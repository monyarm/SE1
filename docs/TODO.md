# TODO — deferred work roadmap

Work explicitly **not** in the unified-engine MVP (see
[`FEATURES.md`](FEATURES.md)). Each group is intended to become its own design +
plan. Ordered roughly by the recommended implementation sequence.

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
  - **WorldEditor is broken for ammo packs** until the dehardcoding is finished:
    their per-type amounts have no static properties for its property sheet to edit,
    and saving extra types into levels waits for the new level format. Editor support
    (data-driven editable fields) is delegated to the editor work below.
  - The minigun's spin is a generic spinning-weapon kind
    (`MiniGunSpinUp`/`MiniGunFire`/`MiniGunSpinDown`, driven by `spin_up_steps`,
    `shot_steps`, `smoke_steps`, ...), not steps.
  - The scoped shot (the sniper's imprecision and trail) is TSE's C++.
  - Level cannons and enemy projectile types keep their C++ numbers.
  - Hooks' code is not in the network checksum (only which hooks exist): the mod-list
    check (see Network consistency) has to cover that.
- **API surface.** Expose the Classics Patch API shape (the SE1 precedent) plus a
  BromScript-style `RegisterHook` entry point, with a minimal library set: Core,
  Shell, Timer, Message, World, Entities.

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

## Sound

- **OpenAL Soft backend with EFX reverb.** The engine's sound is SDL only; the EAX
  reverb that the DirectSound path applied on Windows is gone. EAX is deprecated in
  favour of OpenAL's EFX, which OpenAL Soft (LGPL-2.1+, GPLv2-compatible) runs on
  every platform: add it as a sound system, map the levels' EAX environments
  (`sli_iEnvironmentType`/`sli_fEnvironmentSize`, `CSoundLibrary::SetEnvironment`) to
  EFX reverb presets, and pin an OpenAL Soft that still runs on Windows XP for that
  target (check which release last does).

## Revolution support

- **Game profile + overlays.** Add a `Revolution` game profile (`games/Sam1/Revolution/`)
  and the `Sources/**/Sam1/Revolution/` overlay layers, so the single binary selects it
  like TFE/TSE. Include its build/version detection.
- **Revolution theme compatibility.** Parse/apply the Revolution UI theme formats
  (`.des` / `.ini` / `.tbn`) through the HUD/NETRICSA/console preset system.
- **Study BromScript.** Revolution's scripting language is closed-source; study its
  observable behaviour for API shape only. **Do not reuse its code or assets.**

## Entities superset merge

- **Reconcile the divergent `.es` classes into the base.** The TSE overlay currently
  duplicates the whole entity set. Work the ~89 classes that genuinely differ back into
  the shared base (`Entities/` ← `Entities/Sam1/` ← `…/<GAME>`), leaving only true
  per-game/version deltas in overlays. Frozen class IDs and property IDs must be
  preserved (serialized into worlds/saves/network).
- Shrinking overlays reduces both duplication and the per-game rebuild surface.

## Save format

- Our own save format is done (see FEATURES.md). Still to do:
  - Bosses in the test demos: the arena (`TestArena`) spawns one of every regular enemy
    and skips the bosses (Devil, Summoner, Exotech Larva, Air Elemental, the lava
    Elemental, BigHead, Santa) for their health; add them later.

## Single game module + feature toggles

- **Merge `libGame` into one module** once entities are no longer compile-time (after the
  superset merge / data-driven entities): a single game module usable by base, Sam1 and
  TSE, with per-game behaviour chosen at runtime. The engine/exe/tools/shaders are already
  built once, unsuffixed. (Deferred because the game module references entity classes whose
  per-game definitions currently differ; unifying game before entities would mismatch.)
- **Version-locked features become toggleable.** Behaviour gated by game/version (TFE vs
  TSE) should be runtime-togglable — e.g. run TFE with a specific TSE feature enabled —
  and later de-hardcoded entirely (see HUD / level fixups).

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

## Game-aware tools

- **WorldEditor / Modeler / SkaStudio / ECC should select the game via the profile**
  (runtime `Se1GameInfo`) instead of being bound to one game tree at build time.
- **Round-trip check for the generated data schemas in `tools/check.sh`.** The
  generators (`extract-compmodels.py`, …) and their C++ readers in
  `Sources/Engine/Game/Se1Config.cpp` are two halves of one schema with no test between
  them, so a key rename silently yields default values instead of an error (this already
  cost one debugging round on the CompModels `placement` table). Parse the generated
  TOML and compare against the source data it was extracted from.

## Build, packaging and CI

- **Nix flake.** `packages` and `checks` for Linux and macOS (x86_64, aarch64), and
  `legacyPackages.<system>.cross.<target>` for every other supported platform: Windows
  (MinGW + SDL2), Linux i686, armv7l, riscv64, loongarch64, ppc64le and mipsel,
  FreeBSD, NetBSD and OpenBSD. A target is a nixpkgs cross system or a custom
  toolchain plus SDL port, so the Vita and Switch forks plug in as new targets when
  they are merged. CMake stays the build system.
- **Distro packaging** (AppImage, flatpak, a desktop file and icons) built from the
  Nix package; the old upstream packaging is gone.
- **Ogg in the smoke tests.** The engine loads libvorbisfile at runtime, and the test
  environment has none on its library path, so every smoke run has Ogg playback off.
  The Nix wrapper puts it on the path; the tests should run the wrapped build.
- **Tests in CTest.** Each check (self-check flags, golden IDs, Lua lint, smoke, demo,
  save and HUD tests) becomes a labelled CTest test; the tests that need retail game
  data skip without it. `tools/check.sh` becomes a thin wrapper.
- **Nix CI.** GitHub Actions: `nix-eval-jobs` builds the matrix from the flake outputs
  (skipping what is already cached), one build job per output, the `se1` Cachix cache,
  a results job naming the outputs that failed, and an artifact per target (a tag
  makes a release). The smoke, demo and save tests stay out of CI until it can reach
  the game data, or until `games/base` is playable (see Base test assets).
- **No retro toolchains.** C++17 is required and MSVC is not a target, which drops VS6
  and Win95/98 builds.
- **e2k (Elbrus).** The upstream ifdefs stay but are untested: the only compiler is
  MCST's proprietary LCC, and nixpkgs has no e2k toolchain. Look into whether it can
  be built or tested at all.
- Non-portable build-dir include alias for the `EntitiesMP/` prefix (Task 6) must be
  replaced for Windows.

## Editors in wxWidgets

- **Port the editors to wxWidgets 3.3.** WorldEditor, Modeler, SeriousSkaStudio,
  EngineGui, GameGUIMP and RCon are MFC, Windows-only and unbuilt; they move onto
  `Sources/Tools/EditorKit` (CMake/Nix part `editors`) so they build on every platform
  and in CI (Windows 7 and newer for the editors; the game keeps XP). Done: RCon,
  EngineGui (in EditorKit), Modeler, SeriousSkaStudio. Left: WorldEditor and
  GameGUIMP, then deleting the MFC leftovers (`.rc`, `res/*.bmp|ico`).
- **A converter to SKA.** The `LWSkaExporter` plugin (removed with NewTek's SDK,
  which has no licence grant) exported meshes, skeletons and animations from
  LightWave for SeriousSkaStudio (`.am`/`.as`/`.aa`). assimp cannot stand in for it on
  LightWave files: its LWO reader drops weight maps (checked: a `WGHT` map gives no
  bones or weights) and its LWS reader has the bone keys but no skinning. Options: a
  converter from the formats assimp reads with skins and animation (glTF, FBX,
  Collada; LightWave exports them), or LightWave's own weight maps read by us.
  Undecided.
- **More 3D formats through assimp.** Model import and export (`CObject3D`) go through
  assimp, built with only the formats the original tools read: LightWave (`.lwo`),
  3D Studio (`.3ds`) and Wavefront `.obj`. assimp reads about 40 more (FBX, glTF,
  Collada, Blender, ...); turn them on in `nix/assimp.nix` and the import filters, and
  check that each one's axes, units, UVs and per-frame meshes come through right.

## Level format

- **A new level package.** A zip/7z holding the level as JSON, a thumbnail image, and
  an optional `content/` folder that is loaded as an extra mod for that level only.
  This is also where new entity types, extra ammo types and new ids go (see Scripting).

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

## Network consistency

- **Bit-identical floats on every platform.** Gameplay is built without -ffast-math and
  without FMA contraction so builds agree (see `Sources/CMakeLists.txt`). libm still
  differs: `sin`, `cos`, `pow` and friends come from glibc, the MinGW CRT or macOS's
  libm and can differ in the last bit, which breaks lockstep co-op between them.
  Gameplay code could use one portable implementation (e.g. a vendored correctly
  rounded libm) instead. If multiplayer ever moves off lockstep, -ffast-math could be
  reconsidered.

- **Retire the file CRC check.** A joining client sends CRCs of the files the
  session uses, the entity and game modules included (`CRCT_AddFile_t`,
  `CEntityClass::AddToCRCTable`). Module binaries differ per platform and compiler,
  so co-op between Linux, the BSDs, macOS and later Windows builds would always
  fail the check.
- **Replace it with what actually has to match:**
  - the hashes of the content in use: the archives (`.gro`) and loose assets of the
    content VFS, in load order;
  - the build's commit hash (the build-id version);
  - the mod list: the content menu's enabled sources and their order.

## Version handling

- **TFE/TSE build/version attribute gating.** Parse the build/version (e.g. from the
  `Sam_Version.var` data) and gate level-name parsing and added entity/property
  behaviour on it, rather than assuming a single build per game.
- **Per-version overlays** (`Entities/Sam1/<GAME>/<ver>/`) to hold true version deltas.

## Config

- **Stricter `[game.<name>]` validation** (required keys, bad values, duplicate ids).

## Demo replay fidelity

- **Retail demos don't replay faithfully on this fork.** `.dem` files recorded by the
  retail (DirectX) build **desync** on the SDL2/OpenGL fork — on **both** TFE and TSE, and
  also on the pre-merge fork (`3bc0196`) build, so it is an engine-level divergence, not
  the source unification. Investigate the mismatches (timer, RNG / network determinism,
  entity behaviour) and make demo playback exact **if possible**; until then demos are not
  a correctness oracle.
- Consequence: `tools/check.sh` runs our own demos (`tools/demos/`, recorded on this
  fork) instead; `tools/smoke.sh` still plays any `[demo]` for observation.

## Known deferred minors (from reviews)

Small correctness/robustness items captured during the MVP reviews, to fold into the
relevant follow-up work (not blockers):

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

## Licensing

- **Replace `Sources/cmake/FindSDL2.cmake`** (Kitware, BSD-3-Clause) with SDL2's own
  CMake config (`find_package(SDL2 CONFIG)`, `SDL2::SDL2`), so the last BSD file in
  the repository goes.

- **Ask Croteam for an "or later" grant.** Their source headers say "version 2 of the
  GNU General Public License" with no "or any later version", so the engine is
  GPLv2-only and no part of it can be relicensed as GPLv3 (the "later version" text in
  `licenses/GPL-2.0.txt` is the GPL's own §9 and its "How to Apply" template, not a grant). A grant
  from Croteam would allow GPLv3 parts and GPLv3 dependencies.
