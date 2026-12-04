# SDL2 itself, where nixpkgs' SDL2 (sdl2-compat, which runs on SDL3) can't be used:
# Windows XP (SDL3 needs Windows 7; SDL 2.32 still runs on XP) and the BSDs (nixpkgs'
# SDL3 doesn't build for them). On Unix it has its X11 video (SDL loads X11 and GL at
# runtime; it needs their headers to build the backend) and OSS audio.
{
  lib,
  stdenv,
  fetchurl,
  cmake,
  xorg,
}:

stdenv.mkDerivation (finalAttrs: {
  pname = "SDL2";
  version = "2.32.10";
  src = fetchurl {
    url = "https://github.com/libsdl-org/SDL/releases/download/release-${finalAttrs.version}/SDL2-${finalAttrs.version}.tar.gz";
    sha256 = "0rairall0w18hffphpg2ndli2i5d4sdrx1x6cmf5717h632r6naz";
  };
  nativeBuildInputs = [ cmake ];
  buildInputs = lib.optionals (!stdenv.hostPlatform.isWindows) (
    with xorg;
    [
      libX11
      libXext
      libXcursor
      libXi
      libXrandr
      libXfixes
      libXScrnSaver
    ]
  );
  cmakeFlags = [
    "-DSDL_SHARED=ON"
    "-DSDL_STATIC=OFF"
    "-DSDL_TEST=OFF"
    # relative, as sdl2.pc joins them onto its prefix (nixpkgs passes absolute ones)
    "-DCMAKE_INSTALL_LIBDIR=lib"
    "-DCMAKE_INSTALL_INCLUDEDIR=include"
    "-DCMAKE_INSTALL_BINDIR=bin"
  ]
  # (NetBSD's OSS needs libossaudio, which nixpkgs' NetBSD lacks; its own audio is used)
  ++ lib.optional stdenv.hostPlatform.isNetBSD "-DSDL_OSS=OFF";
  meta = {
    description = "Simple DirectMedia Layer 2 (the original, not sdl2-compat)";
    homepage = "https://libsdl.org";
    license = lib.licenses.zlib;
    platforms = lib.platforms.windows ++ lib.platforms.unix;
  };
})
