# Proposal

## Why

The long-term goal is a reactive mathematical notebook, but ink recognition,
expression parsing, computation, and presentation are separate problems with
different correctness constraints. The safest first increment is a
typed-expression scratch calculator: it exercises the parser, the computation
engine, threading/limits, and the result UI without touching ink, recognition, or
SVG serialization. A working Linux desktop build now exists to test it.

`explore-writable-cas` agreed the direction: a typed-expression calculator first,
reactive notebook ultimately, an embeddable C++ CAS, and desktop-first/offline.
The owner chose **Giac** because it is a mature, broad engine whose behavior
matches the GeoGebra-style algebra they already rely on; SymEngine was rejected as
too limited for the intended feature set.

## What Changes

- Add an embedded C++ CAS adapter (Giac, GPL-3.0-or-later, compatible with Write's
  AGPL-3.0-or-later) behind a narrow `CasEngine` interface so the UI does not
  depend on Giac directly.
- Add a typed-expression calculator UI: enter an expression, choose an explicit
  operation (evaluate, simplify, expand, factor, differentiate, integrate, solve,
  substitute), and preview the result.
- Run computation on a dedicated worker with input-size and time bounds; show clear
  parse, unsupported-operation, and evaluation-error messages.
- Keep this increment preview-only: it does not insert results into the document
  or change serialization, ink, undo/redo, or save/recovery.
- Add synthetic-expression tests plus a headless smoke path, and document the
  supported syntax and operations.
- Linux desktop first; Android packaging and ink recognition are later increments.

**BREAKING**: none.

## Capabilities

### New Capabilities

- `math-cas`: offline typed-expression parsing and computation with an explicit
  operation set, bounded/responsive execution, and non-destructive preview.

### Modified Capabilities

None.

## Impact

Affected areas: `syncscribble/` (new CAS adapter and calculator dialog plus the
Makefile source list), the Nix build (Giac dependency for Linux), and
documentation. Adding a GPL-3 dependency and a new UI command requires explicit
owner review under `docs/safeguards.md`; the owner has approved Giac as the engine.

No SVG/SVGZ serialization, document format, ink geometry, recognition, undo/redo,
or save/recovery behavior changes in this increment.
