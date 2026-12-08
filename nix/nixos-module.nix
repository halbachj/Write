{
  self,
}:
{
  config,
  lib,
  pkgs,
  ...
}:
let
  cfg = config.programs.write;
  system = pkgs.stdenv.hostPlatform.system;

  # Resolve the flake's package for the host system lazily, so the module can be
  # imported on an unsupported system without failing unless it is enabled.
  defaultPackage =
    if self.packages ? ${system} then
      self.packages.${system}.write-linux
    else
      throw "Write is only packaged for x86_64-linux and aarch64-linux (got ${system})";
in
{
  options.programs.write = {
    enable = lib.mkEnableOption "the Write handwritten notes application";

    package = lib.mkOption {
      type = lib.types.package;
      default = defaultPackage;
      description = "The Write package to install.";
    };
  };

  config = lib.mkIf cfg.enable {
    environment.systemPackages = [ cfg.package ];
  };
}
