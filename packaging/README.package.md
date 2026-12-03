# SE1 — Serious Engine 1, unified

One engine for every Serious Engine 1 game: `SE1` runs Serious Sam Classic: The
First Encounter and The Second Encounter, and the mods made for them, from an
installed copy of the game. Source, issues and documentation:
<https://github.com/monyarm/SE1>.

## The game data

No game data comes with this package. You need an installed copy of the game:

- Serious Sam Classic: The First Encounter —
  <https://store.steampowered.com/app/41050/>
- Serious Sam Classic: The Second Encounter —
  <https://store.steampowered.com/app/41060/>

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

**Linux (tarball):** run `Bin/SE1`. The tarball uses the system's libraries for
everything every distribution packages:

| Distribution | Install |
| --- | --- |
| Debian, Ubuntu | `apt install libsdl2-2.0-0 libvorbisfile3 libmpg123-0 libluajit-5.1-2` |
| Fedora | `dnf install SDL2 libvorbis mpg123-libs luajit` |
| Arch | `pacman -S sdl2 libvorbis mpg123 luajit` |

The editors also need GTK 3, which every desktop has.

It needs glibc 2.36 or newer (Debian 12, Ubuntu 24.04, and newer releases of
the others).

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
they are in `Bin/`; the editor AppImage starts a picker, or one editor with
`--worldeditor`, `--modeler`, `--skastudio` or `--rcon`.

## Support

| Tier | What | Means |
| --- | --- | --- |
| 1 | Linux (x86_64, aarch64: tarball, AppImage), macOS, Windows | built and tested on every change, released |
| 1.5 | Windows XP | released; tested on current Windows |
| 2 | other Linux CPUs, FreeBSD, NetBSD, OpenBSD | built and tested on every change, no release package (build from source) |
| 3 | the distribution recipes in `packaging/` | kept current, fixed when reported broken, not tested |

## Licence

SE1 is free software under the GNU General Public License, version 2 (see
`LICENSE.md` and `licenses/`), as Croteam released Serious Engine 1.10. "Serious
Sam" and the Croteam and Serious Engine logos are trademarks of their owners;
this project is not endorsed by them.
