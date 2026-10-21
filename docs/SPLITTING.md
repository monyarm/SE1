# Remaining split / de-hardcoding work

The unified engine collapsed the two `Sources` trees into one tree and one `SE1`
binary, made game selection runtime (config-driven detection, content VFS, TOML
config) and removed all compile-time `FIRST_ENCOUNTER` branching. This is the
inventory of what is *still* split or hardcoded, and what finishing each item needs.

Tracker: [`TODO.md`](TODO.md) holds the sequenced roadmap; this file is the technical
inventory. Features: [`FEATURES.md`](FEATURES.md).

## 1. Per-game code still duplicated as overlays

TSE is a full entity set layered over the TFE base by file-level shadowing, so a
divergent file means two copies to maintain.

| Area | Base | Overlay | Notes |
| --- | --- | --- | --- |
| Entities | `Sources/Entities/` | `Sources/Entities/Sam1/TSE/` | 143 `.es` classes in the overlay; `tools/classify-entities.py` buckets them as identical / additive / conflict. A superset merge is the remaining big job |
| HUD state | `Entities/Common/HudGameData.h` | `Entities/Sam1/TSE/Common/HudGameData.h` | the one HUD renderer reads TSE-only player fields (sniper, serious bomb, powerups, match info) through this adapter; TFE's answers are inert |

Merged already, previously listed here: the `Game/` overlay copies
(`Console`/`Game`/`Map`/`LoadingHook`/`Computer` now branch at runtime on
`Se1GameInfo`), `CompModels`, the HUD renderer (one `Entities/Common/HUD.cpp`
for both games), the legacy `Sources/EntitiesMP/` tree, and the
`ShadersMP` target (`libShaders` is built once).

## 2. Runtime identity still hardcoded

- `_se1Games[]` (`Sources/Engine/Game/Se1GameInfo.cpp`) repeats `id`,
  `moduleSuffix` and the data-test `.gro` that also live in `games/**/game.toml` —
  a second source of truth used for detection fallback only.
- `Sources/Engine/Base/Stream.cpp` falls back to the retail `TSE` module suffix;
  startup overwrites it from the resolved profile (`SeriousSam.cpp`,
  `SE_UpdateModExt()`).
- No Steam/GOG install auto-detect; the content root is `--folder`, else the
  detected install, else the current directory.

## 3. Tools / editors are not game-aware

`WorldEditor`, `Modeler`, `SeriousSkaStudio` and `Ecc` still build per game instead of
selecting it through the profile at runtime. The game and dedicated server were
unified; the tools were not.

## 4. Data-driven work still in code

Done already: HUD (colours, art, `[layout]`, `base =`; four presets of one renderer),
NETRICSA / console / loading colours, the loading map (`ui/map`), clouds and grid, the
menu artwork (`ui/menu` background layers, `pointer` texture), level fixups
(`fixups.toml`) and credits (`ui/credits`).

Still in code, none of which needs a script interpreter (most valuable first):

- **Three game-name checks left in `Game.cpp`.** `PrintStats`, `GameRedrawView` and
  `CGame::LCDGetColor` test `SE_GetGameInfo().id == "tse"` to pick hardcoded colours:
  the stats box, chat box, thumbnail and popup borders, tooltips, and the selected,
  unselected and disabled menu text. They should be `[colors]` keys in the `ui/menu`
  and `ui/hud` presets. This is the last place that breaks "no game name in C++".
- **Game identity duplicated in code** (see §2): `_se1Games[]` repeats each game's
  first, intro, tech-test and training levels as well as its id, suffix and
  detection `.gro`. `SeriousSam.cpp` also defaults `sam_strFirstLevel` and
  `sam_strTrainingLevel` itself, and `Menu.cpp` hardcodes the tooltip "start training
  level - KarnakDemo". The detection rules (`ModEXT.txt` == `MP`, the `.gro` sniff)
  could be a `[detect]` table in `game.toml`.
- **Menu assets.** Menu sounds (`Sounds\Menu\Select.wav`, `Press.wav`), the chat
  sound (`Chat.wav`, `Game.cpp`), the menu logos (`sam_menulogo256a/b` and their
  `_demo` versions), the corner logos (`LogoCT`, `LogoEAX`, `GodGamesLogo`), the
  crosshair list (`astrCrosshair[]`, `Menu.cpp`) and the console/display fonts
  (`Console1.fnt`, `Display3-narrow.fnt`). All fit the `ui/menu` and `ui/console`
  presets.
- **The default player model is built by hand** in `Menu.cpp` (SeriousSam's body,
  head and a MiniGun attachment). It could come from the profile or preset, or reuse
  the `.amc` files the model picker reads.
- **Choice lists.** Difficulty names, game modes (`SessionProperties.cpp`),
  max-player counts and the other `RADIOTRANS` arrays in `Menu.cpp` are plain lists
  for `game.toml`.
- **Menu structure.** Apart from the options screens (already data,
  `Scripts/Menu/*.cfg`), every menu is built by hand in `Menu.cpp`, which is over
  6000 lines. A TOML menu description, like GZDoom's MENUDEF, would cover the main,
  single-player, network and profile menus. This is the biggest item.
- **HUD weapon and ammo tables.** `HUD_InitWeaponTable` and `aiWeaponsRemap`
  (`Entities/Common/HUD.cpp`) are pure tables (order, icon key, ammo type), so they
  can move to the HUD preset before weapons themselves become data. The widget set
  stays code.
- **Install discovery.** There is no Steam/GOG auto-detect. A per-game list of
  candidate install paths in `game.toml`, plus reading Steam's
  `libraryfolders.vdf`.
- **Version handling.** TFE (1.00-1.05) and TSE (1.05-1.10) build differences are
  not gated by a version attribute. They should be named feature flags in
  `game.toml` (the toggle item in `TODO.md`).
- **Session defaults** in `SessionProperties.cpp` (spawn invulnerability, credits
  and similar) can be a `[session]` table.

Waiting for scripting, by decision: level structure rules (`LevelIndexFromName`, the
level-name to map-bit mapping), the `_FixTextures*` / `MusicHolder` hacks in the
entity code, and the asset paths written into the `.es` files (about 5,900).
Scripting itself is planned in `TODO.md`. Native mod code stays disallowed.

## 5. Deferred minors

- `tools/check.sh` can `SKIP` a missing implemented flag; the required three should
  hard-fail.
- `Se1GameInfo.h` includes `CTString.h` where `Base.h` suffices.
- Strict system-install metadata names when `USE_SYSTEM_INSTALL` is used.
- Legacy packaging/CI (`cibuild.yml`, `build-linux*demo.sh`, `appimage/`,
  `templates/`, `debian/`, `flatpak/`, `man/`) still reference the removed `Sam*`
  trees and DirectX/GameAgent. Replace them with Nix rather than repairing them.
- Generators and readers in `Sources/Engine/Game/Se1Config.cpp` share a schema with
  no round-trip test; see the note in `TODO.md`.

## 6. Windows-only code

There is no Windows build path today. CMake never compiles `Engine/Base/Win32/*`, its
threaded build uses `UnixSynchronization.cpp` only (marked `#!! TODO Win32/Linux
case`), and its MSVC branch is untested ("I don't know if this will build with
MSVC"). The Visual Studio projects are gone. If Windows comes back, it should come
back through SDL2 like every other platform, which makes the following redundant:

| Item | Where | Replacement |
| --- | --- | --- |
| Native input, timer, threading | `Engine/Base/Win32/Win32{Input,Timer,Synchronization}.cpp` | The `Engine/Base/SDL/` versions that already exist |
| File system and module loading | `Win32FileSystem.cpp`, `Win32DynamicLoader.cpp` (plus the `Unix/` pair) | One portable version (`std::filesystem` + `SDL_LoadObject`) for every platform |
| DirectSound, EAX, `waveOut` | `Engine/Sound/SoundLibrary.cpp` (17 Windows-only sections), `Engine/Sound/eax.h` | SDL audio |
| IFeel force feedback | `Engine/Base/IFeel.*`; calls in `Engine.cpp`, `SoundLibrary.cpp`, `SeriousSam.cpp`, `Menu.cpp`, `MenuGadgets.cpp` and 18 `.es` files (the items, `Player`, `PlayerWeapons` and their TSE copies) | Nothing; it loads `Bin/ImmWrapper.dll` for Immersion's force-feedback mouse from around 2001 and can't load off Windows. SDL haptics if rumble is wanted. Removing the calls from `.es` code leaves class and property IDs alone |
| Multi-monitor workaround | `Engine/Graphics/MultiMonitor.cpp` | SDL display handling |
| `wgl` code, splash window, message boxes | `Gfx_OpenGL.cpp`, `SeriousSam/SplashScreen.cpp`, `Engine/Base/ErrorReporting.cpp` | SDL GL contexts, `SDL_ShowSimpleMessageBox` |
| `_MSC_VER` (120 files), `PLATFORM_WIN32` (60 files) | throughout | Mostly `#pragma` warnings and MSVC inline asm. Clean up once it's decided whether MSVC stays a compiler (MinGW or clang-cl avoid most of it) |
| `.rc`, `.rc2`, `.ico`, `.def` (62 files) | mostly the editors | Stay or go with the editors |

The MFC editors (`WorldEditor`, `Modeler`, `SeriousSkaStudio`, `EngineGui`,
`GameGUIMP`, `RCon`, `DecodeReport`, `LWSkaExporter`) are Windows-only by nature and
have no build path at all now. They need a port (see "Game-aware tools" in
`TODO.md`) before they run on anything we build.

## Done (out of the split set)

- Compile-time `FIRST_ENCOUNTER` removed everywhere; `GameMP/` renamed to `Game/`.
- Single `Sources/` tree; single `SE1` binary building **both** module sets.
- Runtime game selection (config tokens, `--game`, detection).
- Content VFS (`--folder`/`--gro`), TOML config, `autoexec`.
- NETRICSA preview models and per-level fixups moved to `games/**` data.
- UI colours, HUD asset paths, and the LCD cloud/grid moved to `games/**` presets.
- One HUD renderer for both games; the TSE `HUD.cpp` overlay is gone.
- The loading-screen map is drawn from `ui/map` data.
- GameSpy/GameAgent removed — multiplayer is direct-IP only.
- Direct3D/DirectX removed — graphics is SDL2 + OpenGL.
- Visual Studio project files removed — CMake is the only build path.
- `SE_VfsAddDir` skips symlinked directories and has a depth guard.
