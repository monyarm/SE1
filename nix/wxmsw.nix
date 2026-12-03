# wxWidgets 3.2 for Windows (wxMSW), cross-built with mingw: nixpkgs' wxwidgets_3_2
# targets Unix only. Same source and autotools build, with the MSW toolkit, what
# Windows itself provides (WinHTTP, opengl32) and wx's own copy of libtiff. Runs on
# Windows 7 and newer, so the editors ship for the ucrt64 and i686 targets but not
# on XP.
{
  lib,
  wxwidgets_3_2,
  libpng,
  libjpeg_turbo,
  zlib,
  pcre2,
  expat,
}:

(wxwidgets_3_2.override {
  withMesa = false;
  withWebKit = false;
}).overrideAttrs
  (old: {
    pname = "wxmsw";
    buildInputs = [
      libpng
      libjpeg_turbo
      zlib
      pcre2
      expat
    ];
    configureFlags =
      lib.filter (
        f:
        !lib.elem f [
          "--enable-mediactrl"
          "--with-libcurl"
        ]
      ) old.configureFlags
      ++ [
        "--with-msw"
        # no TIFF: the editors read no TIFF files, nixpkgs' libtiff pulls in libwebp
        # and giflib, which don't cross-build, and 3.2's source lacks the bundled copy
        "--without-libtiff"
        "--with-opengl"
        "--disable-mediactrl"
        "--disable-webview"
      ];
    env = { };
    # the DLLs go to lib/ with the import libraries; Windows finds them beside the exe
    postInstall = (old.postInstall or "") + ''
      mkdir -p $out/bin
      mv $out/lib/*.dll $out/bin/ 2>/dev/null || true
    '';
    meta = old.meta // {
      platforms = lib.platforms.windows;
    };
  })
