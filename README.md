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
- **Runtime game selection + detection.** A positional name is a **game**, an install
  defined in your config (`[game.<name>]`: its game type, data folders, archives and
  settings); `--game <type>` is the **game type**, a shipped `[type.<type>]` (what used
  to be compile-time conditionals). With neither, the type is detected from each type's
  markers (`modext`, `data_test_file`); no game name is special-cased in code.
- **Ordered content VFS.** `--folder <dir>` (recursive, repeatable) and `--gro <file>`
  (repeatable) build a last-wins content stack; when no `--folder`/`--gro` is given, the
  current directory is the content root. A folder serves its loose files too (ranked
  after its own archives), so `SE1 --folder <install>` runs a game straight from the
  build tree; the game is detected from the first folder when the working directory
  isn't an install.
- **TOML config** under `~/.config/SE1/` (or `$XDG_CONFIG_HOME/SE1/`), layered so user
  settings override the shipped game profiles.
- **Self-check flags** that print state and exit, for scripts/CI: `--print-game-info`,
  `--list-content`, `--dump-config`, `--check-data`.

Not yet done (scripts, Revolution, HUD presets, level fixups, retro toolchains) is
tracked in [`docs/TODO.md`](docs/TODO.md).

## Downloads and support

Releases and the rolling `nightly` build are on the
[releases page](https://github.com/monyarm/SE1/releases). No game data is included:
SE1 runs a supported game from an installed copy.

| Game | Type (`--game`) | Status | Stores |
| --- | --- | --- | --- |
| Serious Sam Classic: The First Encounter | `tfe` | supported | [Steam](https://store.steampowered.com/app/41050/), [GOG](https://www.gog.com/game/serious_sam_the_first_encounter) |
| Serious Sam Classic: The Second Encounter | `tse` | supported | [Steam](https://store.steampowered.com/app/41060/), [GOG](https://www.gog.com/game/serious_sam_the_second_encounter) |
| Serious Sam Classics: Revolution | none yet | not tested ([`docs/TODO.md`](docs/TODO.md)) | [Steam](https://store.steampowered.com/app/227780/) |
| Rakion | none | not supported | [Softnyx](https://rakion.softnyx.com/Downloads/GameDownload.aspx) |

Every other Serious Engine 1 game ([`docs/GAMES.md`](docs/GAMES.md)) has no digital release.

| Platform | Architectures | Tier | Packages |
| --- | --- | --- | --- |
| Linux | x86_64, aarch64 | 1 | tarball, AppImage; `.deb` and `.rpm` on x86_64 |
| Linux | i686, armv7l, riscv64, loongarch64, ppc64le, mipsel | 2 | none (build from source) |
| macOS | aarch64 | 1 | `.dmg` |
| macOS | x86_64 | 3 | none (build from source; nixpkgs dropped Intel Macs) |
| Windows | x86_64 | 1 | zip |
| Windows XP | i686 | 1.5 | zip, without the editors |
| BSD (FreeBSD, NetBSD, OpenBSD) | x86_64 | 2 | none (build from source) |
| Distribution recipes ([`packaging/`](packaging/README.md)) | as the distribution builds them | 3 | AUR, Gentoo, BSD ports, Homebrew, Scoop |

- **Tier 1:** built and tested on every change, released.
- **Tier 1.5:** released; its tests run on current Windows, which checks its code but
  not XP's API level.
- **Tier 2:** built and tested on every change (Nix), no release package.
- **Tier 3:** kept current and fixed when reported broken, not built in CI.

The packages aren't signed: on macOS, right-click the app and choose Open the first
time; on Windows, SmartScreen's "More info", then "Run anyway".

## Usage

```
SE1 [game] [--game <type>] [--folder <dir>] [--gro <file>] [--print-game-info]
    [--list-content] [--dump-config] [--check-data] [--dedicated <config>]
```

| Flag | Meaning |
| --- | --- |
| `[game]` | Run a game defined in your config: `[game.<name>]` (an install). |
| `--game <type>` | The game type (`[type.<type>]`, e.g. `tfe`, `tse`); over the game's own `type`. |
| `--folder <dir>` | Add a content root (recursive, includes `*.gro`); repeatable, later wins. |
| `--gro <file>` | Add a single `.gro` archive; repeatable, later wins. |
| `--print-game-info` | Print `game=`, `moduleSuffix=`, `dataTestFile=` and exit. |
| `--list-content` | Print the resolved content stack in order and exit. |
| `--dump-config` | Print the merged config as TOML and exit. |
| `--check-data` | Read the game's data files (the NETRICSA models) as the game does, print every key no reader knows or of the wrong type, and exit (1 when there is one). |
| `--dedicated <config>` | Run a dedicated server (no window, sound or input) from `Scripts/Dedicated/<config>/`. |

Detection when neither a game nor `--game` is given: every `[type.<name>]` is scored against the
install. `ModEXT.txt` holding the profile's `modext` scores 2 (TSE: `MP`), and its
`data_test_file` existing scores 1 (`1_00_music.gro` for TFE, `SE1_00_Levels.gro` for
TSE). The single best match wins. No match, or a tie, stops with a message asking for
`--game`; nothing falls back to TFE.

### Editors

The editors (WorldEditor, Modeler, SeriousSkaStudio and RCon, on wxWidgets 3.2) take the same game arguments, so
an editor sees the base game and the mods a level uses in the game's load order:

```
<Editor> [game] [--game <type>] [--folder <dir>] [--gro <file>] [--open <file>]
         [--self-test] [--version]
```

`--open` opens a document (repeatable); `--self-test` starts, renders each GL view
once, checks it and quits. File dialogs browse the game's content (every folder and
archive of the load order as one tree) and return game-relative paths. Each editor's Content dialog reorders and turns off the
game's content, saved where the game's own content menu saves it. Preferences go to
`editors.toml` in the config directory. What an editor writes goes into the last
`--folder` (the mod being edited), and is read from there first. Ported so far:

- `Modeler`: models (`.mdl`) from scripts (`.scr`) and their frames (LightWave
  `.lwo`, Wavefront `.obj`, 3D Studio `.3ds`); `--create <file>` makes a model as
  File/New does.
- `SeriousSkaStudio`: SKA model instances (`.smc`) with their meshes, skeletons,
  animations, textures and shaders; Convert turns the ASCII lists (`.aml`, `.asl`,
  `.aal`) into the binary files.
- `RCon <host> <port> [password]`, the dedicated server's remote console.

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
  Tools/                      Ecc, MakeFONT, TEXConv, Depend and the wxWidgets editors
/CMakeLists.txt
/games/                       data + config + UI (overlay: base -> franchise -> game)
  base/game.toml              shared engine defaults
  Sam1/TFE/game.toml          TFE game type ([type.tfe])
  Sam1/TSE/game.toml          TSE game type ([type.tse])
/README.md  /docs
```

## Config

TOML at `~/.config/SE1/`, merged (later wins):

1. the shipped `games/**/game.toml` game types (`[type.tfe]` / `[type.tse]` are just
   default config — selection special-cases no name, and detection scores their markers);
2. `config.toml` — `[general]` then the `[game.<name>]` tables, your games:

   ```toml
   [game.mytse]
   type = "tse"                                  # the game type
   folders = ["~/Games/TSE", "~/Mods/MyMod"]     # content in load order, base game first
   gro = ["~/Mods/extra.gro"]                    # extra archives after them
   hud = "TFE"                                   # its own settings, and any of its type's keys
   ```

   `SE1 mytse` runs it; `--folder`/`--gro` add content on top. A `[game.<type>]` with no
   `type` holds the settings of a bare `--game <type>` run;
3. `<name>.toml` — runtime-saved settings for the active game (its install name, else
   its type), and `<name>-content.toml` its saved content order.

`autoexec` (console commands/cvars run once after load) is read from the active game's
table, then its type's, falling back to `[general]`. Command-line flags override everything.

## Documentation

- [`docs/FEATURES.md`](docs/FEATURES.md) — every feature, where it comes from, and its status.
- [`docs/TODO.md`](docs/TODO.md) — the deferred-work roadmap (scripting, Revolution, HUD, fixups, …).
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

The editors need wxWidgets 3.2 or newer, assimp and the GL headers (`nix profile add
nixpkgs#wxwidgets_3_2 'nixpkgs#assimp^out,lib,dev' 'nixpkgs#libGL^out,dev'`); without them
the configure skips the editors.
`-DSE1_PARTS=...` limits what is built (`engine;game;exe;tools;editors`).

See the [SeriousSamClassic wiki](https://github.com/tx00100xt/SeriousSamClassic/wiki)
for base build details, and [`packaging/`](packaging/README.md) for how the release
packages and the distribution recipes are made. A build for your own machine is
compiled for its CPU (`-march=native`); `-DSE1_NATIVE_CPU=OFF` builds for others.

## License

Serious Engine 1.10 is released under the **GNU General Public License v2.0**
(see [`LICENSE.md`](LICENSE.md), which also lists the few files under other licences and the system libraries). All work in this repository remains under that license.
Third-party components retain their own licenses.
