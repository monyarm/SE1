# The engine, built as separate derivations so a change rebuilds only what depends
# on it: each part's source is a fileset of the files it compiles plus the headers
# it includes, and the parts it links come in prebuilt (CMake: SE1_PARTS and
# SE1_PREBUILT). games/ is data, its source as it is, which no C++ part sees.
{
  lib,
  stdenv,
  buildPackages,
  cmake,
  ninja,
  bison,
  flex,
  pkg-config,
  makeBinaryWrapper,
  symlinkJoin,
  SDL2,
  zlib,
  libvorbis,
  libogg,
  # the library alone: the full package wraps its player in a bash script, which
  # needs the target's bash
  libmpg123,
  luajit,
  wxwidgets_3_2,
  assimp,
  libGL,
  windows,
  sdl3,
  callPackage,
  writeTextDir,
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
  # On i686, without its web view (WebKit), password store (libsecret) and spell
  # checker (gspell): the editors use none of them, nixpkgs' cache has no i686 wx, and
  # building them fails (libsecret's tests) or takes hours (gspell's enchant needs
  # pandoc, so GHC). Elsewhere nixpkgs' own, which the cache has.
  wx =
    if stdenv.hostPlatform.isWindows then
      callPackage ./wxmsw.nix { }
    else if !stdenv.hostPlatform.isi686 then
      wxwidgets_3_2
    else
      (wxwidgets_3_2.override { withWebKit = false; }).overrideAttrs (old: {
        buildInputs = lib.filter (
          p:
          !lib.elem (p.pname or "") [
            "libsecret"
            "gspell"
          ]
        ) old.buildInputs;
        configureFlags = old.configureFlags ++ [
          "--disable-secretstore"
          "--disable-spellcheck"
        ];
      });
  assimp' = callPackage ./assimp.nix { };
  root = ../.;
  src = fileset: fs.toSource { inherit root fileset; };

  hasExt = exts: file: lib.any (e: file.hasExt e) exts;

  # what every CMake configure reads (VERSION: the compiled-in build id's default)
  cmakeFiles = fs.unions [
    ../VERSION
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
        libmpg123
      ]
      ++ lib.optional withLuajit luajit
      # the engine's threads are POSIX threads, on Windows too (MinGW's winpthreads)
      ++ lib.optional stdenv.hostPlatform.isWindows windows.pthreads
      ++ extraInputs;
      cmakeFlags = [
        "-DCMAKE_BUILD_TYPE=Release"
        "-DLOCAL_INSTALL=ON"
        # the builder's CPU is not the user's
        "-DSE1_NATIVE_CPU=OFF"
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
    extraAttrs = {
      # the test programs go to their own output: no package ships them
      outputs = [
        "out"
        "tests"
      ];
      postBuild = lib.optionalString runTests ''
        ctest -L unit --output-on-failure
      '';
      postInstall = ''
        moveToOutput tests "$tests"
      '';
    };
  };

  # The unit tests packed for the CI runner of a target Nix can't run them for:
  # Windows gets the test program with every DLL it needs; a BSD gets a tarball of
  # the program's runtime closure, unpacked at the same /nix/store paths in its VM.
  # null elsewhere (those run in the engine's own build).
  testBundle =
    if stdenv.hostPlatform.isWindows then
      stdenv.mkDerivation {
        pname = "se1-test-bundle";
        version = buildId;
        dontUnpack = true;
        installPhase = ''
          mkdir -p $out
          cp -L ${engine.tests}/tests/* ${engine}/Bin/*.dll $out/
        ''
        + collectDlls "$out" false;
      }
    else if stdenv.hostPlatform.isBSD then
      buildPackages.runCommand "se1-test-bundle" { } ''
        mkdir -p $out
        tar -cf - $(cat ${buildPackages.closureInfo { rootPaths = [ engine.tests ]; }}/store-paths) \
          | ${buildPackages.gzip}/bin/gzip -9 > $out/closure.tar.gz
        echo ${engine.tests}/tests/se1-tests > $out/test-program
      ''
    else
      null;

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
      (fs.maybeMissing ../Sources/Tools/EditorPicker)
      (fs.maybeMissing ../Sources/Tools/Modeler)
      (fs.maybeMissing ../Sources/Tools/SeriousSkaStudio)
      (fs.maybeMissing ../Sources/Tools/WorldEditor)
      (fs.maybeMissing ../Sources/Tools/GameGUIMP)
    ];
  };

  # the shipped game profiles, scripts and UI presets
  # games/: data, the same for every target. The source itself, not a derivation: one
  # store path for all of them, and a change to it rebuilds no part (se1-bin)
  games = src ../games;
  gamesDir = "${games}/games";

  meta = {
    description = "Serious Engine 1, unified: one binary for every SE1-family game";
    license = lib.licenses.gpl2Only;
    mainProgram = "SE1";
    platforms = lib.platforms.unix ++ lib.platforms.windows;
  };

  # Windows: copy into `dir` every DLL its executables and DLLs import, from where the
  # inputs keep them (a library's DLL may be in its bin, its dev output's bin or its
  # lib), until nothing is missing; a name only Windows itself has is left alone
  collectDlls =
    dir: withEditorLibs:
    let
      # sdl2-compat runs on SDL3 (XP has the original SDL2, which doesn't)
      sdlCompat = (SDL2.pname or "") == "sdl2-compat";
    in
    ''
    dirs="${lib.concatMapStringsSep " " (d: "${d}/bin ${d}/lib")
      (lib.concatMap (p: [ (lib.getBin p) (lib.getDev p) (lib.getLib p) ]) (
        [ SDL2 zlib libvorbis libogg libmpg123 windows.pthreads windows.mcfgthreads ]
        ++ lib.optional sdlCompat sdl3
        ++ lib.optional withLuajit luajit
        ++ lib.optionals withEditorLibs [ wx assimp' ]
      ))} ${stdenv.cc.cc.lib}/${stdenv.hostPlatform.config}/lib"
    objdump=${stdenv.cc.bintools.bintools}/bin/${stdenv.cc.targetPrefix}objdump
    # loaded at runtime, not imported: vorbisfile by the engine, SDL3 by sdl2-compat
    for dll in libvorbisfile-3.dll ${lib.optionalString sdlCompat "SDL3.dll"}; do
      for d in $dirs; do
        if [ -e "$d/$dll" ]; then cp -L "$d/$dll" ${dir}/; break; fi
      done
      if [ ! -e "${dir}/$dll" ]; then echo "$dll not found"; exit 1; fi
    done
    for pass in 1 2 3 4 5 6; do
      added=0
      for f in ${dir}/*.dll ${dir}/*.exe; do
        for dll in $($objdump -p "$f" | sed -n 's/.*DLL Name: //p'); do
          if [ -e "${dir}/$dll" ]; then continue; fi
          for d in $dirs; do
            if [ -e "$d/$dll" ]; then cp -L "$d/$dll" ${dir}/; added=1; break; fi
            # (nixpkgs' MinGW libogg is libogg.dll, which libvorbis imports as ogg.dll)
            if [ "$dll" = ogg.dll ] && [ -e "$d/libogg.dll" ]; then cp -L "$d/libogg.dll" ${dir}/ogg.dll; added=1; break; fi
          done
        done
      done
      if [ $added = 0 ]; then break; fi
    done
  '';

  # THIRD-PARTY.md: the libraries a package carries (on Windows and in the .dmg, every
  # one SE1 and the editors link), with version, licence and source
  notices =
    let
      # (no lib.unique: it compares with ==, which evaluates each package in full)
      libs = (
        lib.filter lib.isDerivation (
          [ SDL2 zlib libvorbis libogg libmpg123 ]
          # (under sdl2-compat; XP has the original SDL2)
          ++ lib.optional ((SDL2.pname or "") == "sdl2-compat") sdl3
          ++ lib.optional withLuajit luajit
          ++ lib.optionals stdenv.hostPlatform.isWindows [ windows.pthreads windows.mcfgthreads stdenv.cc.cc ]
          ++ lib.optionals withEditors ([ wx assimp' ] ++ (wx.buildInputs or [ ]) ++ (assimp'.buildInputs or [ ]))
        )
      );
      # where nixpkgs' metadata leaves out the runtime exception these are under
      exact = {
        mcfgthread = "LGPL-3.0-or-later WITH GCC-exception-3.1";
      };
      # (by name: comparing derivations evaluates them in full)
      isGcc = l: (l.pname or "") == (stdenv.cc.cc.pname or "") && (l.pname or "") != "";
      name = l: if isGcc l then "GCC runtime (libgcc, libstdc++)" else l.pname or l.name;
      licence =
        l:
        if isGcc l then
          "GPL-3.0-or-later WITH GCC-exception-3.1"
        else
          exact.${l.pname or ""} or (lib.concatMapStringsSep ", " (x: x.spdxId or x.shortName or "see source") (
            lib.toList (l.meta.license or [ ])
          ));
      row = l: "| ${name l} | ${l.version or ""} | ${licence l} | ${l.meta.homepage or ""} |";
      # one row per library (a library can come twice, as two builds of it)
      uniqueByName = ls: lib.attrValues (lib.listToAttrs (map (l: lib.nameValuePair (name l) l) ls));
    in
    writeTextDir "share/doc/se1/THIRD-PARTY.md" ''
      # Third-party libraries

      SE1 is GPLv2 (LICENSE.md). This package also carries these libraries, each
      under its own licence; their source is at the address given (the versions
      are nixpkgs').

      | Library | Version | Licence | Source |
      | --- | --- | --- | --- |
      ${lib.concatMapStringsSep "\n" row (uniqueByName libs)}
    '';

  # SE1's self-checks (tools/tests, the `binary` label: the self-check flags, start and
  # quit, the UI presets) run for the targets the build machine runs natively (i686 on
  # x86_64 too)
  testsTree = src ../tools/tests;
  selfChecks = [
    "selfcheck.sh --game tfe --print-game-info"
    "selfcheck.sh --game tse --print-game-info"
    "selfcheck.sh --game tfe --list-content"
    "selfcheck.sh --game tse --list-content"
    "selfcheck.sh --game tfe --check-data"
    "selfcheck.sh --game tse --check-data"
    "selfcheck.sh --dump-config"
    "selfcheck.sh --lua-selftest"
    "startup.sh"
    "dump-config-bogus.sh"
    "ui-presets.sh"
  ];

  # SE1 runs from <prefix>/Bin with its modules beside it. se1-bin is everything built
  # (SE1, its modules, the tools and editors, the libraries on Windows); it has no
  # games/, so a change to games/ rebuilds none of it. se1 adds games/ and the
  # wrappers (or the build id) to it, in seconds.
  se1-bin =
    if stdenv.hostPlatform.isWindows then
      stdenv.mkDerivation {
        pname = "se1-bin";
        version = "0";
        dontUnpack = true;
        installPhase = ''
          mkdir -p $out/Bin
          for p in ${engine} ${game} ${exe} ${tools}; do cp -L $p/Bin/* $out/Bin/; done
        ''
        + lib.optionalString withEditors ''
          cp -L ${editors}/Bin/* $out/Bin/
        ''
        + collectDlls "$out/Bin" withEditors
        + ''
          cp ${notices}/share/doc/se1/THIRD-PARTY.md $out/THIRD-PARTY.md
        '';
        inherit meta;
      }
    else
      symlinkJoin {
        name = "se1-bin";
        paths = [
          engine
          game
          exe
          tools
          notices
        ]
        ++ lib.optional withEditors editors;
        inherit meta;
      };

  se1 =
    if stdenv.hostPlatform.isWindows then
      # a folder to zip up: Bin/ with every DLL it needs, and games/ beside it, which
      # SE1 finds by walking up from its own directory
      buildPackages.runCommand "se1-${buildId}" { inherit meta; } ''
        mkdir -p $out
        cp -r ${se1-bin}/. $out/ && chmod -R u+w $out
        echo ${buildId} > $out/Bin/build-id
        cp -r ${gamesDir} $out/games
      ''
    else
      # the program tree in lib/se1/Bin/ (where SE1 runs), the wrappers in bin/: not
      # Bin/ and bin/ side by side, one directory on a case-insensitive file system
      # (macOS), where a wrapper would be written over its program
      buildPackages.runCommand "se1"
        {
          # a compiled wrapper: a script one would need the target's bash, which nixpkgs
          # can't cross-build for every target (NetBSD, OpenBSD)
          nativeBuildInputs = [ makeBinaryWrapper ];
          inherit meta;
        }
        ''
          mkdir -p $out/lib/se1 $out/bin
          # (games/ is not linked in: the config scan skips symlinks, so SE1 reads it in
          # place, through SE1_GAMES_DIR)
          ln -s ${se1-bin}/Bin $out/lib/se1/Bin
          ln -s ${se1-bin}/share $out/share
          app=$out/lib/se1/Bin
          # the engine loads libvorbisfile at runtime
          makeWrapper $app/SE1 $out/bin/SE1 \
            --set-default SE1_GAMES_DIR ${gamesDir} \
            --set-default SE1_BUILD_ID ${buildId} \
            --prefix ${
              if stdenv.hostPlatform.isDarwin then "DYLD_LIBRARY_PATH" else "LD_LIBRARY_PATH"
            } : ${lib.makeLibraryPath [ libvorbis ]}
          # the tools and editors
          for e in $app/*; do
            n=$(basename $e)
            case $n in SE1|lib*|*.so*|*.dylib) continue ;; esac
            [ -x $e ] && makeWrapper $e $out/bin/$n --set-default SE1_GAMES_DIR ${gamesDir} \
              --set-default SE1_BUILD_ID ${buildId}
          done
        '';

  # the self-checks: se1-bin with games/
  selfcheck =
    if stdenv.buildPlatform.canExecute stdenv.hostPlatform then
      buildPackages.runCommand "se1-selfcheck" { nativeBuildInputs = [ buildPackages.python3 ]; } ''
        cat > $TMPDIR/SE1 <<EOF
        #!${buildPackages.runtimeShell}
        export SE1_GAMES_DIR=${gamesDir} SE1_BUILD_ID=${buildId}
        exec ${se1-bin}/Bin/SE1 "\$@"
        EOF
        chmod +x $TMPDIR/SE1
        export SE1_ROOT=${testsTree} HOME=$TMPDIR SE1=$TMPDIR/SE1
        for t in ${lib.escapeShellArgs selfChecks}; do
          echo "self-check: $t"
          bash ${testsTree}/tools/tests/$t
        done
        touch $out
      ''
    else
      null;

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
    se1-bin
    se1
    selfcheck
    testBundle
    ;
}
