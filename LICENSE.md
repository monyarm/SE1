# License

This engine is free software under the **GNU General Public License, version 2
only** ([`licenses/GPL-2.0.txt`](licenses/GPL-2.0.txt)), the licence Croteam released
Serious Engine 1.10 under. That covers everything in this repository unless a file
says otherwise; the exceptions are listed below.

Croteam's file headers grant "version 2 of the GNU General Public License" with no
"or any later version", so the engine as a whole is GPLv2-only. The "later version"
wording in the GPL text itself (section 9, and the "How to Apply" template at the
end) describes how a program *could* grant that option; it isn't a grant.

## Code in this repository under other licences

Each is compatible with GPLv2, and keeps its own copyright notice in its files.

| Code | Licence | Text |
| --- | --- | --- |
| `Sources/External/sol2/` (sol2, Rapptz, ThePhD and contributors) | MIT | [`licenses/MIT.txt`](licenses/MIT.txt), notice in `Sources/External/sol2/LICENSE.txt` |
| `Sources/External/toml++/` (toml++, Mark Gillard) | MIT | [`licenses/MIT.txt`](licenses/MIT.txt), notice in `toml.hpp` |
| `Sources/External/lua51/` (PUC Lua 5.1.5, Lua.org, PUC-Rio) | MIT | [`licenses/MIT.txt`](licenses/MIT.txt), notice in `Sources/External/lua51/COPYRIGHT` |
| `Sources/External/doctest/` (doctest, Viktor Kirilov) | MIT | [`licenses/MIT.txt`](licenses/MIT.txt), notice in `Sources/External/doctest/LICENSE.txt` |
| `Sources/External/musl-math/` (musl libm subset: Rich Felker et al., Arm Limited, and Sun Microsystems' fdlibm) | MIT; the fdlibm files under Sun's permissive notice | [`licenses/MIT.txt`](licenses/MIT.txt), notice in `Sources/External/musl-math/COPYRIGHT`, Sun's in each file |
| `Sources/cmake/FindSDL2.cmake` (Kitware, Inc.) | BSD-3-Clause | [`licenses/BSD-3-Clause.txt`](licenses/BSD-3-Clause.txt) |

Parsers generated during the build from our `.y` grammars contain Bison's skeleton,
which is GPLv3+ with the **Bison special exception**: the exception lets the
generated parser be used under any licence, so it is part of the GPLv2 engine like
the grammar it comes from. No generated parser is committed.

## Libraries from the system

These are not in the repository: the build finds them on the system (Nix provides
them), and a binary distribution must carry their licences.

| Library | Used for | Licence |
| --- | --- | --- |
| SDL2 | video, input, audio, threads | zlib |
| zlib | archives and network compression | zlib |
| libogg, libvorbis (vorbisfile) | Ogg Vorbis music and sounds | BSD-3-Clause |
| libmpg123 | MP3 music and sounds | LGPL-2.1-or-later |
| LuaJIT (when available) | the Lua VM | MIT |
| wxWidgets 3.2 (editors only) | the editors' windows, dialogs and GL views | wxWindows Library Licence 3.1 (LGPL-2.0-or-later with an exception for binaries) |
| assimp (editors only) | importing and exporting 3D models (3D Studio, OBJ) | BSD-3-Clause |

## Contributing code

New code is GPLv2, or under a licence compatible with it: GPL-2.0-or-later,
LGPL-2.1, MIT, BSD, zlib and similar permissive licences. **Not** GPLv3-only,
LGPLv3 or Apache-2.0: none of these can be combined with GPLv2-only code. A
dependency with such a licence can't be linked into the engine either.

## Game data and trademarks

No Croteam game data ships here; it comes from an installed copy of the games.
"Serious Sam" and the Croteam and Serious Engine logos are trademarks of their
owners; this fork is not endorsed by them.
