#ifndef SE_INCL_SE1LUA_H
#define SE_INCL_SE1LUA_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/Base.h>
#include <sol/forward.hpp>
#include <string>

// The engine's Lua runtime: one sandboxed Lua 5.1 VM (LuaJIT, or PUC Lua 5.1.5
// where LuaJIT is unavailable; scripts can't tell which).
//
// Scripts are found by a relative path ("ui/hud/TFE.lua"): the content VFS first,
// so mods add or override scripts like any other file, then the shipped data
// directories of the active game (SE_ConfigDataDirs). `require "a.b"` loads
// "a/b.lua" the same way. Each script runs in its own environment over the shared
// globals, so a global it sets is its own, and gets `base_script()`: what the same
// path returns from the shipped layers under it (a mod's or Sam1's script extends
// base's that way).
//
// setcvar writes only `user` shell symbols, the ones the console offers players.
//
// The sandbox is the only protection: no io, os, debug or package, no loading of
// code except through require, and no precompiled chunks.

// Creates the VM (once; later calls do nothing).
ENGINE_API void SE_LuaInit(void);
ENGINE_API void SE_LuaShutdown(void);
// The VM, created on first use.
ENGINE_API sol::state &SE_Lua(void);
// "LuaJIT 2.1..." or "Lua 5.1.5", for logs.
ENGINE_API const char *SE_LuaVmName(void);

// Runs the script at `path` and gives back what it returned. Returns false, after
// printing `file:line: message` to the console, when it is missing or fails; the
// caller then keeps its C++ default.
ENGINE_API bool SE_LuaRunFile(const char *path, sol::object &result);

// Reports a failed protected call (`what` names the caller) to the console.
ENGINE_API void SE_LuaReport(const char *what, const char *message);

// Forgets every module `require` has loaded, so the next require reads it again.
ENGINE_API void SE_LuaForgetModules(void);

// `--lua-selftest`: checks the sandbox, module loading and mod overrides; prints
// each case and returns the number that failed.
ENGINE_API int SE_LuaSelfTest(void);

#endif
