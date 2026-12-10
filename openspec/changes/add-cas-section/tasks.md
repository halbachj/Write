# Tasks

## 1. CAS gesture recognition

- [x] 1.1 Implement a one-stroke CAS-shape recognizer (closed loop at a corner; horizontal-to-the-right and vertical-down segments; size/aspect thresholds; direction-tolerant) evaluated on pen-up; verify against a positive/negative synthetic corpus (L, 7, Γ, square, scribble) with positive matches accepted and non-matches rejected.
- [x] 1.2 Show a small on-screen confirmation when a stroke matches, and create the section only on confirm; verify dismissing leaves the stroke as ordinary ink and no section is created.

## 2. Section creation, box, and persistence

- [x] 2.1 Create a CAS section from the matched stroke's axis-aligned bounding box, keep the drawn shape, and insert a translucent light-gray region node behind it; verify the box covers the AABB and the shape remains.
- [x] 2.2 Persist section geometry and identity in an SVG-compatible way and restore them on save/reopen; verify reopening restores the box and preserves unrelated ink and unknown attributes.
- [x] 2.3 Make creation/deletion undoable through the document undo path; verify undo removes the section without removing the original stroke and redo restores it.

## 3. Corner menu and resize

- [x] 3.1 Add a corner hit region (the loop) that opens a section menu with resize (and section actions); verify pressing it opens the menu and does not add ink.
- [x] 3.2 Implement resizing of the region and persist the new geometry; verify the box and evaluation region resize, survive save/reopen, and remain undoable.

## 4. Typed cells

- [ ] 4.1 Add typed cells, one per line, with tap-to-edit and Enter-to-create-next; verify cells can be added, edited, reordered/deleted, and that the expressions persist across save/reopen.
- [ ] 4.2 Keep typed expressions authoritative and store them SVG-compatibly while preserving unknown content; verify round-trip fidelity with a corpus that includes unrelated ink and metadata.
- [x] 4.3 Tap a cell to reopen the CAS-cell dialog prefilled; inserting updates that cell and re-evaluates it and all later cells in order.
- [x] 4.4 Offer Clear cells from the section menu and Delete cell in the cell editor; verify removed cells leave no orphan results and unrelated content is preserved.

## 5. Sequential evaluation and derived results

- [x] 5.1 Add a raw-expression entry to the CAS adapter and evaluate cells top to bottom with a shared environment; verify `a=2` then `a^2` yields `4`, and that editing the first cell re-evaluates the second.
- [x] 5.2 Show each result below its cell in a reserved area (progress placeholder while computing) and treat results as derived; verify long computations reserve space, failures keep the expression and show an explicit error, and results are not authoritative.
- [x] 5.3 Recompute cells on load and overwrite any rendered cache; verify reopening recomputes results, and that a failed recompute preserves the expression and reports the error.
- [x] 5.4 Add a section-menu Recompute action and a stable section id on the box and cells so multiple/overlapping sections remain distinct.
- [ ] 5.5 Make section and cell creation/edit/deletion undoable via the document undo path (owner review of the undo integration).

## 6. Export and preservation

- [x] 6.1 Render the shape, box, expressions, and derived results into PDF/HTML/SVG exports as fully rendered page content; verify an exported file contains them.
- [ ] 6.2 Verify section operations never discard unrelated ink, metadata, unknown SVG, or other sections, including after save/reopen and undo/redo.

## 7. Verification and review

- [x] 7.1 Run and record the applicable checks with exact commands and outcomes: `nix fmt`, `nix flake check --no-update-lock-file`, `nix develop -c ./scripts/check quick`, `nix develop -c ./scripts/check linux` (recording the pre-existing smoke result if still failing), and `nix develop .#android -c ./scripts/check android` if build inputs changed.
- [x] 7.2 Record tested revision, dirty status, commands, results, and untested behavior in `verification.md`; confirm no ink, metadata, or document-content loss.
- [ ] 7.3 Obtain explicit owner review for the input/gesture, rendering, serialization/export, and undo/redo changes before archiving.

## Workflow follow-up

- Handwriting recognition, line segmentation for ink cells, reactive dependency graphs, and Android support are separate reviewed changes.
- Archive only after the applicable checks and owner review succeed.
