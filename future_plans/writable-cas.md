# Writable CAS: design discussion

Status: proposal, not an implementation or a document-format commitment.

## First useful workflow

1. Write an expression normally, then lasso it and choose **Recognize math**.
2. Show the original ink alongside a typeset interpretation. Offer alternative
   symbols/groupings and let the user correct them before evaluation.
3. Choose an explicit operation: evaluate, simplify, factor, differentiate,
   integrate, or solve for a selected variable.
4. Preview the result and assumptions; insert it next to the ink only on request.
   Never replace or erase the source handwriting automatically.

Start with selected expressions, not automatic whole-notebook interpretation.
Start with arithmetic and single-variable polynomials before calculus/matrices.
An editable typed-expression fallback makes the CAS useful before recognition
is reliable.

## Separate the hard problems

- **Ink capture:** retain original SVG paths and pressure data as the authority.
- **Recognition:** convert a snapshot of selected strokes into candidate symbols
  and two-dimensional structure. Fractions, superscripts, roots, matrices, and
  implicit multiplication need layout recognition, not just text OCR.
- **Parsing:** turn confirmed structure into a typed expression tree. LaTeX is a
  presentation/export format, not the sole semantic representation.
- **Computation:** use a replaceable CAS adapter with explicit supported
  operations, assumptions, precision, domain restrictions, and error results.
- **Presentation:** render a result preview without changing source ink. Track
  which source revision and operation produced it.

Ambiguities such as `x` versus multiplication, `1` versus `l`, and function
application versus multiplication must remain visible. Confidence scores alone
are not a correctness guarantee. Solving an equation is different from evaluating
an expression; approximate output must not masquerade as exact output.

## Architecture and safety

- Keep recognition and algebra off the UI/input thread. Use immutable snapshots,
  cancellation, time/memory limits, and revision tokens to reject stale results.
- Prefer local/offline operation on Android and Linux. Any cloud recognition
  must be separately enabled with clear disclosure of what ink leaves the device.
- Prototype through an isolated worker/adapter rather than linking a large
  recognition stack into the pen renderer. Do not execute arbitrary generated
  Python or shell strings; pass a constrained operation/tree representation.
- Recognition failure or CAS failure must leave the document unchanged.
- Treat recognition and computation as derived data. Initially use disposable
  caches; persistent source/result links need a reviewed SVG-compatible metadata
  design, stable identifiers, undo/redo semantics, and round-trip tests.
- Do not introduce a second canonical notebook format. Older Write versions
  should still display ordinary ink and any inserted visible results.
- Evaluate recognition models on synthetic/consented math ink. Do not use private
  note libraries as test fixtures or silently upload them.

## Backend investigation (not selected yet)

- Compare a desktop SymPy worker with an embeddable C++ backend such as Giac or
  SymEngine. Check operation coverage, licensing, Android ABI/build footprint,
  cancellation, and isolation before choosing. SymEngine is not a drop-in
  replacement for all SymPy features.
- Compare on-device ink-to-structure recognition with raster math recognition.
  Test correction UX, model licensing, download/storage cost, offline latency,
  and accuracy on actual handwriting styles using consented examples.
- Keep the backend interface independent of either choice. No new dependencies
  or submodule pins are proposed for the initial design stage.

## Milestones

1. Typed expression → explicit operation → preview, on disposable test data.
2. Lasso snapshot → recognition alternatives → correction → confirmed tree.
3. Android/Linux worker with bounded resource use and responsive pen input.
4. Explicit insertion of visible results with undo/redo and save/reload coverage.
5. Only then consider linked equations, definitions, units, dependencies, and
   recalculation. Detect cycles; distinguish local symbols from notebook scope.

Acceptance: source ink remains unchanged; cancellation and stale results are safe;
ambiguous inputs require confirmation; undefined/domain-sensitive operations are
explained; no recognition/evaluation stalls pen input. Owner review is required
before persistence, renderer/input, or dependency changes.

## Decision: first increment (agreed)

- Start with a typed-expression scratch calculator (no ink recognition); the
  long-term goal is a reactive notebook.
- Use an embeddable C++ CAS, desktop-first and offline.
- Engine: **Giac** (nixpkgs 2.0.0-19, GPL-3.0-or-later, compatible with the app's
  AGPL-3.0-or-later) behind a `CasEngine` adapter; chosen for its broad, reliable
  algebra/calculus behavior and familiarity with GeoGebra. It keeps global state,
  so evaluations run on one serialized worker. SymEngine (BSD-3) was considered
  but rejected as too limited.
- Initial operations: evaluate, simplify, expand, factor, differentiate,
  integrate, solve, substitute. Preview only; no document mutation.
- Embedding: use Giac's stable C entry point `caseval(const char*)` and link
  `-lgiac`. Compiling Giac's C++ headers crashes at static init (inline `gen` ABI
  interposition) and couples to GMP/MPFR/MPFI/PARI/NTL/GSL headers; the C entry
  point avoids both. Verified offline in a throwaway stdenv derivation.
- Implementation tracked in `openspec/changes/add-typed-expression-cas`.

## Notebook model: persist the expression, derive the result

- The document persists the **expression** (with its operation and variables), not
  the computed result. Results are derived data.
- On load, results are recomputed lazily (visible pages or on demand) and cached in
  memory only; nothing derived is written back to the document.
- The expression is stored SVG-compatibly: visible typed text as ordinary
  text/vector content, or, for handwriting, the ink stays authoritative with the
  recognized expression as metadata. Older versions that do not understand the
  metadata still show the expression/ink.
- Record the engine identity (Giac 2.0.0-19) so a changed engine can be explained;
  recomputation is deterministic for a given engine and input.
- If recomputation fails (invalid expression after editing, engine change), keep the
  expression and show an error/stale state; never drop the source.
- Undo/redo applies to expressions; derived results are not separate undo entries.
- Bounded and offline; tests cover reload/recompute determinism.
- This needs a separate reviewed change (metadata, undo/redo, round-trip, Android);
  the preview-only first increment persists nothing.

## Decisions for discussion

- Is the main goal a scratch calculator, step-by-step algebra, or a reactive
  mathematical notebook? The first is the smallest useful increment.
- Should recognized expressions remain handwriting, become typeset objects, or
  offer both? Default proposal: preserve ink and show an optional typeset result.
- Which subjects matter first: school algebra, calculus, linear algebra, units?
- Must all recognition run offline? What tablet resource budget is acceptable?
- Should the CAS explain transformations, or merely return results? A normal CAS
  result alone is not a verified pedagogical derivation.
