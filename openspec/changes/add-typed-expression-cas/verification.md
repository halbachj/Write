# Verification

Status: adapter, Linux build integration, self-tests, and the preview-only Math
Calculator dialog are implemented and locally built/launched. On-display dialog
interaction, the full Linux/Android check runs, and owner review remain; the
change is not archived.

Baseline revision: `4eff67f85fe080419fa7aa3226bae9e7f295ee82` on
`feature/typed-expression-cas` (branch; the adapter stage is commit `3baf797`),
plus the dirty working tree. Pre-existing unrelated work was preserved.

## Engine decision and feasibility

- nixpkgs `giac` 2.0.0-19 (GPL-3.0-or-later), chosen and approved by the owner;
  SymEngine was rejected as too limited.
- Compiling Giac's C++ headers into a consumer crashes at `libgiac` static
  initialization (inline `gen` ABI interposition) and needs GMP/MPFR/MPFI/PARI/
  NTL/GSL headers. Giac's stable C entry `caseval(const char*)` is used instead,
  linked with `-lgiac`.

## Implementation

- `casengine.h` / `casengine.cpp`: `CasOp`, `CasResult`, const `CasEngine::run`.
  Builds a Giac command per operation; serializes `caseval` with a mutex; copies
  the result immediately; maps empty/`undef` to `parse`; caps input at 1024; runs
  the call on a worker and waits with a bounded timeout (default 2000 ms),
  returning `timeout` and discarding the late result. The `caseval` path is
  compiled only for desktop Linux (`__linux__ && !__ANDROID__`); other targets
  return `unsupported` without referencing `caseval` or linking Giac.
- `mathdialog.h` / `mathdialog.cpp`: modal `MathDialog` with `TextEdit`
  expression, `ComboBox` operation, `TextEdit` variable/value, read-only
  `TextEdit` result, and Run/Copy/Close. Run starts a detached worker and polls
  completion with `SvgGui::setTimer`, so the UI thread does not block; Copy uses
  `SDL_SetClipboardText`. The dialog never inserts results or touches the note.
- `mainwindow.*`, `scribbleapp.*`: a `Document > Math Calculator...` action
  (`Ctrl+M`) that opens the dialog via `asyncDialog`.
- `syncscribble/Makefile`: `casengine.cpp` and `mathdialog.cpp` in `SOURCES`;
  `-lgiac` on the Linux link line; a self-contained `cas_selftest` target.
- `nix/write-linux.nix`: `giac` in `buildInputs` and the explicit RUNPATH.
  `flake.nix`: `pkgs.giac` in the Linux dev shell; the packaged source now strips
  `openspec`, `future_plans`, `docs`, and editor/config trees so planning docs do
  not perturb the build store hash. This build-source change needs owner review.
- `docs/math-calculator.md`: syntax, operations, errors, and limitations.

## Commands and outcomes

- `nix develop .#linux -c make -C syncscribble USE_SYSTEM_SDL=1 cas_selftest` and
  running `syncscribble/Release/cas_selftest`: all pass — factor `(x+1)^2`,
  expand `x^2+2*x+1`, simplify `x+1`, differentiate `2*x+2`, integrate `x^3/3`,
  substitute `9`, evaluate `5.0`, solve `list[-2,2]`; invalid → `parse`,
  oversized → `too-large`, missing variable → `unsupported`, bad variable →
  `parse`.
- Timeout: `run("factor((x+1)^300)", Factor, …, 1 ms)` returned `timeout` on 5/5
  runs.
- `mathdialog.o` compiles; `casengine.cpp` compiles for both the Linux and the
  forced non-Linux stub (`-U__linux__`) branches.
- `nix build .#write-linux`: exit 0,
  `/nix/store/nyhvn3aycywcqxirwx8p3srxxyi7amr5-write-3.1.0`. The binary starts
  headless (`SDL_VIDEODRIVER=dummy`) printing `Write r` / `nvg2: 6 x 2 threads`,
  so the linked dialog and Giac code initialize without crashing.
- `nix develop -c ./scripts/check quick`: exit 0 (treefmt, flake check,
  statix/deadnix, actionlint, gitleaks, ShellCheck).
- `nix fmt` leaves `docs/math-calculator.md` unchanged.

## Owner on-display test

The owner ran the packaged Linux desktop build and reported: the dialog opens,
clipboard Copy works, and it closes. All operations, complex equations, the
timeout path, and every error class were not exercised on display. No document
change was observed; the dialog has no code path that modifies the note, ink,
undo history, metadata, or saved file.

## Not yet verified

- On-display dialog behavior: opening, entering fields, Run, error text, Copy,
  timeout display, and closing without changing the note. Only headless startup
  and the adapter-level self-tests were exercised, so tasks 3.1–3.3 remain open
  for testing on a real display.
- `nix develop -c ./scripts/check linux` and the Android check were not run for
  this UI stage. The Linux smoke test has a pre-existing LeakSanitizer failure.
- Owner review of the dependency, UI command, and build-source exclusion is not
  recorded.

## Blockers

- Pre-existing Linux smoke LeakSanitizer failure in the radial menu (unrelated,
  must be reported, not suppressed).
- Owner review pending, so the change is not archived.
