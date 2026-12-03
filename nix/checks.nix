# The tests in tools/tests/ as flake checks, each on only the files it reads. The
# `data` tests need the installed games, so they run only locally (tools/check.sh).
{
  lib,
  runCommand,
  python3,
  stylua,
  lua51Packages,
  parts,
}:

let
  fs = lib.fileset;
  root = ../.;
  src = fileset: fs.toSource { inherit root fileset; };
  tests = ../tools/tests;

  # runs tools/tests/<script> on `tree` with the environment the tests expect
  check =
    {
      name,
      tree,
      scripts,
      inputs ? [ ],
      env ? "",
    }:
    runCommand "se1-check-${name}" { nativeBuildInputs = [ python3 ] ++ inputs; } ''
      export SE1_ROOT=${tree} HOME=$TMPDIR ${env}
      ${lib.concatMapStringsSep "\n" (s: "bash ${tree}/tools/tests/${s}") scripts}
      touch $out
    '';
in
{
  lint = check {
    name = "lint";
    tree = src (fs.unions [
      tests
      ../games
      ../stylua.toml
      ../.luacheckrc
      ../Sources/Entities/Common/HUD.cpp
      (fs.fileFilter (f: lib.any f.hasExt [ "c" "cpp" "h" "hpp" "inl" "y" "l" "es" ]) ../Sources)
    ]);
    scripts = [
      "lua-lint.sh"
      "ui-data.sh"
      "no-game-names.sh"
      "include-case.sh"
      "rnd-order.sh"
    ];
    inputs = [
      stylua
      lua51Packages.luacheck
    ];
  };

  # ECC's class, property and state tables against the frozen layout
  golden-ids =
    let
      tree = src (fs.unions [
        tests
        ../tools/golden-ids.py
        ../tools/golden-ids.txt
        ../tools/level-classes.txt
        ../tools/runtime-classes.txt
        (fs.fileFilter (f: f.hasExt "es") ../Sources/Engine/Classes)
        (fs.fileFilter (f: f.hasExt "es") ../Sources/Entities)
      ]);
    in
    runCommand "se1-check-golden-ids" { nativeBuildInputs = [ python3 ]; } ''
      cp -r ${tree} tree && chmod -R u+w tree && cd tree/Sources
      for es in $(find Engine/Classes Entities -name '*.es' ! -path '*/variants/*'); do
        ${parts.ecc}/bin/ecc "$es" >/dev/null
      done
      cd ..
      SE1_ROOT=$PWD SE1_TABLES_ROOT=$PWD bash tools/tests/golden-ids.sh
      touch $out
    '';

  # SE1's self-check flags, on the built package
  binary = check {
    name = "binary";
    tree = src tests;
    scripts = [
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
    env = "SE1=${parts.se1}/bin/SE1";
  };
}
