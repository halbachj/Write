# Tasks

## 1. Giac feasibility and build integration

- [x] 1.1 Confirm the nixpkgs `giac` package builds and exposes a usable offline entry point. Verified in a throwaway stdenv derivation: linking `-lgiac` and calling the C entry point `caseval()` evaluated factor, expand, simplify, differentiate, substitute, integrate, solve, and numeric cases. Recorded in `verification.md`.
- [x] 1.2 Add `giac` to the Linux build inputs in `nix/write-linux.nix` and link `-lgiac` in `syncscribble/Makefile` (no Giac C++ headers); verify `nix build .#write-linux` succeeds and the linked binary starts.

## 2. CAS adapter and tests

- [x] 2.1 Add a `CasEngine` interface and a Giac implementation through `caseval` covering evaluate, simplify, expand, factor, differentiate, integrate, solve, and substitute, using one serialized worker; verify each operation returns the expected result on synthetic expressions.
- [x] 2.2 Copy `caseval` results immediately, map `undef`/parse/unsupported/domain/timeout to explicit errors, and enforce input-size and wait-time bounds; verify invalid, oversized, and unsupported inputs return errors without crashing or fabricating a result.
- [x] 2.3 Add deterministic synthetic-expression tests to the build/check flow (or a self-contained test target); verify they run with no network and no private note data, and that adding them does not silently change the required test count (harness changes need owner review).

## 3. Calculator UI

- [ ] 3.1 Add a modal calculator dialog (expression field, operation selector, variable/equation fields, result/error area, Run/Cancel/Close) and a document menu command; verify it opens and closes without changing the note (ink, undo, save/reload unchanged).
- [ ] 3.2 Run computation on the CAS worker off the UI/input thread with the input-size and timeout behavior; verify the UI stays responsive during a long operation and reports a timeout.
- [ ] 3.3 Present each operation and error class clearly in the running desktop build; verify `undef`/unsupported show an explicit message rather than a partial result, and that `infinity`-style outputs are labelled as such.

## 4. Documentation and verification

- [ ] 4.1 Document the supported syntax, operation set, and preview-only limitation; verify the document matches observed behavior and that `nix fmt` leaves it unchanged.
- [ ] 4.2 Run and record the applicable checks with exact commands and outcomes: `nix fmt`, `nix flake check --no-update-lock-file`, `nix develop -c ./scripts/check quick`, `nix develop -c ./scripts/check linux` (recording the pre-existing smoke result if still failing), and `nix develop .#android -c ./scripts/check android` if Android build inputs changed.
- [ ] 4.3 Record the tested revision, dirty status, commands, observed results, and untested behavior in `verification.md`; confirm no serialization, ink, undo/redo, save/recovery, or document-format change.
- [ ] 4.4 Obtain explicit owner review for the new dependency, the UI command, and any test-harness change before archiving; do not archive while verification or review is incomplete.

## Workflow follow-up

- UX and notebook integration require a dedicated discussion before implementing the dialog.
- Ink recognition/correction, result insertion, reactive definitions, Android packaging, and hard-isolation/helper-process evaluation are separate reviewed increments.
- Archive only after the applicable checks and owner review succeed.
