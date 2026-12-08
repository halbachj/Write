# Exploration direction

See `future_plans/writable-cas.md` for the detailed workflow, ambiguity handling,
backend candidates, offline considerations, milestones, and open questions.

Proposed smallest increment: typed expression → constrained explicit operation →
result preview, before lasso recognition. Keep original ink authoritative and
recognition/CAS jobs asynchronous, cancellable, bounded, and revision-aware.
LaTeX is a presentation format rather than the sole semantic representation.
Never execute unrestricted generated code or silently evaluate ambiguous ink.

Compare SymPy, Giac, and SymEngine against required operations, licensing, Android
packaging/resource limits, and cancellation. Compare local recognition methods on
consented/synthetic data. These are candidates, not selected dependencies.
Persistent links, reactive definitions, and automatic recomputation are later
questions requiring compatible metadata, undo/redo, and save/reload designs.
