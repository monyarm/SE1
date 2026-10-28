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
      buildId = "${self.lastModifiedDate or "0"}-${self.shortRev or self.dirtyShortRev or "dirty"}";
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
