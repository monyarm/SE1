# Lua 5.1.5 (fallback VM)

PUC Lua 5.1.5 from https://www.lua.org/ftp/lua-5.1.5.tar.gz
(sha256 `2640fc56a795f29d28ef15e13c34a47e223960b0240e8cb0a82d9b0738695333`),
`src/` only, without the `lua`, `luac` and `print` programs, plus `etc/lua.hpp`
(sol2 includes it; without it a LuaJIT `lua.hpp` elsewhere on the path is found). MIT, see `COPYRIGHT`.

`bit.c` is LuaBitOp 1.0.3 (https://bitop.luajit.org/, MIT, licence in the file
header), so this VM offers the same `bit` library LuaJIT has built in.

The engine builds this only when LuaJIT is unavailable (`SE1_LUA`, see
`Sources/CMakeLists.txt`). Both VMs run the Lua 5.1 language; do not update this to
a later Lua without changing that rule.
