SE1 runs Serious Sam Classic: The First Encounter and The Second Encounter from an
installed copy of the game; no game data is included. `README.md` in each package
says how to point it at the game.

| Package | For |
| --- | --- |
| `SE1-*-linux-<cpu>.tar.gz` | Linux with glibc 2.36+ (Debian 12, Ubuntu 24.04 and newer), SE1 and the editors: extract anywhere, run `bin/SE1`; uses the system's SDL2, libvorbis, mpg123, LuaJIT (and GTK 3 for the editors) |
| `SE1-*-windows-x86_64.zip` | Windows 7 and newer, SE1 and the editors |
| `SE1-*-windows-xp-i686.zip` | Windows XP and newer, 32-bit, SE1 only: **no editors** (wxWidgets needs Windows 7) |
| `SHA256SUMS` | the checksums; every file also has a build provenance attestation (`gh attestation verify <file> -R <owner>/<repo>`) |

The packages aren't signed: on Windows, SmartScreen's "More info", then "Run
anyway" starts them.
