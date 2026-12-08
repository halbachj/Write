# Design

## Context

See `proposal.md` for motivation. Relevant current state:

- `explore-writable-cas` agreed: typed-expression calculator first, reactive
  notebook ultimately, embeddable C++ CAS, desktop-first/offline.
- nixpkgs provides `giac` 2.0.0-19 (GPL-3.0-or-later), a mature computer algebra
  system used by GeoGebra-style tooling. The owner chose it for reliability and
  familiarity; SymEngine was considered and rejected as too limited.
- `caseval(const char*)` — Giac's `extern "C"` entry point — was verified to
  build, link, and evaluate offline: factor, expand, simplify, differentiate,
  substitute, integrate, solve, and numeric evaluation all return correct strings.
- Compiling Giac's C++ headers (`<giac/giac.h>`) into a consumer is **not viable**:
  its inline `gen` code interposes over the library's and crashes during static
  initialization. It also drags in GMP/MPFR/MPFI/PARI/NTL/GSL headers. The C entry
  point avoids both problems.
- Giac keeps process-global state and is not designed for concurrent use, so calls
  must be serialized and kept off the UI/input thread.
- The Linux desktop package (`write-linux`) is buildable and runnable.

## Goals / Non-Goals

**Goals:**

- A native, offline typed-expression calculator backed by Giac with explicit
  operations (evaluate, simplify, expand, factor, differentiate, integrate, solve,
  substitute).
- A stable `CasEngine` boundary so the UI is independent of Giac.
- Responsive execution with input-size and wait-time bounds, isolated from the UI
  thread.
- Preview-only, with no document or serialization change.
- Synthetic-expression tests and clear documentation.

**Non-Goals:**

- Handwriting recognition, lasso capture, or insertion of results into the note.
- Reactive definitions, dependency tracking, or recomputation.
- Android packaging (deferred; Giac's NDK build and footprint are a later task).
- Step-by-step derivations or a guarantee of closed-form results for every input.

## Decisions

### Embed Giac through its C entry point `caseval`

Declare and use the stable C ABI rather than including Giac's C++ headers:

```cpp
extern "C" const char* caseval(const char* command);
```

A `CasEngine` adapter builds a Giac command from the user's expression and chosen
operation, calls `caseval`, copies the returned string immediately (Giac uses a
static/global buffer), and maps the result. This was verified to work in a
stdenv derivation with `buildInputs = [ giac ]` and `-lgiac`; stdenv's
autoPatchelf supplies the RPATH for `libgiac` and its dependencies.

Alternatives considered and rejected: including `<giac/giac.h>` and calling
`gen`/`expand`/`derive` directly (static-init crash, ABI/header coupling), a
SymPy subprocess (different engine), and the `giac` CLI subprocess (works, but a
second process per evaluation and a larger packaging surface; retained as a
fallback if crash isolation is later required).

### Operation set and command mapping

Map operations to Giac command strings, e.g. `evalf(<expr>)`,
`simplify(<expr>)`, `expand(<expr>)`, `factor(<expr>)`, `diff(<expr>, <var>)`,
`integrate(<expr>, <var>)`, `solve(<equation>, <var>)`, and
`subst(<expr>, <var>=<value>)`. `solve` takes an equation and a variable;
`integrate`/`differentiate` take a variable. The UI exposes only operations valid
for the entered expression/variables and reports anything unsupported.

### Result and error semantics

- Copy the `caseval` return value before any further call (static buffer).
- Empty/"`undef`" means the command could not be evaluated: report a parse or
  domain error with the original input; never present it as a numeric answer.
- Values such as `infinity` are legitimate outputs; surface them as such rather
  than as ordinary finite results or errors.
- Giac prints syntax diagnostics to its own stream on failure. Keep them out of
  the result area; log them for debugging. Do not fabricate a result when the
  return value is `undef`.

### Single serialized worker, isolated from the UI

Giac's global state is not concurrency-safe. Run evaluations on one dedicated
worker (one request at a time), never on the UI or pen/input thread. Return
results/errors asynchronously to the dialog.

### Bounds and timeout

Enforce a maximum expression length and a wait timeout. On timeout, stop waiting
and report `timeout`; the worker result is discarded. `caseval` has no portable
hard interrupt, so the size bound is the primary guard. A later increment can move
evaluation into a helper process for hard kill/crash isolation; this increment
does not claim immediate termination.

### Preview-only dialog

Add `MathDialog` (modal, opened from a Document menu action) with:
`TextEdit` expression, `ComboBox` operation, `TextEdit` variable and value,
read-only `TextEdit` result, and Run / Copy / Close buttons. It neither inserts
results nor touches the open note, so ink, undo/redo, serialization, and
save/recovery are unchanged.

Run copies the inputs, starts a detached worker calling `CasEngine::run`, and
polls completion with `SvgGui::setTimer` from the UI event loop; the UI thread
never blocks on Giac. The timer updates the result field and stops. If the dialog
is closed first, the timer is removed and the worker writes only to its own
shared state. Copy uses `SDL_SetClipboardText`.

### Build integration

Add `giac` to the Linux package build inputs in the flake and link `-lgiac` in
`syncscribble/Makefile`. Do **not** add Giac's C++ headers to the application
build. Android is out of scope (Giac NDK build and ABI/packaging are separate).
The dependency and UI command require owner review; the owner approved Giac.

### Expressions are the persisted unit (forward compatibility)

The adapter SHALL return the normalized/echoed expression alongside the derived
value, so a future notebook can persist the expression and recompute the value on
load instead of storing the result. This increment persists nothing and remains
preview-only; the notebook metadata/undo/round-trip design is a separate reviewed
change.

### Tests and documentation

Add deterministic tests driven by synthetic expressions (one per operation plus
parse/unsupported/oversized/timeout cases) using the same `caseval` path. Prefer a
self-contained test target; any change to `scripts/check` or the required test
count needs owner review. Document syntax, operations, and limitations.

## Risks / Trade-offs

- **Giac is large** → measure closure/binary size; Linux-first; Android footprint
  is a separate decision.
- **GPL-3.0-or-later dependency** → compatible with Write's AGPL-3.0-or-later and
  approved by the owner; the combined work stays under AGPL-3 terms.
- **`caseval` static buffer and global state** → copy immediately; serialize on
  one worker; never on the UI thread.
- **Diagnostics on stderr** → keep out of the result area; map `undef` to an
  explicit error.
- **No portable hard cancellation** → size bounds plus stop-waiting; a helper
  process is the documented follow-up if hard isolation is needed.
- **Result semantics (exact vs numeric, domains)** → show exact results where
  Giac produces them; document assumptions/limitations; never present `undef` as
  an answer.
- **New UI command** → keep it out of the pen input path and obtain owner review.

## Migration Plan

1. Add `giac` to the Linux build inputs and link `-lgiac`.
2. Add the `CasEngine` adapter (via `caseval`) and a serialized worker with tests.
3. Add the calculator dialog and menu command with operations/error handling.
4. Document syntax/operations/limitations.
5. Build and run on the Linux desktop; add focused tests to the check flow (with
   owner review if the harness changes).
6. Roll back by removing the dialog/adapter, Makefile entries, and the dependency;
   no data migration is involved.

## Open Questions

UX and notebook integration are deliberately deferred to a dedicated discussion
(user experience, how results relate to the note, and the path toward the reactive
notebook) before UI implementation begins.
