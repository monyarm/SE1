# AGENTS.md

Serious Engine 1 — a **unified fork** of `tx00100xt/SeriousSamClassic` (SDL2, GPLv2 SE
1.10). Goal: one `SE1` binary that runs any SE1-family game by loading a config-defined
game profile at runtime. The upstream two trees (`SamTFE/Sources`, `SamTSE/Sources`) were
merged into one `Sources/` and deleted — do not reintroduce them.

## Layout
- `Sources/` — the single unified tree (`Engine/`, `Game/`, `Entities/`, `Shaders/`,
  `SeriousSam/` (the `SE1` exe), `External/`, and `Tools/`: `Ecc`, `MakeFONT`,
  `TEXConv`, `Depend`, and the editors (WorldEditor with GameGUIMP's dialogs, Modeler,
  SeriousSkaStudio, RCon), ported from MFC to wxWidgets 3.2 on `Tools/EditorKit`;
  CMake/Nix part `editors`, skipped when wxWidgets 3.2+ or assimp is missing). Every
  build uses nixpkgs' wx 3.2 (3.2.11): Nix, and the Linux tarball's static build of the
  same version (`packaging/linux/wx.sh`, bumped with nixpkgs). 3.2.2 also worked
  (87ac2bd1), and 3.3; a newer API takes a `wxCHECK_VERSION` fallback.
  The model headers entities include as `<Models/...>` are in `Entities/ModelHeaders/`.
  Per-game code is an **overlay** under `Sources/**/Sam1/<GAME>/`
  (e.g. `Entities/Sam1/TSE/`); build = base + overlay, file-level shadowing.
- `games/` — game data: `games/base/`, `games/Sam1/{TFE,TSE}/game.toml`
  (the game types `[type.tfe]` / `[type.tse]`), plus per-game `fixups.toml` and `netricsa/models/`.
- `tools/` — dev harness only (`check.sh`, `smoke.sh`, `hudcmp.sh`, `run.sh`, `se1-env.sh`,
  `golden-ids.py`, `classify-entities.py`, `extract-compmodels.py`, `record-demo.sh`,
  `demo-hits.py`, `save-test.sh`, `xvfb.sh`, `xp-imports.py`, and the test demos in
  `demos/`). Engine/tool sources live in `Sources/`, not here.
- `docs/` — `FEATURES.md`, `BUGFIX.md`, `TODO.md`, `SPLITTING.md`, `CORPUS.md`,
  `GAMES.md`.
- No `/Bin`; build output goes to `build/` (`build-tse/` is gitignored too).

## Build & verify
- `direnv allow` once: `.envrc` loads the flake's dev shell (cachix, cmake, bison,
  flex, stylua, luacheck, actionlint, shellcheck), pulls from the `se1` Cachix cache,
  reads `.env` (gitignored: `CACHIX_AUTH_TOKEN`), and puts `tools/direnv/nix` first on
  PATH: with a token, `nix build`/`develop`/`run`/`flake` run under `cachix
  watch-exec se1`, so what you build lands in the cache. It also sets
  `core.hooksPath tools/git-hooks`: a commit first runs the `lint` and `golden-ids`
  Nix checks on the working tree (`--no-verify` skips them). CI pins each output it builds
  on `main` (its runtime closure with it) so the cache's retention keeps it.
- `. tools/se1-env.sh` — machine build flags (`SE1_CMAKE_FLAGS`). On this machine
  cmake/ninja/bison/flex/SDL2/zlib/libvorbis/mpg123 come from a `nix profile` and are
  **not on PATH by default**; install them with `nix profile install nixpkgs#cmake
  nixpkgs#ninja nixpkgs#luajit 'nixpkgs#mpg123^out,dev' …`
  (without LuaJIT the build uses the vendored PUC Lua 5.1.5).
- **`tools/check.sh` is the gate:** configures+builds, asserts both module sets exist
  (`libEntitiesTFE.so`+`libEntitiesTSE.so`, `libGameTFE.so`+`libGameTSE.so`, `libShaders.so`;
  the engine/exe/tools/shaders are built once, unsuffixed),
  then runs the tests with CTest (`--no-smoke` leaves out the `data` label).
- **Tests are CTest** (`Sources/CMakeLists.txt`, scripts in `tools/tests/`), by label:
  `lint` (Lua format/lint/no-goto, UI data, no game-name checks, random-draw order),
  `source` (golden IDs), `binary` (SE1's self-check flags), `unit` (the test programs in
  `Sources/Tests`, `se1-tests`: doctest `TEST_CASE`s, each its own CTest test; the
  gameplay math's hashes against the ones in `MathTest.cpp`; the Nix engine part runs
  them for its target, under qemu-user when only the CPU differs), `editors` (each
  editor's `--version` and `--self-test` on a private Xvfb) and `data` (smoke, demo and
  save runs; they skip without `SE1_TFE_DATA`/`SE1_TSE_DATA`). `cd build && ctest -L
  lint`, `ctest -R demo-tse -V`. A new check is a script there plus one `se1_test(...)`
  line; the ones that need no game also go in `nix/checks.nix` (`nix flake check`).
- **Installed layout** (CMake's install rules, then `packaging/install.sh` for what lives
  in the repo): `bin/` (SE1, the tools, the editors), `lib/se1/` (the engine, its
  modules, the shaders, and in the self-contained packages assimp with its dependencies),
  `share/se1/games/`, and `share/{applications,metainfo,icons,licenses/se1,doc/se1}/`.
  SE1 loads its modules through `$ORIGIN/../lib/se1` (`@loader_path` on macOS) and finds
  the games by walking up from its directory to `share/se1/games` or `games`. The tarball,
  `.deb`/`.rpm`, AppImages and the Nix package all use it (`nix/parts.nix`'s `se1`); the
  Windows zip keeps one `Bin/` beside the exe with `games/` next to it, and the macOS
  `.app` keeps `Contents/MacOS`, `Contents/Frameworks` and `Contents/Resources/games`.
- **CI** (`.github/workflows/ci.yml`): `nix-eval-jobs` over `ciJobs` in `flake.nix`, one
  build job per output the `se1` Cachix cache lacks (the engine builds run the unit
  tests, natively or under qemu-user), the unit tests of Windows/XP on a Windows runner
  and of FreeBSD (x86_64 and aarch64), NetBSD and OpenBSD in VMs (`testBundle`s, from the
  cache), the Windows XP package's system imports checked against a reviewed baseline
  (`tools/xp-imports.py`; Windows resolves them before `main()`), the results job;
  on pushes to `main` and tags also the Linux tarball (`packaging/linux/tarball.sh`,
  plain CMake in a Debian 12 container: the oldest supported Debian/Ubuntu LTS release
  that packages our dependencies, with wx.sh's static wxWidgets, cached), the Windows
  zips, the `.deb`/`.rpm` (x86_64, `debrpm.sh`), the AppImages (`appimage.sh`:
  SE1's, and the editors' with the `se1-editors` picker; linuxdeploy) and the release
  job: a `v*` tag publishes a release, a push to `main` replaces
  the `nightly` pre-release (assets named by build id, `SHA256SUMS`, provenance
  attestations). Every package carries the game profiles, the licences and
  `packaging/README.package.md` as its README: the Unix ones through `install.sh`, the
  Windows zip and the `.dmg`'s folder through `stage.sh`. The `data` tests don't run in CI.
  `tools/ci-local.sh [prefix]` builds this machine's CI jobs the same way and lists what
  failed.
- **Version:** `VERSION` holds the version being worked on (e.g. `0.2.0-dev`); the build id
  (shown in game, compared by the network join check) is that plus the commit hash
  (`0.2.0-dev-abc1234`), or just the version when it has no `-dev`. A release commits
  `VERSION` without `-dev`, is tagged `v<version>`, and the next commit bumps it to the
  next `-dev`. Packages carry the id in the wrapper's `$SE1_BUILD_ID` or a `build-id`
  file beside the executable, so the executable isn't rebuilt for every commit.
- `tools/smoke.sh <tfe|tse> <SE1-binary> [libdir] [demo]` — muted run against the installed
  game (`--folder <install>`, no run dir). PASS = reaches gameplay with no `FatalError`. The optional
  `[demo]` plays a `Demos/*.dem` back via `+script` — a deeper entity/gameplay test;
  `check.sh` plays our own `tools/demos/se1-{tfe,tse}.dem` (retail demos desync), whose
  behaviour records fail the run on a `Demo desync` (it names the first differing
  entity or damage event). When behaviour changes on purpose, re-record them with
  `tools/record-demo.sh <build> <tfe|tse>` and check `tools/demo-hits.py` (every
  weapon should hit, every enemy die). Needs `SE1_TFE_DATA` / `SE1_TSE_DATA` (Steam dirs by default).
  Modules load from beside the exe (or its `Debug/`).
- `tools/save-test.sh <build> <tfe|tse>` — quicksave mid-fight in the test arena, quickload,
  keep playing. A save stores its state and loading compares (`Save check: N lines
  match`, or the properties that differ by `Class.member`); `check.sh` runs it.
- **Never open a game window on the user's screen.** Smoke tests, `check.sh`, demo
  recording and playback, and manual runs always use a fake X server (Xvfb). The agent's
  shell may have the user's `DISPLAY` (e.g. `:0`), so never rely on it or on a
  `${DISPLAY:-...}` default: `smoke.sh` and `record-demo.sh` start their own private Xvfb
  (`tools/xvfb.sh`); for anything else start one (`Xvfb :99 -screen 0 1280x960x24 &`)
  and set `DISPLAY=:99` on that command. xdotool input must go only to that display.
- `tools/hudcmp.sh ref|check [build-dir]` — HUD pixel comparison: every preset's frozen
  preview on its own 2560x1440 Xvfb, with `ui_bPreviewFreeze` (clock pinned, no damage
  shake). `ref` saves `tools/hudref/` (gitignored: it holds retail HUD art, never commit
  it), `check` compares and keeps the diffs. A worktree build of an older commit runs with
  its own `games/`, so references come from the last known-good build.
- `tools/golden-ids.py dump|check <file>` — snapshots/verifies every entity classID,
  property `(classID<<8|propNum,type)` and state code (with the procedure it runs) from the
  generated `*_tables.h`; fails if any baseline ID changed (additions allowed). Protects
  serialized content; `check.sh` runs it against `tools/golden-ids.txt`.
- `tools/classify-entities.py` — buckets the base-vs-TSE `.es` files (identical/additive/
  conflict) for the entity layer merge.
- Raw CMake: `cmake -S . -B build $SE1_CMAKE_FLAGS && cmake --build build -j`. On Nix it
  needs `-DSDL2_INCLUDE_DIR`/`-DSDL2_LIBRARY` + `-I<prefix>/include`. `-DSERIOUS_GAME=tfe|tse`
  only picks the exe's default profile — **one configure emits both games' modules**.
  A native build compiles for its own CPU (`-march=native`, `SE1_NATIVE_CPU`); anything
  that ships to other machines (Nix, `packaging/`, the distro recipes) passes
  `-DSE1_NATIVE_CPU=OFF`, and a cross build is off by default.

## The `SE1` binary / game model
- Selection (`Engine/Game/Se1Startup.h`, shared by SE1 and the tools): `--game <type>` is
  the **game type**, a shipped `[type.<type>]` (what used to be hardcoded conditionals);
  a positional name is a **game**, an install in the user config, `[game.<name>]`, with
  its `type`, data `folders` (load order), `gro` archives and its own settings. With
  neither, detection scores every type's `modext` (the `ModEXT.txt` marker, `MP` for
  retail TSE, not our module suffix `TSE`) and `data_test_file`; no match or a tie stops
  and asks for `--game`. **No game name is special-cased in code** — `tfe`/`tse` are
  ordinary shipped config.
- Content: ordered **last-wins** VFS — the game's `folders`/`gro`, then `--folder <dir>`
  (recursive, includes `*.gro`, then the folder's loose files) and `--gro <file>`; with
  none, the current directory. Archives and folders share one rank (list position), see
  `SE_VfsFindLoose` / `UNZIPGetFilePriority`.
- Config: TOML at `${XDG_CONFIG_HOME:-~/.config}/SE1/` (`config.toml` with `[game.<name>]`,
  plus `<name>.toml`, the install's name else the type's); `autoexec` runs once.
- Lua: `Sources/Engine/Script/Se1Lua.h` (LuaJIT or PUC Lua 5.1.5, one 5.1 dialect, sol2,
  sandbox only). Scripts are found by relative path in the content VFS, then the
  game's `games/` dirs (its own, its `fallbacks`, the family folder such as `games/Sam1`,
  then `games/base`: generic content in base, Sam-specific in Sam1 or the game); keep them 5.1-only (no `goto`; `check.sh` fails on it).
  Format with `stylua games` and lint with `luacheck games` (`stylua.toml`, `.luacheckrc`;
  `nix profile add nixpkgs#stylua nixpkgs#lua51Packages.luacheck`); `check.sh` runs both. Lua has
  no lambda syntax: inline actions are `function() ... end`. A script extends the shipped one
  below it with `super()`; items (a weapon, ammo type, projectile, difficulty) are a file
  each, `<kind>/<name>.lua`, collected by `items(kind)` (see `Se1Lua.h`). `pairs`
  iterates in sorted key order, `next` is not available and `math.random` is the
  engine's own generator, so a script gives the same result on both VMs and every
  machine; gameplay data (`ammo.lua`) depends on that.
- Scriptable self-checks (early-exit flags): `--print-game-info`, `--list-content`, `--lua-selftest`,
  `--dump-config`, `--check-data` (data keys no reader knows), `--render-selftest`
  (offscreen render and readback; needs a display).

## Hard constraints (violating these corrupts saved content)
- **Entity class IDs are frozen.** Every `.es` starts with a numeric class ID; property IDs
  are `(classID<<8)|propID` and are serialized into worlds/levels, savegames and network.
  Overlay `.es` files must stay byte-identical (never edit IDs); additive classes go in the
  base, true variants shadow via the overlay (a merged class whose new property would
  change old levels at its default gives them the old value: `CEntity::WasPropertyRead`
  in its `Read_t`, see `Teleport.es`). The one exception: a property whose data
  moved out of properties may be removed if the class's `Read_t` still loads it from old
  saves/levels via `CEntity::GetRetiredProperty`; its number goes on the `RETIRED` list in
  `tools/golden-ids.py` and is never declared again. Procedures are numbered in file
  order (state codes, saved too), so a removed procedure leaves `retired N Target;` in its
  place (ECC reserves its N codes and points them at `Target`) and its name goes on
  `RETIRED_PROCEDURES`. `check.sh` runs `golden-ids.py check tools/golden-ids.txt` (the
  original layout, with each state code's procedure). This binds the classes retail
  levels place (`tools/level-classes.txt`) and their bases; runtime-only classes
  (`tools/runtime-classes.txt`: player, weapons, animator) are saved by member and
  procedure name in our own save format (original saves and demos are refused), so they
  change freely, with no retirements.
- No **retail** Croteam/Serious Sam game data in the repo (`SE1_00.gro` etc. — it comes from
  installs; our own test demos in `tools/demos/` don't count, though they embed a level).
  Croteam's engine resource bundle (`SE1_10.gro`) ships in their GPLv2 repo, so it is
  probably OK for *non-branded* base resources — but weigh carefully: art-under-GPL is
  ambiguous, and Croteam / Serious Engine **logos are trademarks** (using one may imply
  endorsement). Prefer CC/original assets; a textual "built on Serious Engine" credit is the
  safe reference.
- No third-party native mod code (mods = content + future scripts).
- `Engine/` is shared; do not fork it per game.

## Deprecated in this fork
- **GameSpy/GameAgent removed** — multiplayer is **direct-IP only**.
- **DirectX/Direct3D removed** — graphics is SDL2 + OpenGL (Vulkan is future).
- **Platform assembly in gameplay removed** — the Pandora port's ARM NEON hacks (BSP
  sphere test, ray casting) and the x87 `fistp`/`fyl2x` paths: they made 32-bit ARM
  and x86 compute gameplay differently. Gameplay code is portable C, the same on
  every build (`MathTest.cpp` checks it); don't add CPU-specific paths to it.

## Editors (wxWidgets port)
- `Sources/Tools/EditorKit/` is the base every editor builds on: `CEdApp` (the startup
  shared with SE1, `--open`, `--self-test`, `--version` through `ED_IMPLEMENT_APP`),
  `CEdCanvas` (a `wxGLCanvas` the engine renders into through `CHostSurface`; all
  canvases share one context), `EdPrefs` (`editors.toml`), the Content dialog, and
  the old EngineGui DLL's dialogs (`EngineGui.h`: `CEngineGUI`, the file requester
  over the merged content with thumbnails, the texture creation dialogs).
  `EdKitTest` is its own check (given a game, it also checks the requester and
  texture dialogs on that game's content). Include `EditorKit.h` first: wx and `wx/glcanvas.h`
  must come before the engine (`gl_types.h` defers to the system GL header then).
- Dialogs, menus, toolbars and shortcuts are `.xrc` files, converted once from the old
  `.rc` files (since deleted) by `tools/rc2xrc.py`, whose conventions EditorKit reads
  (`<IDR>_TOOLBAR`, `se1Accelerators`, stock IDs); edit the XRC by hand (sizers where
  layouts should grow). `se1_embed()` compiles them and `res/png/` into the editor.
  Look controls up by their old `IDC_` names (`EDCTRL`); `GetDlgItem(id)` stringizes
  its argument, so inside another macro pass `#id` to `EdGetDlgItem` (the argument
  would expand to `resource.h`'s number first).
- The editors' code keeps its MFC shape: `ED_COMMAND`/`ED_UPDATE` tables (`EdCommands.h`) replace
  message maps and keep the MFC route (active view, document, frame, app);
  `CEdDialog`/`CEdPropertyPage` (`EdDialog.h`) keep `DoDataExchange` and `DDX_*`;
  `CEdCtrl` stands for the `CButton`/`CComboBox`/... members, `CEdOwnerDrawButton`
  for owner-drawn ones; `EdGetKeyState` and `VK_*` (`EdKeys.h`) for key tests. Each
  editor's `StdH.h` includes `EdPortAids.h`, the MFC names the old code still uses
  (`typedef CTString CString`, `CButton` as `CEdCtrl`, `AfxMessageBox` and the like).
- 3D files reach the engine through `_pfnRead3DMesh_t` (`Engine/Math/Object3D.h`):
  EditorKit's `Ed3DImport.cpp` reads LightWave objects itself (the file's point list,
  which model frames and DEFINE_MAPPING need; assimp loses it), and OBJ/3DS through
  assimp. LightWave is deprecated: plain meshes only, for the existing model scripts
  (no weight or morph maps, no scenes, no SKA export); new formats come through assimp. `_fnmEditWriteDir` (the last
  `--folder`) is where an editor's files go; a `--self-test` saves only when that is a
  scratch folder on top of the game's (`EdSelfTestCanWrite`), never into an install.
- Never pass a `CTString` itself through `printf`-style varargs (only MSVC accepted
  it): cast to `(const char *)`. The MFC code is full of `(CTString&)` casts there.
- `--self-test` sets `_bNoErrorDialogs`: engine errors print instead of opening a
  message box, so no test waits on a dialog; wx's log goes to stderr and its errors
  (a bad XRC) fail the test.
- Plain-key shortcuts (no Ctrl/Alt, not F-keys) go on the views, the rest on the frame
  (`EdLoadAccelerators(..., EAK_COMMANDS)`), so edits and trees keep their keys.
- Code that reads the engine's input (`_pInput`: the WorldEditor's fly mode, test
  play) runs with `CEdEngineInput` on the window: the engine's host input mode takes
  the window's keys and mouse, and with game messages the game's message loop pumps
  the editor's events and reads the keys it posts (there is no SDL video in an editor).
- An editor's own flex/bison parser takes a prefix (SkaStudio's is `ska_yy`): the
  engine's console parser is unprefixed, and the executable's `yyin` would replace it.

## Gotchas
- **Never leave a shell that can run forever.** To wait for a long job (`check.sh`, a
  demo run), run the job itself in the background and wait for it to exit; don't start
  a second shell that polls for it. If a poll loop can't be avoided, give it a hard
  bound (`timeout 900 sh -c 'until …; do sleep 3; done'`) and never test with
  `pgrep -f '<pattern>'` from a shell whose own command line contains that pattern: it
  matches itself and never ends. Before finishing, list what you started
  (`ps -u $USER -o pid,etime,args`) and kill leftovers by PID (never `pkill -f`).
- **Never hand-edit or commit generated files** (they are gitignored and regenerate during
  the build): ECC output (`Sources/Entities*/*.h|cpp`), Bison/Flex (`**/Parser.*`,
  `**/Scanner.cpp`, `Sources/Engine/Ska/smcPars*`).
- C++17 is required; `Sources/External/toml++/toml.hpp`, `Sources/External/sol2/`,
  `Sources/External/lua51/`, `Sources/External/musl-math/` and
  `Sources/External/doctest/` are vendored (don't
  replace them; see their READMEs).
- **Never two random draws in one expression's unordered parts.** C++ leaves the
  order of a call's arguments and an operator's operands open (GCC: right to left on
  x86, left to right on ARM), so `FLOAT3D(FRnd(), FRnd(), FRnd())` desyncs those
  builds. Use braces, which evaluate in order (`FLOAT3D{FRnd(), FRnd(), FRnd()}`; ECC
  accepts a type keyword's braced list), or a local per draw. The `rnd-order` lint
  test fails on it.
- **Gameplay math is `se1m_sin`, `se1m_pow`, ...** (`musl-math/se1m.h`), not the C
  library's `sin`/`pow`, in `Sources/Entities` and the engine's gameplay math
  (`Sin`, `ATan2`, `Quaternion.h`): lockstep play, demos and saves need the same bits
  on every platform. `sqrt`, `floor`, `fmod` and the like are exact everywhere.
- SDL2, zlib, libvorbis and libmpg123 (and, for the editors, wxWidgets 3.2 and
  assimp) come from the system, never vendored; their
  licences and every in-repo exception are in `LICENSE.md`.
- Git signing is configured with no key: commit with `git commit --no-gpg-sign`.
- A commit AI touched ends with `Assisted-by: AGENT:MODEL` (e.g.
  `Assisted-by: Claude:claude-opus-5-5`), never a `Co-Authored-By` line for the AI.
- **A crashed or killed build leaves truncated (often zero-byte) object files** that make
  treats as up to date, so the next build links them and the modules fail to load with
  undefined symbols (e.g. `_apenPlayers`). After any build crash, always delete them
  before rebuilding: `find build -name '*.o' -size 0 -delete` (also any `*.o` newer than
  the crash that `nm` shows as empty), then rebuild with fewer jobs (`-j2`).
- **Nix builds each part on its own** (`flake.nix`, `nix/parts.nix`): `ecc`, `engine`,
  `game`, `exe`, `tools`, `editors` (wxWidgets: nixpkgs' wxGTK/wxOSX, `nix/wxmsw.nix`
  on Windows; `nix/assimp.nix`) and `games`, each from a `lib.fileset` of only the files it
  compiles plus the headers it includes, so an edit rebuilds only what depends on it.
  When a part starts including a new directory, add it to that part's fileset; CMake's
  `SE1_PARTS`/`SE1_PREBUILT` build one part against the others' installs.
- **MinGW builds the Unix path**: `PLATFORM_UNIX` and `PLATFORM_MINGW` are both set,
  so Windows-specific code goes under `PLATFORM_MINGW`. `PLATFORM_WIN32` and
  `_MSC_VER` are gone (MSVC stops the build). `Types.h` includes a trimmed `windows.h` with the
  engine's `ULONG`/`COLORREF` renamed while it is read; POSIX calls MinGW lacks go in
  `Engine/Base/PosixCompat.h`. GL under Wine is unverified. The editors get the
  full `windows.h` through wx: EditorKit's `EdWindows.h` reads it first, with the
  names that clash renamed; a new clash goes on its list.
- Compile-time `FIRST_ENCOUNTER` is gone; the remaining split is the TSE entity/HUD
  overlay — tracked in `docs/SPLITTING.md`.
- `docs/CORPUS.md`, `docs/GAMES.md` and `docs/*.jsonl` are generated by
  `docs/update_corpus.py` (uses `gh`); edit via the script, not by hand.

## Where to read first
- `README.md` — fork goals, CLI and config.
- `docs/FEATURES.md` — what this fork adds, inherits and removed.
- `docs/BUGFIX.md` — fixes to the base/fork SDL code and ported features.
- `docs/TODO.md` — deferred roadmap; `docs/SPLITTING.md` — remaining hardcoding/overlays.
- `docs/CORPUS.md`, `docs/GAMES.md` — fork/game catalogue.
