# SDL2 itself, for the Windows XP target: nixpkgs' SDL2 is sdl2-compat, which runs on
# SDL3, and SDL3 needs Windows 7. SDL 2.32 still runs on XP.
{
  lib,
  stdenv,
  fetchurl,
  cmake,
}:

stdenv.mkDerivation (finalAttrs: {
  pname = "SDL2";
  version = "2.32.10";
  src = fetchurl {
    url = "https://github.com/libsdl-org/SDL/releases/download/release-${finalAttrs.version}/SDL2-${finalAttrs.version}.tar.gz";
    sha256 = "0rairall0w18hffphpg2ndli2i5d4sdrx1x6cmf5717h632r6naz";
  };
  nativeBuildInputs = [ cmake ];
  cmakeFlags = [
    "-DSDL_SHARED=ON"
    "-DSDL_STATIC=OFF"
    "-DSDL_TEST=OFF"
    # relative, as sdl2.pc joins them onto its prefix (nixpkgs passes absolute ones)
    "-DCMAKE_INSTALL_LIBDIR=lib"
    "-DCMAKE_INSTALL_INCLUDEDIR=include"
    "-DCMAKE_INSTALL_BINDIR=bin"
  ];
  meta = {
    description = "Simple DirectMedia Layer 2 (the original, not sdl2-compat)";
    homepage = "https://libsdl.org";
    license = lib.licenses.zlib;
    platforms = lib.platforms.windows;
  };
})
