# SE1 — Serious Engine 1, unified

One engine for every Serious Engine 1 game: `SE1` runs Serious Sam Classic: The
First Encounter and The Second Encounter, and the mods made for them, from an
installed copy of the game. Source, issues and documentation:
<https://github.com/monyarm/SE1>.

## The game data

No game data comes with this package. You need an installed copy of a supported game:

| Game | Status | Stores |
| --- | --- | --- |
| Serious Sam Classic: The First Encounter | supported | [Steam](https://store.steampowered.com/app/41050/), [GOG](https://www.gog.com/game/serious_sam_the_first_encounter) |
| Serious Sam Classic: The Second Encounter | supported | [Steam](https://store.steampowered.com/app/41060/), [GOG](https://www.gog.com/game/serious_sam_the_second_encounter) |
| Serious Sam Classics: Revolution | not tested | [Steam](https://store.steampowered.com/app/227780/) |
| Rakion | not supported | [Softnyx](https://rakion.softnyx.com/Downloads/GameDownload.aspx) |

Every other Serious Engine 1 game has no digital release.

Point SE1 at the install:

```
SE1 --folder "<path to the game>"
```

It recognizes which game it is. To keep an install for good, add it to
`config.toml` in the config directory (`~/.config/SE1/`, or `$XDG_CONFIG_HOME/SE1/`;
on Windows `%APPDATA%\SE1\`):

```toml
[game.tse]
type = "tse"
folders = ["/path/to/Serious Sam Classic The Second Encounter"]
```

and start it by name: `SE1 tse`.

## Running it

**Linux (tarball):** extract it anywhere and run `bin/SE1`. The game profiles are in
`share/se1/games/`, the engine and its modules in `lib/se1/`. The tarball uses the
system's libraries for everything every distribution packages:

| Distribution | Install |
| --- | --- |
| Debian, Ubuntu | `apt install libsdl2-2.0-0 libvorbisfile3 libmpg123-0 libluajit-5.1-2` |
| Fedora | `dnf install SDL2 libvorbis mpg123-libs luajit` |
| Arch | `pacman -S sdl2 libvorbis mpg123 luajit` |

The editors also need GTK 3, which every desktop has.

It needs glibc 2.36 or newer (Debian 12, Ubuntu 24.04, and newer releases of
the others).

**Linux (.deb, .rpm):** install it and run `SE1`; the same tree goes to `/usr`.

**Linux (AppImage):** make it executable (`chmod +x SE1-*.AppImage`) and run it. It
carries everything it needs.

**macOS:** the app isn't signed. The first time, right-click `SE1.app` and choose
Open (or run `xattr -dr com.apple.quarantine SE1.app`); after that it opens
normally.

**Windows:** the executables aren't signed. If SmartScreen stops the first start,
choose "More info", then "Run anyway". The Windows XP package has no editors
(wxWidgets needs Windows 7 or newer).

## The editors

WorldEditor, Modeler, SeriousSkaStudio and RCon take the same game arguments as
`SE1` (`--folder`, a configured game's name). In the Linux and Windows packages
they are in `bin/` (Windows: `Bin/`); the editor AppImage starts a picker, or one editor with
`--worldeditor`, `--modeler`, `--skastudio` or `--rcon`.

## Support

| Platform | Architectures | Tier | Packages |
| --- | --- | --- | --- |
| Linux | x86_64, aarch64 | 1 | tarball, AppImage; `.deb` and `.rpm` on x86_64 |
| Linux | i686, armv7l, riscv64, loongarch64, ppc64le, mipsel | 2 | none (build from source) |
| macOS | aarch64 | 1 | `.dmg` |
| macOS | x86_64 | 3 | none (build from source; nixpkgs dropped Intel Macs) |
| Windows | x86_64 | 1 | zip |
| Windows XP | i686 | 1.5 | zip, without the editors |
| BSD (FreeBSD, NetBSD, OpenBSD) | x86_64 | 2 | none (build from source) |
| Distribution recipes (`packaging/` in the source) | as the distribution builds them | 3 | AUR, Gentoo, BSD ports, Homebrew, Scoop |

- **Tier 1:** built and tested on every change, released.
- **Tier 1.5:** released; its tests run on current Windows, which checks its code but
  not XP's API level.
- **Tier 2:** built and tested on every change (Nix), no release package.
- **Tier 3:** kept current and fixed when reported broken, not built in CI.

## Licence

SE1 is free software under the GNU General Public License, version 2 (see
`LICENSE.md` and `licenses/`), as Croteam released Serious Engine 1.10. "Serious
Sam" and the Croteam and Serious Engine logos are trademarks of their owners;
this project is not endorsed by them.
