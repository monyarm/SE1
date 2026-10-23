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
- **Runtime (delivered).** `Sources/Engine/Script/Se1Lua.*`:
  - **VMs:** LuaJIT, or the vendored PUC Lua 5.1.5 where LuaJIT is missing
    (`SE1_LUA=auto|luajit|lua51`). Both run exactly the Lua 5.1 language: no 5.2
    compat, and `bit` on both (LuaBitOp on PUC). `Se1LuaBackend.cpp` is the only
    code that knows which VM is built.
  - **Sandbox, the only protection:** no `io`, `os`, `debug`, `package` or `jit`,
    no code loading except `require`, and no precompiled chunks. There is no
    instruction budget or memory cap, since both would need the JIT off.
  - **Mods ship Lua:** scripts resolve through the content VFS first, then the
    game's shipped `games/` directories.
  - **Same result on every machine:** `pairs` iterates in sorted key order (LuaJIT
    seeds its string hashes per run, and both VMs order table keys by address),
    `next` is not available, and `math.random` is one generator of ours on both VMs
    and every platform.
  - `--lua-selftest` checks all of this on whichever VM is built.
- **UI layouts in Lua.** Done for the HUD: each preset's `ui/hud/<preset>.lua`
  draws it with C++ primitives (`border`, `icon`, `text`, `bar`, value colours,
  shakes) and two C++ blocks (the enemies counter, the multiplayer list); there is
  no C++ fallback. Done for the menus that are lists of buttons and option
  forms (see FEATURES.md); left: UI Settings (its live preview stays a C++
  widget), Select Players, the player profile and controls, and the special
  screens, which stay C++ unless they turn out to be layouts.
- **Entities in Lua, ammo and weapons first.** Gameplay Lua runs in lockstep on
  every machine, so it only runs when definitions load (once per process), its result
  is turned into C++ arrays, and a checksum of those joins the network file check
  (`SE_LuaAddCRC`). State stays in the existing properties; every existing entry
  keeps its old number as `id` (new ones may leave it out until a new level format
  exists).
  - **E1, ammo (done):** `games/Sam1/ammo.lua` (and TSE's layer) define the ammo
    types (max, mana value, name, take-ammo bit) and the pickups (what each gives).
    The player's ammo and `AmmoPack`'s amounts are no longer properties: they are
    per-type arrays saved by type name (chunks `AMMN`, `APAK`), so a mod type needs
    no C++. Old saves and levels still load: their numbers are read through
    `CEntity::GetRetiredProperty`, mapped by each type's `old_save`/`old_pack`, and
    the retired numbers are listed in `tools/golden-ids.py`. Left in C++: the
    pickups' models.
  - **WorldEditor is broken for ammo packs** until the dehardcoding is finished:
    their per-type amounts have no static properties for its property sheet to edit,
    and saving extra types into levels waits for the new level format. Editor support
    (data-driven editable fields) is delegated to the editor work below.
  - **E2, weapon data (done for gameplay):** `games/Sam1/weapons.lua` with the
    TFE and TSE layers: ids, pickups, names and Netricsa messages, ammo type,
    starting ammo, the number-key slots, the next/previous order and the
    out-of-ammo fallbacks, the HUD's icons, ammo-list order and weapon row, and
    each weapon's view-model placement and firing source (was `WeaponPositions.h`).
    Recoil needs nothing: Croteam left it all commented out.
  - **E3, firing numbers (done for hitscan):** each weapon's `fire` table holds
    range, damage, pellets, spread, jitter, bullet size, melee reach and the sniper's
    zoomed values, each a number or `{ coop, dm }`. Left: projectile damage (it lives
    in `Projectile.es`), the shotgun pellet patterns and the fire timings.
  - **E3, remaining (done):** the fixed fire delays (`shell_delay`, `refire`,
    `fire_delay`, `start_delay`, with `{ coop, dm }` pairs) and the shotgun pellet
    patterns are in the fire tables; waits on animation length stay, since they
    follow the model.
  - **Projectiles (done):** `projectiles.lua` holds the player weapons' rocket,
    grenade, flame, laser bolt and cannonball numbers (speed, fly time, damage,
    explosion), and the weapons' fire tables their launch strength. A cannonball uses
    them only when a player fired it; level cannons and enemy projectile types keep
    their C++ numbers until those are dehardcoded.
  - **E4, hooks (done):** `hooks.lua` (base ships none) may define `on_pickup`
    (ammo items, packs and weapons: refuse, or change the amounts), `on_fire` (once
    per trigger pull: cancel, or scale the damage of its hitscan, projectiles and
    cannonball, kept in a property so saves and joining clients agree) and
    `on_damage` (damage players deal or take, through the engine's `_pDamageFilter`;
    return the new amount). A hook gets a snapshot (`ctx`: health, armor, weapon,
    coop, ammo, max ammo) plus `give_ammo`, `message` and `play_sound`, which work
    only during its call; `math.random` is reseeded from the player's own random
    sequence first. Prediction copies skip hooks. Which hooks exist joins the network
    checksum, but not their code: the mod-list check (see Network consistency) has to
    cover that.
  - **E5, weapons described in full (done for the stock weapons):** a weapon's
    `weapons.lua` entry describes its view and third-person models (by path from the
    installed game, with an optional second model and second item), animations by
    name, body stance and the steps of its shots, so no stock weapon has C++ cases,
    components or fire procedures left; the removed procedures' state codes are retired
    to the generic ones (`FireData`, `FireDataStart`, `FireDataStop`, `FireDataSingle`,
    `FireDataReload`). Step lists: `fire_steps` (run by `FireData` while fire is held),
    `start_steps`/`stop_steps` around a burst, `reload_steps`, `bring_up_steps`/
    `put_down_steps`/`ready_steps`, and the spinning weapon's lists (below). Steps and
    weapon fields are documented in `games/Sam1/weapons.lua` and
    `Sources/Entities/Common/WeaponData.h`. Assets are precached from the data paths.
    Still C++ (and next): the minigun's spin is a generic spinning-weapon kind
    (`MiniGunSpinUp`/`MiniGunFire`/`MiniGunSpinDown`, driven by `spin_up_steps`,
    `shot_steps`, `smoke_steps`, ...), not steps; and the scoped shot (the sniper's
    imprecision and trail) is TSE's. Projectiles are launched by their class's type name
    (`projectile = "Rocket"`, with offset, speed/power, `chain`, `class =
    "cannonball"`), and bullets are one hitscan shaped by the weapon's fire numbers
    (pattern, jitter, size). TSE-only behaviour goes through `Sam1/TSE/Common/HudGameData.h`. The sniper's
    zoom (`zoom`), the chainsaw's view shake (`cut_shake`) and the flamer's particle
    source are data now, and body stances are animation names (`<BODY>_<STATE>`,
    `<BODY>_SWIM_<STATE>`), so a new stance needs only the player model's animations.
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

- **Our own save format; original saves and demos are not supported (the OpenMW way).**
  Saves, demos and the network join state store entity property IDs and procedure
  state codes, so today every removed property or procedure is retired in place
  (`GetRetiredProperty`, ECC `retired N Target;`, `tools/golden-ids.py`). Levels use
  the same world-state stream (placed entities are stored running), so classes placed
  in levels keep their frozen IDs and state codes and the fallbacks for them; original
  levels keep loading. Runtime-only classes (player, weapons, animator, projectiles,
  effects) stop being frozen:
  - `golden-ids` splits level classes (checked) from runtime classes (not).
  - ECC emits each property's member name and, per state code, its procedure, resume
    ordinal and a hash of the procedure's source.
  - Saves get a new world-state version: properties by member name, state frames by
    (procedure, ordinal, hash). A frame whose hash changed restarts its procedure
    from the entry (or pops to the nearest frame that still exists, or `Main`); a
    changed Lua step list restarts at step 0. Progress lives in properties, as
    `FireData` does. Loading an original save says it isn't supported.
  - Our own demos (TFE and TSE, recorded by this build, kept in the repo as test
    data) replace the retail ones in `tools/smoke.sh`/`check.sh`; re-record them
    when a runtime class changes incompatibly.
  - **A save holds a copy of its level and of every Lua script running** when it was
    made, so an updated or modified script or level can't break it. Loading the save
    runs those copies; scripts (and the level) are reloaded from the installed game
    and mods only when a level is loaded or changed (e.g. finishing the level).
  - **A demo holds a copy of its level only** (no scripts), so replaying it exercises
    the current code and data: it is a behaviour check, not a time capsule.
  - Then the runtime-only retirements go (`PlayerWeapons` retired procedures, ammo
    `old_save`), and the minigun's spin can become steps.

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

## Packaging / CI

- **Replace the legacy packaging with Nix.** The old packaging/CI paths still reference
  the removed `Sam*` trees and are **broken**: `.github/workflows/cibuild.yml`,
  `build-linux*demo.sh`, `appimage/`, `flatpak/`, `debian/`, and `templates/` must be
  removed or reworked. (Not touched by the MVP — documentation only, per its scope.)
- **C++17 toolchain tradeoff.** The MVP requires **C++17** (toml++). This **drops
  VS6 / retro Win95-98 toolchains.** Decide whether retro builds are dropped, pinned to
  a frozen branch, or given a C++11 fallback.
- Non-portable build-dir include alias for the `EntitiesMP/` prefix (Task 6) must be
  replaced for Windows.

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
- Until then the module checksum reads the file the loader really opened
  (`CDynamicLoader::GetPath`) under its logical name, so a run from the build tree
  can host.

## Version handling

- **TFE/TSE build/version attribute gating.** Parse the build/version (e.g. from the
  `Sam_Version.var` data) and gate level-name parsing and added entity/property
  behaviour on it, rather than assuming a single build per game.
- **Per-version overlays** (`Entities/Sam1/<GAME>/<ver>/`) to hold true version deltas.

## Config

- **`--dump-config` with an unknown token should error** like `--print-game-info`
  (currently silently ignored).
- **Stricter `[game.<name>]` validation** (required keys, bad values, duplicate ids).

## Demo replay fidelity

- **Retail demos don't replay faithfully on this fork.** `.dem` files recorded by the
  retail (DirectX) build **desync** on the SDL2/OpenGL fork — on **both** TFE and TSE, and
  also on the pre-merge fork (`3bc0196`) build, so it is an engine-level divergence, not
  the source unification. Investigate the mismatches (timer, RNG / network determinism,
  entity behaviour) and make demo playback exact **if possible**; until then demos are not
  a correctness oracle.
- Consequence: `tools/check.sh` no longer runs the demo smoke (commented out).
  `tools/smoke.sh` still accepts a `[demo]` argument for manual play/observation.

## Known deferred minors (from reviews)

Small correctness/robustness items captured during the MVP reviews, to fold into the
relevant follow-up work (not blockers):

- `SE_VfsAddDir` should `lstat` and **skip symlinked directories**, plus add a depth
  guard (mirror `SE_ConfigLoad`'s bounded `games/**` scan).
- `--print-game-info` positional-path handling: detection honours `--folder` but not a
  bare positional path.
- Strict **install metadata names** when a system install is used.
- `sys_strModExt` snapshot vs `_strModExt`: the shell symbol is captured before the
  profile-driven `_strModExt` is applied, so it can go stale.
- **Steam/GOG install auto-detect**: default is currently `--folder` else cwd; add
  auto-detection of the standard install locations.
- Cleanup: dead `Sources/EntitiesMP/` left in place; `XPLUS` configure-time `.es` copy
  can dirty frozen overlay `.es`; `check.sh` should hard-FAIL a missing self-check flag
  rather than SKIP; `Se1GameInfo.h` should include `Engine/Base/Base.h` not `CTString.h`.

- **UI Settings "Show Weapon" preview.** `hud_bShowWeapon` hides the first-person
  weapon, which only exists in a running level; the HUD preview has no world to draw
  it in, so the toggle changes nothing there.
