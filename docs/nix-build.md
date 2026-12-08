# Building Write for Linux with Nix

This repository exposes Write's Linux build as a Nix flake with locked source
inputs. The same flake can be built locally, run without installing, or consumed
as a remote flake input from a NixOS or home-manager configuration.

Supported systems: `x86_64-linux` and `aarch64-linux`.

## Build

```sh
nix build .#write-linux
```

The result is linked at `./result`:

- `result/bin/write` — launcher on `PATH`
- `result/lib/write/` — the executable and its runtime resources (fonts,
  `Intro.svg`) kept together so the app finds them at startup
- `result/share/applications/write.desktop` — desktop entry
- `result/share/icons/hicolor/144x144/apps/write.png` — icon

Inspect the runtime library path (this includes SDL3, which `sdl2-compat`
loads dynamically):

```sh
readelf -d result/lib/write/Write | grep -i 'runpath\|rpath'
```

## Run without installing

```sh
nix run .#write-linux
```

The flake's `apps.default` launches `result/bin/write`.

## Install into a profile

```sh
nix profile install .#write-linux
```

Or point directly at the built result: `./result/bin/write`.

## Consume as a remote flake input

Add this repository as a flake input. Replace `halbachj/Write` with the owner
and repository you publish from:

```nix
{
  inputs.write.url = "github:halbachj/Write";
}
```

Because the flake pins its submodules as inputs, publishing the repository also
publishes the exact dependency revisions. The first evaluation needs network
access to fetch them; later evaluations resolve from `flake.lock` and the local
store.

### Complete example (NixOS)

A self-contained `flake.nix` for a NixOS configuration that installs Write via
the module:

```nix
{
  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    write.url = "github:halbachj/Write";
  };

  outputs =
    { self, nixpkgs, write, ... }:
    {
      nixosConfigurations.myhost = nixpkgs.lib.nixosSystem {
        modules = [
          { nixpkgs.hostPlatform = "x86_64-linux"; }
          write.nixosModules.default
          {
            programs.write.enable = true;
            # Optional: pin the package explicitly instead of the module default.
            # programs.write.package = write.packages.x86_64-linux.write-linux;
          }
        ];
      };
    };
}
```

Prefer the overlay or `packages` output instead? The equivalent host
configuration fragments are:

```nix
# Overlay route: exposes `pkgs.write`.
{ pkgs, inputs, ... }:
{
  nixpkgs.overlays = [ inputs.write.overlays.default ];
  environment.systemPackages = [ pkgs.write ];
}
```

```nix
# No module or overlay: reference the package directly.
{ pkgs, inputs, ... }:
{
  environment.systemPackages = [
    inputs.write.packages.${pkgs.stdenv.hostPlatform.system}.write-linux
  ];
}
```

### As a NixOS module

```nix
{
  imports = [ inputs.write.nixosModules.default ];

  programs.write.enable = true;
}
```

The module installs the package into `environment.systemPackages`. Override the
package if needed:

```nix
programs.write.package = inputs.write.packages.${pkgs.stdenv.hostPlatform.system}.write-linux;
```

### As a home-manager module

```nix
{
  imports = [ inputs.write.homeManagerModules.default ];

  programs.write.enable = true;
}
```

This adds the package to `home.packages`. Use either the NixOS module or the
home-manager module for a given machine, not both, to avoid installing the
package twice.

### Via the overlay

The overlay exposes the package as `pkgs.write`:

```nix
{
  nixpkgs.overlays = [ inputs.write.overlays.default ];

  environment.systemPackages = [ pkgs.write ];
}
```

### Directly from `packages`

If you prefer no module and no overlay:

```nix
{
  environment.systemPackages = [
    inputs.write.packages.${pkgs.stdenv.hostPlatform.system}.write-linux
  ];
}
```

### Pinning and updates

`flake.lock` records the application source and every pinned submodule. To move
to newer upstream revisions, update the inputs deliberately and review the
result; do not update pins as part of an unrelated change:

```sh
nix flake update
nix flake check --no-update-lock-file
```

`flake.lock` is part of the repository, so a consumer's lock file pins the exact
revision it first resolved.

## Development

The Linux development shell provides the compiler, SDL, and quick-check tooling:

```sh
nix develop .#linux
```

Inside it, a manual build uses the same flags as `nix build`:

```sh
make -C syncscribble DEBUG=0 USE_SYSTEM_SDL=1 real_tgz
```

## Limitations

- This flake does not publish, push, or host a binary cache. Consumers either
  build locally or use their own cache; no Cachix cache is configured.
- The package is not signed and makes no claim about update compatibility with
  an existing installation.
- `nix build`/`nix run` verify the package builds and launches the executable; no
  pen, save/reload, or on-device behavior is covered by these commands.
- Pre-existing Linux smoke-test results (including the recorded LeakSanitizer
  findings) are unaffected by packaging and are not suppressed here.
