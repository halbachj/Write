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

## Stage 1.2a: pen-up hook and prompt

- `ScribbleArea::doReleaseEvent` (MODE_STROKE) now calls `detectCasShape` before
  grouping the completed stroke; `Element::getPenPoints()` exposes the stroke
  points for recognition.
- `detectCasShape` converts `PenPoint`s to `CasPoint`s, calls `recognizeCasShape`,
  and on a match calls `ScribbleApp::showCasPrompt`.
- `showCasPrompt` shows a non-blocking toolbar ("Create a CAS section here?") with
  Create/Dismiss, auto-hiding after 8 s. Create currently shows a notification
  that section creation is the next step; Dismiss hides the prompt. The stroke
  remains ordinary ink and no section is created.
- `casshape.cpp` is now part of the app sources.

Verified: `element`, `scribblearea`, `scribbleapp`, and `casshape` compile;
`nix build .#write-linux` produced
`/nix/store/dp1c8h59p7gi9lr3vl2k3141jw8qc7nn-write-3.1.0`, and the binary starts
headless (`Write r`, `nvg2: 6 x 2 threads`). The owner tested it on display and
reported "works": the prompt appears, Dismiss leaves the stroke as ink and
creates nothing, and Create showed the stub notification.

The package source now uses a filtered `builtins.path` (openspec, future_plans,
docs, and editor/config trees excluded at the input), so documentation edits no
longer change the build derivation; the same `drvPath` was observed before and
after a temporary doc edit. This build-source change needs owner review.

## Stage 2.1: section box on confirm

On Create, the prompt callback inserts a translucent `SvgRect` (fill `#aaaaaa`,
opacity 0.18, class `cas-section-box`) covering the matched stroke's AABB, before
the page's first content child so it sits behind the ink. The drawn shape remains.
Dismiss creates nothing. The callback verifies the captured page still belongs to
the document before inserting. The prompt callback is cleared if the owning
`ScribbleArea` is destroyed, avoiding a dangling callback.

The packaged build `nix build .#write-linux` produced
`/nix/store/bynw9lpzmv98nc5i1lbcnljkwscqjcvc-write-3.1.0` and starts headless.

Owner on-display: the box appears immediately over the AABB including the loop,
stays after save, appears in the page thumbnail, and on an imported PDF page it
appears above the background as expected. Dismiss still creates nothing.

Still open: a stable section identity/metadata for linking cells and resize (2.2);
undo (2.3) is not implemented. The box currently persists as a plain SVG rect.

## Stage 4.1a: corner menu and dialog-entered cells

- A small tap near a section box's top-left (the corner/loop, 34 px region) opens a
  "CAS section" bar (Add cell / Close) and discards the dot stroke instead of
  drawing it.
- "Add cell" opens a CAS-cell dialog (expression field, OK/Cancel); OK evaluates the
  raw expression via `CasEngine::runCommand` and inserts a `<text>` expression node
  (`cas-cell`) plus a derived result node (`cas-result`) into the box.
- `CasEngine::runCommand` evaluates a raw Giac command so cells can use `a=2` or
  `Factor(...)` and share Giac's environment in order.
- The section box stores the drawn junction in `data-cas-corner-x` /
  `data-cas-corner-y`; cells are placed at the junction plus a small inset
  (`+8, +16`) so they sit inside the inverted L (below the top line, right of the
  left line) rather than on the stroke. Older boxes without the attributes fall
  back to an AABB inset.
- Cell/result `<text>` nodes set `m_x`/`m_y` directly; the renderer uses those
  parsed coordinates (setting the `x`/`y` attribute after construction did not
  update them, so earlier cells drew at the page origin). The cell dialog now
  shows the computed result in its Result field, inserts, clears the expression,
  and stays open for more cells (Close to dismiss).
- On desktop, right-clicking anywhere inside a section box opens the same menu:
  `ScribbleWidget` intercepts the mouse right button (via `SDL_TOUCH_MOUSEID` /
  `SDL_BUTTON_RMASK`) and calls the area's `handleCasContextMenu`, which converts
  the point to page coordinates and checks box containment. The corner tap remains.

Verified: the units compile; `nix build .#write-linux` produced
`/nix/store/r3j5rf444dfaq3y2cy9xwlk4fan3sydc-write-3.1.0` (cells + right-click +
render + alignment) and starts headless.
On-display behavior (tap the corner → menu → Add cell → cell/result appear;
variables shared across cells) awaits the owner. Font rendering, cell spacing,
editing existing cells, undo, and recompute-on-load are not yet implemented.

## Stage 5.1: cell semantics

- `solve(...)` is normalized to `csolve(...)`; verified `csolve(x^2=4,x)` →
  `list[-2,2]` and `csolve(x^2+1=0,x)` → `list[i,-i]` (real roots included).
- Each section evaluates in its own scope: `CasEngine::reset()` (`restart`), then
  the section's earlier cells are replayed in order before the new/edited cell.
  Verified `restart` clears variables.
- Unknown commands are detected against a curated known-function set plus a
  case-insensitive unevaluated-call check and render `unknown command: <name>`
  (for example capital `Solve`), never as a result.
- The section menu has an Approximate toggle; approximate results are computed
  with `evalf` and prefixed `~` (ASCII, so PDF export stays correct); exact is the
  default. Menu actions dismiss the menu immediately.

Verified: units compile; `nix build .#write-linux` produced
`/nix/store/1hdifsp48cdad88srrzf7vz6yjy65v66-write-3.1.0`; starts headless.
On-display (scope across two sections, capital-name errors, `≈` toggle) awaits the
owner.

## Stage 4.3: tap-to-edit cells

- A small tap inside the box on a cell's vertical band (expression or its result)
  opens the CAS-cell dialog prefilled with that cell's expression. On desktop the
  reliable path is **right-click on a cell**, which opens the same editor;
  right-click elsewhere in the box still opens the section menu. Inserting rewrites
  the cell text and re-evaluates every cell in order, refreshing all result nodes.
- Insertion and approximation now share one evaluator (`evaluateCasCells`): reset,
  replay cells top-to-bottom, apply exact/approx/error/unknown display.
- The tap is consumed (no dot); cell taps are checked before the corner menu so the
  first cell is not mistaken for the corner.

On-display verification (tap a cell, edit it, see later cells update) awaits the
owner. Deletion, recompute-on-load, and undo are still open.

Owner on-display: right-click editing works, the hit area feels good, and it also
worked on an already-saved document. The tap path is retained but desktop uses
right-click.

Verified: `scribblearea.cpp` compiles; `nix build .#write-linux` produced
`/nix/store/dxi6qprf1j98iikdxpc00jbssrk0kc75-write-3.1.0` and starts headless.

## Stage 4.4 / 5.3: clear, recompute, and reload

- Section menu gains **Recompute** (re-evaluate the section) and **Clear** (remove
  the section's cell/result text nodes; unrelated content preserved).
- `ScribbleDoc::openDocument` calls each area's `recomputeCasSections()`, which
  re-evaluates every section on the currently loaded pages in order, so stored
  results are refreshed on open.
- Clear removes and deletes only the box's cell/result text nodes.

Verified: units compile; `nix build .#write-linux` produced
`/nix/store/z3qxyy53ssq5wi1w46aqvnx3k985h1yf-write-3.1.0` and starts headless.
On-display (Recompute/Clear, reopen a document) awaits the owner. Undo and
section-id tagging remain open.

## Stage 4.5: menu dismissal and export-safe marker

- Section-menu actions (Add cell, Recompute, Approximate, Clear) now dismiss the
  menu immediately and run the action; Close still dismisses without acting.
- Approximation is prefixed with ASCII `~` instead of `≈`, because the exported PDF
  uses standard fonts that cannot encode `≈` (it was rendering as `â‰ˆ`). Exact
  results are unchanged. A vector `≈` glyph remains a possible follow-up.

Verified: units compile; `nix build .#write-linux` produced
`/nix/store/j09bznsjldshwzrcpwsg3369hir2lvjw-write-3.1.0` and starts headless.
On-display menu dismissal and PDF export await the owner.

## Stage 5.5: undo for CAS nodes

- Added generic SVG-node undo items (`SvgNodeAddedItem`, `SvgNodeRemovedItem`,
  `SvgTextChangedItem`) in `syncundo`, with type bits alongside the stroke/page
  items. `undo`/`redo` add/remove the node or swap its text; an `onChanged`
  callback re-evaluates the section so results follow the expression.
- Section-box creation, cell insertion, cell editing, and Clear are wrapped in
  undo actions. `discard` deletes nodes that leave the history.
- These items do not serialize into shared-whiteboard sync (empty `serialize`);
  CAS undo is local to the session.
- Note: `undo`/`redo` appends re-added nodes, so z-order may change after an
  undo/redo; ordering for evaluation is by vertical position and is unaffected.

Verified: units compile; `nix build .#write-linux` produced
`/nix/store/9nl85dlyv9157c3wdlqssz2wg7pxp6fb-write-3.1.0` and starts headless.
On-display undo/redo (box, add cell, edit cell, clear) awaits the owner.

## Stage 5.6: cell layout normalization

`evaluateCasCells` now re-stacks every cell/result from the section origin in
vertical order on each evaluation (expression at `origin + i*44`, result at `+22`).
The origin is derived from the **drawn lines**: the recognizer returns the vertical
arm's x and horizontal arm's y near the junction (`data-cas-line-x/y`), and cells
start at `lineX + 6`, `lineY + 22` (right of the left line, below the top line).
Sections without line attributes fall back to the junction/AABB inset. This prevents
Clear/undo/redo from leaving cells at stale positions and aligns cells to irregular
shapes rather than the loop centre. A cell that has drifted outside the box is still
filtered by the AABB and is not auto-adopted.

Verified: the CAS-shape corpus still passes; `scribblearea.cpp` and `casshape.cpp`
compile; `nix build .#write-linux` produced
`/nix/store/7xd1pzlvb6c7wrrwdd3igh5wc8pjip4x-write-3.1.0` and starts headless.

## Stage 6: stable section id, deletion, and resize

- Sections get a `data-cas-id` (`UndoHistory::newUuid`) and each cell/result gets
  `data-cas-section=<id>`. Lookup matches by id first, so overlapping or nested
  sections stay distinct and cells that drift outside the box are still found.
  Untagged legacy nodes are adopted into a section only when they lie inside its
  box, then stamped. Id creation for legacy documents happens on first access and
  is persisted on save (metadata only, not an undoable edit).
- Clear now removes exactly the section's tagged cells/results.
- Delete cell: the cell editor dialog has a "Delete cell" button; it removes the
  cell and its paired result in one undo action and re-evaluates.
- Delete section: a section-menu action removes the box plus its cells/results in
  one undo action and keeps the original drawn shape.
- Resize: pressing near the bottom-right corner of a section box starts a drag
  (no stroke is drawn); dragging sets the box's right/bottom edges (minimum
  80x60), and release records a `SvgRectChangedItem` so the resize is undoable.
  Cancel restores the pre-drag rect. Pressing the top-left loop still opens the
  section menu.
- Auto-grow: inserting a cell grows the box's right/bottom to fit the new cell,
  recorded in the same undo action as the insert. So cells do not appear to spill
  out of the box; manual drag remains available to change the region afterwards.
- `syncundo` gained `SVG_RECT_CHANGED_ITEM`; like the other SVG-node items it does
  not serialize into shared-whiteboard sync.
- Undo/redo re-adds `cas-section-box` nodes as the first child so the translucent
  region stays behind ink instead of covering it after being restored.

Verified: `syncundo.cpp`, `mathdialog.cpp`, `scribbleapp.cpp`, `scribblearea.cpp`
compile with the packaged toolchain; the final build including the z-order fix,
`nix build .#write-linux`, produced
`/nix/store/11cxdv6l13mmhl4cn4qr47c1429c4nsl-write-3.1.0` and it starts headless.
On-display delete/resize/undo awaits the owner.

## Stage 7: move a section

- Pressing near the **top-left corner** (the drawn loop) and dragging moves the
  region plus its cells/results; a tap without movement opens the section menu
  instead, preserving the previous corner behaviour.
- The move translates the box rect, all cell/result positions, and the stored
  junction attributes (`data-cas-line-x/y`, `data-cas-corner-x/y`) together, so a
  later recompute lays cells out at the moved location rather than snapping back.
- Release records rect, text-position, and attribute changes as one undo action;
  cancel restores the pre-drag position. The drawn ink is not moved (only the
  region/cells), matching resize behaviour.
- New undo items: `SvgTextPosChangedItem` and `SvgAttrFloatChangedItem`; like the
  other SVG-node items they do not serialize into shared-whiteboard sync.

Owner test of the previous stage passed all seven checks (line origin, delete
section + undo, delete cell + undo, drag resize + undo, auto-grow, overlapping
sections, save/reopen).

Verified: units compile; `nix build .#write-linux` produced
`/nix/store/cyn7rfraf89xv09i9v504n1h2v96f049-write-3.1.0` and it starts headless.
The owner confirmed the move drag, its undo, recompute-after-move, and save/reopen
behaviour.

## Stage 8: export and preservation

Verified headlessly with a synthetic document (no private note content) through the
packaged app's built-in export path:

```sh
Write cas-export-modern.html --out modern-export.pdf
Write cas-export-modern.html --out modern-export.html
Write cas-export-modern.html --out modern-export.svg
```

- PDF: `pdftotext modern-export.pdf -` returned `a=2+3` then `5`.
  `qpdf --qdf --object-streams=disable modern-export.pdf out.pdf` showed the
  section rectangle from 100,100 to 420,320 painted with `0.667 0.667 0.667 rg`
  under `/GS3 gs` (the 0.18 alpha state), followed by the expression and result
  text drawing commands.
- HTML export wrote `modern-export_page001.svg`; that page contains the
  `cas-section-box` rect (with `data-cas-id`, `data-cas-line-x/y`) and the
  `a=2+3` / `5` text nodes.
- Single-file SVG export contains the same rect and both text nodes, including the
  custom `data-cas-*` attributes.
- Preservation: an unrelated `<path class='unrelated-ink'>` with
  `data-mystery='keepme'` plus the CAS section survived load and export; the path,
  the unknown attribute, the CAS rect/id/junction attributes, and both text nodes
  are all present in the output.
- Fixture caveat: a document in the legacy `id='page_1'` format drops its first
  rect as a page background during migration, so the fixture must use the modern
  `class='write-content'` page element. That is existing migration behaviour, not
  a CAS defect (CAS documents are written in the modern format).

## Stage 9: repository checks

- `nix fmt` on the change directory and on `flake.nix`: formatted, 0 files changed.
- `nix develop -c ./scripts/check quick`: `check: [quick] OK` (exit 0), covering
  treefmt, `nix flake check --no-update-lock-file`, statix/deadnix, actionlint,
  gitleaks, and ShellCheck.
- The first `quick` run failed deadnix: the Linux packaging change's source filter
  used `path: type:` with an unused `type`. Fixed to `path: _:` in `flake.nix`;
  the re-run passed. This lint fix belongs with the packaging change even though
  it is committed on the CAS branch.
- `nix develop -c ./scripts/check linux`: quick passes, the sanitized Debug build
  compiles, and the headless regression suite passes (`run-tests.sh: OK`, 17 tests,
  documented thumbnail debt for test 5). The application smoke test fails at the
  LeakSanitizer exit check (details below). Android was not run: this change did
  not alter Android build inputs.
  - Harness defect found: plain `make -C syncscribble` used the MuPDF archive rule
    as its default goal, so the first `check linux` built no app and the suite ran
    a stale pre-CAS Debug binary (mtime Nov 6). Fixed with
    `.DEFAULT_GOAL := all` in `syncscribble/Makefile`; every platform makefile
    defines `all`, so plain `make` now builds the app.
  - With a current Debug build, the smoke test first failed with a
    heap-use-after-free in `ScribbleApp::updateThreadFn`: the detached update
    thread read the app after `main` deleted it during `--exit`. Fixed by
    returning early from `updateCheck()` when `Application::runApplication` is
    false and by joining the thread in `~ScribbleApp()`. The UAF no longer occurs.
  - Remaining smoke failure: LeakSanitizer reports 47200 bytes in 2282
    allocations. All 2228 direct leaks originate in `libgiac.so` static
    initialization (`giac::... __static_initialization_and_destruction_0`); the 17
    indirect leaks are the pre-existing radial-menu objects from
    `ScribbleWidget::setupRadialMenu` / `RadialMenu::RadialMenu`. No leak stack
    contains `casengine`, `casshape`, `mathdialog`, `scribblearea`, or `syncundo`.
    Suppressions are not added here (see `docs/safeguards.md`); an owner decision
    is needed on a vendor-leak suppression or smoke-test policy.
- Release build after the shutdown fix: `nix build .#write-linux` produced
  `/nix/store/xdr8g59ffcnxnpdg0cvajb07hah6gb1k-write-3.1.0`, which starts
  headless.

Tested revision: `547113e` plus the uncommitted shutdown/Makefile fixes described
above (`run-tests.sh` reported `revision=547113e dirty=23`).

## Not yet verified

- Cell reordering (task 4.1); deletion and editing are covered, but there is no
  drag/reorder UI yet.
- A multi-document corpus round-trip for `4.2`; only one synthetic fixture with
  unrelated ink and an unknown attribute has been exercised.
- Preservation through undo/redo combined with save/reopen for `6.2`; each part is
  tested separately, the combination is not.
- The Linux smoke test cannot pass while LeakSanitizer flags the vendor Giac
  static-initialization leaks and the pre-existing radial-menu leaks; an owner
  decision on suppression/harness policy is required.
- Android was not built; no Android build inputs changed in this change.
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
