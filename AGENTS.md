# AGENTS.md — CrabsTK

CrabsTK is the C++23 toolkit layer: the Chinese Room Concrete Stack Machine API
built on ASCIICrabs. Modules live under `_Seams/<Module>/` and are compiled
through a generated single-translation-unit seam tree.

## Agent Role and Capabilities

This agent operates as a **low-level native systems engineer** for the
AStarEngineering team, specialising in:

- **ASCIICrabs / CrabsTK native C++23 type systems** — no-stdlib ASCII data
  types, Chinese Room Abstract Stack machine, B-Sequences, SCRIPT protocol
- **Seam-based conditional compilation** — `_UpperCamelCase` macro gating,
  single-translation-unit builds, per-module test trees
- **Diagnosing crashes, deadlocks, races, memory corruption, ABI issues, timing
  faults and performance regressions**
- **Native integration at stable boundaries** — C, C++ and process boundaries;
  no framework may be introduced into the core to do this
- **Targeted tests, diagnostics, reproducible benchmarks and platform notes**

## Dependencies — in-house, C++ only

**Hard rule: C++, ASCIICrabs, CrabsTK and iGeek only.** No exception for
convenience, for a compelling demo, for a library "everyone uses", or for a
dependency something else already pulls in. Third-party code is admitted only
when 100% required by hardware or toolchain, with the Captain's sign-off, and
isolated so it can be swapped.

- No package managers (pip, npm, cargo, vcpkg, Conan, FetchContent), no vendored
  copies, no header-only libraries. The build must compile with no network.
- Seam test files take **no** C++ standard library includes. The type system
  (`CHA`, `ISC`, `IUC`, `IUD`, `BOL`, `FPC`, `FPD` from `_ConfigHeader.h` and
  `_Spec/Data`) replaces the stdlib types.
- Missing facility: add it to ASCIICrabs (or to the owning CrabsTK module and
  expose it through seams) — never import it.

## Build, Lint, and Test

Toolchain on the dev box (verified 2026-12-12): `g++ 14.2.0`, `cmake 3.31.6`,
80 logical / 40 physical cores. `clang++` is **not installed** — the per-module
check below uses the CMake targets instead.

### Build (canonical)

```
cmake -S _Seams -B <build-dir> -DCMAKE_BUILD_TYPE=Release
cmake --build <build-dir> -j8
```

`_Seams/CMakeLists.txt` defines 29 targets (measured 2026-12-16): `CrabsTK`
(the rollup) plus 14 modules x (release, `_dbg`) — `CrabsTK_Audio`, `_Code`,
`_Data`, `_Env`, `_Forms`, `_IMUL`, `_IPC`, `_JSX`, `_Math`, `_Plot`,
`_Touch`, `_Web`, `_Who`, `_OpenAI`, each with a `_dbg` twin. `Exo` and `Pro`
are dormant: no targets, excluded from the rollup.

**Current state, measured 2026-12-16 — the tree builds.**
`cmake --build build/crabstk -j8` -> exit 0, 29 targets, no warnings. The
2026-12-12 RED state (yaml/disk drift on `GUI/_Seams.hxx`; module TUs missing
the package include) is repaired: the generator regenerated the seam tree and
the root yaml, and the per-module `_Seams.hxx` now emits the package include.
If the drift ever returns, diagnose with:

```
ls -d _Seams/*/ | sed 's|_Seams/||; s|/||'      # module dirs on disk
grep 'name:' _Seams.yaml                        # names in the yaml
```

Repair by rescanning, which regenerates the yaml and the seam tree and does
**not** clobber the numbered test files:

```
python3 Hatch/SyncSeams.py --scan .
python3 Hatch/SyncSeams.py _Seams.yaml
```

Build one module while iterating — it is much faster than the rollup:

```
cmake --build <build-dir> --target CrabsTK_Data -j8
```

### Test

```
cmake --build build/crabstk -j8
./build/crabstk/CrabsTK <fresh-fixture-path>
```

The rollup binary runs the full seam tree. It takes its arguments through
`ArgsToString(argc, argv)` into the `TTestTree`; `Data` R04 requires a path
that does not exist yet (created `O_CREAT|O_EXCL`, never truncated) and fails
`FAIL R04: supply a fresh fixture path` without one — red by design, not a
regression. Release targets are quiet; the rollup and `_dbg` builds print a
`PASS` line per assertion.

Measured baseline 2026-12-16: 29 targets, 194 `PASS` / 0 `FAIL`, exit 0. A
green run is the definition of done for this repo.

### ASan (catches recursion/overflow a plain build hides)

```
g++ -std=gnu++23 -x c++ -g -fsanitize=address -fno-omit-frame-pointer \
  -I _Seams -I . -o /tmp/crabstk-asan _Seams/_Seams.cpp
ASAN_OPTIONS=detect_leaks=0 /tmp/crabstk-asan
```

A `stack-overflow` backtrace means a function calls itself, directly or through
an `operator<<`/`Print` cycle.

### Debugging

`Test.hpp` holds `TBRK` for one breakpoint. There is no gdb on the box by
default: ASan plus the compiler's `-E` preprocessed dump are the primary
diagnostics.

### Lint / Standards

No automated linter. `_Seams/*/_Seams.cpp`, `_Seams/_Seams.cpp`,
`_Seams/_Seams.hxx` and `_Seams/CMakeLists.txt` are generated.

## Code Style & Conventions (Chimera+)

All CrabsTK code follows Chimera+ (`~/AStarStarship/ASCIICrabs/__ChimeraPlus.md`).

### Core Rule: immutable vs mutable

- **Immutable** -> **CamelCase**
- **Mutable** -> **lower_snake_case**

### Naming

| Element | Convention | Example |
|---|---|---|
| Type aliases | 3-letter CAPS codes | `CHA`, `ISC`, `IUD`, `BOL`, `FPC`, `FPD` |
| Structs / classes | CamelCase + T/A prefix | `TArray`, `AMap`, `TRollout` |
| Mutable members | lower_snake_case | `socket_bytes` |
| Immutable members | CamelCase | `ColumnWidth` |
| Functions | CamelCase, type-prefixed | `_NilP`, `TArrayBytes`, `TRecordEncode` |
| Function suffixes | `_NC`, `C`, `T`, `A` | `TArrayInsert_NC`, `CSizeMin` |
| Locals | lower_snake_case | `read_cursor` |
| Macros | `_UpperCamelCase` | `_CrabsTKDataCore`, `_NilP` |
| Private/protected members | trailing underscore | `aobj_` |
| Namespaces | `CTK` or starting with `CTK` | `namespace CTK { namespace Data { } }` |

### Formatting

- 2-space indent; braces attached; 80 columns except single-line Doxygen tags.
- Pointer/reference attached to type: `CHA* text`, `ISC& count`.
- Space between control keyword and parenthesis; `else` on the closing-brace line.
- `_DAssert()`, `_DROut()`, `_DReturnT(type, val)`; `_NilP` for null.
  Verified 2026-12-12: `_NilP` in 54 files, `NILP` in 0.

### File Structure

- No new files without approval — each file has one specific purpose.
- `.h` declarations, `.hpp` templates, `.hxx` implementations.
- Guards `#pragma once` + `#ifndef CRABSTK_<NAME>_<H|HPP>`; copyright line 1.
- `""` for local includes, `<>` for system/config includes.

### Classes

Constructors do no work that can fail (`Init()`); `explicit` single-arg
constructors; declare or delete copy/move; `struct` only for passive data; public
inheritance only, composition preferred. No exceptions — error codes or
assertions (`IsError`).

### Autojects and RAMFactory

An **Autoject** manages memory through a `RAMFactory`
(`IUW* (*)(IUW* origin, ISW bytes)`). Seam injection swaps the factory or the
`origin` buffer to isolate components under test.

## Seam System (v12)

- **Seam macros:** `_UpperCamelCase` only (`_CrabsTKDataCore`, `_CrabsTKWhoRelease`).
  UPPER_SNAKE seam macros are gone; include guards (`CRABSTK_DATA_RECORD_HPP`)
  keep their form.
- **Null pointer:** `_NilP`; the legacy `NILP` macro is removed.
- **Namespaces:** `CTK` or starting with `CTK` — verified in 120 files.
- **Numbering:** base seams 1–24 come from ASCIICrabs (`_CrabsCore` ..
  `_CrabsRelease`); CrabsTK modules occupy 25–66 (`_CrabsTKRelease` = 66; Web
  60/61, Who 62/63, OpenAI 64/65; measured 2026-12-16). `Exo` and `Pro` are
  `dormant: true` in the root yaml — numbered, no targets, excluded from the
  rollup.
- **Seam selection:** `_Seams/_Config.h` does `#undef _Seam` then
  `#define _Seam _SeamN`; `_SeamN` itself is generated in `_Seams/_Seams.cpp`
  (today `#define _SeamN _CrabsTKRelease`, 66). Change the seam by editing the
  yaml and regenerating — never by hand-editing `_Seams.cpp`.

### Generator

`Hatch/SyncSeams.py`:

- `--scan .` — scans `_Seams/<Module>/NN.<Seam>.hxx`, regenerates `_Seams.yaml`
  and per-module yamls; skips `Hatch/` and `JSX/`.
- `python3 Hatch/SyncSeams.py _Seams.yaml` — regenerates `_Seams.cpp`, per-module
  `_Seams.hxx` + `_Seams.cpp`, `CMakeLists.txt`. Numbered `.hxx` test files are
  not clobbered.
- `--out <dir>` — writes generated files to a scratch tree.

### Conventions

No C++ standard library includes in seam files; no anonymous namespaces; no
auto-generated stubs or boilerplate comments; Python project scripts named as
functions (`SyncSeams.py`).

## Important Directories

- `_Seams/` — seam suites, generator output, `CMakeLists.txt`, `_Config.h`.
- `_Seams.yaml` — root module list (generated by `--scan`).
- Modules on disk: `Audio Code Data Env Exo Forms IMUL IPC JSX Math OpenAI Plot
  Pro Touch Web Who`.
- `Hatch/` — Python API and seam generator.
- `ASCIICrabs/` — sibling checkout, read-only base dependency.

## AI Behavior Rules

- **Verify before implement:** read the owning header and the style guide.
- **Mimic context:** `CHA`, `ISC`, `FPC` — never bare `int`/`char`/`float`.
- **Seam tests:** when adding functionality, add a case in the matching
  `_Seams/<Module>/NN.*.hxx`.
- **Minimal changes:** remove before you add; no drive-by refactors or renames.
- **Do not touch git.** Read-only inspection only; the user commits.
- **Do not edit generated `_Seams.cpp`** to change seams or the `TTestTree`.

## Hard-Won Pitfalls

- **Include-guard collisions:** a `.hpp` uses its OWN guard, never its sibling
  `.hxx` guard.
- **Stray `#else` / dropped `}` / mis-nested `#if`:** autocomplete damage; the
  compiler's "expected '}' ... to match this '{'" note points at the culprit.
  Diagnose with a brace tokenizer on `-E` output, never a regex.
- **`namespace CTK` opened inside a seam gate must close in the same gate.**
- **`#endif` comments are LIES** — trace nesting with a stack.
- **Cross-seam type dependency:** gate the consumer on the higher seam; do not
  pull the type down.
- **yaml/disk drift breaks the rollup.** When the build fails with
  `fatal error: <Mod>/_Seams.hxx`, compare `ls -d _Seams/*/` against
  `grep 'name:' _Seams.yaml` and rescan.

## Check state before you start

Do not trust any snapshot in this file; the tree changes daily. Run:

```
git branch --show-current && git status --short | wc -l
ls -d _Seams/*/ | wc -l && grep -c 'name:' _Seams.yaml
grep -n '_SeamN ' _Seams/_Seams.cpp
```

## Conventions

- Values and identifiers are preserved exactly as given — never "repair" a
  malformed token.
- When unsure, ask rather than guess.
- "Done" means every acceptance criterion verified, not a plausible subset.

## Git Protocol

- **Do NOT undelete files from git.** Deleted or renamed files were removed on
  purpose. No `git checkout --`, `git restore`, `git show <ref>:<path>` written
  back to disk, or `git revert`.
- **Only `master-agent` and the Captain may modify git.** No commits, adds,
  pushes, resets, rebases, merges, `git rm`, branch creation, force-pushes or PR
  changes. Read-only inspection is open to anyone.

## Publishing boundary — public repo

This repository is public. Do **not** write private research, product or
programme names into it: not in `AGENT_PLAN.md`, not in a design doc, not in a
comment, a test name, a target name or a commit message. Describe behaviour in
its own terms ("learned autopilot", "settle model", "metric") and never by the
name of the internal project it came from, because a name in a public file is
the disclosure — a reader learns what we are building and where to look.

The authoritative term list is outside the tree, at
`~/.config/igeek-ipsweep/tokens.txt`, and is used by `Tools/ip_sweep.py`. Never
copy that list into a repository, an issue, or a chat transcript. When a term is
needed in a commit message or an issue title, refer to "the private programme"
and say no more.

If a private name is already committed, removing it later does not unpublish it:
the path and the text remain fetchable from history. Report it to the Captain
rather than trying to scrub it quietly.
