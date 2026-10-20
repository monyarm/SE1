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
| Content VFS | Ordered last-wins stack: `--folder <dir>` (recursive, includes `*.gro`) and `--gro <file>`; `--list-content` |
| Game profiles as data | `games/base/` + `games/Sam1/{TFE,TSE}/game.toml`, with a `fallbacks` list so TSE layers over TFE's data |
| TOML config | `~/.config/SE1/config.toml` + `<game>.toml`, layered over the shipped `games/**`; `--dump-config` |
| Data-driven content | NETRICSA preview models (`games/Sam1/<GAME>/netricsa/models/`), per-level fixups (`fixups.toml`) and UI appearance presets (`games/Sam1/<GAME>/ui/<screen>/`) are data, extracted from the old compiled-in tables. Presets inherit through the same `fallbacks` list, so TSE sees TFE's too |
| Self-checks | `--print-game-info`, `--list-content`, `--dump-config` print state and exit before engine init |
| Build-id version | In-game version = commit date + short hash + running game build |
| UI appearance presets | Per-screen presets (`games/Sam1/<GAME>/ui/<screen>/`) carry the HUD master colour and asset paths, and the console/NETRICSA/loading colours, LCD textures and cloud shape. Options > UI Settings previews the screen live - the HUD through the real `DrawHUD` itself, given a throwaway player carrying sample values, and the others through the game's LCD code - and drives the HUD options it shows, so the preview is what those settings produce. Every screen's accent is separately overridable | Per-screen presets (`games/Sam1/<GAME>/ui/<screen>/`) carry the HUD master colour and asset paths, and the console/NETRICSA/loading colours, LCD textures and cloud shape. Options > UI Settings lists them, previews the screen live, and shows but refuses presets whose assets this game lacks |
| Player model in single player | The player-profile menu's model picker is available in SP (it was multiplayer-only); the choice is stored in the profile, applied to the running player immediately and persisted in `Players/PlayerN.plr` |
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
| NETRICSA large font | `gam_bBigComputerFont` for high resolutions |
| Legacy HUD | `hud_bLegacyHUD` switches to the classic HUD |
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
