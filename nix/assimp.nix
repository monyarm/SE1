# assimp for the editors' 3D model import and export: only the formats they read and
# write through it (3D Studio, Wavefront OBJ; LightWave has its own reader in
# EditorKit), with the libraries assimp bundles, so
# one small build works on every target (nixpkgs' package unbundles them and lists
# only Linux and darwin).
{
  lib,
  stdenv,
  assimp,
  zlib,
}:

assimp.overrideAttrs (old: {
  patches = [ ];
  postPatch = "";
  buildInputs = [ zlib ];
  doCheck = false;
  # a Windows build installs everything under out (DLL in bin, import library in
  # lib), and splitting it would leave the CMake config without its import library
  outputs = if stdenv.hostPlatform.isWindows then [ "out" ] else old.outputs;
  cmakeFlags = [
    (lib.cmakeBool "ASSIMP_BUILD_ASSIMP_TOOLS" false)
    (lib.cmakeBool "ASSIMP_BUILD_TESTS" false)
    (lib.cmakeBool "ASSIMP_WARNINGS_AS_ERRORS" false)
    (lib.cmakeBool "ASSIMP_INSTALL_PDB" false)
    (lib.cmakeBool "ASSIMP_BUILD_ZLIB" false)
    (lib.cmakeBool "ASSIMP_BUILD_ALL_IMPORTERS_BY_DEFAULT" false)
    (lib.cmakeBool "ASSIMP_BUILD_ALL_EXPORTERS_BY_DEFAULT" false)
  ]
  ++ lib.concatMap (f: [
    (lib.cmakeBool "ASSIMP_BUILD_${f}_IMPORTER" true)
    (lib.cmakeBool "ASSIMP_BUILD_${f}_EXPORTER" true)
  ]) [ "OBJ" "3DS" ];
  meta = old.meta // {
    platforms = lib.platforms.unix ++ lib.platforms.windows;
  };
})
