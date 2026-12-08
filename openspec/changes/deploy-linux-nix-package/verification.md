# Verification

Status: implemented and locally exercised. Owner review is outstanding and the
change is not archived.

Tested revision: `9eaf644ec79ca29dbc5d03c1d76c5c8fbf0ae8e0` on
`feature/vector-pdf-import`, plus the dirty working tree. This change adds/modifies
`flake.nix`, `flake.lock`, `docs/nix-build.md`, and `nix/` (new). Pre-existing
work was preserved and not reset: `syncscribble/pdfimport.cpp`,
`syncscribble/radialmenu.h`, `syncscribble/android/.../MainActivity.java`, dirty
`ulib` (`painter.h`) and `usvg` (`svgpainter.cpp`), and untracked `.opencode/`,
`agent-resouces/`, `docs/openspec*.md`, `future_plans/`, `openspec/`, `pdf_debug/`,
`scripts/openspec`, `tools/`.

Tooling: `nix` 2.34.8 on `x86_64-linux`. Node is not on `PATH`, so the pinned
OpenSpec CLI was invoked through `nix shell --inputs-from . nixpkgs#nodejs`.

## What changed

- Every pinned repository is now a `flake = false` input (23 inputs), replacing
  impure `builtins.fetchGit` calls. This includes the top-level submodules,
  MuPDF's nested `thirdparty/*`, `freetype/subprojects/dlg`, and the Android SDL
  tree. Pinned revisions are unchanged; `flake.lock` was regenerated.
- Two latent defects in the old sourcing were corrected: the Brotli
  `exportIgnore` failure, and a wrong MuPDF submodule URL
  (`ArtifexSoftware/thirdparty-jbig2dec` → `ArtifexSoftware/jbig2dec`).
- `license = licenses.agpl3` (removed from nixpkgs) became `licenses.agpl3Plus`.
- The Linux derivation moved to `nix/write-linux.nix`; it installs into
  `$out/lib/write/`, exposes `$out/bin/write` as a symlink, sets an explicit
  RUNPATH, keeps it via `dontPatchELF`, installs a desktop entry and icon, and
  sets `meta.mainProgram`.
- The flake now exposes `packages.<system>.default`, `apps.<system>.default`,
  `overlays.default`, `nixosModules.default`, and `homeManagerModules.default`.
- `docs/nix-build.md` documents build/run/install and consumption.

## Commands and outcomes

- `nix flake metadata --json`: lists every submodule input; resolved revisions
  equal the original pins; existing `nixpkgs` pin unchanged
  (`8ce4ef6cb6f871616146b9fe26d2a5ae594e94fe`).
- `nix eval .#write-linux.drvPath`: succeeds.
- `nix eval --offline .#write-linux.drvPath`: succeeds and resolves the same
  derivation from `flake.lock`/the store, demonstrating locked/offline
  evaluation (Brotli no longer fails).
- `nix flake check --no-update-lock-file`: exit 0, `all checks passed!`
  (`aarch64-linux` was omitted as incompatible on this x86_64 host).
- `nix build .#write-linux`: exit 0,
  `/nix/store/vkiwxhsdis7q8f4pa7jdpwhjj4gxzq45-write-3.1.0`.
- Layout: `result/bin/write` → `../lib/write/Write`; `result/lib/write/`
  contains `Write`, `DroidSansFallback.ttf`, `Roboto-Regular.ttf`, `Intro.svg`,
  `Write.desktop`, `Write144x144.png`; `result/share/applications/write.desktop`
  and `result/share/icons/hicolor/144x144/apps/write.png` exist.
- `readelf -d result/lib/write/Write`: RUNPATH includes `sdl2-compat`, `sdl3`
  (`63ai3hhg…-sdl3-3.4.14-lib/lib`), `libX11`, `libXi`, `libglvnd`, and the GCC
  runtime — so the dlopen-only SDL3/libGL dependencies are retained.
- `desktop-file-validate result/share/applications/write.desktop`: exit 0; the
  entry's `Exec` is `result/bin/write`.
- `nix run .#write-linux` with `SDL_VIDEODRIVER=dummy SDL_AUDIODRIVER=dummy`:
  the app starts (`Write r`, `nvg2: 6 x 2 threads`) with no
  "Failed loading SDL3 library"; it is then stopped by the 15 s timeout because
  the dummy driver has no display.
- NixOS module unit evaluation (`lib.evalModules` with a stub
  `environment.systemPackages`): enabled → installs `write-3.1.0`; disabled →
  installs nothing.
- Overlay: `(pkgs.extend <flake>.overlays.default).write.drvPath` resolves;
  `packages.<system>.default` and `apps.<system>.default` resolve.
- `nix develop -c ./scripts/check quick`: exit 0 (treefmt, flake check,
  statix/deadnix, actionlint, gitleaks, ShellCheck all pass).
- `nix develop -c ./scripts/check linux`: exit 1. The Debug build and headless
  regression suite completed; the application smoke test aborted with a
  LeakSanitizer report in `RadialMenu::layoutItems()`
  (`syncscribble/radialmenu.cpp:21`). This matches the pre-existing failure
  recorded in `fix-tablet-radial-menu/verification.md`; it was not suppressed.
- `nix develop .#android -c ./scripts/check android`: exit 0 —
  `BUILD SUCCESSFUL in 10m 38s`, 51 tasks (`lintDebug`, `assembleDebug`),
  `check: [android] OK`. The disposable Android build consumed the new
  `android-sdl` flake input.

## Not verified

- `aarch64-linux`: not built (no aarch64 builder; `nix flake check` omitted it).
- Real display/compositor launch: only a headless dummy video driver was used.
- `nix profile install .#write-linux`: documented but not executed, to avoid
  mutating the user's profile.
- Home-manager module was added but only the NixOS module was exercised.
- On-device pen, save/reload, and installation behavior (unchanged by this
  change and not covered by these commands).
- Owner review of the flake/lock/dependency-acquisition changes.

## Blockers

- The Linux smoke test fails on the pre-existing `RadialMenu` LeakSanitizer
  defect, so `scripts/check linux` is not green. This is not caused by and was
  not hidden by this change; it must be resolved separately.
- Explicit owner review (task 5.3) has not occurred, so the change is not
  archived.
