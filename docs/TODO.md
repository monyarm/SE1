# TODO — deferred work roadmap

Work explicitly **not** in the unified-engine MVP (see
[`FEATURES.md`](FEATURES.md)). Each group is intended to become its own design +
plan. Ordered roughly by the recommended implementation sequence.

## Scripting

- **Embed Squirrel (v1 runtime scripting).** Bring logic out of C++ into a VM so mods
  can extend the shipped games via scripts only. Expose the Classics Patch API surface
  (the SE1 precedent) plus a BromScript-style `RegisterHook` entry point and a minimal
  library set: Core, Shell, Timer, Message, World, Entities.
- **Evaluate Squirrel vs Lua.** Squirrel has SE1 (Classics Patch) and SE4 / Serious
  Sam Fusion precedent; weigh binding/embedding cost, sandboxing and existing SE1 mod
  ecosystem. Record the decision before implementation.
- **Trust model.** No arbitrary native mod code: mods ship **content + scripts only**;
  only built-in game modules are native. The VM must run untrusted scripts without
  giving them native reach. Legacy native mod loading stays untouched/deprecated.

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

## HUD subsystem

- **Extract HUD from `Entities` into a shared, parameterised subsystem.** The two
  existing logic variants (TFE "new"; TSE "new + legacy") are hardcoded today.
- **Texture-set selector.** `Textures/Interface` (TFE) vs `TexturesMP/Interface` (TSE);
  TSE ships both, so "TFE HUD in TSE" should work from existing assets.
- **Per-component UI presets** under `games/**/ui/{hud,netricsa,console}`, layered
  base → franchise → game. Presets ship **configuration only — never art** (no Croteam
  asset redistribution).

## Level fixups as data

- **Per-level TOML sidecars resolved through the VFS** (so mods can override), applied
  by a generic "apply fixups" pass.
- **Replace the hardcoded hacks:** `_FixTextures*`, `MusicHolder`, and the `Game.cpp`
  level special-cases.

## Game-aware tools

- **WorldEditor / Modeler / SkaStudio / ECC should select the game via the profile**
  (runtime `Se1GameInfo`) instead of being bound to one game tree at build time.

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

## Version handling

- **TFE/TSE build/version attribute gating.** Parse the build/version (e.g. from the
  `Sam_Version.var` data) and gate level-name parsing and added entity/property
  behaviour on it, rather than assuming a single build per game.
- **Per-version overlays** (`Entities/Sam1/<GAME>/<ver>/`) to hold true version deltas.

## Config

- **`--dump-config` with an unknown token should error** like `--print-game-info`
  (currently silently ignored).
- **Stricter `[game.<name>]` validation** (required keys, bad values, duplicate ids).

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
