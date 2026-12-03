# The engine, built as separate derivations so a change rebuilds only what depends
# on it: each part's source is a fileset of the files it compiles plus the headers
# it includes, and the parts it links come in prebuilt (CMake: SE1_PARTS and
# SE1_PREBUILT). games/ is data, a derivation of its own that no C++ part sees.
{
  lib,
  stdenv,
  buildPackages,
  cmake,
  ninja,
  bison,
  flex,
  pkg-config,
  makeWrapper,
  symlinkJoin,
  SDL2,
  zlib,
  libvorbis,
  libogg,
  mpg123,
  luajit,
  wxwidgets_3_3,
  assimp,
  libGL,
  windows,
  sdl3,
  callPackage,
  buildId ? "unknown",
  # the wxWidgets editors in the package (the flake turns them off where wx isn't
  # practical to cross-build: the BSDs and the exotic Linux CPUs)
  withEditors ? true,
}:

let
  fs = lib.fileset;
  # LuaJIT where it runs, else the vendored PUC Lua 5.1 (loongarch64, ppc64le, ...)
  # (nixpkgs' MinGW LuaJIT builds no library)
  withLuajit = lib.meta.availableOn stdenv.hostPlatform luajit && !stdenv.hostPlatform.isWindows;
  # the editors' toolkit: nixpkgs' wxGTK (Linux) or wxOSX (darwin), and on Windows
  # wxMSW built from the same recipe
  wx = if stdenv.hostPlatform.isWindows then callPackage ./wxmsw.nix { } else wxwidgets_3_3;
  assimp' = callPackage ./assimp.nix { };
  root = ../.;
  src = fileset: fs.toSource { inherit root fileset; };

  hasExt = exts: file: lib.any (e: file.hasExt e) exts;

  # what every CMake configure reads
  cmakeFiles = fs.unions [
    ../CMakeLists.txt
    ../Sources/CMakeLists.txt
    ../Sources/cmake
  ];
  # the engine as other parts see it: headers, the template sources they include,
  # and the engine entity classes ECC turns into headers
  engineHeaders = fs.unions [
    (fs.fileFilter (hasExt [ "h" "hpp" "inl" "es" ]) ../Sources/Engine)
    (fs.fileFilter (hasExt [ "cpp" ]) ../Sources/Engine/Templates)
  ];
  external = ../Sources/External;
  entitiesHeaders = fs.unions [
    (fs.fileFilter (hasExt [ "h" "es" ]) ../Sources/Entities)
  ];
  gameHeaders = fs.fileFilter (hasExt [ "h" ]) ../Sources/Game;

  # ECC turns .es entity sources into C++ during the build, so it is built for the
  # build machine (when cross-compiling too); without CMake, it needs nothing else
  ecc = buildPackages.stdenv.mkDerivation {
    pname = "se1-ecc";
    version = "0";
    src = src ../Sources/Tools/Ecc;
    nativeBuildInputs = [
      buildPackages.bison
      buildPackages.flex
    ];
    buildPhase = ''
      cd Sources/Tools/Ecc
      bison -o Parser.cpp -d Parser.y
      cp Parser.hpp Parser.h
      flex -oScanner.cpp Scanner.l
      $CXX -O2 -DPLATFORM_UNIX=1 -I../.. Main.cpp Parser.cpp Scanner.cpp -o ecc
    '';
    installPhase = "install -Dm755 ecc $out/bin/ecc";
  };

  # one CMake configure of the tree, building `parts`
  part =
    {
      name,
      parts,
      fileset,
      prebuilt ? null,
      extraInputs ? [ ],
      extraFlags ? [ ],
      extraAttrs ? { },
    }:
    stdenv.mkDerivation (extraAttrs // {
      pname = "se1-${name}";
      version = "0";
      src = src (fs.unions [
        cmakeFiles
        fileset
      ]);
      nativeBuildInputs = [
        cmake
        ninja
        bison
        flex
        pkg-config
      ];
      buildInputs = [
        SDL2
        zlib
        libvorbis
        libogg
        mpg123
      ]
      ++ lib.optional withLuajit luajit
      # the engine's threads are POSIX threads, on Windows too (MinGW's winpthreads)
      ++ lib.optional stdenv.hostPlatform.isWindows windows.pthreads
      ++ extraInputs;
      cmakeFlags = [
        "-DCMAKE_BUILD_TYPE=Release"
        "-DLOCAL_INSTALL=ON"
        "-DSE1_PARTS=${lib.concatStringsSep ";" parts}"
        "-DECC=${ecc}/bin/ecc"
        "-DSE1_LUA=${if withLuajit then "luajit" else "lua51"}"
        "-DSDL2_INCLUDE_DIR=${lib.getDev SDL2}/include/SDL2"
        # (on Windows, the DLL's import library)
        "-DSDL2_LIBRARY=${lib.getLib SDL2}/lib/libSDL2${if stdenv.hostPlatform.isWindows then ".dll.a" else stdenv.hostPlatform.extensions.sharedLibrary}"
      ]
      ++ lib.optional (prebuilt != null) "-DSE1_PREBUILT=${prebuilt}"
      ++ extraFlags;
    });

  # The unit tests (Sources/Tests, CTest label `unit`) run for the target: natively, or
  # under qemu-user when only the CPU differs from the build machine's. Another OS
  # (Windows, whose emulator would be Wine, and the BSDs) runs them elsewhere (CI).
  # (nixpkgs skips checkPhase whenever it cross-compiles, so they run after the build.)
  sameOs = stdenv.hostPlatform.parsed.kernel.name == stdenv.buildPlatform.parsed.kernel.name;
  runTests = sameOs && stdenv.hostPlatform.emulatorAvailable buildPackages;

  engine = part {
    name = "engine";
    parts = [
      "engine"
      "tests"
    ];
    fileset = fs.unions [
      ../Sources/Engine
      ../Sources/Shaders
      ../Sources/Tests
      external
    ];
    extraFlags = lib.optional (
      runTests && !(stdenv.buildPlatform.canExecute stdenv.hostPlatform)
    ) "-DCMAKE_CROSSCOMPILING_EMULATOR=${stdenv.hostPlatform.emulator buildPackages}";
    extraAttrs.postBuild = lib.optionalString runTests ''
      ctest -L unit --output-on-failure
    '';
  };

  game = part {
    name = "game";
    parts = [ "game" ];
    # a DLL resolves the engine's symbols when it is linked; a Linux module at load time
    prebuilt = if stdenv.hostPlatform.isWindows then engine else null;
    fileset = fs.unions [
      engineHeaders
      external
      ../Sources/Entities
      ../Sources/Game
    ];
  };

  exe = part {
    name = "exe";
    parts = [ "exe" ];
    prebuilt = engine;
    fileset = fs.unions [
      engineHeaders
      external
      entitiesHeaders
      gameHeaders
      ../Sources/SeriousSam
    ];
  };

  tools = part {
    name = "tools";
    parts = [ "tools" ];
    prebuilt = engine;
    fileset = fs.unions [
      engineHeaders
      external
      ../Sources/Tools/MakeFONT
      ../Sources/Tools/TEXConv
      ../Sources/Tools/Depend
    ];
  };

  # the wxWidgets editors (Sources/Tools/EditorKit and the apps on it)
  editors = part {
    name = "editors";
    parts = [ "editors" ];
    prebuilt = engine;
    extraInputs = [
      wx
      assimp'
    ]
    ++ lib.optional (!stdenv.hostPlatform.isWindows && !stdenv.hostPlatform.isDarwin) libGL;
    extraFlags = [
      "-DSE1_EDITORS_REQUIRED=ON"
      "-DwxWidgets_CONFIG_EXECUTABLE=${lib.getDev wx}/bin/wx-config"
    ];
    fileset = fs.unions [
      engineHeaders
      external
      entitiesHeaders
      gameHeaders
      (fs.maybeMissing ../Sources/Tools/EditorKit)
      (fs.maybeMissing ../Sources/Tools/RCon)
      (fs.maybeMissing ../Sources/Tools/Modeler)
      (fs.maybeMissing ../Sources/Tools/SeriousSkaStudio)
      (fs.maybeMissing ../Sources/Tools/WorldEditor)
      (fs.maybeMissing ../Sources/Tools/GameGUIMP)
    ];
  };

  # the shipped game profiles, scripts and UI presets
  games = stdenv.mkDerivation {
    pname = "se1-games";
    version = "0";
    src = src ../games;
    dontBuild = true;
    installPhase = "mkdir -p $out/share/se1 && cp -r games $out/share/se1/games";
  };

  meta = {
    description = "Serious Engine 1, unified: one binary for every SE1-family game";
    license = lib.licenses.gpl2Only;
    mainProgram = "SE1";
    platforms = lib.platforms.unix ++ lib.platforms.windows;
  };

  # SE1 runs from <prefix>/Bin with its modules beside it
  se1 =
    if stdenv.hostPlatform.isWindows then
      # a folder to zip up: Bin/ with every DLL it needs, and games/ beside it, which
      # SE1 finds by walking up from its own directory
      stdenv.mkDerivation {
        pname = "se1";
        version = buildId;
        dontUnpack = true;
        installPhase = ''
          mkdir -p $out/Bin
          for p in ${engine} ${game} ${exe}; do cp -L $p/Bin/* $out/Bin/; done
        ''
        + lib.optionalString withEditors ''
          cp -L ${editors}/Bin/* $out/Bin/
        ''
        + ''
          # every DLL the executables and modules import, from where the inputs keep
          # them (a library's DLL may be in its bin, its dev output's bin or its lib),
          # until nothing is missing; a name only Windows itself has is left alone
          dirs="${lib.concatMapStringsSep " " (d: "${d}/bin ${d}/lib")
            (lib.concatMap (p: [ (lib.getBin p) (lib.getDev p) (lib.getLib p) ]) (
              [ SDL2 sdl3 zlib libvorbis libogg mpg123 windows.pthreads windows.mcfgthreads ]
              ++ lib.optional withLuajit luajit
              ++ lib.optionals withEditors [ wx assimp' ]
            ))} ${stdenv.cc.cc.lib}/${stdenv.hostPlatform.config}/lib"
          objdump=${stdenv.cc.bintools.bintools}/bin/${stdenv.cc.targetPrefix}objdump
          # loaded at runtime, not imported: vorbisfile by the engine, SDL3 by sdl2-compat
          for dll in libvorbisfile-3.dll SDL3.dll; do
            for d in $dirs; do
              if [ -e "$d/$dll" ]; then cp -L "$d/$dll" $out/Bin/; break; fi
            done
            if [ ! -e "$out/Bin/$dll" ]; then echo "$dll not found"; exit 1; fi
          done
          for pass in 1 2 3 4 5 6; do
            added=0
            for f in $out/Bin/*.dll $out/Bin/*.exe; do
              for dll in $($objdump -p "$f" | sed -n 's/.*DLL Name: //p'); do
                if [ -e "$out/Bin/$dll" ]; then continue; fi
                for d in $dirs; do
                  if [ -e "$d/$dll" ]; then cp -L "$d/$dll" $out/Bin/; added=1; break; fi
                  # (nixpkgs' MinGW libogg is libogg.dll, which libvorbis imports as ogg.dll)
                  if [ "$dll" = ogg.dll ] && [ -e "$d/libogg.dll" ]; then cp -L "$d/libogg.dll" $out/Bin/ogg.dll; added=1; break; fi
                done
              done
            done
            if [ $added = 0 ]; then break; fi
          done
          cp -r ${games}/share/se1/games $out/games
        '';
        inherit meta;
      }
    else
      symlinkJoin {
        name = "se1";
        # games/ is not joined: the config scan skips symlinks, so SE1 reads it in place
        paths = [
          engine
          game
          exe
        ]
        ++ lib.optional withEditors editors;
        nativeBuildInputs = [ makeWrapper ];
        postBuild = ''
          # the engine loads libvorbisfile at runtime
          makeWrapper $out/Bin/SE1 $out/bin/SE1 \
            --set-default SE1_GAMES_DIR ${games}/share/se1/games \
            --set-default SE1_BUILD_ID ${buildId} \
            --prefix ${
              if stdenv.hostPlatform.isDarwin then "DYLD_LIBRARY_PATH" else "LD_LIBRARY_PATH"
            } : ${lib.makeLibraryPath [ libvorbis ]}
        ''
        + lib.optionalString withEditors ''
          for e in $out/Bin/*; do
            n=$(basename $e)
            case $n in SE1|lib*|*.so*|*.dylib) continue ;; esac
            [ -x $e ] && makeWrapper $e $out/bin/$n --set-default SE1_GAMES_DIR ${games}/share/se1/games \
              --set-default SE1_BUILD_ID ${buildId}
          done
        '';
        inherit meta;
      };
in
{
  inherit
    ecc
    engine
    game
    exe
    tools
    editors
    wx
    games
    se1
    ;
}
