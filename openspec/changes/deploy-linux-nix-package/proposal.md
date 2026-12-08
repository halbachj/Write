# Proposal

## Why

The repository already exposes a Linux package (`packages.<system>.write-linux`),
but it is not deploy-ready. `nix build .#write-linux` currently fails during
evaluation: the pinned MuPDF `thirdparty-brotli` submodule is fetched with Nix's
default `exportIgnore = true`, and that repository's `.gitattributes`
(`**/** export-ignore`) turns the checkout into a fetch error. The package also
lacks `apps`/`meta.mainProgram` for `nix run`, installs no `.desktop` entry or
icon, has no wrapper guaranteeing bundled fonts/resources resolve, and acquires
its submodules with impure `builtins.fetchGit` calls rather than locked inputs.
The owner wants to publish this build and consume it from their own Nix
configuration as a remote flake input used inside a module.

## What Changes

- Repair flake source acquisition so `nix build .#write-linux` and
  `nix flake check` evaluate and build reliably, without changing application
  behavior.
- Make the Linux package deploy-ready: a stable install layout, an installed
  `.desktop` entry and icon under `share/`, a wrapper that resolves the bundled
  fonts/resources next to the executable, `meta.mainProgram`, and an `apps`
  output so `nix run` works.
- Expose a consumable flake interface — `packages` including `default`, an
  overlay providing `pkgs.write`, and module-friendly outputs — so a remote flake
  input can be included from a NixOS/home-manager module.
- Replace impure evaluation-time submodule fetching with locked, reproducible
  inputs so the flake builds from an unchanged revision and works offline once
  cached.
- Add a build/consume procedure document under `docs/`, covering `nix build`,
  `nix run`, installation, the overlay/module usage, and the flake-input workflow.

**BREAKING**: none. This change does not publish, push, or cache anything, and
does not change application source behavior. Signing, binary caches, and CI
publishing are out of scope.

## Capabilities

### New Capabilities

- `build/linux-package`: deploy-ready Linux packaging (install layout, desktop
  integration, wrapper, runnable app), a consumable flake/overlay interface,
  reproducible locked source acquisition, and the documented build/consume
  procedure.

### Modified Capabilities

None.

## Impact

Affected areas: `flake.nix` (package/overlay/apps outputs and source fetching),
`flake.lock` if submodule acquisition moves to locked inputs, a new `docs/`
build procedure, and possibly a module file. The pinned upstream revisions
themselves are not changed; only how they are acquired. No application C++, SVG
serialization, renderer/input path, save/recovery behavior, golden output, or
existing check definition is intended to change.

Flake, lock, and dependency-acquisition edits require explicit owner review
under this repository's safeguards. Publishing the fork and pushing are operator
actions performed outside this change.
