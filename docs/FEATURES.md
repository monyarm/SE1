# Features

A running list of every feature in this fork, where it comes from, and its status.

Status legend: **base** = already in our tree (inherited); **planned** = to be integrated;
**in progress**; **done** = integrated by us; **original** = created here.

Our base is [**tx00100xt/SeriousSamClassic**](https://github.com/tx00100xt/SeriousSamClassic),
so everything it does is inherited as-is. Features pulled from other forks are listed
as planned until integrated.

## In the base (source: `tx00100xt/SeriousSamClassic`)

| Feature | Details | Status |
| --- | --- | --- |
| SDL2 backend | SDL2 for video/input/audio, replacing the Windows-only DirectX8 path | base |
| Cross-platform support | Linux, FreeBSD, OpenBSD, NetBSD, macOS, Raspberry Pi | base |
| CMake build system | Replaces MSVC solutions; install rules, `-GNinja`, demo builds | base |
| Multi-platform CI | GitHub Actions builds Linux/Windows/retro targets | base |
| Packaging | Debian `.deb`, Ubuntu PPA, Gentoo ebuild, Arch AUR, Flatpak, Snap, AppImage, BSD templates, man pages | base |
| DirectX 8/9 Windows builds | Separate Win9x (DX8/DX9) and Vista+ (DX9) builds; retro Win95 OSR2 / 98SE support | base |
| 64-bit support | x64 builds; `USE_ASM` toggle for 32-bit i386 | base |
| `libEngine.so` split | Engine built as a shared library; small `SeriousSam`/`DedicatedServer`/`MakeFONT` binaries | base |
| Wide aspect ratios | 16:9 / 16:10 / 21:9 support across menu, NETRICSA, fonts, HUD, weapon position and FOV | base |
| Borderless windowed mode | Added alongside fullscreen in the video menu | base |
| Resolution fixes | e.g. 1366×768 correction | base |
| Large NETRICSA font | High-resolution font (`gam_bBigComputerFont`) | base |
| Legacy HUD toggle | Switch to classic HUD (`hud_bLegacyHUD`) | base |
| HUD options | Show kills and ping (`hud_bShowKills`, `hud_bShowPing`) | base |
| Mod launching | Launch mods from the game menu; active mod reported in server query | base |
| DedicatedServer + GameAgent | TFE **and** TSE support; full GameSpy query/reporting (`\status\ \info\ \rules\ \basic\`) | base |
| Precise timer | RDTSC/libcpuid-based timing, fixing CPU p-state speed issues in 32/64-bit | base |
| Stereo sound fix | 64-bit stereo output (`MixStereo`) | base |
| Cyrillic filenames | Windows-1251 ↔ UTF-8 conversion for resources and window title | base |
| MakeFONT via CMake | In-engine font generation | base |
| GRO cleanup | Dropped broken `SE1_10.gro`; `SE1_10b.gro` for level switching; localization-safe | base |
| TexConv | `.tex` → `.tga` converter tool | base |
| Android crashfixes | Entity/EntitiesMP crashfixes merged from the Android port (Skyrimus) | base |
| Network robustness | Master-server timeouts, non-blocking sockets, prediction/connection fixes | base |
| Crash fixes | Editor, level loading, lightning entity, world-connect, `chT_iGotoMarker` | base |
| Xplus / Alpha Remake support | Packaged support for both community mods | base |

## Planned (from other forks)

| Feature | Source | Status |
| --- | --- | --- |
| Vulkan renderer | `sultim-t/Serious-Engine-Vk` / `tx00100xt/SeriousSamClassic-VK` | planned |
| Ray-traced renderer | `sultim-t/Serious-Engine-RT` | planned |
| Shader-based multi-texturing | `darkoffalex/brutal-engine` | planned |
| Nintendo Switch port | `fgsfdsfgs/Serious-Engine` | planned |
| Android port (full) | `Skyrimus/Serious-Sam-Android` / `aarcangeli/Serious-Sam-Android` | planned |
| iOS port | `CodeWriter-Jay/SeriousiOS` / `arjunkl/SeriousiOS` | planned |
| PS Vita port | `efimandreev0/SeriousSamClassic-vita` | planned |
| Emscripten / WebAssembly | `ololoken/SeriousSamClassic`, `martinmullins/Serious-Engine` | planned |
| ARM / OpenPandora tuning | `ptitSeb/Serious-Engine` | planned |
| Editor enhancements (Serious Editor EX) | `SeriousAlexej/Serious-Engine` | planned |
| 64-bit extended WorldEditor | `SamClassicPatch/WorldEditor` | planned |
| Runtime patch/injection plugin system | `SamClassicPatch/SuperProject` (+ `DreamyCecil/SE1-Injector`) | planned |
| 64-bit x64 build modernization | `plzombie/Serious-Engine-RT-TWE` | planned |
| Modernized mod SDK | `DreamyCecil/SE1-ModSDK` | planned |
| Cross-version Entity Class Compiler | `DreamyCecil/SE1-ECC` | planned |
| C / C++ engine API bindings | `SeriousAlexej/SeriousEngineCAPI`, `SeriousEngineCppAPI` | planned |
| Format tooling (`.gro`, `.ska`, `.tex`) | `DreamyCecil/DreamyGRO`, `SeriousSkaConverter`, `purifetchi/SS1TexConverter`, `zcaliptium/Serious-Engine-Formats` | planned |
| Static-library / symbol data | `DreamyCecil/SE1-StaticLibrariesForGames`, `SE1-LibrarySymbolDifferences` | planned (data) |

## Backports from future Sam titles

| Feature | Source title / engine | Status |
| --- | --- | --- |
| File/script format support (SE2 metadata, SE4 containers, `.tex`) | SE2 / SE3 / SE4 | planned |
| Entity/gameplay systems | SE2 / SE3 / SE4 | planned |
| Modern renderer features + aspect/UI handling | HD / Fusion / SE4 | planned |
| TNE formats and tooling | Serious Sam: The Next Encounter | planned |

## Original features

None yet. Features created specifically for this fork will be listed here as
**original** and credited to this project.

---

Sources for every project above are catalogued in [`CORPUS.md`](CORPUS.md); games and
builds are in [`GAMES.md`](GAMES.md).
