# Tasks

## 1. Reproducible locked source acquisition

- [x] 1.1 Declare flake inputs for every pinned repository currently fetched with `builtins.fetchGit` — the eight top-level submodules plus MuPDF's `thirdparty/*` (brotli, cmark-gfm, extract, freetype, gumbo-parser, harfbuzz, jbig2dec, lcms2, libjpeg, mujs, openjpeg, zlib), `freetype/subprojects/dlg`, and the Android SDL tree — using `flake = false` and `git+https://...?rev=<sha>`; verify `nix flake metadata --json` lists every input and the resolved revisions equal the current pins in `flake.nix`.
- [x] 1.2 Replace the `fetchSubmodule`/`builtins.fetchGit` splicing with the new inputs while preserving each nested destination path (including `SDL` swap for Android); verify `nix eval .#write-linux.drvPath` succeeds and `nix build .#write-linux` exposes `mupdf/include`, `mupdf/thirdparty/brotli`, and `mupdf/thirdparty/freetype/subprojects/dlg` in the built source.
- [x] 1.3 Confirm the Brotli export-ignore failure is gone and evaluation is reproducible; verify `nix flake check --no-update-lock-file` no longer fails fetching `thirdparty-brotli` and that a second evaluation with the network disabled (or from cache) resolves from `flake.lock`. Record the exact command and outcome.

## 2. Deploy-ready Linux package

- [x] 2.1 Extract the Linux derivation into a reusable file (e.g. `nix/write-linux.nix`) taking the flake source and resolved submodule trees, and make `packages`, `checks`, and the overlay call it; verify `nix build .#write-linux` still builds and `result/bin/write` exists.
- [x] 2.2 Install the binary and its resources under `$out/lib/write/` with `$out/bin/write` symlinked to the real executable; verify the result layout contains the fonts and `Intro.svg` in `lib/write/` and that running `result/bin/write` starts without missing-resource errors.
- [x] 2.3 Add `pkgs.sdl3` to the package's runtime path so `sdl2-compat` can load the real SDL3; verify `readelf -d result/lib/write/Write | grep -i 'runpath\|rpath'` includes the SDL3 lib directory and `nix run` does not abort with "Failed loading SDL3 library."
- [x] 2.4 Install `scribbleres/linux/Write.desktop` to `$out/share/applications/` and an icon to `$out/share/icons/hicolor/<size>/apps/`, and set `meta.mainProgram = "write"`; verify `desktop-file-validate result/share/applications/*.desktop` reports no errors and the entry's `Exec` resolves to `result/bin/write`.
- [x] 2.5 Declare `apps.<system>.default` (`type = "app"; program = "${pkg}/bin/write";`); verify `nix run .#write-linux` (and `nix run .#write-linux -- --help`-style launch) starts the installed executable.

## 3. Consumable flake and overlay interface

- [x] 3.1 Add `packages.<system>.default` and `overlays.default = final: prev: { write = <the package>; }`; verify with `nix eval --impure --expr '(builtins.getFlake (toString ./.)).packages.${builtins.currentSystem}.default.drvPath'` and an overlay smoke check that `pkgs.write` resolves.
- [x] 3.2 Add a minimal importable `nixosModules.default` (and/or `homeManagerModules.default`) that installs the package when enabled; verify it evaluates cleanly (`nix eval` of the module's options) and documents that the overlay/package is the primary integration.

## 4. Documentation

- [x] 4.1 Add `docs/nix-build.md` covering `nix build .#write-linux`, `nix run`, `nix profile install`, overlay usage, the remote flake-input workflow for a NixOS/home-manager module, supported systems, and the no-publishing/no-cache limitations; verify every documented command matches the implemented outputs and `nix fmt` leaves the file unchanged.

## 5. Verification and review

- [ ] 5.1 Run and record the applicable repository checks with their exact commands and outcomes: `nix fmt`, `nix flake check --no-update-lock-file`, `nix develop -c ./scripts/check quick`, `nix develop -c ./scripts/check linux`, and `nix develop .#android -c ./scripts/check android`; keep any pre-existing blocker (for example the Linux smoke LeakSanitizer failure) recorded rather than suppressed.
- [x] 5.2 Record the tested revision, dirty status, exact commands, observed results, artifact paths, and untested behavior in `verification.md`; confirm the application source, submodule gitlinks, goldens, and check definitions are unchanged.
- [ ] 5.3 Obtain explicit owner review for the flake/lock and dependency-acquisition changes, the extracted package file, and the new module before archiving; do not archive while verification or review is incomplete.

## Workflow follow-up

- Publish the fork (`halbachj/Write`) and add the remote as a flake input in the owner's configuration — an operator action performed outside this change.
- Archive only after the required checks and owner review succeed.
