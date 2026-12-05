# TODO — deferred work roadmap

Work explicitly **not** in the unified-engine MVP (see
[`FEATURES.md`](FEATURES.md)). Each group is intended to become its own design +
plan. Ordered by priority: what is broken first, then what unblocks other work, the
de-hardcoding, new features, and last what is out of our hands.

## Network consistency

- **CPUs without SSE2**, if a target needs them (32-bit x86 builds require SSE2): a
  build with x87 math set to round like SSE2, and a math-mode tag in the join check
  so it never meets an SSE2 build in a network game.
- **-ffast-math**, if multiplayer ever moves off lockstep.

## Entities superset merge

- **Merge the remaining shared classes into the base** (`tools/classify-entities.py`
  lists them; a new property that changes old levels at its default gets the old
  value through `CEntity::WasPropertyRead`):
  - different behaviour: the items (`Item` and its pickups: TSE also counts
    `m_bRespawn` as picked-once), `TouchField` (projectiles touch it), `Lightning` (no
    wait when the thunder delay is 0), `PlayerView` (camera distances): keep the old
    behaviour for the other game's levels (a saved flag set when a level lacks the new
    property, or a per-game toggle);
  - coupled: `Global` with `BasicEffects` and `BloodSpray` (their particle enums),
    `ParticlesHolder` (TSE's particles), `Switch` (TSE's `ModelHolder2`),
    `BlendController` (TSE's `GetWSC`);
  - large: `Player`, `PlayerWeapons`, `Projectile`, `EnemyBase`, `WorldBase`,
    `BasicEffects`, `Twister`, `ModelHolder2`, `MovingBrush`, `Camera` and the rest;
  - then the TSE-only classes, once what they derive from is one class.
  `EnemyRunInto`, `KeyItem` and `DoorController` stay overlays (their IDs differ).
- Shrinking overlays reduces both duplication and the per-game rebuild surface.

## Base test assets

- **Engine bundle: probably OK for non-branded resources, needs care for logos.** Croteam's
  official GPLv2 repo commits `SE1_10.gro` ("resources that allow you to freely use the
  engine…"), so redistributing it in our GPLv2 repo is likely fine for *copyright* — but
  GPLv2 is a software licence and art-under-GPL is ambiguous. The **Croteam / Serious Engine
  logos are trademarks** (copyright ≠ trademark; a logo can imply endorsement), and the
  bundle/intros may contain third-party publisher marks. So: don't bank on the logo — use a
  textual "built on Serious Engine" credit; prefer CC/original art for anything branded.
  The **retail** game data (`SE1_00.gro` etc.) still requires owning TFE/TSE.
- **Add CC-licensed assets** where the engine bundle lacks something (models, a small test
  map) so features can be exercised without the games and the base/`none` entities have
  assets.
- Lets `none` (and CI/smoke) run a real level built from base entities.
- **Make `games/base` a playable game**, enough that the smoke, demo and save tests
  can run on it in CI without the retail data.

## Save format

- Our own save format is done (see FEATURES.md). Still to do:
  - Bosses in the test demos: the arena (`TestArena`) spawns one of every regular enemy
    and skips the bosses (Devil, Summoner, Exotech Larva, Air Elemental, the lava
    Elemental, BigHead, Santa) for their health; add them later.

## Scripting

- **Base language: Lua, through sol2 (MIT, C++17).** It runs our own features and the
  de-hardcoding work. Lua is also what Serious Engine 3, 4 and the Fusion games use, so
  it's needed for compatibility anyway. Every language any SE game or fork used is
  meant to be supported eventually, as a compatibility layer on top:
  - SE1's console shell language, which stays as it is
  - Squirrel 3, from the Classics Patch
  - SE2's Macro
  - Revolution's BromScript: closed source, so study only its observable behaviour,
    never its code or assets
- **UI layouts in Lua.** The HUD and the button-list and option-form menus are done
  (see FEATURES.md). Left: UI Settings (its live preview stays a C++ widget), Select
  Players, the player profile and controls, and the special screens, which stay C++
  unless they turn out to be layouts.
- **Entities in Lua: what is left of ammo and weapons.** Ammo, weapons, projectiles and
  hooks are data (see FEATURES.md). Left:
  - The pickups' models (ammo packs) are still C++.
  - The minigun's spin is a generic spinning-weapon kind
    (`MiniGunSpinUp`/`MiniGunFire`/`MiniGunSpinDown`, driven by `spin_up_steps`,
    `shot_steps`, `smoke_steps`, ...), not steps.
  - The scoped shot (the sniper's imprecision and trail) is TSE's C++.
  - Level cannons and enemy projectile types keep their C++ numbers.
- **API surface.** Expose the Classics Patch API shape (the SE1 precedent) plus a
  BromScript-style `RegisterHook` entry point, with a minimal library set: Core,
  Shell, Timer, Message, World, Entities.

## HUD subsystem

- **Generalize the player → HUD connection, then move the HUD out of `Entities`.**
  Today `Player.es` calls `extern DrawHUD` (3 arguments in TFE, 4 in TSE) and the HUD
  reads `CPlayer`/`CPlayerWeapons` fields directly, with TSE-only ones behind
  `HudGameData.h`. Eventually the HUD renderer and a de-hardcoded player model
  (health, armour, ammo, weapons and powerups as data rather than per-game ES
  fields) should live in Engine/Game, with the entity module only feeding it state.
- **Weapon, ammo and powerup art belongs to their definitions.** When weapons, ammo
  and powerups are de-hardcoded into Lua + TOML, each definition should name its own
  HUD icon (and the weapon-row order), replacing the HUD preset's `w*`/`a*`/`powerup*`
  keys and the `HUD_InitWeaponTable` / `aiWeaponsRemap` tables.
- Presets ship **configuration only — never art** (no Croteam asset redistribution).

## Level fixups as data

- **Per-level TOML sidecars resolved through the VFS** (so mods can override), applied
  by a generic "apply fixups" pass.
- **Replace the hardcoded hacks:** `_FixTextures*`, `MusicHolder`, and the `Game.cpp`
  level special-cases.

## UI appearance presets

- **A `ui/menu` preset.** The cloud/grid collapse left the main menu as the last
  screen reading the game id: `CGame::LCDRenderMenuArt()` draws TSE's MenuBack plus
  four character portraits at hardcoded pixel offsets, and `LCDDrawPointer` uses the
  Win32 cursor in fullscreen. The menu's background composition (TFE parallax + grid +
  flat; TSE artwork only) is currently two thin wrappers that should become data.
- **Menu actions to write the UI picks.** The picks are already declared as
  `persistent` shell symbols next to the other options (`ui_strPresetHud`,
  `ui_strPresetConsole`, `ui_strPresetNetricsa`, `ui_strPresetLoading`,
  `ui_colHudMaster`), so `CGame::StorePersistentSymbols` saves them to
  `Scripts/PersistentSymbols.ini` and startup includes them back - no writer needed.
  What is missing is the menu side: setting them (via the shell, since the exe has no
  link-time link to the game module) and the colour picker that sets `ui_colHudMaster`.
- **Edit a preset's properties in place.** The menu can pick a preset and override one
  colour; overriding individual asset paths or cloud parameters needs a sub-screen
  that edits the preset's keys.
- **Retire `hud_bLegacyHUD`.** The legacy layout is now a preset (`TFE Legacy`,
  `TSE Legacy`); the shell symbol is still declared by both `Player.es` but nothing
  reads it.
- **Map level index as data.** `LevelIndexFromName` (LoadingHook.cpp) maps a level's
  file name to its map bit for both filename schemes; other SE1 games use other
  structures, so this waits for scripting rather than a TOML schema.

## Single game module + feature toggles

- **Merge `libGame` into one module** once entities are no longer compile-time (after the
  superset merge / data-driven entities): a single game module usable by base, Sam1 and
  TSE, with per-game behaviour chosen at runtime. The engine/exe/tools/shaders are already
  built once, unsuffixed. (Deferred because the game module references entity classes whose
  per-game definitions currently differ; unifying game before entities would mismatch.)
- **Version-locked features become toggleable.** Behaviour gated by game/version (TFE vs
  TSE) should be runtime-togglable — e.g. run TFE with a specific TSE feature enabled —
  and later de-hardcoded entirely (see HUD / level fixups).

## Version handling

- **TFE/TSE build/version attribute gating.** Parse the build/version (e.g. from the
  `Sam_Version.var` data) and gate level-name parsing and added entity/property
  behaviour on it, rather than assuming a single build per game.
- **Per-version overlays** (`Entities/Sam1/<GAME>/<ver>/`) to hold true version deltas.

## Content VFS: extension-agnostic lookup

- **References use the vanilla extension. The last source in load order wins,
  whatever its actual extension, as long as it's in the same format group.** If a
  level asks for `song1.ogg` and a later mod ships `song1.mp3`, the `.mp3` plays.
- **Format groups are hardcoded** to what the engine can decode, not configurable.
  Today: audio = `wav`, `ogg`, `mp3`. Textures and models get groups when a second
  decoder exists (only `.tex` and `.mdl` load now). An extension in no group matches
  exactly, as today.
- **Lookup.** `ExpandFilePath_read` (`Engine/Base/Stream.cpp`) resolves through one
  index keyed by the lower-case path without extension. The index holds
  (rank, actual extension) from every archive and folder and is built when the VFS is
  mounted. It also replaces `UNZIPGetFileIndex`, which scans every archive entry on
  each lookup. Highest rank wins. If one source has two candidates, the requested
  extension wins, then group order.
- **Loaders read the resolved name.** `fnmExpanded` carries the real extension.
  `CSoundDecoder` already checks it. `SoundData.cpp` tests the *requested* name to
  choose streaming, so it has to switch to the resolved one (a `.wav` effect
  replaced by a long `.ogg` must stream).
- **What stays exact:**
  - Writes (`EFP_WRITE`), savegames, screenshots.
  - Every stored reference: levels, saves and network messages keep the vanilla
    name, so a save made with a mod loads without it.
  - `MakeDirList`, which reports the vanilla name so a file isn't listed twice.
- **Content menu.** Conflicts compare by path without extension and show both names
  ("`song1.mp3` overrides `song1.ogg`").
- **Multiplayer file check.** It hashes the file actually used. That's correct as
  long as every player runs the same mods, which is required already.

## Level format

- **A new level package.** A zip/7z holding the level as JSON, a thumbnail image, and
  an optional `content/` folder that is loaded as an extra mod for that level only.
  This is also where new entity types, extra ammo types and new ids go (see Scripting).

## Sound

- **OpenAL Soft backend with EFX reverb.** The engine's sound is SDL only; the EAX
  reverb that the DirectSound path applied on Windows is gone. EAX is deprecated in
  favour of OpenAL's EFX, which OpenAL Soft (LGPL-2.1+, GPLv2-compatible) runs on
  every platform: add it as a sound system, map the levels' EAX environments
  (`sli_iEnvironmentType`/`sli_fEnvironmentSize`, `CSoundLibrary::SetEnvironment`) to
  EFX reverb presets, and pin an OpenAL Soft that still runs on Windows XP for that
  target (check which release last does).

## Music

- **ZMusic Lite** (LGPL-2.1, GPLv2-compatible) for MIDI, tracker and game-music
  formats.
  - **Lite vs full:** ZMusic's `source/CMakeLists.txt` builds two libraries from the
    same `zmusic-obj` sources. `zmusiclite` links only `fluidsynth` and compiles
    with `ZMUSIC_LITE=1`. That leaves out the `HAVE_*` synths listed in
    `source/zmusic/zmusic_internal.h`, with their licences:
    - `HAVE_GUS` (the internal TiMidity GUS player): "legally viable but not really
      useful"
    - `HAVE_TIMIDITY` (TiMidity++): GPL v2.0
    - `HAVE_OPL`, `HAVE_ADL`, `HAVE_OPN`: GPL v3.0
    - `HAVE_WILDMIDI`: LGPL v3.0

    The streamed formats are in both builds: DUMB and libxmp (MOD/XM/IT/S3M),
    game_music_emu (NSF/SPC/VGM and similar), libsndfile and mpg123.
  - **What Lite loses.** Nothing for the shipped games: SE1 music is OGG (libvorbis)
    and MP3 (amp11lib), and neither game ships MIDI. For mods:
    - MIDI still plays in Lite, through FluidSynth with a SoundFont (`.sf2`).
    - Lost: the FM-chip sound of MIDI. OPL (`oplsynth`) emulates the AdLib / Sound
      Blaster OPL2/OPL3 chip with Doom's GENMIDI bank. ADL (libADLMIDI) is a more
      accurate OPL3 MIDI player with many DOS game banks. OPN (libOPNMIDI) emulates
      the YM2612/YM2608, the Sega Genesis and PC-98 sound.
    - Lost: raw OPL captures (`.imf`, `.raw`, `.dro`). Nothing else plays these.
    - Lost: WildMidi, a GUS-patch MIDI player. FluidSynth and TiMidity cover what it
      does.
  - **What a GPLv2 engine can switch back on above Lite.** OPL, ADL and OPN (GPLv3)
    and WildMidi (LGPLv3) stay out, since neither licence can be linked into
    GPLv2-only code. Two can come back:
    - **`HAVE_GUS`**, the internal TiMidity GUS-patch player. GZDoom lists it as
      LGPL and ZMusic calls it "legally viable", so it's compatible.
    - **`HAVE_TIMIDITY`**, TiMidity++, marked GPL v2.0. Compatible either way, but
      check whether it's "v2 only" or "v2 or later" before shipping. That decides
      whether our combined binary stays GPLv2-only or could also be distributed
      under a later GPL.
    Building this needs a `zmusic` variant of our own: the Lite target with
    `HAVE_GUS` and `HAVE_TIMIDITY` defined, linking `timidity` and `timidityplus`.
  - **Roland SC-55 emulation:** ZMusic issue #94 asks to integrate jcmoyer's
    Nuked-SC55 fork, which has been GPL-2.0-or-later since commit `062ea49`. That's
    GPLv2-compatible for us even though it isn't LGPL, so it could be added next to
    Lite. It needs the user's own SC-55 ROMs.
  - The full build's GPLv3 and LGPLv3 parts can't be linked into this GPLv2-only
    engine.

## Editors in wxWidgets

- **WorldEditor gaps left by the port.** Full screen test play runs in a wx full
  screen frame and has only been tried on a private X server.
- **Windows build under Wine.** The MinGW build (the SDL/POSIX path) starts under
  Wine and `--print-game-info` works, but creating the OpenGL context failed under
  Wine on Xvfb, so rendering on Windows is unverified. The Nix Windows package (the
  game and the editors, with the DLLs they import) builds but has not been run on
  Windows.
- **A converter to SKA from glTF (and more).** SeriousSkaStudio works on SKA files
  that already exist (the ASCII `.am`/`.as`/`.aa` and their lists, and the binary
  files). New skinned meshes, skeletons and animations come from glTF first, through
  assimp (which reads its skins and animations), then the other formats assimp reads
  with skins (FBX, Collada). LightWave is not a source: `LWSkaExporter` (removed with
  NewTek's SDK) does not come back, and LightWave's weight maps and scenes are not
  read.
- **More 3D formats through assimp.** Model import and export (`CObject3D`) read
  LightWave objects (`.lwo`) with EditorKit's own reader, and 3D Studio (`.3ds`) and
  Wavefront `.obj` through assimp. assimp reads about 40 more (glTF, FBX, Collada,
  Blender, ...); turn them on in `nix/assimp.nix` and the import filters, and check
  that each one's axes, units, UVs and per-frame meshes come through right.

## Other ports

- **Pandora / Pyra** (the OpenPandora handhelds): a tier 3 or 4 port, low priority;
  no hardware to test on.

## Revolution support

- **Game profile + overlays.** Add a `Revolution` game profile (`games/Sam1/Revolution/`)
  and the `Sources/**/Sam1/Revolution/` overlay layers, so the single binary selects it
  like TFE/TSE. Include its build/version detection.
- **Revolution theme compatibility.** Parse/apply the Revolution UI theme formats
  (`.des` / `.ini` / `.tbn`) through the HUD/NETRICSA/console preset system.
- **Study BromScript.** Revolution's scripting language is closed-source; study its
  observable behaviour for API shape only. **Do not reuse its code or assets.**

## Platform layer

- **Platform backends, as ScummVM has them.** A thin interface for what the engine
  takes from SDL (window and GL context, input, audio, timing, paths, message boxes),
  grown from `Engine/Base/SDL` and `Engine/Graphics/SDL`, with a backend per runtime:
  SDL3 for current systems, SDL2 where SDL3 doesn't run (Windows XP: SDL3 needs
  Windows 7), and a console SDK's own where a port needs it.
- **The SDL3 backend.** The engine uses SDL2's API (27 files, about 165 functions),
  which runs on SDL3 through sdl2-compat in the Nix builds; port it to SDL3's (SDL's
  migration guide and rename script), keeping SDL2 for XP.

## Build, packaging and CI

- **Icons.** SE1, the editors and the packages use a plain-text placeholder
  (`packaging/linux/io.github.monyarm.SE1.svg`); the Windows executables and the
  macOS apps have none.
- **Code signing**: SignPath.io (free for open source) for the Windows executables;
  the macOS apps are only ad-hoc signed.
- **Flatpak** (Flathub), with the same desktop and AppStream files.
- **Check the packages nobody here can run**: the macOS `.dmg`, the BSD and Gentoo
  recipes and the Homebrew cask and Scoop manifest, and the Windows XP zip on real XP
  (CI compares its system imports with `tools/xp-imports.txt`, which catches a function
  from a newer Windows creeping in, not a wrong one going missing).
- **Unit tests on more targets**: aarch64-freebsd (an emulated VM, slow), and Android
  once that port is in.
- **CI caching**: nothing to configure while the released closures stay pinned — Cachix
  collects unpinned paths by least-recent use only when the account reaches its storage
  limit, and a retained pin protects a release's whole runtime closure. Revisit if the
  account starts hitting the limit (the cross editors' wxWidgets builds are the bulk).
- **Ogg in the smoke tests.** The engine loads libvorbisfile at runtime, and the test
  environment has none on its library path, so every smoke run has Ogg playback off
  (the packages carry it in `lib/se1/`). The tests should find that copy.
- **e2k (Elbrus).** The upstream ifdefs stay but are untested: the only compiler is
  MCST's proprietary LCC, and nixpkgs has no e2k toolchain. Look into whether it can
  be built or tested at all.

## Small items

Quick fixes that can go in at any time, most of them from the MVP reviews.

- **Printf-style functions as variadic templates.** Passing a `CTString`/`CTFileName`
  through `...` is undefined behaviour (clang refuses it; GCC compiles it). Turn
  `CTString::PrintF`/`ScanF` and its formatting constructor, `CPrintF`, `ThrowF_t`,
  `FatalError`, `WarningMessage`, `InfoMessage`, `YesNoMessage`, `CShell::ErrorF`,
  `CTStream::Throw_t`/`FPrintF_t` and SkaStudio's `NotificationMessage`/`ErrorMessage`
  into `template<class... A>` wrappers that convert those arguments to `const char *`
  and call the existing body (renamed `..._v`; `FPrintF_t`'s stays virtual), so no
  call needs a cast. Code that takes one's address uses the `_v` name; direct
  `sprintf`/`printf`/`wxString::Format` calls keep their casts.

- `--print-game-info` positional-path handling: detection honours `--folder` but not a
  bare positional path.
- Strict **install metadata names** when a system install is used.
- `sys_strModExt` snapshot vs `_strModExt`: the shell symbol is captured before the
  profile-driven `_strModExt` is applied, so it can go stale.
- **Steam/GOG install auto-detect**: default is currently `--folder` else cwd; add
  auto-detection of the standard install locations.
- Cleanup: `XPLUS` configure-time `.es` copy can dirty frozen overlay `.es`;
  `Se1GameInfo.h` should include `Engine/Base/Base.h` not `CTString.h`.

- **UI Settings "Show Weapon" preview.** `hud_bShowWeapon` hides the first-person
  weapon, which only exists in a running level; the HUD preview has no world to draw
  it in, so the toggle changes nothing there.
- **Stricter `[game.<name>]` validation** (required keys, bad values, duplicate ids).
- **Replace `Sources/cmake/FindSDL2.cmake`** (Kitware, BSD-3-Clause) with SDL2's own
  CMake config (`find_package(SDL2 CONFIG)`, `SDL2::SDL2`), so the last BSD file in
  the repository goes.

## Demo replay fidelity

- **Retail demos don't replay faithfully on this fork.** `.dem` files recorded by the
  retail (DirectX) build **desync** on the SDL2/OpenGL fork — on **both** TFE and TSE, and
  also on the pre-merge fork (`3bc0196`) build, so it is an engine-level divergence, not
  the source unification. Investigate the mismatches (timer, RNG / network determinism,
  entity behaviour) and make demo playback exact **if possible**; until then demos are not
  a correctness oracle.
- Consequence: `tools/check.sh` runs our own demos (`tools/demos/`, recorded on this
  fork) instead; `tools/smoke.sh` still plays any `[demo]` for observation.

## Licensing

- **Ask Croteam for an "or later" grant.** Their source headers say "version 2 of the
  GNU General Public License" with no "or any later version", so the engine is
  GPLv2-only and no part of it can be relicensed as GPLv3 (the "later version" text in
  `licenses/GPL-2.0.txt` is the GPL's own §9 and its "How to Apply" template, not a grant). A grant
  from Croteam would allow GPLv3 parts and GPLv3 dependencies.
