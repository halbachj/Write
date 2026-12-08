# Spec Delta

## Purpose

Define what a deploy-ready Linux build of Write means when it is produced and
consumed through the repository's Nix flake: an installable, desktop-integrated,
runnable package whose sources are acquired reproducibly and whose usage is
documented for an operator integrating it into their own Nix configuration.

## ADDED Requirements

### Requirement: Evaluatable and buildable flake

`nix build .#write-linux` and `nix flake check --no-update-lock-file` SHALL
evaluate and build successfully from the repository's locked inputs, without
impure evaluation-time fetches and without changing application behavior.

#### Scenario: Building the Linux package

- **WHEN** an operator runs `nix build .#write-linux` on a supported system
- **THEN** evaluation completes and a Linux package is produced at `./result`
- **AND** no submodule fetch fails or changes the pinned upstream revision

#### Scenario: Source is acquired reproducibly

- **WHEN** the flake is evaluated on a second machine or from cache
- **THEN** every source tree is resolved from locked inputs rather than an
  impure branch or default ref
- **AND** the resolved revisions match those recorded in the lock

### Requirement: Deployable install layout

The Linux package SHALL install a runnable executable on `PATH` and place the
runtime resources the application needs (fonts, intro document, desktop file)
at a stable location that the executable resolves at runtime.

#### Scenario: Installed package runs

- **WHEN** the package is installed into a profile or merged into a system
- **THEN** a `write` executable is available on `PATH`
- **AND** the application starts and loads its bundled fonts and resources
  without relying on files in the build directory

### Requirement: Desktop integration

The package SHALL install a freedesktop `.desktop` entry and an application icon
into the standard `share/` locations, and the entry SHALL reference the installed
executable.

#### Scenario: Application appears in a launcher

- **WHEN** the package is installed on a desktop with a freedesktop-compliant
  environment
- **THEN** the application is discoverable by name with its icon
- **AND** activating the entry launches the installed executable

#### Scenario: Desktop entry validates

- **WHEN** the installed `.desktop` file is checked with a desktop-entry
  validator
- **THEN** it reports no errors
- **AND** its `Exec` resolves to the executable installed by the package

### Requirement: Runnable via `nix run`

The flake SHALL declare an application/default package such that `nix run` starts
Write without manual environment setup.

#### Scenario: Running from the flake

- **WHEN** an operator runs `nix run` against the flake output
- **THEN** Write launches using the package's declared main program
- **AND** no additional arguments or environment variables are required

### Requirement: Consumable flake and overlay interface

The flake SHALL expose the Linux package through `packages` (including a
`default`), provide an overlay that adds the package as `pkgs.write`, and expose
outputs that can be imported from a NixOS/home-manager module, so a remote flake
input can be integrated declaratively.

#### Scenario: Consuming through an overlay

- **WHEN** a configuration applies the flake's overlay
- **THEN** `pkgs.write` resolves to the Linux package
- **AND** the package can be referenced like any other nixpkgs package

#### Scenario: Consuming as a remote flake input

- **WHEN** a configuration adds the repository as a flake input and references
  its package output for the current system
- **THEN** the package builds or substitutes from that input
- **AND** no local checkout or manual build step is required

### Requirement: Documented build and consume procedure

A document under `docs/` SHALL describe how to build, run, and install the Linux
package with Nix and how to consume the flake and overlay, including the
flake-input workflow and any operator prerequisites.

#### Scenario: Following the procedure

- **WHEN** an operator follows the documented steps on a supported system
- **THEN** they can build, run, and install the package using only the
  documented commands
- **AND** every command in the document matches the implemented flake outputs

#### Scenario: Documented limitations are current

- **WHEN** the package or flake outputs change
- **THEN** the document is updated to match
- **AND** it does not claim publishing, signing, or binary-cache behavior that
  the repository does not provide
