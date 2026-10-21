#include "Engine/StdH.h"
#include <Engine/Script/Se1LuaBackend.h>

extern "C" {
#include <lua.h>
#include <lauxlib.h>
#include <lualib.h>
#if SE1_LUA_LUAJIT
#include <luajit.h>
#else
// LuaBitOp (External/lua51/bit.c), built into the PUC Lua library
LUALIB_API int luaopen_bit(lua_State *L);
#endif
}

void SE_LuaBackendOpenBit(lua_State *L)
{
  lua_pushcfunction(L, luaopen_bit);
  lua_pushstring(L, "bit");
  lua_call(L, 1, 0);
}

const char *SE_LuaBackendName(void)
{
#if SE1_LUA_LUAJIT
  return LUAJIT_VERSION;
#else
  return LUA_RELEASE;
#endif
}
