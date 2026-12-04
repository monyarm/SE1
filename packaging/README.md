# Packaging

How SE1's binary packages are made, and the recipes for distributions.

## Release packages (CI)

`.github/workflows/ci.yml` makes these on every push to `main` (the `nightly`
pre-release) and every `v*` tag (a release). Each is named by the build id
(`build-id.sh`), and carries `stage.sh`'s files: the `games/` profiles, the licences,
`README.package.md` as its README, and a `THIRD-PARTY.md` for the libraries inside.

| Package | Made by | Where |
| --- | --- | --- |
| `SE1-<id>-linux-<cpu>.tar.gz` (x86_64, aarch64) | `linux/tarball.sh` | Debian 12 container: the oldest supported Debian or Ubuntu LTS release that packages our dependencies. wxWidgets is `linux/wx.sh`'s static build of nixpkgs' version |
| `SE1-<id>-linux-x86_64.deb`, `.rpm` | `linux/debrpm.sh` (nfpm) | from the x86_64 tarball |
| `SE1-<id>-<cpu>.AppImage`, `SE1-Editors-<id>-<cpu>.AppImage` (+ `.zsync`) | `linux/appimage.sh` (linuxdeploy) | from the tarball, in the same container |
| `SE1-<id>-macos-aarch64.dmg` | `macos/dmg.sh` | macOS runner, from the aarch64-darwin Nix package (Intel Macs are tier 3: nixpkgs dropped x86_64-darwin) |
| `SE1-<id>-windows-x86_64.zip`, `SE1-<id>-windows-xp-i686.zip` | the `package` job | the Nix packages |

Every build for other machines passes `-DSE1_NATIVE_CPU=OFF` (a local build is
compiled for its own CPU).

The Linux files shared by the packages and the recipes: the desktop files, the
AppStream template (`io.github.monyarm.SE1.metainfo.xml.in`, filled in by
`linux/metainfo.sh`) and a placeholder icon.

## Distribution recipes (support tier 3)

Kept current and fixed when reported broken, but not built in CI: the tarball job
covers the CMake build they run, and the Nix builds cover the BSDs. All install with
`install.sh` (`<prefix>/lib/se1/{Bin,games}`, the programs linked into
`<prefix>/bin`, desktop files, AppStream, icon, licences).

| Recipe | For | Submitted to |
| --- | --- | --- |
| `arch/se1/PKGBUILD` | a release | the AUR |
| `arch/se1-git/PKGBUILD` | `main` | the AUR |
| `gentoo/games-engines/se1/se1-9999.ebuild` | `main`; renamed `se1-<version>.ebuild`, a release | an overlay |
| `freebsd/games/se1` | a release | FreeBSD ports (`make makesum` first) |
| `openbsd/games/se1` | a release | OpenBSD ports (`make makesum`, `make update-plist`, and `WANTLIB` from `make port-lib-depends-check` first) |
| `netbsd/games/se1` | a release | pkgsrc (`make makesum` first) |
| `homebrew/se1.rb` | the `.dmg` | a Homebrew tap |
| `scoop/se1.json` | the Windows zip | a Scoop bucket (it updates itself from GitHub releases) |

On a tag, the release job runs `fill-recipes.sh`, which fills in the version and the
checksums, and uploads the result as the `recipes-v<version>` workflow artifact.
