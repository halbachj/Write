# Design

## Context

See `proposal.md` for motivation. Current state that shapes the approach:

- The typed calculator and Giac adapter (`caseval`, serialized, bounded) already
  exist and pass self-tests.
- Write is pen-first; documents are SVG/SVGZ and the renderer supports `<text>`
  (`SvgText`/`SvgTspan`), so typed cells and derived results can be rendered and
  exported as page content.
- Element/selection/erase code assumes path (ink) nodes in places, so section
  nodes are a new document extension with explicit behavior.
- Owner decisions: stroke AABB region; keep the drawn shape; results below each
  cell with space reserved for long computations; typed cells first; corner press
  opens the menu/resize; section/box/results visible in all exports.

## Goals / Non-Goals

**Goals:**

- A pen-native, gesture-created CAS section that persists and exports.
- Typed cells evaluated in order with a shared environment and derived results.
- Recompute on load; expression is authoritative.
- Ordinary ink and unrelated content are untouched.

**Non-Goals:**

- Handwriting recognition (a later change).
- Reactive dependency graphs beyond ordered top-to-bottom evaluation.
- Android support in this change (desktop Linux first, matching the current CAS).
- Inserting results as ink.

## Decisions

### Gesture recognition

On pen-up, analyze only the just-finished stroke. Match a template with tolerances:

- a closed loop near one corner (start/end proximity and curvature);
- two long, roughly perpendicular segments from that corner (horizontal to the
  right, vertical down);
- minimum size and aspect; allow stroke direction variation.

On a match, show a small confirmation notification. Only confirmation creates the
section; dismissal leaves the stroke as ink. Keep a positive/negative test corpus
(L, 7, Γ, square, random scribbles) and require no false creation on the corpus.

### Section geometry and box

The region is the axis-aligned bounding box of the matched stroke. The drawn shape
stays as ink. Add a translucent light-gray rectangle node behind the shape as the
region indicator; it is document content (not editor-only), so it exports.

### Corner menu, resize, and undo

The loop/corner is a small hit region. Pressing it opens a section menu and resize
handles; on desktop, right-clicking anywhere inside the box opens the same menu,
which is the reliable access when a pen tap is awkward. Resizing updates the box
and region and persists geometry. Section creation, resize, deletion, and cell
edits go through the existing document/undo path so they can be undone and saved.

### Section and cell model

Store the section as an SVG-compatible node with attributes for geometry and cell
records; each cell stores its typed expression string (authoritative) and order.
The drawn shape remains ordinary ink. Unknown attributes and unrelated nodes are
preserved on save.

### Typed cells entered through the calculator dialog

A cell is a `<text>` node inside the section box holding the typed expression,
with a derived `<text>` node below for its result; cells are ordered by vertical
position. Cells are entered and edited through a small CAS-cell dialog (a variant
of the calculator): pressing the section corner opens a menu with "Add cell",
which opens the dialog; OK evaluates the raw expression and inserts the cell and
result. Inline on-canvas editing is deferred. The expression is persisted; the
result node is derived.

CAS cells evaluate a raw Giac command (for example `a=2` or `Factor(x^2-1)`), so
the adapter gains a raw-expression entry (`runCommand`) alongside the fixed
operation set. Cells share Giac's environment and are evaluated in order.

### Cell semantics

- Lowercase Giac function names only; GeoGebra-style capitalized names
  (`Solve`, `Factor`, `Derivative`, ...) are an error, not silently echoed.
- `solve(...)` is normalized to `csolve(...)`, which returns real and complex
  solutions (so `x^2=4` gives `-2, 2` and `x^2+1=0` gives `±i`).
- Definitions use `:=` and `=` with a single identifier (`a=2` defines `a`),
  matching GeoGebra for now; function definitions `f(x):=...` work.
- Variables/functions are scoped per section: before evaluating a cell the engine
  is reset (`restart`) and the section's earlier cells are replayed in order, so
  two sections do not share `a`/`b`.
- Unknown commands are detected (curated known-function set plus unevaluated-call
  check) and shown as `unknown command: <name>`, never as a result.
- Results are exact by default. The section menu toggles approximation; approximate
  results are computed with `evalf` and prefixed with `~` (ASCII, so exported PDFs
  stay correctly encoded; standard PDF fonts cannot encode `≈`, so a vector glyph is
  a possible follow-up). Menu actions dismiss the menu immediately.

Equation numbering (①, ②) and set solving are a later change.

### Editing, deletion, recomputation, undo

- Tapping a cell (a small tap in its vertical band, distinct from drawing) opens the
  CAS-cell dialog prefilled; inserting updates that cell and re-evaluates it and all
  later cells in order.
- The section menu offers Recompute and Clear cells.
- On document load, sections are found and all cells are re-evaluated in order; the
  stored expression is authoritative and results are refreshed.
- Section/cell node add, edit, and delete go through undo items so they can be
  reverted; this undo integration needs owner review.
- Each section carries a stable id and each cell is tagged with it, so multiple or
  overlapping sections stay distinct.

### Sequential evaluation and shared environment

Evaluate cells top to bottom. Extend the CAS adapter with a raw-expression entry
(CAS cells carry full commands such as `a=2` or `Factor(...)`), reusing `caseval`
and its serialized worker. Cells share Giac's environment, so later cells can use
earlier definitions. Editing a cell re-evaluates it and later cells; stale results
are discarded. Evaluation runs off the UI thread with bounds.

### Derived results and reserved space

Each cell shows its result below the expression. When evaluation starts, reserve
the result area immediately (progress placeholder) so the user does not write
there; replace it with the result or an explicit error. Results are derived:
recompute on load and overwrite any rendered result; a stored result is only a
rendered cache for export, never authoritative. A failed recompute keeps the
expression and shows an error.

### Persistence and export

Section geometry, cell expressions, and order are stored SVG-compatibly. Rendered
result nodes are marked derived and regenerated on load/export. The shape, box, and
results are real page content, so PDF/HTML/SVG exports include them. Older readers
that ignore the metadata still show the shape and ordinary content.

### Preservation and performance

Only insert/replace section-owned nodes; never rewrite unrelated ink or metadata.
Debounce changes inside the box, evaluate only affected cells, and keep the UI
thread free. Large sections are bounded.

## Risks / Trade-offs

- **Gesture false positives** → confirmation plus a strict template and corpus tests.
- **Line/cell layout on handwriting** → typed cells first; handwriting segmentation
  is a later change.
- **Result overlap** → reserve the result area before computing.
- **Serialization/undo complexity** → stage section before cells; round-trip and
  undo tests; owner review.
- **Text/font rendering differences** → use the existing `SvgText` path and verify
  export rendering.
- **Stale/parallel evaluation** → serialize and discard stale results.
- **Android deferred** → do not claim tablet behavior.

## Migration Plan

1. Gesture recognizer + corpus tests (no document change).
2. Section creation/confirmation, box rendering, persistence, undo.
3. Corner menu/resize.
4. Typed cells + edit + persistence.
5. Sequential evaluation, derived results, reserved area, recompute on load.
6. Export rendering and preservation tests.
7. Rollback by removing section nodes/handlers; existing ink is untouched.

## Open Questions

None that change scope. Exact toast styling, font size, and cell spacing follow
existing app conventions during implementation.
