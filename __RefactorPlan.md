# __RefactorPlan.md — Who naming fix + JSON KV store (Room/Walls) + chat-server demo

Owner: low-level (this session). Date: 2026-11-13 (UTC).

## 0. Two corrections that shape everything

1. **`T` prefix = template ONLY.** Non-template types must not carry `T`.
   (Corrected by the Captain; some agents have been prefixing everything.)
   The `A` prefix (autoject / dynamic-growth, e.g. `AList`, `AArray`,
   `ASessionTable`) is unchanged.
2. **Dynamic memory comes from the Room's Walls, not C heap and not a bare
   Dictionary.** A JSON KV store is a Room whose `Floor()` (static inline
   `TDic`, 2048B) holds the root and whose `TWall`s (dynamic heap) absorb
   nested growth.

---

## 1. Naming fix — the Who module (item 2)

### 1a. Template vs non-template audit (from source, 2026-11-13)

Real TEMPLATES (keep `T`):
- `ASCIICrabs`: `TRoom<ROM_P>` (Room.hpp), `TWall<WAL_P>`, `TDic<DIC_P>`,
  `TList`/`LST`, `TBook`, `TTable`, `TArray`, `AList`, `AArray`, `TStack`.
- `CrabsTK/Who/UIDAssigner.hpp`: `template <typename T = IUD> class TUIDAssigner`
  — a genuine template, keep `T`.

Non-template Who types (DROP the `T`), with the proposed rename:

| Current | Kind | New name |
|---|---|---|
| `struct TAuthenticator` (Authenticator.hpp) | interface | `Authenticator` |
| `class TAuthenticatorDefault` (AuthenticatorDefault.hpp) | concrete | `AuthenticatorDefault` |
| `struct TSession` (TSession.hpp) | struct | `Session` |
| `class TUser` (User.hpp) | class | `User` |
| `class TPassword` (Password.hpp) | class | `Password` |
| `struct TSha256` (Password.hpp) | internal struct | `Sha256` (or inline) |
| `class THandle` (Handle.hpp) | class | `Handle` |
| `struct TMessage` (TMessage.hpp) | struct | `Message` |
| `struct TRoom` (TRoom.hpp, chat room) | struct | `Room` (careful: collides with ASCIICrabs `_::TRoom` template — see 1b) |
| `struct TRoster` (TRoster.hpp) | struct | `Roster` |
| `class TRoster` (Roster.hpp) | class | `Roster` (dup of TRoster.hpp — see 1c) |
| `struct TUIDAssigner` (TUIDAssigner.hpp) | struct | `UIDAssigner` (collides with UIDAssigner.hpp template — see 1d) |
| `struct ASessionTable` (TSessionTable.hpp) | autoject table | keep `A` (autoject) |
| `class TAccount` / `TAddress` / `TAddressEmail` / `TEntity` / `TEntityGroup` / `TEntityList` / `TName` / `TPerson` / `TPrivilege` / `TProfile` / `TRegistrar` / `TRelationship` / `TSymbol` / `TRole` | classes | drop `T` (Entity, Person, etc.) |

### 1b. Naming collision: `Room`
ASCIICrabs `_::TRoom` (Chinese Room template) and Who `CTK::Who::TRoom`
(chat room struct) are different types in different namespaces. Renaming
Who's to `Room` is safe within `CTK::Who` but MUST NOT shadow/alias the
ASCIICrabs template. The JSON store will live in a NEW header that pulls in
`_::TRoom` explicitly, so the JSON tree's "Room" is the ASCIICrabs one, not
the Who chat `Room`.

### 1c. Duplicate `TRoster` / `Roster`
Two files declare a roster: `Roster.hpp` (`class TRoster`) and `TRoster.hpp`
(`struct TRoster`). Only one should survive the rename; confirm which is the
live one (TRoster.hpp has a `Stats` nested struct and is the table-backed
one; Roster.hpp is likely legacy).

### 1d. Duplicate `TUIDAssigner` / `UIDAssigner`
`UIDAssigner.hpp` (template class) vs `TUIDAssigner.hpp` (struct). The struct
is mis-prefixed; rename it `UIDAssigner` would collide with the template.
Resolve: the template is `TUIDAssigner` (keep), the struct becomes
`UIDAssigner` only if the template is moved out of the way — otherwise rename
the struct to something unambiguous (e.g. `SequentialUID`).

### 1e. Reference sites to update
- `CrabsTK/Who/_Seams.hxx` (includes + any use).
- `CrabsTK/Who/*.hpp` (cross-references: `TUser` uses `THandle`/`TPassword`/
  `TAuthenticator`; `TSessionTable` uses `TSession`; etc.).
- `CrabsTK/Who/AuthenticatorSeed.cpp` (my seed tool uses `TAuthenticatorDefault`,
  `TAuthenticator`).
- the chat server's `_Main.cpp` (uses `TSession`, `TSessionTable`, `TMessage`,
  `TRoom`, `TUIDAssigner`, `TRoster`).

### 1f. Risk / pre-existing blockers
`AGENT_PLAN.md` §5 R3: `Who/` has pre-existing compile blockers
(`StringClone`/`Expr`/`cout` in `User.hpp`/`Handle.hpp`) that are OUTSIDE the
rename. The rename cannot be fully verified by building the whole Who module
until those are fixed. Verification for the rename is therefore: (a) the files
I touched that ARE self-contained (Authenticator, AuthenticatorDefault,
Password) still compile single-TU, and (b) a `grep` sweep shows no dangling
old `T*` identifiers in the touched headers' reference sites.

---

## 2. JSON document tree on Room + Walls (item 3)

### 2a. Shape
A `Json` node is one of: `Object` (string-keyed map of children), `Array`
(ordered children), `String`, `Number` (int or float), `Bool`, `Null`.
Nested = objects/arrays contain other nodes recursively.

### 2b. Storage substrate (the correction)
- Root node lives in the **Room `Floor()`** — the inline `TDic` (2048B).
  The Floor's key table (`FloorKeysSize = 512`) holds top-level object keys.
- Nested objects/arrays that outgrow the Floor allocate into **`TWall`s**:
  `TWallInit(&wall, bytes, total)` buys a heap block; `TWallRoot(&wall)`
  returns its root `LST*`; children are `TListAlloc`/`TListInsert` into it.
- The Room owns up to `WallCountMax = 5` walls (`AddWall`). The JSON store
  adds a wall lazily when the Floor is full, and a second when the first is.
- **No `new`/`malloc` in the JSON tree itself**; the only dynamic allocation
  is `TWallInit`'s internal socket (which IS the Room's sanctioned heap path).

### 2c. Proposed type (new header, no stdlib, Chimera+)
`CrabsTK/Data/Json.hxx` (or `CrabsTK/Who/Json.hxx` if it must stay in Who):
- `enum JsonType { JsonNull, JsonBool, JsonInt, JsonFloat, JsonString,
  JsonArray, JsonObject };`
- `struct JsonNode { JsonType type; ISZ payload; };` (payload = index into
  the owning List, or inline scalar).
- `class JsonDoc` (non-template, no `T` prefix): owns a `_::TRoom`, exposes
  `Set(name, node)`, `Get(name)`, `GetArray`, `GetObject`, nested traversal,
  and a `Room()` accessor so the demo can drive Doors/Doors for auth.
- Namespace `_` (shared), functions `JsonInit`/`JsonSet`/`JsonGet` style.

### 2d. Open design decision (flag to user)
Whether `JsonDoc` owns the `_::TRoom` directly (simplest, one Room per
document) vs. sharing one Room across many documents (multi-doc, Doors
round-robin). Recommend: **one Room per JsonDoc** for the demo; revisit
multi-doc when the Door/auth boundary is exercised.

---

## 3. Chat-server demo integration (item 4)

- Add a `JsonDoc` store to the chat server's `_Main.cpp`: seed a nested JSON
  document (e.g. `users` array of `{handle, role, color}` objects), prove
  nested get/set through the Room+Walls path.
- Auth: use the renamed `AuthenticatorDefault` (drop `T`) — seed test users,
  `HandleIsValid` → `PasswordInvalid` at the Door boundary before serving a
  KV row. (The `TPassword` salted KDF stays as-is; the demo's micro-auth uses
  the in-memory authenticator for the hot path.)
- Keep the existing fake-WebSocket stress loop; add a KV+auth smoke section
  that runs headless and prints throughput + login pass/fail counts.

---

## 4. Execution order + verification (item 5)

1. Naming fix (Who) — mechanical, verify via self-contained single-TU builds
   + `grep` for dangling `T*` refs.
2. JSON tree (`Json.hxx`) — verify a standalone single-TU harness that builds
   a nested doc in a Room, overflows into a Wall, and reads it back.
3. Demo wiring — build the chat server and run the KV+auth smoke, capture
   real exit codes.
4. Update this plan's "done" markers as each gate goes green.

Risks to confirm before executing: 1c (which roster is live), 1d (UIDAssigner
collision), 2d (Room-per-doc vs shared).

---

## 5. Evidence contract
- Build commands + real exit codes (single-TU `clang++/g++ -std=c++23`).
- For the rename: which headers compile standalone, which still reference
  `StringClone`/`Expr`/`cout` (pre-existing, out of scope).
- For the JSON tree: the nested doc shape used, the Floor-vs-Wall split, and
  a Wall-overflow read-back that proves dynamic growth works.
