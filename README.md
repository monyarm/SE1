# Serious Engine 1 — Unified Fork

A community effort to bring **all of Serious Engine 1** under one roof: a single,
maintained engine tree that unifies the fragmented ecosystem of forks and ports,
supports every SE1 game and build, and moves the engine forward with features
from later Serious Sam titles and modern rendering.

This fork is based on [**tx00100xt/SeriousSamClassic**](https://github.com/tx00100xt/SeriousSamClassic),
the actively maintained, SDL2/cross-platform continuation of Croteam's official GPLv2
release of **Serious Engine 1.10**, and grows outward from there. The base project's
own readme is kept as [`README.upstream.md`](README.upstream.md).

## Goals

### 1. Unify the forks
SE1 has been forked hundreds of times. Valuable work is scattered across ports,
patches, renderer rewrites and build fixes, much of it unmerged and half-forgotten.
We catalogue that work and fold the useful parts back into one tree:

- Cross-platform base already provided by [**tx00100xt/SeriousSamClassic**](https://github.com/tx00100xt/SeriousSamClassic)
  (SDL2, CMake, Windows/Linux/BSD/macOS/Raspberry Pi) — the recommended integration base.
- Renderer work — Vulkan and ray tracing ([sultim-t](https://github.com/sultim-t/Serious-Engine-RT)), shader pipelines (`darkoffalex/brutal-engine`).
- Platform ports — Nintendo Switch, Android, iOS, PS Vita, ARM/Pandora, Emscripten.
- Tooling and reversal — SDL/GL fixes, editor improvements, the Classics Patch suite, static-library and symbol analysis.

The full survey lives in [`docs/`](docs/) (`CORPUS.md`, `corpus.jsonl`), and every
project's integration progress is tracked by its `current_commit` field. See
[`docs/FEATURES.md`](docs/FEATURES.md) for the running list of features and where each one comes from.

### 2. Implement features from future Sam titles
Serious Sam 2/3/4, Fusion, the HD remakes and the VR games each added gameplay,
tooling and file-format features that never existed in SE1. Where it makes sense,
we backport those ideas — renderer features, entity/gameplay systems, and the file
and script formats those titles introduced — so the classic games can benefit.

### 3. Improve modding
Make SE1 a first-class modding platform again:

- A complete, documented mod SDK and entity toolchain.
- The Entity Class Compiler (ECC) working across engine versions and modern compilers.
- Runtime patching/injection support (in the spirit of the Classics Patch) so mods
  can extend the shipped games without replacing them.
- Format tooling for models, textures, levels and archives.

### 4. Improve visuals
Modern, optional rendering on top of the original look:

- Vulkan and ray-traced renderer options.
- Shader-based multi-texturing and effects.
- Correct, scalable handling of resolution, aspect ratios and UI.

### 5. Support all SE1 games and builds
Compatibility is a first-class target — not just the two Croteam classics:

- Every engine build and prototype: `TFE 1.00–1.05`, `TSE 1.05/1.07/1.50`, `Revolution`, the Xbox build, and the leaked alphas/betas.
- Every regional release and localization (English, Russian, Polish, Italian, French, Spanish, Croatian, German, Chinese, Japanese, Portuguese, and the Gold editions).
- Every licensee game that used Serious Engine 1 (Carnivores: Cityscape, Deer Hunter 2003, Bird Hunter 2003, Alpha Black Zero, Nitro Family, EuroCops, Rakion, Last Chaos).
- The GPL engine is meant to run **their** content correctly, with the right text, voices and assets.

See [`docs/GAMES.md`](docs/GAMES.md) for the full game/build catalogue.

## Documentation

Everything above is driven by the catalogues in [`docs/`](docs/):

- `FEATURES.md` — every feature, where it comes from (fork or original), and its status.
- `CORPUS.md` / `corpus.jsonl` — every applicable code project (forks, ports, patches, tools, static-library data, format specs, decomp/RE) with what it adds, why it matters, and integration status.
- `GAMES.md` / `games.jsonl` — every SE1 game, build, prototype, regional release and licensee title, with per-build availability and language support.
- `update_corpus.py` — refreshes project metadata and discovers new forks; `report_corpus.py` reports integration progress.

## Building

Cross-platform CMake builds are the norm (this base already targets
Windows/Linux/BSD/macOS/Raspberry Pi). See the
[SeriousSamClassic wiki](https://github.com/tx00100xt/SeriousSamClassic/wiki)
for detailed build instructions, or the in-tree `CMakeLists.txt` /
`build-*.sh` scripts.

## License

Serious Engine 1.10 is released under the **GNU General Public License v2.0**
(see [`LICENSE`](LICENSE)). All work in this repository remains under that license.
Third-party components retain their own licenses.
