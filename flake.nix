{
  description = "Serious Engine 1, unified: one SE1 binary for every SE1-family game";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  outputs =
    { self, nixpkgs }:
    let
      lib = nixpkgs.lib;
      systems = [
        "x86_64-linux"
        "aarch64-linux"
        "x86_64-darwin"
        "aarch64-darwin"
      ];
      forSystems = f: lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
      # "<commit-date>-<short-hash>", as a git checkout's build shows it
      date = self.lastModifiedDate or "00000000";
      buildId = "${builtins.substring 0 4 date}.${builtins.substring 4 2 date}.${builtins.substring 6 2 date}-${
        self.shortRev or self.dirtyShortRev or "dirty"
      }";
      parts = pkgs: pkgs.callPackage ./nix/parts.nix { inherit buildId; };
    in
    {
      packages = forSystems (
        pkgs:
        let
          p = parts pkgs;
        in
        {
          inherit (p)
            ecc
            engine
            game
            exe
            tools
            games
            se1
            ;
          default = p.se1;
        }
      );
    };
}
