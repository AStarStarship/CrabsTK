# CrabsTK Design

*Status: first draft. This is a design document, not a normative specification.
Where it disagrees with the code, the code wins; where the code disagrees with
`../ASCIICrabs/_Spec/`, the RFC wins and the code is a bug. Nothing here is
invented to fill a hole: what does not exist is labelled as missing.*

*Snapshot: branch `Current`; build and test status re-measured 2026-12-16
(section 15). The tree moves daily; re-read before acting on any status claim
below.*

---

## 1. What CrabsTK Is

CrabsTK is the concrete layer of the AStarship native stack. ASCIICrabs defines
the abstract machine — ASCII Data Types, the Chinese Room, B-Sequences, the
Uniprinter. CrabsTK turns that into things a person can use: an HTTP server, a
JSX renderer, a vector canvas, a chart engine, a text editor, an identity
database, a device-control surface, a compiler for IMUL.

The README is the positioning statement, and it is accurate:

> CrabsTK (Crabs Toolkit) is a C++ API, Hybrid Embedded-C++ webapp API, and
> IMUL (I am You Language) toolkit for making intelligent connected software
> and art.

Three product shapes follow from that sentence, and this document is organised
around them:

1. **Terminal applications** — the seam harness, the test ladder, ASCII charts,
   the Uniprinter. Everything that runs before a window exists.
2. **Web applications** — a POSIX-socket HTTP server, exact-match routing, and
   an HTML renderer driven by a JSX element tree that lives on the Crabs Stack.
3. **Graphical and WebGL widgets** — one vector drawing API (`Exo`) with three
   backends: headless CPU raster, an SDL3/OpenGL 3.3 window, and an offscreen
   render target — plus a software z-buffer rasterizer for 3D, and `Plot` on
   top of the raster layer.

Positioning in the stack:

```
  iGeek                 applications, OS integration, agent runtime
    ^
  CrabsTK               this repository: web, vector graphics, widgets,
    ^                   identity, data, devices, math, compilers
  ASCIICrabs            ASCII Data Types, Crabs machine, Uniprinter, seams
    ^                   (no OS, no hardware, no third-party code)
  C++23 compiler
```

## 2. Design Axioms

ASCIICrabs has axioms A1–A8. CrabsTK inherits all of them and adds the ones
that only make sense once an application exists.

**B1. ASCIICrabs' rules are not renegotiated here.** No C++ standard library in
module code, no exceptions, errors as values, one memory model, seams not stubs,
Chimera+ naming. CrabsTK is where those rules get *used*, and usage is where
they are tested.

**B2. The Room is the application's memory model.** An application owns exactly
one `_::TRoom<>`; every dynamic buffer it needs is a Wall of that Room. A
component that allocates outside the Room has created a second memory model and
is wrong by construction. `Exo::AVCanvas` makes this explicit: there is no
constructor that gives you a canvas without a Room (`Exo/Canvas.h`).

**B3. One translation unit per executable.** The library is compiled by
`#include`ing the seam tree into one `.cpp`. Macro state, seam selection, and
`namespace CTK` are therefore consistent by construction rather than by
convention.

**B4. A seam is the unit of delivery.** A feature is not complete until it has
a numbered seam file, a test in that file, and a `CMake` target that runs it.
The seam ladder is the integration gate, not a formality.

**B5. Third-party code is quarantined to a single file, and named.** CrabsTK
does link against SDL3, Dear ImGui, MKL/CUBLAS, and the nanovg GL backend. Each
lives in exactly one place, behind one class, so it can be replaced. Section 14
is the ledger; nothing else in the tree is allowed to grow a dependency.

**B6. Buffers are caller-owned and bounded.** Every public entry point takes an
output pointer and a capacity. There is no hidden allocation in the request
path, the render path, or the encode path. If a value does not fit, the call
fails and says so; it does not grow a buffer behind the caller's back.

**B7. Single-threaded until proven otherwise.** The web server is one accept
loop. The renderer is one frame at a time. Concurrency exists only at the IPC
boundary (`IPC/Pipe`, futex/mmap) and it is explicit there. A callback is a
boundary; a signal handler is not.

**B8. Text is the exchange format.** B-Sequences between rooms, HTTP between
processes, HTML to the browser, ASCII to the terminal, JSX source to the
compiler. Binary formats exist (the `Data` record wire format, RGBA pixels) but
they are always described by a tag the text layer can name.

**B9. A backend is a vtable, not a `#ifdef`.** `Exo` draws through
`RenderContext` with a params struct (`SHeadless`, `NVGparams`) so the same
drawing code produces pixels on the CPU or triangles on the GPU. Where a
`#ifdef` is unavoidable it is one line at the include, never woven through the
algorithm.

**B10. Report the status you measured.** The build state in section 15 is
reproduced with commands and exit codes. A green claim without a command is a
rumour.

## 3. Architecture at a Glance

```
  +----------------------------------------------------------------------+
  |                        APPLICATION (your main)                       |
  |   one TRoom*, one seam N, one loop; handlers are plain functions      |
  +----------------------------------------------------------------------+
      |                    |                     |                   |
      v                    v                     v                   v
  +---------+        +-----------+        +-----------+       +-----------+
  |  Web    |        |   JSX     |        |   Exo     |       |  Touch    |
  | server  |<------>| tree +    |        | VG/Canvas |       | HMI       |
  | routes  |  HTML  | Render    |        | Window    |       | widgets   |
  +---------+        +-----------+        +-----------+       +-----------+
      |                    |                     |                   |
      |                    v                     v                   |
      |              +-----------+        +-----------+             |
      |              |   Plot    |------->| IDraw /   |             |
      |              | charts    |        | Image     |             |
      |              +-----------+        +-----------+             |
      |                    |                     |                   |
      v                    v                     v                   v
  +----------------------------------------------------------------------+
  |  Data    Record/Dataset/AsciiPlot   Forms  TextEdit   Math  BLAS      |
  |  Who     identity/auth              Pro    projects   IPC   pipes    |
  |  Env     secrets   OpenAI  client   Code   lexer      Audio ADSR      |
  +----------------------------------------------------------------------+
  |                       ASCIICrabs (seams 1..24)                       |
  |   Array List Map Set Loom Book Table Dic Room Door Slot BIn BOut      |
  |   AType BSeq Uniprinter ROut RIn Autoject Math BigInt Hash Clock      |
  +----------------------------------------------------------------------+
  |                            C++23 compiler                            |
  +----------------------------------------------------------------------+
```

Layer rules:

| Layer | May call | May not call |
|---|---|---|
| Application | anything below it | into `_Temp/`, into another module's private state |
| Web, JSX | Exo, Plot, Data, Who, Forms, Env, ASCIICrabs | SDL, GL, ImGui directly |
| Exo, Plot | IDraw, Image, ASCIICrabs, C math at leaf | Web, Who, Pro |
| Data, Forms, Math, Who, Pro, Env, IPC, Code, Audio | ASCIICrabs + POSIX | Exo, Web |
| ASCIICrabs | C++ core language only | everything in this repo |

The reverse edges are the ones that bite. `Plot` includes `Exo/Image.h` and
`Exo/IDraw.h` (`Plot/Plot.h:11-12`) — so a terminal application that only wants
`Data::TAsciiPlot` must *not* include `Plot`, or it drags the raster layer in.
That is why ASCII plotting lives in `Data` and pixel plotting lives in `Plot`.

## 4. The Module Map

Seam numbers are the `#define`s emitted in `_Seams/_Seams.cpp` (measured
2026-12-16: `_CrabsRelease` 24 is the ASCIICrabs ceiling; CrabsTK owns 25–66,
ceiling `_CrabsTKRelease` 66, with Web 60/61, Who 62/63, OpenAI 64/65). `Exo`
and `Pro` are dormant: they have numbers but **no `CMake` targets** and are
excluded from the rollup; `JSX` is numbered (48/49) and has targets — see
section 15.

| Module | Seams | Owns | Maturity |
|---|---:|---|---|
| `Audio` | 25–26 | `SoundWave`, `ADSR` envelope | stub-thin; 2 files |
| `Code` | 27–29 | `Lexer`, `Parser`, `Fitter`, `CommentStripper`, `CodeModule` | working tools; uses `<stdio.h>`/`<stdlib.h>` in the stripper |
| `Data` | 30–34 | `TRecord`/`TRollout` wire format, `TWriter`/`TReader` dataset I/O, `TAsciiPlot` | the most rigorously specified module (Records.md, AsciiPlot.md); its verifier script is still missing from the tree |
| `Env` | 35–36 | `TEnvVar`, `TEnvTable<64>`, `.env` loader | complete and documented (`Env/Env.md`) |
| `Exo` | 37–38 (**dormant**) | VG vector renderer, `AVCanvas`, `AWindow`, `ATexture`, `ARenderTarget`, `AImage`/`CImage`, `IDraw`, `FontStash`, `TrueType`, `RectPack`, `IMGui`, `Exo.h` 3D raster | the deepest module; dormant — no targets, excluded from the rollup |
| `Forms` | 39–40 | `TextEdit` (layout, undo, selection, UTF-8-aware caret) | one class, complete, no form validation yet despite README |
| `IMUL` | 41–42 | `Parser`, `MetaTags`, `UML` for the IMUL compiler | spec + parser skeleton |
| `IPC` | 43–47 | `Pipe` (socketpair + shared rings), `Ring`, `TwoProc` | low-level, futex-based, POSIX-only |
| `JSX` | 48–49 | `TJsx` element tree on the Crabs Stack, `Render` → HTML, `JsxToCpp` transformer | working; runs last in the rollup and is green (measured 2026-12-16) |
| `Math` | 50–52 | `Vector`/`Matrix`, `Blas` (MKL), `CudaBlas`, `Stem` | BLAS paths depend on vendor headers |
| `OpenAI` | 64–65 | chat-completion client over POSIX sockets | single endpoint, `OpenAiChat.cpp` |
| `Plot` | 53–55 | `Figure`, `Axis`, 2D/3D/contour/quiver charts rasterized into an `AImage` | broad API; builds and runs green in the rollup (measured 2026-12-16) |
| `Pro` | 56–57 (**dormant**) | `Project`, `Task`, `Mission`, `Issue`, `Schedule`, `Workspace`, `Git` | data model only; dormant — no targets |
| `Touch` | 58–59 | `Widget`, `Button*` (DMX, MIDI, Macro, Page…), `Mixer`, `Control*`, `Param` | **legacy**: `new`, linked lists, PascalCase methods |
| `Web` | 60–61 | `THttpRequest`, `THttpResponse`, `TRoute`, `WebApp` | working single-threaded server |
| `Who` | 62–63 | `User`, `Password`, `Session`, `Roster`, `Authenticator*`, `Registrar`, `Account` | auth works in memory (issue #207); some headers still reference `StringClone`/`cout` |
| `Hatch` | — | Python: `SyncSeams.py`, `CreateProject.py`, `SeamsToYaml.py`, `VerifyJsx.py`, `CppToAscii.py` | the generator that keeps the seams honest |
| `_Agent`, `_Temp` | — | agent handoffs, scratch ports | not product code |

The naming story still matters for reading the tree: `Exo` *is* the old `GUI`
+ `Image` modules after a rename. Resolved (measured 2026-12-16): the macros in
`_Seams/Exo/_Seams.hxx` are `_CrabsTKExoCore`/`_CrabsTKExoRelease`, and the
root `_Seams.yaml` lists `Exo` (dormant) and `JSX` (`rollup_last`) while
listing neither `GUI` nor `Image`; the rename no longer breaks the build
(section 15).

## 5. The Application Spine

Every CrabsTK application, whatever its shape, is built the same five ways.
Get these right and the rest is module choice.

### 5.1 One Room, passed by reference

```cpp
#include <_Seams.hxx>       // the whole library for seam N

namespace {
_::TRoom<ROM_D> AppRoom("app");   // noncopyable; lives for main's lifetime
}

ISC main(ISC argc, CHA** argv) {
  ...
}
```

`TRoom` is noncopyable by design (deleted copy and assignment). It is
constructed once at the top and handed down by reference. `Exo::AVCanvas::Init`
takes `ARoom&` — `using ARoom = _::TRoom<ROM_D>` — and refuses any other path:
"a canvas without a Room would be a second memory model". Applications never
name `ROM_D` themselves; the alias is the contract.

Inside the Room: the **Floor** is inline state (a 2048-byte `TDic`-backed
List), each **Wall** is a larger block bought from the platform and registered
with `AddWall` (up to `WallCountMax = 5`). Data is offset-addressed and
type-tagged, so it survives re-basing and serializes without pointer fixups.

### 5.2 One translation unit, one seam

The seam number selects which fractions of the library exist:

```
_Seams/_Config.h      #undef _Seam / #define _Seam _SeamN
_Seams/_Seams.cpp     #define _SeamN _CrabsTKRelease         (today; 66)
```

`_Seams/_Seams.cpp` is generated. It defines seams 1–66 (measured
2026-12-16), includes one `_Seams.hxx` per module, and ends in either the
release runner or the test tree:

```cpp
ISC main(ISC arg_count, CHA** args) {
  const CHA* argss = ArgsToString(arg_count, args);
  #if _Seam == _SeamN
  return SeamResult(CTKTest::Release(argss));
  #else
  return SeamResult(TTestTree<CTKAudioTest::Main, ..., CTKOpenAITest::Main>(argss));
  #endif
}
```

So the shipped binary *is* the test binary at any seam below the top. Build
with `_Seam == _SeamN` to get a library whose `main` runs the release checks;
build lower to run the ladder. Change the seam by editing the yaml and
regenerating with `Hatch/SyncSeams.py`, never by hand.

### 5.3 Errors are pointers

`IsError(x)` over a pointer-sized error value; `_NilP` for null; `_DAssert`,
`_DROut`, `_DReturnT`. No exceptions anywhere in module code. A function that
can fail returns a status enum (`RecordStatus`, `PlotStatus`, `EnvStatus`,
`TextEditKey` handlers returning `ISC`) or a pointer that `IsError` can test.

The practical consequence for application code: there is exactly one error
path, it is cheap, and it is visible at the call site. The machine has one
failure mode — disconnect, report, let the caller decide — and so does the app.

### 5.4 The frame

Everything animated or interactive is a frame:

| Component | Begin | Draw | End | Present |
|---|---|---|---|---|
| `AWindow` (GL) | `BeginFrame()` | GL / VG / ImGui calls | `EndFrame(r,g,b,a)` | `Swap()` |
| `AVCanvas` (CPU) | `BeginFrame()` | `BeginPath`/`MoveTo`/`LineTo`/`Circle`/`Fill`/`Stroke` | `EndFrame()` | buffer is `Image()` |
| `ARenderTarget` | `BeginFrame()` (clears to bg) | `Blit`, `FillRect`, `IDraw` | `EndFrame()` (no-op hook) | buffer is `Canvas()` |
| `IMGui` | `NewFrame(window)` | `ImGui::` calls | `Render(window)` before `Swap` | — |

The symmetry is deliberate: the same widget-drawing code can be pointed at a
window, an offscreen buffer, or a test image without knowing which.

### 5.5 Where the application's code lives

Handlers and callbacks are **plain free functions**, not members:

```cpp
using TRouteHandler = void (*)(THttpRequest& req, THttpResponse& resp);
```

There is no application object, no registration singletons, no virtual
`IApplication`. The app is a `main` and a set of functions; the Room is the
state. This is what makes a CrabsTK app trivially testable in a seam: the seam
calls the same functions with the same buffers.

## 6. Terminal Applications

A terminal app is the honest baseline: no window, no sockets, no GPU. CrabsTK
has all the pieces, and they are the oldest and least fragile in the tree.

### 6.1 Output: the Uniprinter

`_::ROut` is the console leaf, reached as `_ROut` or `RefOut()`. It is a
printer — anything with `operator<<` — and it carries formatters as value
types:

```cpp
_ROut << "frame " << frame << " took " << _::Linef('=', 40) << '\n';
_ROut << _::Headingf("Telemetry") << _::Indentf(2) << "cpu ";
_ROut << _::Hexf(cycles) << _::Binaryf(mask) << _::Sizef(bytes);
```

Available formatters (declared in `ASCIICrabs/ROut.hxx`): `Hexf`, `Binaryf`,
`Headingf`, `Centerf`, `Rightf`, `Linef`, `Repeatf`, `Indentf`, `Charsf`,
`Sizef`, plus `ATypef`, `AErrorf`, `ATypeValue`, `ATypePtr`, `TSizeCodef`.
Integers print through the Puff algorithm, floats through Ryu — both are
in-house, both are tested by the ASCIICrabs ladder.

There is no `printf`, no `iostream`, no locale. Width and padding are the
formatter's job, so a terminal UI is a sequence of `<<` with layout objects,
never a format string.

### 6.2 Input: `RIn`

`_::RIn` mirrors the output side: constructors bind a destination (a `CHA&`, a
`CHA*` plus buffer size, and the same for `CHB`/`CHC`, and the integer and
float forms), and the extraction operator fills it. It is a scanner, not a line
editor: it reads a token, converts it, returns.

For interactive editing — a REPL, a config screen, a text field in a TUI — the
same `Forms::TextEdit` that backs the graphical editor is usable headless:

```cpp
CHR buffer[128] = "hello";
TextEdit edit;
TextEditMetrics metrics;      // nil hooks → built-in monospace: 8 px/char,
edit.Start(buffer, sizeof(buffer), metrics);  // 20 px rows, one row/line
edit.Key(TextEditKey::Left | TextEditKey::Shift);
edit.Input(CHR("!"), 1);
```

`TextEdit` never allocates: it edits a caller buffer in place, keeps undo and
redo in a 99-record / 999-character state (`TextEditState::undo`), and steps
the caret by whole characters via `SScan`, so UTF-8 sequences are never split.

### 6.3 Charts in a terminal: `Data::TAsciiPlot`

`TAsciiPlot<Width, Height>` is a bounded ring of `FPC` samples and a renderer
that emits a connected ASCII chart with LF rows and a final NUL:

```cpp
Data::TAsciiPlot<60, 12> plot = {};
Data::TAsciiPlotClear(plot);
Data::TAsciiPlotPush(plot, sample);            // keeps the newest W values
CHA chart[(60 + 3) * (12 + 2) + 1];
IUC written = 0;
if (Data::TAsciiPlotRender(plot, chart, sizeof(chart), &written) == Data::PlotOK)
  _ROut << chart;
```

Constraints are compile-time: `Width` 1–160, `Height` 1–60, a
`static_assert` on both, and `Bytes = (Width+3)*(Height+2)+1`. Capacity
includes the NUL, `written` excludes it, and failure leaves the output buffer
untouched. No heap, no GUI, no OpenGL, no timestamps, no interpretation — the
plot is a window on numbers, and the numbers are the application's business.

This is the terminal counterpart of `Plot` and deliberately a separate module:
`Plot` rasterizes into an image and pulls in `Exo/Image.h`; `TAsciiPlot` pulls
in nothing.

### 6.4 The test ladder *is* a terminal app

`TTestTree<...>` plus `_ATestBegin`/`_DAssert` produce the richest terminal
application in the repository: a runner that walks seam suites in order, prints
a per-test verdict, and stops at the first failure with a `TBRK`-friendly
breakpoint. `ArgsToString` turns `argv` into one `CHA*`; `SeamResult` converts
the tree's return into a process exit code, which is what CI reads. The
contract is one line: a green run is the definition of done.

### 6.5 What a terminal app is not

There is **no terminal abstraction** in CrabsTK. No terminfo, no ANSI escape
generation, no cursor addressing, no key-code decoder for arrows or function
keys beyond `Forms::TextEditKey`'s enumerated set, no resize signalling, no raw
mode switching. A full-screen TUI today would have to emit escapes itself and
read `RIn` tokens.

That is a real gap, and it is the cheapest useful module on the list: a
seam-gated `Term` module owning (a) a fixed 80×24-or-query cell buffer, (b)
dirty-cell diffing to minimal write sequences, (c) escape parsing for key
input, (d) SIGWINCH → resize. Everything it needs already exists —
`TAsciiPlot` shows the bounded-buffer style, `TextEdit` shows the key model,
`Data` shows the wire discipline. It is listed in section 17, not pretended
into existence here.

## 7. Web Applications

The webapp story is the one the README leads with, and it is smaller and more
specific than the phrase "web framework" usually implies. It is: a blocking
HTTP/1.1 server, exact-match routing, and an HTML renderer over a JSX tree.

**Sync 2026-12-17 (WebGL IDE design §1, §4, §9.5):** JSX is the Door for
server-rendered pages (login, reports, no-script fallback). The WebGL IDE
client is **not** a JSX page: it is the **C++ WebGL widget** — Exo/VG rasterizes
into a Room Wall, the RGBA frame goes to a WebGL canvas through a thin WASM
host, and the same widget code is reskinned as the native UI (Qt6 Linux,
Win32/D2D, Cocoa/Metal, iOS, Android). The WASM pattern is measured in iGeek
(`Worlds/Terminal/WebGL`, `Worlds/ExoArena`). First slice measured
2026-12-17: the IDE door builds `door.wasm` (16,636 B) + `door.js`
(11,076 B) + host glue `app.js` (8,105 B) and serves the IDE shell from
the IDE daemon at `/`. The same contract is in ASCIICrabs Design.02 §6.8 and
iGeek Design.09 §18; one `TRoom` per process,
dynamic memory via `TWall`, stack-first.

### 7.1 The pieces

```
  browser ──TCP──> WebApp::Run()
                      accept → recv (8 KiB, 10 s timeout)
                          → THttpRequest::Parse
                              → WebApp::Match  (exact path, 32 routes)
                                  → TRouteHandler(req, resp)
                                      → resp.SetHtml(...) / SetText / SetRedirect
                          → THttpResponse::Serialize (16 KiB out)
                      send → close
```

`Web/WebApp.hxx` defines four types and nothing else:

| Type | Shape | Notes |
|---|---|---|
| `THttpRequest` | `method[16]`, `target[512]`, `headers[4096]`, `body[1024]` + lengths | fixed, stack-allocated, no allocation |
| `THttpResponse` | `status`, `content_type[64]`, `location[256]`, `body[8192]` | defaults to 200 |
| `TRoute` | `path[256]`, `path_len`, `handler` | 32 per app |
| `WebApp` | `routes[32]`, `port` (default 18080), `bind_addr` (default loopback), `jsx`, `ctx` | plus `Run()` |

`Parse` is a hand-written scanner: first token is the method, second is the
target, headers run to the blank line, the rest is the body. It does not
percent-decode, does not parse query strings, does not canonicalise paths, and
does not look inside headers.

`Serialize` writes a status line from a fixed table (200, 301, 302, 303, 400,
404, 405, 500, 501, 503, 507; anything else becomes `500 Error`), an optional
`Location`, `Content-Type`, `Content-Length`, `Connection: close`, and the
body.

### 7.2 Routing

`Match` compares `path_len` and then bytes. Exact match only — no prefix
routes, no parameters, no wildcards, no trailing-slash tolerance, no
method-based dispatch (check `req.method` inside the handler). Thirty-two
routes is the ceiling; the thirty-third is silently dropped
(`if (route_count >= 32) return;`).

For a real application this means a small dispatcher function is the honest
pattern:

```cpp
void Dispatch(THttpRequest& req, THttpResponse& resp) {
  if (req.target_len > 5 && SamePrefix(req.target, "/api/", 5)) {
    ApiRoute(req, resp);       // your own sub-router, parameters live here
    return;
  }
  resp.status = 404;
  resp.SetText("404 Not Found");
}
```

### 7.3 HTML from a JSX tree

Two paths produce the same page.

**Runtime path.** `CTK::JSX::TJsx<ISZ, ISY, DT, CHS, CHT, HSH>` is an element
tree living on a caller-owned Crabs Stack buffer. Each element is an object
allocated out of that stack (`AddObject`), named (`SetTag`), given props, text
and children, then rendered from a context:

```cpp
TJsx<ISC, ISC, DTB, CHR, CHR, IUC> jsx;
void* arena = /* caller memory */;
jsx.Init(arena, bytes, total);

ISC ctx  = jsx.NewContext(8);                  // var -> string table
jsx.SetVar(ctx, "hits", "42");

ISC page = jsx.AddObject(16384, 32, 2048);     // dic bytes, entries, key bytes
jsx.SetTag(page, "div");

ISC h1   = jsx.AddObject(16384, 32, 2048);
jsx.SetTag(h1, "h1");
jsx.SetProp(h1, "class", "title");             // static attribute
jsx.AddText(h1, "Telemetry");
jsx.SetChild(page, h1);                        // append child index

CHA html[8192];
ISZ n = jsx.Render(html, sizeof(html), ctx, page);
```

`Render` walks the tree and emits `<tag attr="value">text</tag>`, resolving
`SetDynProp` attributes against a context created by `NewContext` and filled by
`SetVar` — that is how a page gets per-request values without rebuilding the
tree. Bounds are hard: source ≤ 64 KiB, depth ≤ 64, ≤ 4096 elements.

**Verified by building it** (probe: `_Seams/_Config.h`,
`ASCIICrabs/_Package.hxx`, `JSX/Jsx.hxx`, `-D_SeamN=56` in the then-current
numbering):

```
n=57 html=<div><h1 class="title">Telemetry <live> & well</h1></div>
```

**That output was a bug, since fixed (measured 2026-12-16).** The probe above
records the pre-fix renderer. `AddText`/`SetProp` values now pass through
`EmitEscaped` (`JSX/Jsx.hxx:336-384`): `&` first, then `<`/`>`, plus `"` in
attribute values, with the growth counted in the capacity check. The seam
tests that specify the contract, `JsxRegr_HtmlEscape`
(`_Seams/JSX/01.Core.hxx:237`) and `JsxRegr_AttrEscape` (`:260`), now run in
the JSX module — which the generated `Release.hxx` places last in the rollup
(`rollup_last`) — and that rollup is green: 194 PASS / 0 FAIL (measured
2026-12-16).

**Compile-time path.** `JSX/JsxTransform.hxx` implements `JsxToCpp`: it parses
JSX source and emits an includable C++ builder

```cpp
inline ISC Build<Name>(TJsx<ISC,ISC,DTB,CHR,CHR,IUC>* j, ISC ctx, ISC* out_root);
```

returning 0 on success and a negative byte-offset diagnostic otherwise. The
grammar is deliberately narrow — one root, `name="static"` or `name={var}`
attributes, text children, self-closing tags — and it **rejects** fragments,
spread, comments, mismatched closes, `>` inside text, and any overrun of the
depth/element/source limits rather than guessing. HTML escaping is the
renderer's job, not the transformer's.

So a page is either a tree you build (dynamic, data-driven) or a builder
function generated from markup (static, fast) — and both end at
`TJsx::Render`.

### 7.4 Forms, identity, secrets

The pieces compose without a framework:

* **`Forms::TextEdit`** — a `body[1024]` field is enough to feed a
  `TextEdit` bound to a caller buffer; single-line mode rejects newlines.
* **`Who`** — `AuthenticatorDefault` validates a handle/password pair in
  memory; `Session`, `Roster`, `Privilege`, `Role` model the rest. Issue #207
  delivered the in-memory auth path.
* **`Env`** — `TEnvTable<64>` loads a `.env` file into a bounded,
  pointer-free table so an app can read `SLAVE_HOST`, an API key, or a port
  without strings allocated at runtime.
* **`SetRedirect` + status 303** — the post/redirect/get pattern the response
  type already supports.

### 7.5 The server loop, exactly

`WebApp::Run()` is a blocking, single-threaded accept loop with three
deliberate defences, all documented in comments at the site:

1. `accept()` retries on `EINTR`/`EAGAIN` instead of dying on a hiccup.
2. `SO_RCVTIMEO` of 10 s per client, so a browser that opens a socket and never
   sends cannot wedge the server in `recv()` forever.
3. The recv loop stops at the first `\r\n\r\n`, and on timeout it **breaks**
   rather than continuing — the comment calls out the earlier bug where a
   second stall re-entered `recv()` on the same dead fd and hung the process.

Per connection: at most 8191 request bytes, at most 16384 response bytes, one
request, then `close`. Backlog is 8.

### 7.6 Limits and non-goals (measured, not aspirational)

Absent today, and each is a decision rather than an oversight:

| Not present | Consequence | Where it would go |
|---|---|---|
| keep-alive | one TCP connection per request; `Connection: close` is always sent | `WebApp::Run` |
| threads / fork | one request at a time; a slow handler stalls everyone | new `Web` seam, or `IPC/TwoProc` |
| TLS | plaintext only; terminate elsewhere | out of scope for an in-house stack without crypto review |
| chunked / streaming bodies | body capped at 1024 bytes; larger POSTs truncate | `THttpRequest` |
| percent-decoding, query parsing | handler sees the raw target | `Web` helper, ~80 lines |
| static file serving | no file→response path | `Web` + `Data/TReader` |
| cookies / session store | nothing sets or reads `Set-Cookie` | `Who/TSessionTable` + `Web` |
| compression | no gzip/deflate anywhere in the tree | — |
| image encoding | **no PNG/JPEG encoder exists** (grep: no `png`, `zlib`, `jpeg` outside `_Temp`) | see 8.9 |
| HTML escaping | **done** (measured 2026-12-16): `Render` escapes text/attribute values via `EmitEscaped` (7.3) | `JSX/Jsx.hxx` `Render` |

The last row is the one that blocks the obvious composition, so it gets its own
subsection.

### 7.7 Worked example: a page in twenty lines

```cpp
static TJsx<ISC, ISC, DTB, CHR, CHR, IUC> Page;
static CHR Arena[65536];

static void Index(Web::THttpRequest& req, Web::THttpResponse& resp) {
  Page.Init(Arena, sizeof(Arena), 4096);
  ISC ctx = Page.NewContext(4);
  Page.SetVar(ctx, "hits", "42");

  ISC el = Page.AddObject(16384, 32, 2048);
  Page.SetTag(el, "div");
  Page.SetProp(el, "class", "stat");

  ISC t = Page.AddObject(16384, 32, 2048);
  Page.SetTag(t, "span");
  Page.SetDynProp(t, "title", "hits");     // resolved from ctx at render time
  Page.AddText(t, "requests");
  Page.SetChild(el, t);

  CHA out[8192];
  ISZ n = Page.Render(out, sizeof(out), ctx, el);
  if (n > 0) resp.SetHtml(out);
  else { resp.status = 500; resp.SetText("render failed"); }
}

ISC main() {
  Web::WebApp app;
  app.Route("/", Index).Port(18080);
  return app.Run();          // blocking; Ctrl-C to stop
}
```

Note the API shape: `Run()` takes no arguments and `Port()` returns `WebApp&`
for chaining, so the chain form is the one that compiles. The header comment
at `Web/WebApp.hxx:25` now reads `app.Port(18080).Run();` (fixed, measured
2026-12-16).

## 8. Vector Widgets: One API, Three Backends

`Exo` is the drawing layer, and it is the part of CrabsTK with a real design
thesis: **a widget is a path list plus state, and the backend is a parameter.**

### 8.1 The model

`Exo::VG` is a port of NanoVG into the ASCIICrabs type system: no C heap (all
allocation routes through a RAMFactory shim), no `<string.h>`, `FPC` maths via
the `_::` kernels. It provides the state and geometry a widget needs —
`ExoSave`/`ExoRestore`, transforms, `RenderState` with fill and stroke
`VectorPaint` (solid, linear gradient, box gradient, image pattern), miter
limit, line join/cap, shape anti-aliasing, and a font stack.

Rendering works on a `RenderContext` whose `RenderParams` carry a vtable
(`renderCreate`, `renderViewport`, `renderFlush`, `renderDelete`) and a
`userPtr`. That `userPtr` is the entire backend switch:

* **headless**: `SHeadless { CImage* img; IUA* pixels; ISC w, h; ISC* indices; }`
  — rasterizes strokes and fills into a caller image on the CPU.
* **GPU**: `NVGparams` — the nanovg GL backend (`Exo/nanovg_gl.h`) turning the
  same paths into triangles for an OpenGL 3.3 core context.

### 8.2 Backend A — `AVCanvas` (headless, CPU)

```cpp
Exo::AVCanvas canvas;
canvas.Init(AppRoom, 320, 200, Exo::IWhite);   // Room, width, height, bg
if (!canvas.Ready()) return 1;

canvas.BeginFrame();
canvas.Clear(Exo::IWhite);
canvas.BeginPath();
canvas.Circle(160, 100, 48);
canvas.Fill(Exo::IBlue);
canvas.BeginPath();
canvas.MoveTo(0, 200); canvas.LineTo(320, 0);
canvas.Stroke(Exo::IRed, 2.0);
canvas.EndFrame();

Exo::CImage& pixels = canvas.Image();          // RGBA8, top-left origin
```

`AVCanvas` allocates its pixels, renderer state, and polygon scratch from **one
Wall of the application's Room** (`_::TWall<> wall_` registered with `room_`),
so the canvas rises and falls with the Room, not with a per-canvas heap. Its
destructor detaches only its own Wall.

This backend is what makes `Exo` testable: pixel assertions in a seam need no
window, no GL, no display.

### 8.3 Backend B — `AWindow` (SDL3 + OpenGL 3.3 core)

```cpp
Exo::AWindow window;
if (!window.Init(1280, 720, "CrabsTK")) return 1;
while (window.Open() && window.Poll()) {
  window.BeginFrame();
  // GL calls, VG drawing, ImGui
  window.EndFrame(0, 0, 0, 255);
  window.Swap();
}
window.Close();
```

`AWindow` owns the `SDL_Window`, the `SDL_GLContext`, and the swap interval;
the context is current for the window's lifetime. `Native()` exposes the
`SDL_WindowID`, `SdlWindow()`/`GlContext()` the raw handles for the third-party
backends.

`ATexture` is the CPU→GPU bridge: `Upload(CImage&)` fills a GL texture from a
rasterized image, `Draw(target_w, target_h, x, y, w, h)` blits it. Its intended
use is documented at the site — rasterize with `Exo`/`Plot`, then `Upload`,
then composite. This is also how a *plot* becomes a *widget*.

> Caveat, stated because it is true: `AWindow` includes `<SDL3/SDL.h>` and
> `<SDL3/SDL_opengl.h>` (`Exo/Window.h:6,12`). It is the only place in the tree
> that does, and it is why the Exo module cannot be compiled in a
> dependency-free check without SDL3 present. A1 in ASCIICrabs says "no
> third-party"; B5 here says "quarantined to one file, named in the ledger".
> The two claims coexist only as long as this stays the single site.

### 8.4 Backend C — `ARenderTarget` (offscreen CPU mirror)

```cpp
Exo::ARenderTarget target(640, 480);           // owns an AImage
target.BeginFrame();                           // clears to bg
target.Blit(figure.Canvas(), 0, 0);
target.FillRect(0, 0, 640, 24, Exo::IGray);
target.EndFrame();
```

It mirrors the window's `BeginFrame → draw → EndFrame` discipline with no GL at
all, so code written against `ARenderTarget` can be moved to `AWindow` by
changing one constructor. It is the sane default for tests and for
frame-into-image pipelines.

### 8.5 Fonts

Three layers, in dependency order:

1. **`Exo/TrueType.h`** — an in-house TrueType parser (tables, cmap, glyf,
   hmtx), the sanctioned decoder. It replaces stb_truetype's role without
   stb's `<math.h>`.
2. **`Exo/FontStash.h`** — glyph atlas packing and text measurement over a font
   collection, with its own allocator shim.
3. **`Exo/VG`** — text as a draw call (`nvgText*` semantics: fill, stroke,
   align, blur, letter spacing).

`Exo/RectPack.h` provides the rectangle packer the atlas uses, exposed
separately because packing is also useful for UI layout.

The open design item: the text pipeline (fontstash → glyph → vertex) still
carries its legacy shape. Converting it to the Uniprinter Unicode API was
judged a redesign, not a mechanical swap, and it is flagged in the module
handoff rather than half-done.

### 8.6 Raster primitives and images

`Exo/IDraw.h` is the no-frills layer: all-operations-alpha-blended, all-clipped,
all into a borrowed `CImage`.

```cpp
void PutPixel(CImage&, ISC x, ISC y, const VColor&);
void Line(CImage&, ISC x0, ISC y0, ISC x1, ISC y1, const VColor&, ISC thickness = 1);
void FillRect(CImage&, ISC x0, ISC y0, ISC x1, ISC y1, const VColor&);
void FillCircle(CImage&, ISC cx, ISC cy, ISC r, const VColor&);
void Fill(CImage&, const VColor&);
void Clear(CImage&);
```

`Exo/Image.h` defines the container and, importantly, a **format tag** rather
than a policy:

```cpp
enum class PixelFormat : IUB { RGBA8 = 0, RGB8 = 1, F32 = 2, Gray8 = 3 };
struct CImage { IUA* data; ISC width; ISC height; PixelFormat format; };
```

`CImage` is a borrowed view; `AImage` owns exactly one Autoject block
(`[ISW byte_count | pixels...]`) allocated through a RAMFactory, with one free
and no hidden growth. `Resize` allocates a fresh block and copies surviving
rows rather than growing in place, because a moving realloc would invalidate
the `CImage` views callers hold. The comment says why better than a summary
can: a scientific canvas wants RGBA8, a neural-net tensor wants F32, a video
frame wants NV12 and the tag is the extension point.

### 8.7 `Plot` on the raster layer

`Plot` is a chart engine that draws *into* an image, which is why it can be
either a file, a widget, or a test assertion:

```cpp
CTK::Plot::Figure figure(640, 480);            // owns an AImage
ISC a = figure.AddAxis(0.08, 0.10, 0.96, 0.92); // normalized sub-rect
CTK::Plot::Axis& ax = figure.AxisAt(a);
ax.SetXRange(0, 100);
ax.SetYRange(-1, 1);
ax.SetTitle("telemetry");

FPD xs[100], ys[100];
CTK::Plot::Series2D series{ xs, ys, 100, Exo::IBlue };
CTK::Plot::PlotLine(figure, ax, series, 2);
CTK::Plot::RenderFrame(figure);                // frame + grid + ticks

Exo::CImage& pixels = figure.Canvas();         // RGBA8 in memory
```

Series, charts, and helpers available: `PlotLine`, `PlotScatter`, `PlotArea`,
`PlotStairs`, `PlotStem`, `PlotErrorbar`, `PlotBar`, `PlotHist`, `PlotBoxplot`,
`Plot3`, `PlotSurf`, `PlotMesh`, `PlotContour`, `PlotQuiver`, `RenderFrame`,
`DrawText` (a built-in 5×7 bitmap font, independent of TrueType), `AutoFit`.
Capacity is bounded and POD: `kMaxPoints = 1024`, `kMaxAxes = 4`,
`kMaxSeries = 16`; a series borrows the caller's arrays.

The ownership contract is stated and enforced by deletion: `Figure` owns by
default, `Figure(const CImage&)` borrows with "the pixels must outlive the
Figure", and copy/assign are deleted.

### 8.8 The 3D rasterizer

`Exo/Exo.h` is a small, complete software rasterizer, separate from VG:

* `Mat4FPD` — 4×4 in `FPD[16]`, `m[col*4+row]`, so `v' = M*v` is a dot product.
* `Vertex3FPD` — position, colour, tex coord (mirrors `SDL_Vertex`).
* `FrameFPD` — colour buffer + z-buffer, `Begin` clears z to far.
* `Triangle`, `DrawIndexed` (indexed triangles through a combined MVP),
  `BlitTexture` (pan/zoom UV), `ProjectPoint` (near-plane rejection).
* `SceneFPD` — owns vertex/index arrays (the established no-stdlib `new[]`
  pattern) and draws a whole scene.

This is what makes a "WebGL widget" possible without a GPU: the same scene
rasterizes on the CPU. It is also the honest performance statement — a
software z-buffer at 1280×720 is fine for widgets and wrong for a game.

### 8.9 The missing bridge: pixels → browser

A "WebGL widget" in a webapp needs three things: geometry, a renderer, and a
way to get the result to the browser. CrabsTK has the first two and not the
third.

**Update 2026-12-17 — the bridge exists as a proven pattern, not as a PNG
encoder.** Two Emscripten builds in iGeek already ship the widget path:
`iGeek/Worlds/Terminal/WebGL/tw_wasm.wasm` (em++ 6.0.13; exports
`tw_init`/`tw_render`/`tw_get_frame`/`tw_frame_size`; its 640×480 frame is
byte-identical to the native `ExoSceneTest`) and `iGeek/Worlds/ExoArena/
exoarena.wasm` (106,499 B; GLFW + GLES3 + nanovg via Emscripten). In that path
the C++ side hands a raw RGBA frame to JS, which uploads it with
`gl.texImage2D` — no PNG, no base64 image. **The WebGL IDE design (§4)** makes
this the client: one C++ WebGL widget (Exo/VG raster into a Room Wall → RGBA
frame → WebGL canvas), reskinned per platform (Qt6 Linux, Win32/D2D,
Cocoa/Metal, iOS, Android). Route 1 below (`Exo/Png.hxx`) is still unwritten
and is **not** on the widget path; it remains useful for `<img src>` pages and
sprite export.

**What exists:** rasterize with `AVCanvas`/`ARenderTarget`/`Plot`/`Exo.h` into
an `AImage` of RGBA8, or upload to a texture via `ATexture` on the native
window. For the browser, the WASM host path above already moves the frame
without an encoder.

**What does not:** any image encoder. `grep -i 'png\|zlib\|jpeg'` over the tree
finds only `_Temp/imgui_*`. There is no deflate, so there is no PNG and no
gzip. `THttpResponse` can carry `image/x-...` bytes, but nothing produces them.

Three candidate routes, in ascending order of work, all consistent with the
axioms:

1. **Uncompressed PNG.** PNG permits deflate *stored* (uncompressed) blocks: a
   5-byte block header per 65535 bytes, an Adler-32, and a CRC-32 per chunk.
   That is roughly 200 lines of in-house code, no dependency, and a file every
   browser decodes. It costs ~4 bytes per 65535 on the wire, which is nothing
   next to the 8 KiB response cap that needs raising anyway.
2. **BMP or PPM/PGM.** Trivial to emit (a header plus rows) and universally
   decodable, but browsers do not render PPM and BMP is large and awkward.
   Fine for a terminal-to-file workflow, wrong for `<img src>`.
3. **Client-side canvas.** Send geometry (a JSON/JSX path list over the JSX
   engine) and draw it with WebGL in the browser. Zero native pixel work, but
   it moves the renderer into JavaScript — the opposite of the thesis, and it
   needs a JS runtime on the page.

Recommendation for the next seam: route 1, as `Exo/Png.hxx`, taking a `CImage`
and a caller buffer, with the same bounded-output discipline as everything else
(`ISC EncodePng(const CImage&, IUA* out, ISC cap, ISC* written)`). It unblocks
charts-in-a-page, sprite export, and screenshot tests — three features that are
otherwise waiting on each other.

## 9. Desktop and Native Windows

A native CrabsTK application is `AWindow` plus whichever drawing layer the job
needs:

```
  AWindow (SDL3 + GL 3.3)
    ├── Exo/VG          vector widgets, gradients, text
    ├── Exo/Exo.h       software 3D, or ATexture-composited rasters
    ├── Plot            a Figure blitted as a texture
    ├── IMGui           an immediate-mode inspector on top
    └── Forms/TextEdit  the text field, drawn through VG text
```

`Exo/IMGui.h` is the one class in the tree that fronts a third-party UI
library: `Init(AWindow&)` binds the SDL3 and OpenGL3 backends, `NewFrame` pumps
events, `Render` emits draw data before `Swap`. It exists for tooling —
inspectors, debug panels — not for product UI, which is drawn with VG so it
obeys the same memory and type rules as everything else.

Event handling is `AWindow::Poll()` plus your own routing; there is no retained
widget tree and no event bus. `Touch` provides the widget *model* for hardware
consoles; `Forms` provides the text field; composition is application code.
That is a deliberate inversion of the usual framework: the toolkit gives you
primitives with hard contracts, and the app owns the layout.

## 10. HMI and Device Applications

`Touch` is the human-machine-interface module for physical control surfaces:
`Widget` (a page-able set of control matrices), `Button` and its variants
(`ButtonDMX`, `ButtonMidi`, `ButtonMacro`, `ButtonPage`, `ButtonRadio`,
`ButtonScroller`, `ButtonSwap`), `Control` variants (`ControlXY`,
`ControlMatrix`, `ControlMaster`, `ControlDMX`, `ControlMidi`), `Mixer`,
`MixerChannel`, `MixerPage`, `Param`, `ParamSet`, `ADSR`, `Library`,
`TagLibrary`.

The design intent is stated in `Touch/Widget.hpp`: a widget is a map from
physical controls to meanings, with MIDI implementation maps and multiple pages
so the same hardware can drive a mixer, then an instrument, without rewiring.

Status, plainly: this is the least migrated module in the repository. It uses
`new`/`delete`, intrusive linked lists (`WidgetPage* PsHead`), PascalCase
methods and members (`InsertPage`, `WidgetName`, `HMIComponent`), and a `@todo`
that says "convert from stupid linked list to ASCII". It compiles as legacy
code and is not a model for new work. A migration would be mechanical
(`TList`/`TArray`, snake_case mutables, one Room) and is a separate ticket.

`IPC` is the part that talks to hardware or another process. `IPC/Pipe.hxx`
uses `socketpair`, `mmap`, `futex`, and `sys/socket.h`; `IPC/Ring` is a shared
ring; `IPC/TwoProc` is the two-process test with `wait`/`fork` semantics. This
is the sanctioned concurrency boundary (B7): a ring with a producer, a consumer,
and an explicit memory-ordering contract, not a shared global with a volatile
counter.

`Audio` is thin — `SoundWave` and an `ADSR` envelope — enough to model control
voltage and sample buffers, not a DSP engine.

## 11. Identity, Projects, and Models

**`Who`** is the identity module: `User`, `Person`, `Account`, `Profile`,
`Password` (salted KDF), `Handle`, `Name`, `Address`/`AddressEmail`,
`Organization`, `Role`, `Privilege`, `Relationship`, `Roster`, `Session`,
`SessionTable`, `Registrar`, `Authenticator`, `AuthenticatorDefault`,
`UIDAssigner`, `Entity`/`EntityGroup`/`EntityList`, `Symbol`. The in-memory
authenticator is the hot path (#207); `AuthenticatorSeed.cpp` seeds test users.

Two honest notes: the module still has headers referencing `StringClone`,
`Expr`, and `cout` (a pre-existing compile blocker noted in the refactor plan),
and several types still carry a `T` prefix despite being classes —
`T` marks a template, so those are renames waiting to happen, not a style to
copy.

**`Pro`** is the project model: `Project`, `Task`, `Mission`, `Issue`,
`Schedule`, `Workspace`, `Git`, `Global`. It is the data side of the IMUL
workflow — the types a timesheet or a ticket maps onto — with no CLI built on
top yet.

**`OpenAI`** is a chat-completion client over POSIX sockets
(`OpenAI/OpenAI.hxx` includes `sys/socket.h`, `netinet/in.h`, `arpa/inet.h`,
`unistd.h`). It is a client, not a framework: one endpoint, one request shape,
caller-owned buffers. `Env` supplies the key so no secret is compiled in.

**`IMUL`** is the compiler for *I am You Language*: `Parser`, `MetaTags`, `UML`,
with the 0.1 contract in `IMUL/_Spec/` (syntax, compiler, mappings,
conformance, timesheets, memories, workspace). The spec is explicit that the
0.1 deliverable is an offline, source-preserving compiler for timestamps,
repo/ticket selection, word corrections, recurring sessions, and maps, and that
the implementation is not delivered by the spec update. The README's status
section is unusually honest and worth reading before assuming capability.

**`Code`** is the code-understanding toolset that feeds IMUL and the doc
generator: `Lexer`, `Parser`, `Fitter` (reference walking, which is what emits
the `@def Jsx.hxx:54` index comments in `JSX/Jsx.h`), `CommentStripper`,
`CodeModule`. It is the module that lets the repository describe itself.

## 12. Data and Telemetry

`Data` is the most rigorously verified module, and its discipline is worth
copying everywhere else.

**Wire format.** `TRecord<Capacity, ObsLength, ActionCount, StateWords>` is a
fixed-capacity, pointer-free POD where each active row is one transition:
episode/env/step IDs, observation floats, action, reward, terminal flag, action
mask, value, log-probability, optional state words. `TRollout` is an alias. The
envelope is 72 bytes (`RecordHeaderBytes`), the record cap is 16 MiB
(`RecordMaxBytes`), and a `static_assert` proves the combination fits.

**Rules the code enforces, not documents:**

* Serialization is canonical little-endian; `TRecordEncode` never dumps native
  padding (`TRecordHeader` is host-side only — "never memcpy this struct onto
  the wire").
* CRC32 integrity; a bad checksum is `RecordChecksum`, not a silent pass.
* Signaling NaNs transfer bit-for-bit through reference transfers
  (`FloatBits`/`FloatStore`), verified at `-O0 -mfpmath=387`.
* `TRecordInspect` validates a record and reports consumption; trailing records
  are allowed, garbage is not.
* Rejected input leaves the output object **unchanged** and `consumed` zero —
  every entry point states this, and the tests check it.
* `TWriter`/`TReader` are POSIX fds with append semantics, mode 0600 on create,
  no truncation repair, no concurrent-writer or fsync claim, and I/O failure
  **poisons** the stream until close/reopen rather than pretending to continue.

`Data/README.md` describes a verifier that is the model for the whole
repository: 21 named seam groups, a split-TU consumer, 10,000 mutated decoder
inputs, 10,000 plot pushes, an independent Python reader of a real two-record
dataset, and stdout/file equality on five synthetic charts, at `-O0`, `-O1`,
`-O2`, plus ASan and UBSan modes. **That script is not in the tree today.**
`_Seams/Data/Verify.py` does not exist (the only `Verify*.py` in the repo is
`Hatch/VerifyJsx.py`), so the documented gate cannot be run as written — the
five seam files `01.Core.hxx` .. `05.Release.hxx` are what survives. Restoring
the runner is a prerequisite for calling this module green again.

The live seam still runs (measured 2026-12-16), but R04 needs an argument:
`03.Dataset.hxx` fails with `FAIL R04: supply a fresh fixture path` unless the
rollup is given a path that does not exist yet; it is created
`O_CREAT|O_EXCL` and never truncated.

`AsciiPlot` sits in the same module because a terminal chart is data, not
graphics (section 6.3).

## 13. Math and Compute

`Math` is three tiers:

1. **In-house kernels** — `_::` trigonometric, exponential, logarithmic,
   rounding, and comparison functions in the ASCIICrabs `Math.h`/`Math.hxx`,
   with `FPC` overloads that delegate to the `FPD` kernels and narrow once, so
   there is one implementation and no double-promotion round trip.
2. **`Math/Stem.h`** — vector/matrix stems and the `Matrix`/`Vector` types.
3. **Vendor BLAS** — `Math/Blas.h` includes `<mkl.h>`;
   `Math/CudaBlas.h` includes `<cublas_v2.h>` and `_Seams/Math/02.CudaBlas.hxx`
   includes `<cuda_runtime.h>`.

Tiers 1 and 2 are dependency-free and are what a normal CrabsTK app uses.
Tier 3 is the quarantine case from B5: two headers, one seam, off unless the
toolchain provides MKL or CUDA. A build without them must still compile the
rest of the tree — which is exactly what the seam is for.

Known limit, measured rather than repeated: the in-house `Log_e` range-reduces
into `m` in [1,2) and uses an alternating series in `u = m-1`, so near `u = 1`
(that is, `m` near 2) 40 terms leave ~8e-4 error. Probe, built against
`ASCIICrabs/Math.hxx` at `-O1`: `LogTen(1000) = 3.000824613`,
`LogTen(3) = 0.477121255`, `Log_e(e) = 1.000000000`. The six-line fix (reduce into [1/sqrt2, sqrt2) and use the atanh
series in `u = (m-1)/(m+1)`, which converges in ~10 terms) is not applied
because it touches numerics used by `BigInt`. That is a decision, held open on
purpose.

## 14. Dependency Ledger

Every non-AStarship include in the tree, and its single site. This table is the
whole of B5; if a new row appears, the axiom has been broken.

| Dependency | Site | Why it is allowed | Replaceable? |
|---|---|---|---|
| `<SDL3/SDL.h>`, `<SDL3/SDL_opengl.h>` | `Exo/Window.h:6,12` | windowing + GL context creation is an OS/hardware requirement | yes: one class, one file |
| `imgui.h`, `imgui_impl_sdl3.h`, `imgui_impl_opengl3.h` | `Exo/IMGui.hxx` | tooling UI only | yes: delete the class |
| `<mkl.h>` | `Math/Blas.h` | vendor BLAS | yes: seam-gated |
| `<cublas_v2.h>`, `<cuda_runtime.h>` | `Math/CudaBlas.h`, `_Seams/Math/02.CudaBlas.hxx` | GPU BLAS | yes: seam-gated |
| `<math.h>`, `<stdio.h>` | `Exo/nanovg_gl.h`, font loader | the ported GL backend and the font-file reader | yes: already flagged |
| `<sys/socket.h>`, `<netinet/in.h>`, `<arpa/inet.h>`, `<unistd.h>`, `<sys/time.h>`, `<errno.h>` | `Web/WebApp.hxx`, `OpenAI/OpenAI.hxx` | POSIX sockets — the OS boundary | no, and not desired |
| `<fcntl.h>`, `<unistd.h>`, `<errno.h>` | `Data/Dataset.hxx` | POSIX file I/O for the dataset format | no |
| `<sys/mman.h>`, `<sys/socket.h>`, `<linux/futex.h>`, `<sys/syscall.h>`, `<sys/stat.h>` | `IPC/Pipe.hxx` | shared memory, rings, wakeups | no (Linux-specific by intent) |
| `<cstring>` | `Web/WebApp.hxx`, `Who/TMessage.hpp`, `Who/TSession.hpp` | `memset` in the socket path and legacy Who code | the Web use is one call; Who's is debt |
| `<atomic>`, `<ctime>` | `Who/TMessage.hpp`, `Who/TRoster.hpp`, `Who/TSession.hpp` | legacy concurrency/time in Who | debt, not design |
| `<cstdio>`, `<cstdlib>` | `Code/CommentStripper.hxx`, `Code/Lexer.hxx`, `OpenAI/OpenAiChat.cpp`, `AuthSeed` | file/stdout leaves | convertible to `_::File` |
| `<cstddef>`, `<cstdint>`, `<type_traits>` | `IPC/_Config.h`, `OpenAI/_Config.h` | module-local type shims | trivial |

The pattern to preserve: **a dependency is a header, a class, and a seam — in
that order of visibility.** What is not allowed is a dependency in the middle
of an algorithm (`#ifdef` around a `float` conversion), because that is the
kind that cannot be swapped.

## 15. Build, Seams, and Generation

### 15.1 The generator

`Hatch/SyncSeams.py` is the source of truth for the seam tree:

```
python3 Hatch/SyncSeams.py --scan .        # rescan disk -> _Seams.yaml (+ per-module yaml)
python3 Hatch/SyncSeams.py _Seams.yaml     # regenerate _Seams.cpp, per-module
                                           # _Seams.hxx/_Seams.cpp, CMakeLists.txt
```

`--scan` reads `_Seams/<Module>/NN.<Seam>.hxx` filenames, so the numbered files
are the source of truth and the yaml is a cache. Regeneration does **not**
clobber the numbered test files. Generated and therefore never hand-edited:
`_Seams/_Seams.cpp`, `_Seams/_Seams.hxx`, `_Seams/*/_Seams.cpp`,
`_Seams/*/_Seams.hxx`, `_Seams/CMakeLists.txt`.

### 15.2 Targets

`_Seams/CMakeLists.txt` defines 29 executables (measured 2026-12-16): the
rollup `CrabsTK` plus 14 modules x (release, `_dbg`) — `CrabsTK_Audio`,
`_Code`, `_Data`, `_Env`, `_Forms`, `_IMUL`, `_IPC`, `_JSX`, `_Math`, `_Plot`,
`_Touch`, `_Web`, `_Who`, `_OpenAI`, each with a `_dbg` twin. `Exo` and `Pro`
are dormant: no targets, excluded from the rollup.

```
cmake -S _Seams -B <build-dir> -DCMAKE_BUILD_TYPE=Release
cmake --build <build-dir> --target CrabsTK_Data -j8    # iterate one module
cmake --build <build-dir> -j8                          # everything
<build-dir>/CrabsTK <fresh-fixture-path>               # run the ladder
```

### 15.3 Status — measured 2026-12-16, not inherited

```
cmake --build build/crabstk -j8          # -> exit 0, 29 targets
./build/crabstk/CrabsTK <fresh-fixture-path>
```

The tree builds and the rollup runs green (measured 2026-12-16): the build
exits 0 with no warnings, and the rollup prints 194 `PASS` lines, 0 `FAIL`,
ending `Unit tests completed successfully! (:-)+=<`. `Exo` and `Pro` are
dormant (no targets, excluded from the rollup), so the rollup covers 14
modules and runs `JSX` last — `rollup_last` in the root `_Seams.yaml`, emitted
by `Hatch/SyncSeams.py` into `_Seams/Release.hxx` so a known-failing module
cannot mask the ones after it.

**Argument protocol.** The rollup takes its arguments through
`ArgsToString(argc, argv)` into the `TTestTree`. One module consumes them:
`Data` R04 (`_Seams/Data/03.Dataset.hxx`) requires a fresh fixture path and
fails with `FAIL R04: supply a fresh fixture path` when none is given. The
path is created `O_CREAT|O_EXCL` and never truncated, so pass a path that does
not exist yet. Without the argument, that module is red by design.

**Resolved since 2026-12-13.** Two independent failures made the tree
unbuildable then; both were repaired by the generator, not by hand edits:

1. **yaml/disk drift** — the root yaml listed `GUI`/`Image` and omitted
   `Exo`/`JSX`, so `_Seams.cpp` included a `GUI/_Seams.hxx` that did not
   exist. A rescan plus regeneration fixed it; `Exo` and `JSX` are now in the
   yaml (`Exo` dormant, `JSX` numbered and targeted).
2. **module TUs lacked the package include** — a module TU included its
   numbered seam files but never the module's package header, so
   `namespace CTK` never opened and the test symbols did not exist. The
   generated per-module `_Seams.hxx` now emits the package include; all 29
   targets build.

Repair path (does not clobber test files):

```
python3 Hatch/SyncSeams.py --scan .
python3 Hatch/SyncSeams.py _Seams.yaml
```

### 15.4 What *is* green

Measured 2026-12-16, with the commands that produce the numbers:

* The rollup **builds**: `cmake --build build/crabstk -j8` -> exit 0, 29
  targets, no warnings.
* The rollup **runs**: `./build/crabstk/CrabsTK <fresh-fixture-path>` ->
  194 `PASS`, 0 `FAIL`, exit 0.
* `ASCIICrabs` release suite compiles and passes: `./build-p0/Crabs` -> exit
  0 (measured 2026-12-16); `SeamResult` prints `Unit tests completed
  successfully! (:-)+=<` on success. That is what makes CrabsTK's state
  attributable to CrabsTK rather than to its dependency.
* The old `_RReturn` redefinition warning is gone: `_Undef.h` now has
  `#undef D_CHECK_PTR_RETURN`, which kills the `redefined` warning when
  `_Debug.h` and `_Release.h` meet in one TU, and the duplicate `_RAvow`/
  `_AAvow`/`_RDisavow` literals are gone from `_Release.h` (see ASCIICrabs
  `_Spec/Design.02.md` §15).
* `_Seams/Data/Verify.py` is still absent (section 12), so the documented
  Data gate cannot be run as written; R04 needs the fixture-path argument.

A green run of `<build-dir>/CrabsTK <fresh-fixture-path>` is the definition of
done; as of 2026-12-16 it produces 194 PASS / 0 FAIL.

## 16. Naming and Code Shape

Short version, because `AGENTS.md` and the Chimera+ guide are authoritative:
immutable is `CamelCase`, mutable is `lower_snake_case`, `T` prefix means
template and only template, `A` prefix means Autoject-owned, type aliases are
three-letter CAPS (`CHA`, `ISC`, `IUD`, `BOL`, `FPC`, `FPD`, `IUA`), macros are
`_UpperCamelCase`, members with trailing underscore are private, two-space
indent, 80 columns, braces attached, `_NilP` for null.

Files: `.h` declares, `.hpp` holds template definitions, `.hxx` implements.
Include guards are `#pragma once` **plus** a named guard, and a `.hpp` uses its
own guard, never its sibling's. No anonymous namespaces. No `printf`.

The rule that matters most in practice: **remove before you add.** A new file
needs a purpose no existing file has. `_Temp/` exists precisely so experiments
do not become modules by accident.

## 17. Status, Gaps, and Open Questions

Ordered by what unblocks the most.

**Blockers**

1. **~~Yaml/disk drift breaks the rollup~~ — resolved 2026-12-16** (15.3).
   The rescan plus regeneration ran; the rollup builds and runs green.
2. **~~Module TUs lack the package include~~ — resolved 2026-12-16** (15.3).
   The generated per-module `_Seams.hxx` now emits the package include; all 29
   targets build.
3. **~~Exo and JSX have no seam numbers or targets~~ — resolved 2026-12-16.**
   `JSX` is numbered 48/49 and has targets (green, last in the rollup); `Exo`
   is numbered 37/38 but stays dormant — no targets, excluded from the rollup
   (its `Window.h` needs SDL3, which is not installed and is a banned
   third-party graphics dependency).

**Design work waiting on the Captain**

4. **No image encoder** (8.9). `Exo/Png.hxx` with stored-deflate blocks
   unblocks charts-in-a-page, sprite export, and pixel screenshot tests. ~200
   lines, no dependency, one seam. Not on the WebGL-widget path (the host
   uploads raw RGBA; sync 2026-12-17).
5. **No terminal abstraction** (6.5). A `Term` module (cell buffer, dirty
   diff, escape parsing, SIGWINCH) is the cheapest new capability in the tree
   and the only thing standing between CrabsTK and a real TUI.
6. **`Log_e` accuracy** (13). Six lines, changes `Pow` for non-integer
   exponents and `BigInt` inputs. Needs a decision, not a patch.
7. **Exo text pipeline** (8.5). The fontstash-to-vertex path still carries
   legacy shape; converting it to the Uniprinter Unicode API is a redesign.
8. **`Room`/`Wall` layout.** `TWallInit` does not compile, `Autoject` has no
   grow path, and `TRoom::walls_` is still a door stack rather than a List.
   Carried from the low-level handoff; still open. **Now on the critical path**
   (sync 2026-12-17): the WebGL IDE design requires one `TRoom` per process
   with dynamic memory from `TWall`s and stack-first buffers, for both the
   headless server and the WebGL widget client; ASCIICrabs Design.02 §6.8
   records the same contract. Until this is fixed the client can use the WASM
   path only through the iGeek demo's workaround, not the shared widget core.

**Debt with a ticket shape**

9. **`Touch` is legacy** (10): `new`, linked lists, PascalCase members. A
   mechanical migration to `TList`/`TArray` inside one Room.
10. **`Who` `T` prefix and stdlib leaks** (11, 14): `T`-prefixed classes and
    `<atomic>`/`<cstring>`/`<ctime>` includes that should be `_::Clock` and
    `_::ArrayCopy`.
11. **`Web` limits** (7.6): keep-alive, threads, percent-decoding, static
    files, cookies. Each is a seam-sized feature, not a rewrite.
12. **~~`Render` does not HTML-escape~~ — resolved 2026-12-16** (7.3).
    `EmitEscaped` (`Jsx.hxx:336-384`) escapes `&`, `<`, `>` in text and
    additionally `"` in attribute values; `JsxRegr_HtmlEscape` and
    `JsxRegr_AttrEscape` run green in the JSX seam.
13. **`_Seams/Data/Verify.py` is missing** while `Data/README.md` still
    instructs you to run it. Either restore the runner or correct the README;
    today the best-tested module cannot be re-verified by its documented gate.
    The live seam runs in the rollup when given a fresh fixture path (R04,
    15.3; measured 2026-12-16).
14. **`Hatch/VerifyJsx.py` still cannot run as written.** It used `ISC(...)`
    in Python (an import-time `NameError`, fixed) and then wants
    `_Seams/JSX/JsxRegression.hxx` + a `JsxRegrEntries()` registry that do not
    exist — the tests live in `_Seams/JSX/01.Core.hxx` as `JsxRegr_*`
    functions with an in-file entries table. The JSX suite itself now runs:
    `CrabsTK_JSX` builds and the rollup runs it last, green (measured
    2026-12-16). Only the Python runner remains broken.
15. **~~`_Seams/Web/01.Core.hxx` is empty~~ — resolved 2026-12-16.** The file
    now holds request-parsing, response, and route round-trip assertions (78
    lines) and runs green in the rollup; `Web/WebApp.hxx:25` now documents
    `app.Port(18080).Run();`, matching the real API.

**Questions I cannot answer from the tree**

* Is `Image` meant to be a module again, or was it folded into `Exo` for good?
  The yaml says module, the code says folded.
* Should `Plot` keep its `Exo` dependency, or move to `IDraw` + `Image` only so
  a chart cannot drag in the vector renderer?
* Is the 8 KiB request / 16 KiB response cap a deliberate embedded constraint
  or an artefact of the first draft? It decides whether HTTP is a seam or a
  module.
* `Touch` and `Who` both look like pre-Chimera+ code carried forward. Is the
  plan migration, or replacement?

## 18. File Map

```
CrabsTK/
  _Config.h              module include root
  _Package.hxx           the whole library for one seam
  _Seams/                generated seam tree + CMakeLists.txt + Test harness
  Hatch/                 Python: SyncSeams.py (generator), CreateProject.py,
                         VerifyJsx.py, CppToAscii.py, SeamsToYaml.py
  Audio/                 SoundWave, ADSR
  Code/                  Lexer, Parser, Fitter, CommentStripper, CodeModule
  Data/                  Record, Dataset, AsciiPlot  (+ Records.md, AsciiPlot.md)
  Env/                   EnvVar, TEnvTable               (+ Env.md)
  Exo/                   VG, Canvas, Window, RenderTarget, Image, IDraw,
                         FontStash, TrueType, RectPack, IMGui, Exo.h, nanovg_gl.h
  Forms/                 TextEdit
  IMUL/                  Parser, MetaTags, UML              (+ _Spec/)
  IPC/                   Pipe, Ring, TwoProc
  JSX/                   Jsx (TJsx, Render), JsxTransform (JsxToCpp)
  Math/                  Blas, CudaBlas, Stem, Matrix       (+ CudaBlas.md)
  OpenAI/                chat client
  Plot/                  Figure, Axis, charts
  Pro/                   Project, Task, Mission, Issue, Schedule, Workspace
  Touch/                 Widget, Button*, Control*, Mixer, Param
  Web/                   WebApp (THttpRequest, THttpResponse, TRoute)
  Who/                   User, Password, Session, Roster, Authenticator
  _Agent/                agent handoffs (LowLevelContext.md is the graphics one)
  _Spec/Design.md        this document
  AGENTS.md              build/test/style rules for agents
  __RefactorPlan.md      the naming + JSON-store plan, with its open decisions
```

Reading order for a newcomer: `ASCIICrabs/_Spec/Design.md` first (the machine),
then this document, then `Data/Records.md` and `Data/AsciiPlot.md` (the two
best examples of the contract style), then `Web/WebApp.hxx` end to end (342
lines, the smallest complete application surface in the tree), then `Exo`
starting at `Canvas.h` and following `RenderContext` into `VG.hxx`.

---

*Copyright AStarship <https://astarship.net>.*
