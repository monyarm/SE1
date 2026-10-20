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

- **HUD** — done as data: colours, art (a `pattern` plus the names that do not fit
  it), layout (`[layout]` per-widget scales, positions, legacy toggles) and preset
  inheritance (`base =`). TFE, TFE Legacy, TSE and TSE Legacy are four presets of
  one renderer. Still code: the widget set itself and the weapon/ammo tables.
- **NETRICSA / console / loading** — colours are data
  (`games/Sam1/<GAME>/ui/<screen>/*.toml`, inherited through the `fallbacks` list so
  TSE offers both schemes); no game-name branches are left in those renderers.
- **Loading map** — done: `ui/map/<GAME>.toml` holds the art, icon positions, paths
  and text/progress placement; one `RenderMap` draws both games. The level-name to
  map-bit rule stays in code (`LevelIndexFromName`, one parser for both filename
  schemes) until scripting lands.
- **`Game.cpp` id checks** — the menu/LCD (`LCDInit`, `LCDPrepare`,
  `LCDSetDrawport`, `LCDRenderMenuArt`, `LCDDrawPointer`, `LCDGetColor`) and
  `PrintStats`/`GameRedrawView` still branch on the game id.
- **Clouds and grid** — done: one `_LCDRenderClouds()` driven by the preset's
  `[clouds]` type (`none|parallax2|computer|comp|single|light`), with box outlines
  taking the screen's own colour. What is left is TSE's *menu artwork* —
  `LCDRenderMenuArt()` (MenuBack plus four character portraits at hardcoded pixel
  offsets) and `LCDDrawPointer`'s Win32 cursor handling, both still branched on the
  game id. A `ui/menu` preset would replace the menu's composition the same way.
- **Level fixups** — done: `games/Sam1/<GAME>/fixups.toml`, applied by
  `SE_ConfigGetLevelFixups()`.
- **Version handling** — TFE (1.00–1.05) / TSE (1.05–1.10) build differences are not
  gated by a version attribute.
- **Scripting** — no runtime VM; all logic is compiled C++. Planned: Squirrel, so
  mods/HUD/etc. can be data. Native mod code stays disallowed.

## 5. Deferred minors

- `tools/check.sh` can `SKIP` a missing implemented flag; the required three should
  hard-fail.
- `SE_VfsAddDir` should `lstat` and skip symlinked dirs plus a depth guard (mirror
  `Se1Config`).
- `Se1GameInfo.h` includes `CTString.h` where `Base.h` suffices.
- Strict system-install metadata names when `USE_SYSTEM_INSTALL` is used.
- Legacy packaging/CI (`cibuild.yml`, `build-linux*demo.sh`, `appimage/`,
  `templates/`, `debian/`, `flatpak/`, `man/`) still reference the removed `Sam*`
  trees and DirectX/GameAgent — replace with Nix rather than repair.
- Generators and readers in `Sources/Engine/Game/Se1Config.cpp` share a schema with
  no round-trip test; see the note in `TODO.md`.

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
