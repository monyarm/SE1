# Remaining split / de-hardcoding work

The MVP unified the two `Sources` trees into one tree and one `SE1` binary, and made
**game selection** runtime (config-driven, detection, content VFS, TOML config). But a
large amount of per-game divergence is still expressed as **compile-time branches**
(`FIRST_ENCOUNTER`) or **per-game overlay copies**. This is the inventory of what is
still split or hardcoded, and what "de-hardcoding" each item requires.

Tracker: `TODO.md` holds the sequenced roadmap; this file is the technical inventory.

---

## 1. Compile-time encounter coupling (`FIRST_ENCOUNTER`)

These still branch at build time instead of reading the runtime `GameInfo`/profile.

| File | What it gates | Should become |
| --- | --- | --- |
| `Sources/SeriousSam/SeriousSam.cpp` + `StdH.h` | which `Entities/Global.h` vs `EntitiesMP/Global.h` the **executable** includes | a game-agnostic exe (or per-module global scope) so the single binary doesn't bake the primary game's entity globals |
| `Sources/SeriousSam/SeriousSam.cpp` (`sam_strGameName`, `sam_strVersion`) | game name/version strings | set from the resolved profile at startup |
| `Sources/DedicatedServer/DedicatedServer.cpp` + `StdAfx.h` | dedicated-server game name + global include | same as above |
| `Sources/Engine/Base/Stream.cpp` | compile-time default `_strModExt` (`""`/`MP`) | already overridden at startup by the profile; drop the compile-time default when safe |
| `Sources/GameGUIMP/GameGUI.cpp` | GUI per-game differences | runtime branch or data |
| `Sources/GameMP/{Game,CompModels,Console,LoadingHook}.cpp`, `StdAfx.h` | game-logic differences (base = TFE) | see §2 (superset/overlay) |
| `Sources/Game/Sam1/TSE/GameMP/*` | TSE overlay copies of the above | see §2 |
| `Sources/CMakeLists.txt` | per-target `FIRST_ENCOUNTER` compile definitions (drives both module sets) | keep (build-time module identity is fine); reduce as classes merge |
| `Sources/**/*.vcxproj`, `.sln`, `Sources/DecodeReport|Depend|...` | Visual Studio project files still encode the old `SamTFE`/`SamTSE` split | regenerate/remove in the build-system rework |

## 2. Per-game code still duplicated as overlays

Not yet a single superset; TSE is a full entity/game set layered over the TFE base.

| Area | Base | Overlay | Notes |
| --- | --- | --- | --- |
| Entities | `Sources/Entities/` | `Sources/Entities/Sam1/TSE/` | ~89 divergent `.es` classes, 15 TFE-only, ~39 TSE-only; superset merge pending |
| Game logic | `Sources/GameMP/` | `Sources/Game/Sam1/TSE/GameMP/` | `Game.cpp`, `Map.cpp`, `Computer.cpp`, `Console.cpp`, `Data.h`, `LoadingHook.cpp` |
| HUD | `Sources/Entities/Common/HUD.cpp` | `Sources/EntitiesMP/Common/HUD.cpp` | still per-game; **not extracted** to a shared HUD subsystem |
| NETRICSA (palette + map) | `GameMP/Computer.cpp`, `Map.cpp` | TSE overlay copies | should be selectable skins, not code forks |
| Shaders | `Shaders` target | `ShadersMP` target | output name shared (`Shaders`); verify any real divergence |

## 3. Runtime identity still hardcoded

- `_se1Games[]` (`Sources/Engine/Game/Se1GameInfo.cpp`) duplicates the shipped game data
  (`id`, `module_suffix`, `data_test_file`) that also lives in `games/**/game.toml` — a
  second source of truth (detection/fallback only). Reconcile when convenient.
- `sam_strGameName` / `sam_strVersion` compile-time (see §1).
- **Install auto-detect** (Steam `libraryfolders.vdf`, GOG) is not implemented; the
  default content root is `--folder` else the current directory.

## 4. Tools / editors are not game-aware

`WorldEditor`, `Modeler`, `SeriousSkaStudio`, `Ecc` still build per game (`${MP}` /
`FIRST_ENCOUNTER`) rather than selecting the game through the profile at runtime. The MVP
unified the game + dedicated server; the tools were not made game-selectable.

## 5. Data-driven features that are still code

The plan is to move these out of C++ into data (and, later, scripts):

- **HUD** — extract from `Entities/Common/HUD.cpp` into a shared parameterised subsystem,
  with a **texture-set selector** (`Textures/Interface` vs `TexturesMP/Interface`) and
  per-component presets under `games/**/ui/{hud,netricsa,console}`.
- **NETRICSA** — palette + map icons/backgrounds as selectable skins.
- **Console** — palette/background as a skin.
- **Level fixups** — the hardcoded `_FixTextures*` routines (`Game.cpp`), `MusicHolder.es`
  fixups, and level-name parsing should become per-level data (TOML sidecars via the VFS).
- **Version handling** — TFE (1.00–1.05) / TSE (1.05–1.10) build differences are not gated
  by a version attribute.
- **Scripting** — no runtime VM yet; all logic is compiled C++. Planned: Squirrel
  (BromScript-style hooks) so mods/HUD/etc. can be data. (Native mod code is disallowed.)

## 6. Deferred minors (from task reviews)

- `tools/check.sh` can `SKIP` a missing implemented flag (should hard-FAIL for the required three).
- `SE_VfsAddDir` should `lstat` and skip symlinked dirs + a depth guard (mirror `Se1Config`).
- `Se1GameInfo.h` includes `CTString.h` where `Base.h` suffices.
- Strict system-install metadata names when `USE_SYSTEM_INSTALL` is used.
- Legacy packaging/CI (`cibuild.yml`, `build-linux*demo.sh`, `appimage/`, `templates/`,
  `debian/`, `flatpak/`) still reference the removed `Sam*` trees and DirectX/GameAgent —
  to be replaced (Nix) rather than repaired.

---

## Done (out of the split set)

- **GameSpy/GameAgent removed** — multiplayer is direct-IP only.
- **Direct3D/DirectX removed** — graphics is SDL2 + OpenGL.
- Single `Sources/` tree; single `SE1` binary building **both** module sets.
- Runtime game selection (config-driven tokens, `--game`, detection).
- Content VFS (`--folder`/`--gro`), TOML config, `autoexec`.
