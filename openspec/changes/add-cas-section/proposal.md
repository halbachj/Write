# Proposal

## Why

The typed calculator proves the engine and preview, but CAS needs to live inside
the note like a math notebook. The owner defined a pen-native model: draw a
one-stroke **CAS shape** (a loop at the corner of an upside-down L — horizontal to
the right, vertical down), confirm a prompt, and get a resizable translucent
region where equations are valid. Typed cells are evaluated in order,
GeoGebra-CAS style, and results appear below while the **expression** (not the
result) is persisted and recomputed on load. This change delivers the section and
typed cells; handwriting recognition is a later change.

## What Changes

- Recognize the CAS gesture on pen-up and show a small on-screen confirmation;
  create the section only on confirm.
- Derive the region from the drawn stroke's axis-aligned bounding box, keep the
  drawn shape, render a light translucent gray box, and open a menu/resize by
  pressing the corner of the L.
- Add typed cells inside the box, one per line, with tap-to-edit. Evaluate cells
  sequentially with the existing Giac adapter, sharing variables across cells;
  show derived results below each cell and reserve that space while computing.
- Re-evaluate on edit and on load. Persist section geometry and cell expressions
  SVG-compatibly; results are derived, not authoritative. The section, box, and
  results render in exports.
- Keep normal ink and unrelated content unchanged. Handwriting recognition and
  cross-cell reactive dependencies are follow-ups.

**BREAKING**: none. Existing documents and older versions are unaffected.

## Capabilities

### New Capabilities

- `cas-section`: a gesture-created, resizable in-note CAS region with typed,
  sequentially evaluated cells and derived results.

### Modified Capabilities

None.

## Impact

Affected areas: pen/gesture detection, the page/scene model and rendering,
serialization and export, undo/redo, and the CAS adapter (direct cell commands).
Input, rendering, and serialization changes require explicit owner review under
`docs/safeguards.md`. No ink, metadata, or unknown SVG content may be lost.

Handwriting recognition, result insertion as handwriting, and reactive
recomputation across edited cells beyond simple ordered re-evaluation are out of
scope here.
