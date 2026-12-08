# Verification

Status: adapter, Linux build integration, and self-tests are implemented and
verified. The calculator dialog/menu, documentation, check-flow integration, and
owner review are not done; the change is not archived.

Baseline revision: `4eff67f85fe080419fa7aa3226bae9e7f295ee82` on
`feature/vector-pdf-import`, plus the dirty working tree. Pre-existing unrelated
work (`pdfimport.cpp`, `radialmenu.h`, `MainActivity.java`, dirty `ulib`/`usvg`,
and untracked project files) was preserved.

## Engine decision and feasibility

- nixpkgs `giac` 2.0.0-19 (GPL-3.0-or-later); approved and chosen by the owner for
  reliability and GeoGebra-style behavior. SymEngine was rejected as too limited.
- Compiling Giac's C++ headers into a consumer crashes at `libgiac` static
  initialization (inline `gen` ABI interposition) and requires GMP/MPFR/MPFI/PARI/
  NTL/GSL headers. The stable C entry `caseval(const char*)` was verified to build,
  link, and evaluate offline and is used instead.

## Implementation in this stage

- `syncscribble/casengine.h` / `casengine.cpp`: `CasOp`, `CasResult`, and
  `CasEngine::run`. Builds a Giac command per operation; serializes every
  `caseval` call with a mutex; copies the returned string immediately; maps empty/
  `undef` to `parse`; caps expression length at 1024; runs the call on a worker and
  waits with a bounded timeout (default 2000 ms), returning `timeout` and discarding
  the late result.
- Cross-platform guard: the `caseval` path is compiled only when
  `defined(__linux__) && !defined(__ANDROID__)`; other targets return `unsupported`
  and do not reference `caseval`, so their builds are not broken.
- `syncscribble/cas_selftest.cpp` plus a `cas_selftest` Makefile target.
- `syncscribble/Makefile`: `casengine.cpp` added to `SOURCES`; `-lgiac` added to the
  Linux link line; `cas_selftest` links `$(LDFLAGS) -pthread -lgiac -lm`.
- `nix/write-linux.nix`: `giac` added to `buildInputs` and to the explicit RUNPATH.
  `flake.nix`: `pkgs.giac` added to the `linux` developer shell.

## Commands and outcomes

- `nix develop .#linux -c make -C syncscribble cas_selftest`: built.
- `./syncscribble/Release/cas_selftest`: all pass —
  factor `(x+1)^2`, expand `x^2+2*x+1`, simplify `x+1`, differentiate `2*x+2`,
  integrate `x^3/3`, substitute `9`, evaluate `5.0`, solve `list[-2,2]`;
  invalid → `parse`, oversized → `too-large`, missing variable → `unsupported`,
  bad variable → `parse`. (Giac prints its own syntax diagnostic for the invalid
  case; the mapped result is unaffected.)
- Timeout: an ad-hoc program calling `run("factor((x+1)^300)", Factor, …, 1 ms)`
  returned `timeout` on 5/5 runs.
- `nix build .#write-linux`: exit 0,
  `/nix/store/aw7v506wf4n58h0yi72j14z3l7lnq6vw-write-3.1.0`. `readelf` shows
  `NEEDED libgiac.so.0` and a RUNPATH containing
  `…-giac-2.0.0-19/lib`; the binary starts headless (`SDL_VIDEODRIVER=dummy`)
  printing `Write r` / `nvg2: 6 x 2 threads` with no static-init crash.
- Compile-branch check: `casengine.cpp` compiles both for Linux and for a forced
  non-Linux stub (`-U__linux__`) without errors.

## Not yet verified

- No calculator dialog or menu command (next stage).
- No user documentation.
- `cas_selftest` is a Makefile target, not yet wired into `scripts/check`; adding
  it to the required flow is a harness change needing owner review. The required
  17-case regression count is unchanged.
- Android build was not run; its target compiles the `unsupported` stub and does not
  reference `caseval`.
- The full check suite (`nix flake check`, `scripts/check quick`/`linux`/`android`)
  has not been run for this stage.
- Owner review of the dependency and UI change is not recorded beyond the engine
  decision.

## Blockers

- The pre-existing Linux smoke LeakSanitizer failure in the radial menu is
  unrelated and remains; it must be reported, not suppressed.
- Owner review is pending, so the change is not archived.
