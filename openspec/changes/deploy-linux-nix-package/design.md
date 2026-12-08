# Design

## Context

See `proposal.md` for motivation. The current state that shapes the approach:

- `flake.nix` defines `write-linux` as a `stdenv.mkDerivation` that runs
  `make DEBUG=0 USE_SYSTEM_SDL=1 real_tgz`, unpacks `syncscribble/Release/write*.tar.gz`,
  flattens the `Write/` bundle to `$out/`, sets an RPATH, and symlinks `$out/bin/write`.
- The Linux build genuinely needs MuPDF: `syncscribble/pdfimport.cpp` includes
  `mupdf/fitz.h`, and `syncscribble/Makefile` builds `libmupdf.a`/
  `libmupdf-third.a`. MuPDF is spliced from git submodules, including nested
  `thirdparty/*` (and `freetype` → `subprojects/dlg`).
- All submodules are acquired with `builtins.fetchGit (… // { shallow = true; })`.
  This is impure: it needs the network at evaluation and is not recorded in
  `flake.lock`.
- `nix build .#write-linux` currently fails at evaluation. Root cause (verified):
  `ArtifexSoftware/thirdparty-brotli` at the pinned rev has a `.gitattributes`
  containing `**/** export-ignore`. Nix's default `exportIgnore = true` then
  errors with `'/' does not exist because it was fetched with exportIgnore
enabled`. Passing `exportIgnore = false` (or fetching without export-ignore
  filtering) resolves that fetch.
- The runtime uses nixpkgs `SDL2`, which is `sdl2-compat` and `dlopen`s the real
  SDL3. The dev shell compensates with `LD_LIBRARY_PATH` to `pkgs.sdl3`, but the
  built package's RPATH only lists `SDL2`, so a packaged build may abort with
  "Failed loading SDL3 library."
- The flake already exposes a `packages` set, a `checks` set, and dev shells, and
  is used by `scripts/check` and CI. The superproject default branch is
  `origin = styluslabs/Write` (push disabled); the fork is `halbachj/Write`.

## Goals / Non-Goals

**Goals:**

- `nix build .#write-linux` and `nix flake check --no-update-lock-file` evaluate
  and build from locked inputs with no impure evaluation-time fetches.
- A deploy-ready install layout: `bin/write` on `PATH`, binary + resources in a
  stable private directory, RPATH (or wrapper) that includes SDL3, plus installed
  `.desktop` and icon under `share/`.
- `nix run` works; `meta.mainProgram` and an `apps` output are declared.
- `packages.default`, an `overlays.default` providing `pkgs.write`, and a minimal
  importable module, so a remote flake input can be consumed declaratively.
- A `docs/` procedure matching the implemented outputs.

**Non-Goals:**

- Publishing, pushing, binary caches, signing keys, releases, or CI changes.
- Changing application C++ behavior, SVG serialization, input/rendering, or
  save/recovery.
- Changing the pinned upstream revisions themselves (only how they are acquired).
- Auto-updating `flake.lock`; pin/lock changes are explicit and owner-reviewed.

## Decisions

### Locked source acquisition replaces impure `builtins.fetchGit`

Use flake inputs for every pinned repository and splice their contents in the
same way the current code does, instead of `builtins.fetchGit`. Each becomes an
input of the form:

```nix
inputs.<name>.url = "git+https://github.com/<owner>/<repo>?rev=<sha>";
inputs.<name>.flake = false;
```

Nested MuPDF `thirdparty/*` repositories and `freetype/subprojects/dlg` are
declared the same way and spliced at their nested paths, because a git tree does
not carry submodule contents. This records every revision in `flake.lock`, makes
evaluation offline-capable once cached, and removes the export-ignore failure
because input fetching is not the buggy `builtins.fetchGit` path.

Alternatives considered:

- **Keep `builtins.fetchGit` and add `exportIgnore = false`.** Minimal and fixes
  the immediate error, but stays impure and unpinned in `flake.lock`; rejected
  for the reproducibility goal. Documented as the fallback if a specific input
  still filters files.
- **`pkgs.fetchgit`/`fetchFromGitHub` fixed-output derivations with recorded
  hashes.** Reproducible and cacheable, but requires computing and maintaining a
  hash for every repository; rejected as higher-maintenance than inputs.

Verification note: after conversion, confirm the fetched `thirdparty-brotli`
tree contains its top-level files; if any git input unexpectedly applies
export-ignore, fall back to a fixed-output `fetchgit` with `exportIgnore = false`
handling for that repository only.

### Extract the Linux package into a reusable file

Move the Linux derivation out of the inline `flake.nix` body into a dedicated
file (for example `nix/write-linux.nix`) that takes the flake source plus the
resolved submodule trees and returns the derivation. The flake's `packages`,
`overlays.default`, and `checks` all call this one function, so the overlay and
`nix build` cannot drift. This is a behavior-preserving refactor verified by the
existing `nix build .#write-linux` and `nix flake check`.

### Install layout and runtime dependencies

Install the real binary and its resources under `$out/lib/write/` (bundle
flattened so `SDL_GetBasePath()` finds fonts/`Intro.svg` next to the executable),
and expose `$out/bin/write` as a symlink to the real binary. A symlink keeps
`/proc/self/exe` pointing at the real path, so resources resolve, while `PATH`
stays clean. Add `pkgs.sdl3` to the package's runtime dependency path (RPATH or a
thin wrapper if patchelf ordering requires it) so `sdl2-compat` can `dlopen` the
real SDL3 the way the dev shell does.

Install the existing `scribbleres/linux/Write.desktop` to
`$out/share/applications/` (rewriting `Exec` to the installed binary if needed)
and install an application icon to `$out/share/icons/hicolor/<size>/apps/`.
Set `meta.mainProgram = "write"`.

Alternatives considered: a shell wrapper that `cd`s into a resource directory —
rejected because it does not change `SDL_GetBasePath()` and adds indirection;
keeping resources at `$out/` root — rejected as poor package hygiene.

### Consumable interface: packages, overlay, app, module

Expose `packages.<system>.write-linux`, `packages.<system>.default`, and
`apps.<system>.default` (`type = "app"; program = "${pkg}/bin/write";`), plus
`overlays.default = final: prev: { write = <the package>; }`. Add a minimal
`nixosModules.default`/`homeManagerModules.default` that installs the package
(disabled by default), so the owner can enable it from their module. The primary,
most flexible integration is the overlay; the module is a thin convenience.

### Documentation

Add `docs/nix-build.md` covering `nix build .#write-linux`, `nix run`,
`nix profile install`, the overlay usage, the flake-input workflow for a
NixOS/home-manager module, supported systems, and the no-publishing/no-cache
limitations. Every command must match the implemented outputs.

### Flake/lock changes require owner review

Adding inputs rewrites `flake.lock`. Per `docs/safeguards.md`, pin and lock
changes need explicit owner review and `nix flake check --no-update-lock-file`.
The pinned revisions are unchanged; only the acquisition mechanism moves.

## Risks / Trade-offs

- **Many flake inputs (~27) are verbose** → group them in a single attrset and
  generate the `inputs` block; the extra lines are a one-time cost. Fallback is
  fixed-output `fetchgit` if input count is judged excessive.
- **A git flake input might still filter `thirdparty-brotli`** → verify the
  fetched tree; use `exportIgnore = false`/fixed-output fallback for that repo
  only if needed.
- **Extracting the package file changes flake structure** → keep the derivation
  behavior identical and rerun `nix build .#write-linux` and
  `nix flake check`.
- **SDL3 runtime dependency could be missing from the packaged RPATH** → add
  SDL3 to runtime deps and verify with `nix run` and `readelf -d` on the result.
- **Offline builds need the input cache populated** → document first-run network
  need and that subsequent builds are cacheable.
- **`nix flake check` is currently blocked by the Brotli fetch** → fixing
  acquisition is part of this change; if another pinned input fails, record it
  rather than weakening checks.
- **Existing recorded Linux smoke/LeakSanitizer failures** are pre-existing and
  out of scope; they must not be hidden or suppressed by this change.

## Migration Plan

1. Add locked flake inputs for all pinned repositories; keep splicing logic.
2. Extract the Linux derivation to a reusable file and point `packages`/`checks`
   at it; confirm `nix build .#write-linux` succeeds.
3. Fix install layout, SDL3 runtime dependency, desktop entry, icon,
   `meta.mainProgram`, and `apps.default`.
4. Add `overlays.default` and the minimal module.
5. Add `docs/nix-build.md`.
6. Validate on a supported system: `nix build .#write-linux`,
   `nix flake check --no-update-lock-file`, `nix run`, desktop-entry validation,
   and `readelf -d` on the result. Record outcomes and blockers in
   `verification.md`.
7. Rollback: revert `flake.nix`, `flake.lock`, the new package file, the module,
   and `docs/nix-build.md`; no data migration is involved.
