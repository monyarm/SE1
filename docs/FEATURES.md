# Features

What this fork adds, what it inherits, and what it removed. Every project named here
is catalogued in [`CORPUS.md`](CORPUS.md), games and builds in [`GAMES.md`](GAMES.md).
Deferred work is in [`TODO.md`](TODO.md), fixed defects in [`BUGFIX.md`](BUGFIX.md).

Our base is [**tx00100xt/SeriousSamClassic**](https://github.com/tx00100xt/SeriousSamClassic)
(SDL2, GPLv2 SE 1.10). We inherit everything it does unless it is listed under
**Removed**.

Types: `Architecture` · `Content` · `Dehardcoding` · `Config` · `UI` · `Platform` ·
`Network` · `Sound` · `Input` · `Tooling`. `Dehardcoding` marks values that used to be
compiled in and are now game data; `UI` marks new or changed screens and widgets.

## Ours

One `SE1` binary runs any SE1-family game, picked at startup from a profile defined in
config.

| Type | Feature | Details |
| --- | --- | --- |
| Architecture | Unified tree and binary | `SamTFE/Sources` and `SamTSE/Sources` are one `Sources/`. Per-game code is a file-level overlay (`Entities/` ← `Entities/Sam1/` ← `Entities/Sam1/TSE/`), and each `.es` is ECC-compiled once, into the module that owns it. Only `libEntities{TFE,TSE}` and `libGame{TFE,TSE}` are built per game; the engine, `SE1`, `libShaders` and the tools are built once. Game differences branch at runtime on `Se1GameInfo`. No game name is special-cased in C++, and `FIRST_ENCOUNTER` is gone |
| Architecture | Runtime game selection | A positional name is a game from the user config, `[game.<name>]` (an install: its `type`, data `folders` in load order, `gro` archives, its own settings); `--game <type>` is the game type, a shipped `[type.<type>]`. With neither, each type's markers (`modext` in `ModEXT.txt`, `data_test_file`) are scored against the install; no match or a tie asks for `--game` instead of guessing. SE1 and the tools share it (`Se1Startup`) |
| Architecture | Frozen serializer IDs | Entity classIDs, property IDs and state codes are stored in levels and savegames, so they can never change: the gate checks them, state codes with the procedure each runs, against the original layout (`tools/golden-ids.py`, `tools/golden-ids.txt`). A property whose data moved elsewhere can be retired (old content still loads through `CEntity::GetRetiredProperty`), and a removed procedure's codes stay reserved (`retired N Target;` in ECC) |
| Content | Content VFS | An ordered stack where the last source wins. `--folder <dir>` adds the folder's `*.gro` files (recursively), then the folder's loose files, which are looked up case-insensitively. `--gro <file>` adds one archive. As upstream does, a folder's loose files beat its own archives unless `fil_bPreferZips` is set |
| Content | Content menu | `MODS` on the main menu lists the archive and folder sources in load order, like a mod manager: <ul><li>**Base Game** is one fixed row at the top. It holds the game's own archives (`base_gro`) and the install's loose files.</li><li>Enter toggles a row. Shift+Up/Down or MOVE UP/DOWN moves it.</li><li>Insert adds a named separator. Enter or F2 renames it, Del removes it.</li><li>Symbols at the right of each row: + overrides, - overridden, ± both, a crossed box when everything it holds is overridden, an empty box when it is off and its contents are unknown.</li><li>The focused row lights the rows it overrides in green and the rows that override it in red. The right column lists the files involved.</li><li>APPLY saves `~/.config/SE1/<game>-content.toml`, separators included, and restarts with the same arguments. Sources the file doesn't know are added at the end.</li><li>A usage guide opens on the first visit (`sam_bContentGuideShown`), and F1 or HELP reopens it.</li><li>Legacy `Mods/` total conversions are under TOTAL CONVERSIONS.</li></ul> |
| Dehardcoding | Game data files | `games/base/` and `games/Sam1/{TFE,TSE}/game.toml`, where a `fallbacks` list lets TSE use TFE's data. The data files cover: <ul><li>`base_gro`, the game's own archives</li><li>`auto_demos`, the demo pattern for the title loop</li><li>`intro_level`, which is no longer a persistent setting, so an old save can't override it</li><li>NETRICSA preview models (`netricsa/models/`)</li><li>per-level fixups (`fixups.toml`)</li><li>the credits preset (`ui/credits`): the story scroll, end credits and quit-screen text files, plus their speeds, line height, colour, starfield and music</li></ul>All of these used to be compiled-in tables |
| Dehardcoding | Appearance presets | Each screen has presets in `games/Sam1/<GAME>/ui/<screen>/` with its colours, art and layout. A preset can build on another (`base =`), and a `pattern` names its art, with the exceptions listed. A preset is named after its file. A screen with no preset set in `game.toml` uses the one named after the game, or after the nearest game in `fallbacks`, so TSE can also use TFE's presets. One HUD renderer draws every HUD preset (TFE, TSE and their Legacy variants) in either game. The loading map is a `ui/map` preset. Backgrounds are named lists of layers (`[[background.screen]]`, `panel`, `image`, and in `ui/menu` also `popup` and `model`). Each layer has a texture with stretch, offset, sine drift, tint and alpha. A NETRICSA preset also sets its panel grid (`[grid]`) and model-floor tint (`[floor]`) |
| Architecture | Lua runtime | One sandboxed Lua 5.1 VM in the engine: LuaJIT, or the vendored PUC Lua 5.1.5 where LuaJIT is missing, with sol2 bindings. Scripts can't tell which VM runs them. They get no `io`, `os`, `debug`, `package` or `jit`, and no code loading except `require`. They are found through the content VFS first, so mods ship and override Lua, then in the game's `games/` data. The engine bindings `cvar`, `setcvar` (the `user` shell symbols the console offers), `tr`, `print` and `game` are in `se` and also global. `--lua-selftest` checks the sandbox |
| Config | TOML config | `~/.config/SE1/config.toml` and `<game>.toml` sit on top of the shipped `games/**`. Self-check flags `--print-game-info`, `--list-content` and `--dump-config` print their state and exit before engine init |
| Config | Settings persistence | Every `persistent` shell symbol, which covers all menu options, is saved to one text file, `Scripts/PersistentSymbols.ini`, on every platform. The Win32 registry backend is gone |
| Dehardcoding | HUD layout in Lua | Each HUD preset's `ui/hud/<preset>.lua` lays the HUD out and builds its blocks (health, armor, weapon and ammo, the ammo list, powerups, the weapon-change row, oxygen and boss bars, score, high score, messages) from C++ primitives; the four shipped presets share `games/base/ui/hud/classic.lua` and draw exactly what the C++ HUD drew. A mod can ship its own script for a preset, and `ui_bPreviewFreeze` pins the preview's clock so a HUD can be compared pixel for pixel |
| Dehardcoding | Ammo in Lua | `games/Sam1/ammo/<name>.lua`, a file per ammo type with TSE's layer on top, defines the ammo types (most a player carries, mana value, name, take-ammo bit) and the ammo pickups (what each gives); pickups and limits read it, so a mod rebalances ammo with a script. Every existing entry keeps its old number. Lua gives the same result on every machine (`pairs` in sorted order, one `math.random` for both VMs), and a checksum of the loaded data joins the network file check, so a client with different ammo data is refused at join. The player's ammo and ammo packs are saved by type name, so a mod's ammo type needs no C++; old levels load through each pack's old property numbers (`old_pack`). The WorldEditor lists a pack's amount of each type next to its properties and edits them the same way (an entity's data fields, `CEntity::GetDataField`). |
| Dehardcoding | Weapons in Lua | `games/Sam1/weapons/<name>.lua`, a file per weapon with a layer per game (a mod adds or takes one out by file), defines each weapon's id, pickup, pickup message and Netricsa message, ammo type and starting ammo, the number-key slots (strongest first, the key flips between them), the next/previous order, what to switch to when out of ammo, and the HUD icon of each weapon and ammo type with the ammo list's order, each weapon's view-model placement and firing source, and the hitscan weapons' firing numbers (range, damage, pellets, spread, melee reach, sniper zoom), per game mode where they differ; picking up, selecting and giving weapons, and the HUD's ammo list and weapon row, read it. Firing, models and animations stay C++. Its checksum joins the network file check like the ammo data `projectiles.lua` holds the numbers of their projectiles (rocket, grenade, flame, laser bolt, a player's cannonball). A mod's `hooks.lua` can change pickups (`on_pickup`), shots (`on_fire`) and damage players deal or take (`on_damage`), in step on every machine. A weapon can also be described in full (view and third-person models by path from the installed game, animations by name, a list of fire steps), with no C++ of its own; every stock weapon works that way. |
| Dehardcoding | Menus in Lua | The main, single-player, new game, network, split-screen, options, in-game, join, server address, start server, start split screen, audio and video menus are `games/**/ui/menus/<name>.lua` scripts, and their C++ is gone. A menu's items are keyed by name with an `order`: buttons, labels, choices, sliders and text fields, each with `get`/`on_change` and `enabled`/`visible` that can be functions. Actions are functions, written in Lua or calling a C++ one from `actions`. A script extends the version under it with `super()`: Sam1's difficulties, Serious and Mental, are a layer over the engine's in `difficulties.lua`, and a mod can change one menu item the same way. TRAINING is hidden unless a mod shows it, as it always was. The special screens (content, model picker, load/save, levels, controls, high scores, player profile, UI Settings) stay C++ |
| Architecture | Own saves and demos | Saves, demos and network joins store properties by member name and state frames by procedure, so code can change under a save: an unchanged frame resumes exactly, a changed one restarts its procedure. Original saves and demos are refused; original levels still load. A save holds copies of its gameplay scripts and level. Demos and saves record behaviour (every player, enemy, projectile and item, and every damage done) and playback or loading compares, naming the first difference; `tools/demos/se1-{tfe,tse}.dem` and `tools/save-test.sh` run in the gate |
| UI | Live preset preview | Options > UI Settings lists the HUD and NETRICSA presets and previews them live: <ul><li>The HUD is drawn by the real `DrawHUD` with a stand-in player that shows every widget: the weapon row, unread messages sliding in, the enemy-counter bar, and TSE's bombs and powerups.</li><li>NETRICSA is drawn by the game's own screen code with a real entry, the Kamikaze.</li></ul>Presets whose art this game lacks are listed but can't be selected. Tab, or `+ui_preview <screen>[:<preset>]`, shows the preview full-window |
| UI | Player model picker | CHOOSE MODEL in the player profile also works in single player (upstream offers it only in multiplayer). It lists every `.amc` in `Models/Player` and `ModelsMP/Player` by the name inside the file, with a large live render of the pointed-at model. The model in use is boxed and marked `(current)`. The choice applies to the running player at once and is saved in `Players/PlayerN.plr` |
| UI | NETRICSA smooth animation | `gam_bSmoothComputerModels`: the model clock starts at the first NETRICSA frame, so models don't step once float precision runs out after a long uptime |
| UI | HUD messages above powerups | `hud_bMessagesAbovePowerups` moves the unread-messages box above the powerup row, which upstream's box covers. Off by default, which keeps upstream's behaviour |
| UI | Centred HUD bars and message slide | The oxygen and boss bars are centred; upstream draws them 6-7 units left of centre, and `hud_bOldBarPositions` brings that back. The new-message box slides to the middle at any HUD size, not a fixed distance |
| Platform | Symlink-tolerant launch | The data directory is found from the path `SE1` was started by, so a symlinked `SE1` finds its game |
| Network | Dedicated server mode | `SE1 --dedicated <config>` runs a server with no window, sound or input, for whichever game the profile resolves, with the same content stack as a normal run. It replaces the separate `DedicatedServer` executable, which hardcoded TFE's names and module paths |
| Input | Gamepad rumble | The named feedback effects Croteam wrote for iFeel mice (weapons, pickups, wounds, menu clicks) rumble any SDL gamepad or joystick with motors; `rumble.lua` gives each effect's strength and length, `inp_fRumbleGain` scales it, and Controls has an ENABLE RUMBLE switch |
| Tooling | Build-id version | The in-game version shows the commit date, the short hash and the running game's build. The id is read at runtime (`$SE1_BUILD_ID`, set by the Nix wrapper), so a new commit rebuilds nothing |
| Tooling | Editors on wxWidgets 3.3 | The MFC editors (WorldEditor with the GameGUI dialogs built in, the Modeler, SeriousSkaStudio, RCon and the old EngineGui dialogs) are ported to wxWidgets on `Sources/Tools/EditorKit`, so they build on Linux, the BSDs, macOS and Windows 7 and newer (MinGW). The WorldEditor plays the level in its view (test play) and flies through it with the engine's own input, which an editor feeds from its window (the engine's host input mode). What EditorKit gives every editor: <ul><li>The same command line as `SE1`: a positional install, `--game <type>`, `--folder`/`--gro`, so an editor sees the base game and the mods a level uses in the game's load order. What it writes goes into the last `--folder`, the mod being edited</li><li>The engine renders into the editor's GL views through host surfaces, all on one shared context</li><li>A file requester over the merged content, archives included, with thumbnails, returning game-relative paths; a Content dialog that reorders and turns off content as the game's content menu does</li><li>Docking panes and toolbars (AUI) whose layout is kept, and preferences in `editors.toml` in the config directory instead of the registry</li><li>`--version`, and `--self-test`: start, render every view, check it, save and reload what was opened (into a scratch folder only), quit with a status</li></ul> |
| Tooling | 3D import for models | Model scripts (`.scr`) build their frames from LightWave objects, read by EditorKit's own reader with the file's point order (frames and `DEFINE_MAPPING` need it), and from Wavefront `.obj` and 3D Studio `.3ds` through assimp. LightWave is deprecated: plain meshes only, for the existing scripts; new formats (glTF first) are to come through assimp |
| Tooling | Nix build in parts | `flake.nix` builds `ecc`, the engine, the game modules, the executable, the tools, the editors and the `games/` data as separate derivations, each from only the files it compiles, so an edit rebuilds only what depends on it. Cross targets: Windows (ucrt64, and XP through i686 msvcrt), Linux i686, armv7l, riscv64, loongarch64, ppc64le and mipsel, FreeBSD, NetBSD and OpenBSD. CI fills the `se1` Cachix cache, which `nix build` can fetch from |
| Tooling | Tests and CI | The checks are CTest tests by label: `lint` (Lua format and lint, UI data, no game names in code), `source` (frozen IDs), `binary` (`SE1`'s self-checks, an offscreen render), `editors` (each editor's self-test on a private X server) and `data` (smoke runs, our demos and saves, and the editors on each installed game's content, such as Croteam's HeadMan tutorial built by the Modeler). Those needing no game are also flake checks. CI builds every output the cache lacks, one job each, and zips each target; a `v*` tag publishes them |
| Platform | Identical floats on every compiler | Lockstep multiplayer and the demo and save checks need bit-equal simulation, so `-ffast-math` and FMA contraction are off; `-O3 -fno-math-errno -fno-trapping-math` keep the speed. the GCC 16 Nix build plays demos recorded with GCC 15 in step |
| Platform | Host GL surfaces and work canvases | The engine can draw into a GL context its host owns (an editor's view). Offscreen work canvases are framebuffer objects on every platform; `SE1 --render-selftest` renders into two and reads them back. Every viewport switch makes that viewport current, so a second window no longer draws into the first |
| Sound | MP3 through libmpg123 | MP3 music is decoded by the system's libmpg123, straight from the archive like Ogg |
| Tooling | Depend everywhere | The dependency lister builds on every platform and has a test |

## Inherited

| Type | Feature | Source | Notes |
| --- | --- | --- | --- |
| Platform | SDL2 backend | `tx00100xt/SeriousSamClassic` | Video, input and audio; replaced the Windows-only DirectX path |
| Platform | Cross-platform | `tx00100xt/SeriousSamClassic` | Linux, the BSDs, macOS and Raspberry Pi. CMake build, 64-bit, and a `USE_ASM` toggle for 32-bit |
| UI | Wide aspect ratios | `tx00100xt/SeriousSamClassic` | 16:9, 16:10 and 21:9 in the menu, NETRICSA, fonts, HUD, weapon position and FOV |
| Platform | Window modes | `tx00100xt/SeriousSamClassic` | Borderless as well as fullscreen |
| UI | NETRICSA large font | `tx00100xt/SeriousSamClassic` | `gam_bBigComputerFont`, for high resolutions. We turn it off by default (the original small font) and add a UI Settings row |
| UI | Legacy HUD | `tx00100xt/SeriousSamClassic` | The classic sizing and spacing. Here it is the `TFE Legacy` and `TSE Legacy` HUD presets |
| UI | HUD options | `tx00100xt/SeriousSamClassic` | `hud_bShowKills`, `hud_bShowPing` |
| Content | Mod launching | `tx00100xt/SeriousSamClassic` | Mods launch from the game menu, and the server query reports the active mod |
| Network | Direct-IP multiplayer | `tx00100xt/SeriousSamClassic` | Host and join by address, with the base's prediction and connection fixes |
| Platform | Timing and audio | `tx00100xt/SeriousSamClassic` | An RDTSC-based precise timer, which fixes speed errors from CPU p-state changes, and 64-bit stereo output |
| Platform | Cyrillic resources | `tx00100xt/SeriousSamClassic` | Windows-1251 ↔ UTF-8 conversion for filenames and the window title |
| Content | Community-mod support | `tx00100xt/SeriousSamClassic` | Packaged support for Xplus and Alpha Remake |

The editors' MFC code, ECC and the small tools come from Croteam through the base;
the editor port, the build, tests, CI and packaging are ours (above).
[`AGENTS.md`](../AGENTS.md) covers the build path, and [`TODO.md`](TODO.md) the tool and
packaging work still to do.

## Removed

| Type | Feature | Notes |
| --- | --- | --- |
| Network | GameSpy / GameAgent | The master-server heartbeat and the in-game server browser are gone. The server-enumeration toggle is still in the menu but does nothing. Multiplayer is direct-IP only; the network engine and session code are unchanged |
| Platform | Direct3D backend | The `Gfx_Direct3D*` backends, the Windows DX adapter and the DX8/DX9 Windows build paths are gone. Graphics is SDL2 + OpenGL; Vulkan will be a separate backend |
| Platform | MSVC and Win32-only code | The `_MSC_VER` branches and MSVC inline assembly, crash dumps (DbgHelp), MultiMonitor and `Engine/Base/Win32`. Windows builds use MinGW and the same SDL2/POSIX code as the other platforms (`PLATFORM_UNIX` with `PLATFORM_MINGW`; `Engine/Base/PosixCompat.h` fills in the POSIX calls MinGW lacks) |
| Sound | WaveOut, DirectSound and EAX | Sound is SDL on every platform; the sound-system option picks an SDL audio driver (`snd_strDriver`). Reverb is to come back through OpenAL EFX |
| Content | CD path | `+cdpath` and the data-on-CD lookups; the content VFS covers other locations |
| Tooling | DedicatedServer executable | It is `SE1 --dedicated <config>` now |
| Tooling | Visual Studio projects | The `.sln`, `.vcxproj` (with `.filters` and `.user`) and `.dsw` files are gone. They still named the deleted `SamTFE`/`SamTSE` trees, and CMake is the only build path |
| Tooling | Upstream packaging | AppImage, Debian, flatpak, the man pages, the run and build scripts and the old CI named the deleted `Sam*` trees and were broken. Nix builds everything now; distro packages are to come back built from it |
| Tooling | LightWave SKA exporter | `LWSkaExporter` was a LightWave plugin built on NewTek's SDK, which carries no licence grant. It does not come back: new SKA models are to be converted from glTF and other formats assimp reads |
| Tooling | DecodeReport | It decoded MSVC crash reports with MSVC map files, which nothing makes now |
| Sound | amp11lib | The bundled 2001 MP3 decoder; libmpg123 replaces it |
| Platform | Vendored system libraries | The vendored SDL2 and libogg/libvorbis headers; they come from the system, as zlib, libmpg123, wxWidgets and assimp do |

## Planned from other forks

| Type | Feature | Source | Status |
| --- | --- | --- | --- |
| Platform | Vulkan renderer | `sultim-t/Serious-Engine-Vk`, `tx00100xt/SeriousSamClassic-VK` | planned |
| Platform | Ray-traced renderer | `sultim-t/Serious-Engine-RT` | planned |
| Platform | Shader-based multi-texturing | `darkoffalex/brutal-engine` | planned |
| Platform | Console and handheld ports | Switch (`fgsfdsfgs`), Android (`Skyrimus`, `aarcangeli`), iOS (`CodeWriter-Jay`, `arjunkl`), PS Vita (`efimandreev0`), Emscripten (`ololoken`, `martinmullins`) | planned |
| Platform | ARM / OpenPandora tuning | `ptitSeb/Serious-Engine` | planned |
| Tooling | Editor work | Serious Editor EX (`SeriousAlexej`), 64-bit WorldEditor (`SamClassicPatch`) | planned |
| Tooling | Patch and mod tooling | Runtime injection plugins (`SamClassicPatch`, `DreamyCecil/SE1-Injector`), mod SDK (`SE1-ModSDK`), cross-version ECC (`SE1-ECC`) | planned |
| Tooling | Engine API bindings | C/C++ bindings (`SeriousAlexej/SeriousEngineCAPI`, `SeriousEngineCppAPI`) | planned |
| Tooling | Format tooling | `.gro` / `.ska` / `.tex` converters (`DreamyCecil/DreamyGRO`, `SeriousSkaConverter`, `purifetchi/SS1TexConverter`, `zcaliptium/Serious-Engine-Formats`) | planned |
| Tooling | Static-library / symbol data | `DreamyCecil/SE1-StaticLibrariesForGames`, `SE1-LibrarySymbolDifferences` | planned (data only) |

## Planned from later Sam titles

File formats and entity systems from Serious Engine 2/3/4 and The Next Encounter: SE2
metadata, SE4 containers and their `.tex` variants, entity and gameplay systems, a
modern renderer with aspect/UI handling, and TNE formats with tooling. All of it is
**planned**; [`TODO.md`](TODO.md) says what this fork intends to take and in what order.
