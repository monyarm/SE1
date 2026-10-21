# Features

What this fork adds, what it inherits, and what it removed. Sources for every
project named here are catalogued in [`CORPUS.md`](CORPUS.md); games and builds in
[`GAMES.md`](GAMES.md). Deferred work is in [`TODO.md`](TODO.md), defects fixed in
[`BUGFIX.md`](BUGFIX.md).

Our base is [**tx00100xt/SeriousSamClassic**](https://github.com/tx00100xt/SeriousSamClassic)
(SDL2, GPLv2 SE 1.10); everything it does we inherit unless listed under
**Removed**.

## Unified engine (original, delivered)

One `SE1` binary runs any SE1-family game, selected from a config-defined profile at
startup. Per-game code is a source overlay, not a second tree.

| Feature | Details |
| --- | --- |
| Single source tree | `SamTFE/Sources` + `SamTSE/Sources` collapsed into one `Sources/`; `SamTFE/`, `SamTSE/` deleted |
| Single binary | Per-game differences branch at runtime on `Se1GameInfo`; no game name is special-cased in C++ |
| Source overlay | `Entities/` ← `Entities/Sam1/` ← `Entities/Sam1/TSE/` by file-level shadowing; each `.es` is ECC-compiled once into its owning module |
| Split modules | `libEngine`, `SE1`, `libShaders`, tools built once; only `libEntities{TFE,TSE}` + `libGame{TFE,TSE}` are per-game. `FIRST_ENCOUNTER` is gone entirely |
| Runtime game selection | `--game <name>` or a positional token resolves `[game.<name>]`; otherwise detect via `ModEXT.txt` (`MP` → TSE) and a `.gro` sniff |
| Content VFS | Ordered last-wins stack: `--folder <dir>` (recursive, includes `*.gro`, and serves the folder's loose files case-insensitively) and `--gro <file>`; `--list-content` |
| Content menu | Main menu `MODS` lists every archive and folder source in load order (later wins), like a mod manager. The game's own archives (`base_gro` in `game.toml`) and the install's loose files are one fixed **Base Game** row on top. Enter toggles a row, Shift+Up/Down or MOVE UP/DOWN moves it, Insert adds a named separator (Enter/F2 renames, Del removes). Drawn symbols at a row's right: + overrides, - overridden, both, crossed box (everything it holds is overridden), empty box (off, contents unknown); the focused row lights the rows it overrides green and those overriding it red, and the right column lists the files. Order follows upstream: a folder's loose files beat its own archives unless `fil_bPreferZips`. APPLY saves `~/.config/SE1/<game>-content.toml` (with separators) and restarts with the same arguments; sources the file doesn't know are appended. A usage guide opens on the first visit (`sam_bContentGuideShown`) and on F1/HELP. Legacy `Mods/` total conversions sit under TOTAL CONVERSIONS |
| Game profiles as data | `games/base/` + `games/Sam1/{TFE,TSE}/game.toml`, with a `fallbacks` list so TSE layers over TFE's data |
| TOML config | `~/.config/SE1/config.toml` + `<game>.toml`, layered over the shipped `games/**`; `--dump-config` |
| Data-driven content | NETRICSA preview models (`games/Sam1/<GAME>/netricsa/models/`), per-level fixups (`fixups.toml`) and UI appearance presets (`games/Sam1/<GAME>/ui/<screen>/`) are data, extracted from the old compiled-in tables. Presets inherit through the same `fallbacks` list, so TSE sees TFE's too |
| Self-checks | `--print-game-info`, `--list-content`, `--dump-config` print state and exit before engine init |
| Build-id version | In-game version = commit date + short hash + running game build |
| UI appearance presets | Per-screen presets (`games/Sam1/<GAME>/ui/<screen>/`) carry colours, art and layout; a preset can inherit another (`base =`) and name its art by a `pattern` plus the exceptions. One HUD renderer draws every HUD preset (TFE, TFE Legacy, TSE, TSE Legacy) in either game, and the loading map is a `ui/map` preset. Options > UI Settings lists the HUD and NETRICSA presets and previews them live - the HUD through the real `DrawHUD` with a throwaway player showing every widget (weapon row, unread messages sliding in, enemy-counter bar, TSE bombs and powerups), NETRICSA through the game's own screen drawing with a real entry (the Kamikaze) - and shows but refuses presets whose assets this game lacks. Backgrounds are data too: named layer lists (`[[background.screen]]`, `panel`, `image`, and for the new `ui/menu` presets `popup` and `model`), each layer a texture (clouds, grid or the menu artwork) with stretch, offset, sine drift, tint and alpha; a NETRICSA preset also sets its panel grid (`[grid]`) and model-floor tint (`[floor]`). Tab in UI Settings, or `+ui_preview <screen>[:<preset>]` on the command line, shows the preview full-window |
| Implied presets | A screen with no `<screen> = "..."` in `game.toml` uses the preset named after the game, else after the nearest game in `fallbacks`; preset files take their name from the file |
| Credits and title loop as data | `ui/credits` names the story scroll, end credits and quit-screen text files, their speeds, line height, colour, starfield and music; `auto_demos` in `game.toml` is the title loop's demo pattern, and `intro_level` is no longer a persistent setting a stale save could override |
| Player model in single player | The player-profile menu's model picker is available in SP (it was multiplayer-only); the choice is stored in the profile, applied to the running player immediately and persisted in `Players/PlayerN.plr` |
| Player model picker | CHOOSE MODEL lists every `.amc` in `Models/Player` and `ModelsMP/Player` by its in-file name at the left, with most of the screen a live render of the pointed-at model (the profile's model view, kept framed for a wide box); the model in use is boxed and marked `(current)` |
| Settings persistence | Every `persistent` shell symbol - all menu options - is saved to one cross-platform text file, `Scripts/PersistentSymbols.ini`, and reloaded at startup. The dead Win32 registry backend is gone, so there is a single persistence path on every platform |
| Frozen serializer IDs | Entity classIDs, property IDs and state codes are baked into levels and savegames, so they can never change; the build fails if one does (`tools/golden-ids.py` is the enforcement, not the feature) |
| Symlink-tolerant launch | Resolves the data directory from the *invoked* path, so a symlinked `SE1` finds its game |

## Inherited from the base fork

Gameplay and presentation features that came with `tx00100xt/SeriousSamClassic`:

| Feature | Notes |
| --- | --- |
| SDL2 backend | Video, input and audio; replaced the Windows-only DirectX path |
| Cross-platform | Linux, the BSDs, macOS, Raspberry Pi; CMake build, 64-bit with a `USE_ASM` toggle for 32-bit |
| Wide aspect ratios | 16:9 / 16:10 / 21:9 across menu, NETRICSA, fonts, HUD, weapon position and FOV |
| Window modes | Borderless alongside fullscreen |
| NETRICSA large font | `gam_bBigComputerFont` for high resolutions; now off by default (the original small font) and a UI Settings row |
| NETRICSA smooth animation | `gam_bSmoothComputerModels`: the model clock counts from the first NETRICSA frame, so it no longer steps once float precision runs out after a long uptime |
| HUD messages above powerups | `hud_bMessagesAbovePowerups`: upstream's bottom unread-messages box covers the powerup row; off by default (upstream behaviour) |
| Centred HUD bars and message slide | The oxygen and boss bars are centred (upstream left them 6-7 units left of the middle; `hud_bOldBarPositions` restores that), and the new-message box slides to the middle at any HUD size instead of a fixed distance |
| Legacy HUD | The classic sizing and spacing is a HUD preset (`TFE Legacy`, `TSE Legacy`) |
| HUD options | `hud_bShowKills`, `hud_bShowPing` |
| Mod launching | Launch mods from the game menu; active mod reported in server query |
| Direct-IP multiplayer | Host / join by address, with the prediction and connection fixes from the base |
| Timing and audio | RDTSC-based precise timer (fixes CPU p-state speed errors), 64-bit stereo output |
| Cyrillic resources | Windows-1251 ↔ UTF-8 conversion for filenames and window title |
| Community-mod support | Packaged support for Xplus and Alpha Remake |

Editors, build system, CI and packaging are inherited as-is and are not features:
see [`AGENTS.md`](../AGENTS.md) for the build path and [`TODO.md`](TODO.md) for the
tool and packaging work still queued.

## Removed by this fork

| Feature | Notes |
| --- | --- |
| GameSpy / GameAgent | Master-server heartbeat and the in-game server browser are gone; the server-enumeration toggle is left in the menu but inert. Multiplayer is direct-IP only — the network engine and session code are untouched |
| Direct3D backend | The `Gfx_Direct3D*` backends and the Windows DX adapter are gone, along with the DX8/DX9 retro-Windows build paths. Graphics is SDL2 + OpenGL; Vulkan is a separate future backend |

## Planned from other forks

| Feature | Source | Status |
| --- | --- | --- |
| Vulkan renderer | `sultim-t/Serious-Engine-Vk`, `tx00100xt/SeriousSamClassic-VK` | planned |
| Ray-traced renderer | `sultim-t/Serious-Engine-RT` | planned |
| Shader-based multi-texturing | `darkoffalex/brutal-engine` | planned |
| Console and handheld ports | Switch (`fgsfdsfgs`), Android (`Skyrimus`, `aarcangeli`), iOS (`CodeWriter-Jay`, `arjunkl`), PS Vita (`efimandreev0`), Emscripten (`ololoken`, `martinmullins`) | planned |
| ARM / OpenPandora tuning | `ptitSeb/Serious-Engine` | planned |
| Editor work | Serious Editor EX (`SeriousAlexej`), 64-bit WorldEditor (`SamClassicPatch`) | planned |
| Patch and mod tooling | Runtime injection plugins (`SamClassicPatch`, `DreamyCecil/SE1-Injector`), mod SDK (`SE1-ModSDK`), cross-version ECC (`SE1-ECC`) | planned |
| Engine API bindings | C/C++ bindings (`SeriousAlexej/SeriousEngineCAPI`, `SeriousEngineCppAPI`) | planned |
| Format tooling | `.gro` / `.ska` / `.tex` converters (`DreamyCecil/DreamyGRO`, `SeriousSkaConverter`, `purifetchi/SS1TexConverter`, `zcaliptium/Serious-Engine-Formats`) | planned |
| Static-library / symbol data | `DreamyCecil/SE1-StaticLibrariesForGames`, `SE1-LibrarySymbolDifferences` | planned (data only) |

## Planned from later Sam titles

File formats and entity systems from Serious Engine 2/3/4 and The Next Encounter:
SE2 metadata, SE4 containers and their `.tex` variants, entity and gameplay systems,
modern renderer and aspect/UI handling, and TNE formats with tooling. All **planned**;
see [`TODO.md`](TODO.md) for what this fork intends to take and in what order.
