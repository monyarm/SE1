# assimp for the editors' 3D model import and export: only the formats they read and
# write (LightWave, 3D Studio, Wavefront OBJ), with the libraries assimp bundles, so
# one small build works on every target (nixpkgs' package unbundles them and lists
# only Linux and darwin).
{
  lib,
  assimp,
  zlib,
}:

assimp.overrideAttrs (old: {
  patches = [ ];
  postPatch = "";
  buildInputs = [ zlib ];
  doCheck = false;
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
  ]) [ "OBJ" "3DS" ]
  ++ [ (lib.cmakeBool "ASSIMP_BUILD_LWO_IMPORTER" true) ];
  meta = old.meta // {
    platforms = lib.platforms.unix ++ lib.platforms.windows;
  };
})
