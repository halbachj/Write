# Verification

Status: planning only. No gestures, section model, cells, evaluation, persistence,
or export change has been implemented for this change.

Baseline revision: `7b92766` on `feature/typed-expression-cas` (the calculator
stage), plus the dirty working tree containing unrelated pre-existing work that
must be preserved.

## Observed before implementation

- The typed calculator and Giac adapter (`caseval`, serialized, bounded) exist and
  pass their self-tests.
- The renderer supports `<text>` (`SvgText`/`SvgTspan`), so typed cells and derived
  results can be drawn and exported.
- Element/selection/erase code assumes path (ink) nodes in places; the section is a
  new document extension with explicit behavior.
- Owner decisions: stroke-AABB region; keep the drawn shape; results below each
  cell with space reserved during long computations; typed cells first; corner
  press opens the menu/resize; section/box/results are visible in all exports.
- The drawn CAS shape is the upside-down L with the loop at the corner
  (horizontal to the right, vertical down).

## Stage 1.1: CAS-shape recognizer

`syncscribble/casshape.h/.cpp` implements `recognizeCasShape`: a one-stroke
recognizer requiring a loop closure whose along-stroke path is much longer than
the closure distance, two roughly perpendicular arms (one horizontal to the right,
one vertical down), a compact loop near the top-left of the axis-aligned bounding
box, and minimum size/arm length. It returns the AABB and the corner.

`syncscribble/casshape_selftest.cpp` plus the `casshape_selftest` Makefile target
provide a synthetic corpus. `make -C syncscribble casshape_selftest` then
`./syncscribble/Release/casshape_selftest` passed:

- positives: horizontal-first, vertical-first, 8°-rotated, and jittered (all
  matched with expected bbox/corner);
- negatives: L, Γ, 7, square, circle, scribble, short line (all rejected).

Still open: the confirmation prompt and pen-up wiring (task 1.2), which touch the
input path.

## Not yet verified

- No gesture recognizer or corpus exists.
- No section geometry, box rendering, corner menu/resize, or persistence exists.
- No typed cells, sequential evaluation, derived-result display, or recompute on
  load exists.
- No export rendering or preservation round-trip test exists.
- No owner review of the input/rendering/serialization changes has occurred.

## Known constraints

- Input/gesture, rendering, serialization/export, and undo/redo changes require
  explicit owner review under `docs/safeguards.md`.
- Handwriting recognition and ink-cell line segmentation are out of scope and must
  not be claimed.
- Results are derived; the expression is authoritative. Stored rendered results are
  a cache only and must be recomputed on load.
- No ink, metadata, unknown SVG content, or unrelated sections may be discarded.
- Android is deferred; do not claim tablet behavior.
- The pre-existing Linux smoke LeakSanitizer failure is unrelated and must be
  reported, not suppressed.
