{
  description = "Oryn Flake";

  inputs = {
    nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";
    flake-utils.url = "github:numtide/flake-utils";
  };

  outputs = { self, nixpkgs, flake-utils, ... }:
    flake-utils.lib.eachDefaultSystem (system: let
      pkgs = nixpkgs.legacyPackages.${system};
      oryn = pkgs.callPackage ./default.nix {};
    in {
      packages.oryn = oryn;
      packages.default = oryn;
      apps.oryn = {
        type = "app";
        program = "${oryn}/bin/oryn";
        meta = {
          description = " A music control bar for hyprland.";
          mainProgram = "oryn";
        };
      };
      apps.default = {
        type = "app";
        program = "${oryn}/bin/oryn";
      };
    });
}
