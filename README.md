# Serious Engine 1 — Unified Fork

A community effort to bring **all of Serious Engine 1** under one roof: a single,
maintained engine tree that supports every SE1 game and build, and moves the engine
forward with features from later Serious Sam titles and modern rendering.

This fork is based on [**tx00100xt/SeriousSamClassic**](https://github.com/tx00100xt/SeriousSamClassic),
the actively maintained, SDL2/cross-platform continuation of Croteam's official GPLv2
release of **Serious Engine 1.10**, and grows outward from there. The base project's
own readme is kept as [`README.upstream.md`](README.upstream.md).

## What is real today (unified-engine MVP)

The two near-duplicate `SamTFE/Sources` + `SamTSE/Sources` trees have been collapsed
into **one `Sources/` tree** that builds **one `SE1` binary**. Per-game code
differences are resolved by a *source overlay stack* at configure time; per-game
behaviour is selected at **runtime** from a `GameInfo` profile.

- **One binary, both games.** Point `SE1` at a TFE or TSE install (or a mod folder)
  and it loads the right game, content, code modules and config. TSE is built from the
  same tree through an overlay (`Sources/Entities/Sam1/TSE/` etc.); the module suffix
  (`TFE` / `TSE`, from the profile's `module_suffix`) is applied at runtime.
- **Runtime game selection + detection.** `--game <name>` (or a positional token) names
  a game **defined in config**: the selection path resolves it through the
  `[game.<name>]` table and special-cases no game name. With neither, the game is
  detected from each profile's markers (`modext`, `data_test_file`); there is no
  built-in game table.
- **Ordered content VFS.** `--folder <dir>` (recursive, repeatable) and `--gro <file>`
  (repeatable) build a last-wins content stack; when no `--folder`/`--gro` is given, the
  current directory is the content root. A folder serves its loose files too (ranked
  after its own archives), so `SE1 --folder <install>` runs a game straight from the
  build tree; the game is detected from the first folder when the working directory
  isn't an install.
- **TOML config** under `~/.config/SE1/` (or `$XDG_CONFIG_HOME/SE1/`), layered so user
  settings override the shipped game profiles.
- **Self-check flags** that print state and exit, for scripts/CI: `--print-game-info`,
  `--list-content`, `--dump-config`.

Not yet done (scripts, Revolution, HUD presets, level fixups, Nix/CI, retro toolchains)
is tracked in [`docs/TODO.md`](docs/TODO.md).

## Usage

```
SE1 [game] [--game <name>] [--folder <dir>] [--gro <file>] [--print-game-info]
    [--list-content] [--dump-config] [--dedicated <config>]
```

| Flag | Meaning |
| --- | --- |
| `[game]` / `--game <name>` | Select a game defined in config (`--game` wins over the positional token). |
| `--folder <dir>` | Add a content root (recursive, includes `*.gro`); repeatable, later wins. |
| `--gro <file>` | Add a single `.gro` archive; repeatable, later wins. |
| `--print-game-info` | Print `game=`, `moduleSuffix=`, `dataTestFile=` and exit. |
| `--list-content` | Print the resolved content stack in order and exit. |
| `--dump-config` | Print the merged config as TOML and exit. |
| `--dedicated <config>` | Run a dedicated server (no window, sound or input) from `Scripts/Dedicated/<config>/`. |

Detection when no game is named: every `[game.<name>]` profile is scored against the
install. `ModEXT.txt` holding the profile's `modext` scores 2 (TSE: `MP`), and its
`data_test_file` existing scores 1 (`1_00_music.gro` for TFE, `SE1_00_Levels.gro` for
TSE). The single best match wins. No match, or a tie, stops with a message asking for
`--game`; nothing falls back to TFE.

## Layout

```
/Sources
  Engine/                     shared engine
  Game/                       merged game lib (runtime branches)
  Entities/                   generic base entities
    Sam1/
      TSE/                    TSE entity overlay
  Shaders/
  SeriousSam/                 the SE1 executable
  External/                   vendored libraries
  Tools/                      Ecc, MakeFONT, TEXConv, … and the MFC editors (unbuilt)
/CMakeLists.txt
/games/                       data + config + UI (overlay: base -> franchise -> game)
  base/game.toml              shared engine defaults
  Sam1/TFE/game.toml          TFE profile ([game.tfe])
  Sam1/TSE/game.toml          TSE profile ([game.tse])
/README.md  /docs
```

## Config

TOML at `~/.config/SE1/`, merged (later wins):

1. the shipped `games/**/game.toml` profiles (the built-in `[game.tfe]` / `[game.tse]`
   tables are just default config — the game *selection* path special-cases no game
   name, and detection scores these profiles' markers);
2. `config.toml` — `[general]` then the `[game.<name>]` tables;
3. `<game>.toml` — runtime-saved settings for the active game.

`autoexec` (console commands/cvars run once after load) is read from the active game's
table, falling back to `[general]`. Command-line flags override everything.

## Documentation

- [`docs/FEATURES.md`](docs/FEATURES.md) — every feature, where it comes from, and its status.
- [`docs/TODO.md`](docs/TODO.md) — the deferred-work roadmap (scripting, Revolution, HUD, fixups, packaging/CI, …).
- [`docs/SPLITTING.md`](docs/SPLITTING.md) — remaining split / de-hardcoding inventory.
- [`docs/CORPUS.md`](docs/CORPUS.md) / `corpus.jsonl` — every applicable code project with what it adds and integration status.
- [`docs/GAMES.md`](docs/GAMES.md) / `games.jsonl` — every SE1 game, build, prototype, regional release and licensee title.

## Building

Cross-platform CMake builds are the norm (Windows/Linux/BSD/macOS/Raspberry Pi). The
unified tree requires **C++17**. `SERIOUS_GAME` selects the game module set to build
(`tfe` or `tse`); the resulting `SE1` binary is the same.

```sh
cmake -S . -B build -DSERIOUS_GAME=tfe -DCMAKE_BUILD_TYPE=RelWithDebInfo
cmake --build build -j"$(nproc)"
tools/check.sh        # build + self-check flags
```

See the [SeriousSamClassic wiki](https://github.com/tx00100xt/SeriousSamClassic/wiki)
for base build details; the legacy `Sam*` packaging/CI paths are being reworked (see
[`docs/TODO.md`](docs/TODO.md)).

## License

Serious Engine 1.10 is released under the **GNU General Public License v2.0**
(see [`LICENSE.md`](LICENSE.md), which also lists the few files under other licences and the system libraries). All work in this repository remains under that license.
Third-party components retain their own licenses.
