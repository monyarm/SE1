#ifndef SE_INCL_SE1LUABACKEND_H
#define SE_INCL_SE1LUABACKEND_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

// The only code that differs between the two Lua VMs (LuaJIT and PUC Lua 5.1.5),
// so nothing else needs to know which one is built. Internal to the engine.
struct lua_State;

// Opens the `bit` library (LuaJIT's own, or LuaBitOp on PUC Lua).
void SE_LuaBackendOpenBit(lua_State *L);
// The VM's name and version, for logs.
const char *SE_LuaBackendName(void);

#endif
