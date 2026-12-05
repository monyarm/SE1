{
  description = "Serious Engine 1, unified: one SE1 binary for every SE1-family game";

  inputs.nixpkgs.url = "github:NixOS/nixpkgs/nixos-unstable";

  # the se1 Cachix cache, which CI fills: nix offers it on the first build (accept it,
  # or add both lines to your nix.conf)
  nixConfig = {
    extra-substituters = [ "https://se1.cachix.org" ];
    extra-trusted-public-keys = [ "se1.cachix.org-1:62voFUqUukx/HoAv8iNzP8INfsCMknQ+d8JTG1aJ/b0=" ];
  };

  outputs =
    { self, nixpkgs }:
    let
      lib = nixpkgs.lib;
      systems = [
        "x86_64-linux"
        "aarch64-linux"
        "aarch64-darwin"
      ];
      forSystems = f: lib.genAttrs systems (system: f nixpkgs.legacyPackages.${system});
      # VERSION, and for a development version ("0.2.0-dev") the commit after it, as a
      # git checkout's build shows it (Sources/CMakeLists.txt)
      version = lib.trim (builtins.readFile ./VERSION);
      buildId =
        if lib.hasSuffix "-dev" version then
          "${version}-${self.shortRev or self.dirtyShortRev or "dirty"}"
        else
          version;
      # The BSDs: the original SDL2 (nix/sdl2-classic.nix), as nixpkgs' SDL2 is
      # sdl2-compat, which needs SDL3, and nixpkgs' SDL3 doesn't build for them (a
      # reference cycle between its outputs on FreeBSD).
      fixups =
        pkgs:
        if pkgs.stdenv.hostPlatform.isBSD then
          pkgs.appendOverlays [
            (final: prev: {
              SDL2 = final.callPackage ./nix/sdl2-classic.nix { };
            })
            # OpenBSD: libmpg123 alone. Its audio output library's loadable modules
            # don't link there (libtool), and only the decoder is used.
            (
              final: prev:
              lib.optionalAttrs prev.stdenv.hostPlatform.isOpenBSD {
                libmpg123 = prev.libmpg123.overrideAttrs (old: {
                  configureFlags = (old.configureFlags or [ ]) ++ [
                    "--disable-components"
                    "--enable-libmpg123"
                  ];
                  # (the man pages are the programs', which aren't built)
                  outputs = lib.remove "man" old.outputs;
                });
              }
            )
          ]
        # A cross-built Linux leaves out what of SDL3 the engine doesn't need and no
        # cache has cross-built (native builds keep it all: they're cached):
        # - PipeWire and PulseAudio audio (ALSA plays on both, through their ALSA
        #   plugins), JACK, the tray (GTK3), ibus (an input method) and libdecor
        #   (window borders on GNOME's Wayland; the game runs fullscreen). PulseAudio,
        #   ibus and libdecor bring glib's gobject-introspection and, through libcap,
        #   Go, which doesn't cross-build for every CPU (mipsel);
        # - zenity, for message boxes on Wayland: nixpkgs builds its path in, which
        #   brings GTK4, libadwaita, GStreamer and PipeWire again. A stand-in runs the
        #   system's `zenity` instead, as SDL does outside nixpkgs; without one, SDL
        #   falls back to its own message box.
        # Windows XP (MinGW with msvcrt): the original SDL2, as SDL3 (under nixpkgs'
        # SDL2, sdl2-compat) needs Windows 7
        else if pkgs.stdenv.hostPlatform.isWindows && pkgs.stdenv.hostPlatform.libc == "msvcrt" then
          pkgs.appendOverlays [
            (final: prev: {
              SDL2 = final.callPackage ./nix/sdl2-classic.nix { };
            })
          ]
        else if pkgs.stdenv.hostPlatform.isLinux && pkgs.stdenv.hostPlatform != pkgs.stdenv.buildPlatform then
          pkgs.appendOverlays [
            (final: prev: {
              sdl3 = prev.sdl3.override {
                pipewireSupport = false;
                pulseaudioSupport = false;
                libdecorSupport = false;
                jackSupport = false;
                traySupport = false;
                ibusSupport = false;
                zenity = final.buildPackages.runCommand "zenity-from-path" { meta.mainProgram = "zenity"; } ''
                  mkdir -p $out/bin
                  printf '#!/bin/sh\nexec zenity "$@"\n' > $out/bin/zenity
                  chmod +x $out/bin/zenity
                '';
              };
            })
          ]
        else
          pkgs;
      parts =
        pkgs:
        {
          withEditors ? true,
        }:
        (fixups pkgs).callPackage ./nix/parts.nix { inherit buildId withEditors; };
      # the cross targets that get the editors too: wxWidgets is built for Windows
      # (nix/wxmsw.nix) and Linux i686; the BSDs have no GTK in nixpkgs, and the
      # exotic Linux CPUs would cross-build all of GTK
      editorTargets = [
        "x86_64-windows"
        "i686-windows-xp"
        "i686-linux"
      ];

      # Cross targets, built from any of the systems above, named <CPU>-<platform>. A
      # target is the name of a
      # nixpkgs `pkgsCross` set, a crossSystem attrset, or a function from the build
      # machine's pkgs to a package set: the last is how a console port with its own
      # toolchain and SDL (the Vita and Switch forks) plugs in.
      crossTargets = {
        x86_64-windows = "ucrt64";
        # Windows XP: the posix thread model (winpthreads). nixpkgs' default for
        # MinGW, mcfgthread, imports GetLogicalProcessorInformationEx and the like,
        # which XP doesn't have, and the loader resolves them before main() runs; the
        # engine uses std::mutex, so the win32 model (no std::mutex at all) is no
        # alternative
        i686-windows-xp =
          pkgs:
          import nixpkgs {
            localSystem = pkgs.stdenv.buildPlatform.system;
            crossSystem = {
              config = "i686-w64-mingw32";
              libc = "msvcrt";
            };
            overlays = [ (final: _: { threads = final.windows.pthreads; }) ];
          };
        # i686 through nixpkgs' native 32-bit set rather than a cross toolchain: an
        # x86_64 machine runs it, and cache.nixos.org has its libraries (Hydra builds
        # them for Steam and Wine), where it has only the compilers of a cross target
        i686-linux = pkgs: pkgs.pkgsi686Linux;
        armv7l-linux = "armv7l-hf-multiplatform";
        riscv64-linux = "riscv64";
        loongarch64-linux = "loongarch64-linux";
        ppc64le-linux = "powernv";
        mipsel-linux = "mipsel-linux-gnu";
        x86_64-freebsd = "x86_64-freebsd";
        aarch64-freebsd = "aarch64-freebsd";
        x86_64-netbsd = "x86_64-netbsd";
        x86_64-openbsd = "x86_64-openbsd";
      };
      crossPkgs =
        pkgs: target:
        if builtins.isString target then
          pkgs.pkgsCross.${target}
        else if builtins.isFunction target then
          target pkgs
        else
          import nixpkgs {
            localSystem = pkgs.stdenv.buildPlatform.system;
            crossSystem = target;
          };
    in
    {
      packages = forSystems (
        pkgs:
        let
          p = parts pkgs { };
        in
        {
          inherit (p)
            ecc
            engine
            game
            exe
            tools
            editors
            se1-bin
            se1
            selfcheck
            ;
          default = p.se1;
        }
      );

      # the tools for working on SE1 (direnv loads it, .envrc): cachix for the cache,
      # the build tools, and what the lint tests and CI files are checked with. The
      # libraries come from the system or a nix profile (tools/se1-env.sh)
      devShells = forSystems (pkgs: {
        default = pkgs.mkShellNoCC {
          packages = with pkgs; [
            cachix
            cmake
            bison
            flex
            pkg-config
            python3
            stylua
            lua51Packages.luacheck
            actionlint
            shellcheck
          ];
        };
      });

      # nix flake check: the tests in tools/tests/ that need no installed game
      checks = forSystems (pkgs: pkgs.callPackage ./nix/checks.nix { parts = parts pkgs { }; });

      # what CI builds (nix-eval-jobs --flake .#ciJobs --force-recurse): every system's
      # package, tools and checks, and from x86_64-linux every cross target's package
      ciJobs = lib.genAttrs systems (
        system:
        {
          # what is built (se1-bin: no games/, so a change to games/ rebuilds none of it),
          # then SE1's self-checks on it with games/ (a later CI stage: se1-bin comes
          # from the cache)
          inherit (self.packages.${system}) se1-bin selfcheck;
        }
        // lib.optionalAttrs (system == "x86_64-linux") {
          # (the self-checks where this machine runs the target natively, i686; the unit
          # tests packed for the CI runners of the targets Nix can't run them for)
          cross = lib.mapAttrs (
            _: c:
            { inherit (c) se1-bin; }
            // lib.optionalAttrs (c.selfcheck != null) { inherit (c) selfcheck; }
            // lib.optionalAttrs (c.testBundle != null) { inherit (c) testBundle; }
          ) self.legacyPackages.${system}.cross;
        }
      )
      # the source and data checks give the same answer everywhere: once, named
      # without a system (they run on x86_64-linux)
      // {
        checks = { inherit (self.checks.x86_64-linux) lint golden-ids; };
      };

      # legacyPackages.<build system>.cross.<target>.{se1,engine,game,exe,tools,...}
      legacyPackages = forSystems (pkgs: {
        cross = lib.mapAttrs (
          name: target:
          parts (crossPkgs pkgs target) { withEditors = lib.elem name editorTargets; }
        ) crossTargets;
      });
    };
}
