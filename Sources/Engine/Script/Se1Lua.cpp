#include "Engine/StdH.h"
#include <Engine/Script/Se1Lua.h>
#include <Engine/Script/Se1LuaBackend.h>
#include <Engine/Base/Console.h>
#include <Engine/Base/Console_internal.h>
#include <Engine/Base/CRC.h>
#include <Engine/Base/CRCTable.h>
#include <Engine/Base/Shell.h>
#include <Engine/Base/Shell_internal.h>
#include <Engine/Base/Stream.h>
#include <Engine/Base/Translation.h>
#include <Engine/Game/Se1Config.h>
#include <Engine/Game/Se1GameInfo.h>
#include <Engine/Game/Se1Vfs.h>
#include <Engine/Templates/AllocationArray.h>
#include <Engine/Templates/AllocationArray.cpp>

#include <sol/sol.hpp>
#include <algorithm>
#include <fstream>
#include <dirent.h>
#include <map>
#include <set>
#include <sstream>
#include <stdexcept>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/stat.h>

extern CAllocationArray<ShellType> _shell_ast;   // Engine/Base/ShellTypes.cpp

static sol::state *_pLua = NULL;
// require's cache: module name -> what the module returned.
static sol::table *_ptLoaded = NULL;

// Before the console exists (the early self-check flags) messages go to stderr.
static void lua_print_line(const std::string &str)
{
  if (_pConsole != NULL) CPrintF("%s\n", str.c_str());
  else fprintf(stderr, "%s\n", str.c_str());
}

void SE_LuaReport(const char *what, const char *message)
{
  lua_print_line(std::string("Lua: ") + (what != NULL ? what : "") + ": " + (message != NULL ? message : ""));
}

static bool read_file(const std::string &path, std::string &out)
{
  std::ifstream f(path.c_str(), std::ios::binary);
  if (!f) return false;
  std::ostringstream ss;
  ss << f.rdbuf();
  out = ss.str();
  return true;
}

// Where a script was found: the content VFS, or one of SE_ConfigDataDirs().
static const int LAYER_VFS = -1;
static const int LAYER_TOP = -2;   // search from the top

// Finds `rel` ('/'-separated, relative): the content VFS first (archives and
// folders, last-wins, as for any file), then the game's shipped data directories,
// highest first. With `iBelow` it looks only in the layers under that one.
static bool find_script_file(const std::string &rel, std::string &code, int iBelow, int &iLayer)
{
  iLayer = LAYER_VFS;
  if (iBelow != LAYER_TOP) {
    // below a layer: only the shipped directories under it
  } else if (_fnmApplicationPath != "") {
    // the engine is up: the stream layer resolves archives and folders together
    std::string strEngine = rel;
    for (char &c : strEngine) if (c == '/') c = '\\';
    const CTFileName fnm(strEngine.c_str(), 0);
    if (FileExists(fnm)) {
      try {
        CTString str;
        str.Load_t(fnm);
        code = (const char *)str;
        return true;
      } catch (const char *) {}
    }
  } else {
    // before the engine starts only folder sources can be read
    std::string strFull;
    if (SE_VfsFindLoose(rel.c_str(), 0, strFull) >= 0 && read_file(strFull, code)) return true;
  }
  const std::vector<std::string> dirs = SE_ConfigDataDirs();
  for (int i = iBelow == LAYER_TOP ? 0 : iBelow + 1; i < (int)dirs.size(); i++) {
    if (read_file(dirs[i] + "/" + rel, code)) { iLayer = i; return true; }
  }
  return false;
}

// The gameplay scripts (what the loaders SE_LuaAddGameplayLoader names read, with
// their super chains and modules): each lookup and what it found. A save
// keeps them, so loading it runs these copies, not whatever the files say now.
struct ScriptCopy { std::string code; int iLayer; };
static std::map<std::pair<std::string, int>, ScriptCopy> _mapGameplayScripts;
static bool _bRecordScripts = false, _bUseCopies = false;
static std::vector<void (*)(void)> _apfnGameplayLoaders;

static bool find_script(const std::string &rel, std::string &code, int iBelow, int &iLayer)
{
  const std::pair<std::string, int> key(rel, iBelow);
  if (_bUseCopies) {
    std::map<std::pair<std::string, int>, ScriptCopy>::const_iterator it = _mapGameplayScripts.find(key);
    if (it != _mapGameplayScripts.end()) { code = it->second.code; iLayer = it->second.iLayer; return true; }
  }
  if (!find_script_file(rel, code, iBelow, iLayer)) return false;
  if (_bRecordScripts) { ScriptCopy &sc = _mapGameplayScripts[key]; sc.code = code; sc.iLayer = iLayer; }
  return true;
}

static int lua_super(lua_State *L);
static int lua_here(lua_State *L);
static int lua_kind_call(lua_State *L);

// The helpers every script gets for one kind of item, each a file of its own
// (`weapons/colt.lua`): weapon("colt") is require "weapons.colt", the item as the
// top layer has it; weapon.super("colt") and weapon.here("colt") are
// super("weapons.colt") and here("weapons.colt"). (Difficulties have none: the
// menus' `difficulty` is the engine's levels.)
static const char *const _astrKinds[][2] = {
  { "weapon", "weapons" }, { "ammo", "ammo" }, { "projectile", "projectiles" },
};

// Loads `rel` as a function with its own environment over the globals. Throws on
// failure, which sol turns into a Lua error when called from a script.
static sol::protected_function load_script(const std::string &rel, int iBelow = LAYER_TOP, int *piLayer = NULL)
{
  std::string code;
  int iLayer;
  if (!find_script(rel, code, iBelow, iLayer)) {
    throw std::runtime_error(iBelow == LAYER_TOP ? "no script '" + rel + "'" : "no script '" + rel + "' below this one");
  }
  if (piLayer != NULL) *piLayer = iLayer;
  // precompiled chunks can break out of any sandbox, so only source is loaded
  if (!code.empty() && code[0] == '\x1b') throw std::runtime_error(rel + ": precompiled chunks are not loaded");
  sol::state &L = SE_Lua();
  sol::load_result lr = L.load_buffer(code.data(), code.size(), "@" + rel);
  if (!lr.valid()) {
    sol::error e = lr;
    throw std::runtime_error(e.what());
  }
  sol::protected_function fn = lr;
  sol::environment env(L, sol::create, L.globals());
  // super(): what the same script one layer down returns, so a game or mod
  // changes the shipped version instead of copying it; super("a.b") is another
  // script from the layers under this one, and here("a.b") one from this layer only.
  // Each closure holds (this script, its layer, the module prefix of its argument).
  lua_State *LS = L.lua_state();
  env.push();
  const auto push_closure = [&](lua_CFunction pfn, const std::string &strPrefix) {
    lua_pushstring(LS, rel.c_str());
    lua_pushinteger(LS, iLayer);
    lua_pushstring(LS, strPrefix.c_str());
    lua_pushcclosure(LS, pfn, 3);
  };
  push_closure(&lua_super, "");
  lua_setfield(LS, -2, "super");
  push_closure(&lua_here, "");
  lua_setfield(LS, -2, "here");
  for (size_t i = 0; i < sizeof(_astrKinds) / sizeof(_astrKinds[0]); i++) {
    const std::string strPrefix = std::string(_astrKinds[i][1]) + ".";
    lua_newtable(LS);
    push_closure(&lua_super, strPrefix);
    lua_setfield(LS, -2, "super");
    push_closure(&lua_here, strPrefix);
    lua_setfield(LS, -2, "here");
    lua_newtable(LS);
    lua_pushstring(LS, strPrefix.c_str());
    lua_pushcclosure(LS, &lua_kind_call, 1);
    lua_setfield(LS, -2, "__call");
    lua_setmetatable(LS, -2);
    lua_setfield(LS, -2, _astrKinds[i][0]);
  }
  lua_pop(LS, 1);
  env.set_on(fn);
  return fn;
}

// Runs the script `rel` from the layers under `iBelow` and pushes its result. With
// `iOnly` it has to be found in that layer.
static bool run_below(lua_State *L, const std::string &rel, int iBelow, std::string &err, int iOnly = LAYER_TOP)
{
  try {
    int iLayer;
    sol::protected_function fn = load_script(rel, iBelow, &iLayer);
    if (iOnly != LAYER_TOP && iLayer != iOnly) { err = "no script '" + rel + "' in this layer"; return false; }
    sol::protected_function_result r = fn();
    if (!r.valid()) { sol::error e = r; err = e.what(); return false; }
    sol::object result = r.get<sol::object>();
    result.push(L);
    return true;
  } catch (const std::exception &e) {
    err = e.what();
    return false;
  }
}

static bool module_path(const std::string &name, std::string &rel);
static bool require_module(lua_State *L, const std::string &name, std::string &err);

// The script super/here name: the caller's own, or the module in argument 1
// (with the closure's prefix: weapon.super("colt") is "weapons.colt").
static bool target_path(lua_State *L, bool bOwn, std::string &rel, std::string &err)
{
  if (bOwn && lua_isnoneornil(L, 1)) { rel = lua_tostring(L, lua_upvalueindex(1)); return true; }
  if (!lua_isstring(L, 1)) { err = "expected a script name"; return false; }
  const std::string name = std::string(lua_tostring(L, lua_upvalueindex(3))) + lua_tostring(L, 1);
  if (!module_path(name, rel)) { err = "bad module name '" + name + "'"; return false; }
  return true;
}

// Raised only after the C++ objects are gone (see lua_require).
static int lua_super(lua_State *L)
{
  bool bOk;
  {
    std::string err, rel;
    bOk = target_path(L, true, rel, err) && run_below(L, rel, (int)lua_tointeger(L, lua_upvalueindex(2)), err);
    if (!bOk) lua_pushstring(L, err.c_str());
  }
  if (!bOk) return lua_error(L);
  return 1;
}

// here("a.b"): the script from the caller's layer only. The layers are searched
// from the one above it (LAYER_VFS - 1 is LAYER_TOP), and it has to be found first.
static int lua_here(lua_State *L)
{
  bool bOk;
  {
    std::string err, rel;
    const int iLayer = (int)lua_tointeger(L, lua_upvalueindex(2));
    bOk = target_path(L, false, rel, err) && run_below(L, rel, iLayer - 1, err, iLayer);
    if (!bOk) lua_pushstring(L, err.c_str());
  }
  if (!bOk) return lua_error(L);
  return 1;
}

// weapon("colt"): require "weapons.colt".
static int lua_kind_call(lua_State *L)
{
  bool bOk;
  {
    std::string err;
    const char *strName = lua_tostring(L, 2);
    bOk = strName != NULL && require_module(L, std::string(lua_tostring(L, lua_upvalueindex(1))) + strName, err);
    if (!bOk) lua_pushstring(L, strName == NULL ? "expected a name" : err.c_str());
  }
  if (!bOk) return lua_error(L);
  return 1;
}

// A module name is dotted words: "ui.hud.common" -> "ui/hud/common.lua".
static bool module_path(const std::string &name, std::string &rel)
{
  if (name.empty() || name[0] == '.' || name[name.size() - 1] == '.') return false;
  rel.clear();
  for (size_t i = 0; i < name.size(); i++) {
    const char c = name[i];
    if (c == '.') {
      if (name[i + 1] == '.') return false;
      rel += '/';
    } else if (isalnum((unsigned char)c) || c == '_' || c == '-') {
      rel += c;
    } else {
      return false;
    }
  }
  rel += ".lua";
  return true;
}

// Loads (or returns the cached) module `name`. Gives the error text instead when
// it fails.
static bool require_module(lua_State *L, const std::string &name, std::string &err)
{
  sol::table &loaded = *_ptLoaded;
  sol::object cached = loaded[name];
  if (cached.valid() && cached.get_type() != sol::type::lua_nil) {
    cached.push(L);
    return true;
  }
  std::string rel;
  if (!module_path(name, rel)) { err = "bad module name '" + name + "'"; return false; }
  try {
    sol::protected_function fn = load_script(rel);
    sol::protected_function_result r = fn(name);
    if (!r.valid()) {
      sol::error e = r;
      err = e.what();
      return false;
    }
    sol::object result = r.get<sol::object>();
    if (!result.valid() || result.get_type() == sol::type::lua_nil) result = sol::make_object(L, true);
    loaded[name] = result;
    result.push(L);
    return true;
  } catch (const std::exception &e) {
    err = e.what();
    return false;
  }
}

// The names of the scripts directly in `dir` ("weapons"), in every layer: the content
// VFS and every shipped data directory. A save's copies stand in for the files.
static std::set<std::string> list_scripts(const std::string &dir)
{
  std::set<std::string> names;
  const std::string strPrefix = dir + "/";
  const auto add = [&](const std::string &file) {
    if (file.size() > 4 && file.compare(file.size() - 4, 4, ".lua") == 0) names.insert(file.substr(0, file.size() - 4));
  };
  if (_bUseCopies) {
    for (std::map<std::pair<std::string, int>, ScriptCopy>::const_iterator it = _mapGameplayScripts.begin(); it != _mapGameplayScripts.end(); ++it) {
      const std::string &rel = it->first.first;
      if (it->first.second != LAYER_TOP || rel.compare(0, strPrefix.size(), strPrefix) != 0) continue;
      if (rel.find('/', strPrefix.size()) == std::string::npos) add(rel.substr(strPrefix.size()));
    }
    return names;
  }
  if (_fnmApplicationPath != "") {
    std::string strEngine = strPrefix;
    for (char &c : strEngine) if (c == '/') c = '\\';
    CDynamicStackArray<CTFileName> afnm;
    MakeDirList(afnm, CTString(strEngine.c_str()), CTString("*.lua"), 0);
    for (INDEX i = 0; i < afnm.Count(); i++) add((const char *)afnm[i].FileName() + std::string(".lua"));
  } else {
    // before the engine starts only folder sources can be read
    for (int iSrc = 0; iSrc < SE_VfsCount(); iSrc++) {
      if (!SE_VfsIsFolder(iSrc) || !SE_VfsEnabled(iSrc)) continue;
      const std::vector<std::string> &astr = SE_VfsFolderFiles(iSrc);
      for (size_t i = 0; i < astr.size(); i++) {
        if (astr[i].size() <= strPrefix.size() || strcasecmp(astr[i].substr(0, strPrefix.size()).c_str(), strPrefix.c_str()) != 0) continue;
        if (astr[i].find('/', strPrefix.size()) == std::string::npos) add(astr[i].substr(strPrefix.size()));
      }
    }
  }
  const std::vector<std::string> dirs = SE_ConfigDataDirs();
  for (size_t i = 0; i < dirs.size(); i++) {
    DIR *pd = opendir((dirs[i] + "/" + dir).c_str());
    if (pd == NULL) continue;
    for (struct dirent *pde = readdir(pd); pde != NULL; pde = readdir(pd)) add(pde->d_name);
    closedir(pd);
  }
  return names;
}

// items("weapons"): every weapons/<name>.lua of any layer, by name, as
// require "weapons.<name>" gives it. One that returns no table (false, to take an
// item out) is left out.
static bool collect_items(lua_State *L, const std::string &kind, std::string &err)
{
  std::string rel;
  if (!module_path(kind, rel)) { err = "bad item kind '" + kind + "'"; return false; }
  const std::set<std::string> names = list_scripts(rel.substr(0, rel.size() - 4));   // "a/b.lua" -> "a/b"
  lua_newtable(L);
  for (std::set<std::string>::const_iterator it = names.begin(); it != names.end(); ++it) {
    std::string strModule = kind + "." + *it;
    if (!module_path(strModule, rel)) continue;
    if (!require_module(L, strModule, err)) { lua_pop(L, 1); return false; }
    if (lua_istable(L, -1)) lua_setfield(L, -2, it->c_str());
    else lua_pop(L, 1);
  }
  return true;
}

// Bound as raw C functions: a Lua error unwinds without running destructors on
// PUC Lua and is a foreign exception to LuaJIT, so these raise it only after
// every C++ object of theirs is gone.
static int lua_require(lua_State *L)
{
  bool bOk;
  {
    std::string err;
    bOk = require_module(L, luaL_checkstring(L, 1), err);
    if (!bOk) lua_pushstring(L, err.c_str());
  }
  if (!bOk) return lua_error(L);
  return 1;
}

static int lua_items(lua_State *L)
{
  bool bOk;
  {
    std::string err;
    bOk = collect_items(L, luaL_checkstring(L, 1), err);
    if (!bOk) lua_pushstring(L, err.c_str());
  }
  if (!bOk) return lua_error(L);
  return 1;
}

static int lua_collectgarbage(lua_State *L)
{
  if (!lua_isnoneornil(L, 1) && strcmp(luaL_checkstring(L, 1), "count") != 0) {
    return luaL_error(L, "collectgarbage only answers \"count\"");
  }
  lua_pushnumber(L, lua_gc(L, LUA_GCCOUNT, 0) + lua_gc(L, LUA_GCCOUNTB, 0) / 1024.0);
  return 1;
}

// pairs() in a fixed order: numbers ascending, then strings bytewise, then false,
// true. Both VMs order hash keys by their own (LuaJIT: per-run seeded) hashes, so
// the built-in order differs between machines, which gameplay data can't allow.
// Keys of other types have no fixed order and raise an error.
struct OrderedKey {
  int rank;   // 0 number, 1 string, 2 boolean
  double num;
  std::string str;
  bool operator<(const OrderedKey &o) const {
    if (rank != o.rank) return rank < o.rank;
    return rank == 1 ? str < o.str : num < o.num;
  }
};

static int lua_ordered_next(lua_State *L)
{
  // upvalue 1: the sorted keys, upvalue 2: the position in them
  const int ctKeys = (int)lua_objlen(L, lua_upvalueindex(1));
  for (int i = (int)lua_tointeger(L, lua_upvalueindex(2)) + 1; i <= ctKeys; i++) {
    lua_pushinteger(L, i);
    lua_replace(L, lua_upvalueindex(2));
    lua_rawgeti(L, lua_upvalueindex(1), i);
    lua_pushvalue(L, -1);
    lua_rawget(L, 1);
    if (!lua_isnil(L, -1)) return 2;   // a key removed while iterating is skipped
    lua_pop(L, 2);
  }
  return 0;
}

static int lua_ordered_pairs(lua_State *L)
{
  luaL_checktype(L, 1, LUA_TTABLE);
  // check the key types first, so the error is raised before any C++ object exists
  lua_pushnil(L);
  while (lua_next(L, 1) != 0) {
    lua_pop(L, 1);
    const int t = lua_type(L, -1);
    if (t != LUA_TNUMBER && t != LUA_TSTRING && t != LUA_TBOOLEAN) {
      return luaL_error(L, "pairs: a %s key has no fixed order", lua_typename(L, t));
    }
  }
  {
    std::vector<OrderedKey> keys;
    lua_pushnil(L);
    while (lua_next(L, 1) != 0) {
      lua_pop(L, 1);
      OrderedKey k;
      const int t = lua_type(L, -1);
      k.rank = t == LUA_TNUMBER ? 0 : t == LUA_TSTRING ? 1 : 2;
      k.num = t == LUA_TBOOLEAN ? (double)lua_toboolean(L, -1) : t == LUA_TNUMBER ? lua_tonumber(L, -1) : 0.0;
      if (t == LUA_TSTRING) {
        size_t len;
        const char *str = lua_tolstring(L, -1, &len);
        k.str.assign(str, len);
      }
      keys.push_back(k);
    }
    std::sort(keys.begin(), keys.end());
    lua_createtable(L, (int)keys.size(), 0);
    for (size_t i = 0; i < keys.size(); i++) {
      const OrderedKey &k = keys[i];
      if (k.rank == 0) lua_pushnumber(L, k.num);
      else if (k.rank == 1) lua_pushlstring(L, k.str.data(), k.str.size());
      else lua_pushboolean(L, k.num != 0.0);
      lua_rawseti(L, -2, (int)i + 1);
    }
  }
  lua_pushinteger(L, 0);
  lua_pushcclosure(L, &lua_ordered_next, 2);
  lua_pushvalue(L, 1);
  lua_pushnil(L);
  return 3;
}

// math.random/randomseed on one generator of ours (xorshift32), so a seed gives
// the same numbers on both VMs and every platform (libc rand() differs).
static const uint32_t RANDOM_DEFAULT_SEED = 2463534242U;
static uint32_t _ulRandom = RANDOM_DEFAULT_SEED;

void SE_LuaRandomSeed(uint32_t ulSeed)
{
  _ulRandom = ulSeed != 0 ? ulSeed : RANDOM_DEFAULT_SEED;
}

static int lua_random(lua_State *L)
{
  _ulRandom ^= _ulRandom << 13;
  _ulRandom ^= _ulRandom >> 17;
  _ulRandom ^= _ulRandom << 5;
  const double r = _ulRandom / 4294967296.0;   // [0,1)
  switch (lua_gettop(L)) {
  case 0:
    lua_pushnumber(L, r);
    return 1;
  case 1: {
    const int iHigh = luaL_checkint(L, 1);
    luaL_argcheck(L, 1 <= iHigh, 1, "interval is empty");
    lua_pushnumber(L, floor(r * iHigh) + 1);
    return 1;
  }
  case 2: {
    const int iLow = luaL_checkint(L, 1);
    const int iHigh = luaL_checkint(L, 2);
    luaL_argcheck(L, iLow <= iHigh, 2, "interval is empty");
    lua_pushnumber(L, floor(r * (iHigh - iLow + 1)) + iLow);
    return 1;
  }
  default:
    return luaL_error(L, "wrong number of arguments");
  }
}

static int lua_randomseed(lua_State *L)
{
  SE_LuaRandomSeed((uint32_t)(int64_t)luaL_checknumber(L, 1));
  return 0;
}

static ShellTypeType symbol_type(const CShellSymbol *pss)
{
  return (pss->ss_istType >= 0 && pss->ss_istType < _shell_ast.Count())
    ? _shell_ast[pss->ss_istType].st_sttType : STT_ILLEGAL;
}

// A shell symbol's value (INDEX/FLOAT as a number, CTString as a string), or nil.
static sol::object lua_cvar(sol::this_state ts, const std::string &name)
{
  sol::state_view L(ts);
  CShellSymbol *pss = (_pShell != NULL) ? _pShell->GetSymbol(name.c_str(), TRUE) : NULL;
  if (pss == NULL || pss->ss_pvValue == NULL) return sol::make_object(L, sol::lua_nil);
  switch (symbol_type(pss)) {
  case STT_INDEX:  return sol::make_object(L, (double)*(INDEX *)pss->ss_pvValue);
  case STT_FLOAT:  return sol::make_object(L, (double)*(FLOAT *)pss->ss_pvValue);
  case STT_STRING: return sol::make_object(L, std::string((const char *)*(CTString *)pss->ss_pvValue));
  default:         return sol::make_object(L, sol::lua_nil);
  }
}

// Sets a `user` shell symbol: what a player can already set from the console
// (the menu options and their like). Internal and constant ones are refused.
static bool lua_setcvar(const std::string &name, sol::object value)
{
  CShellSymbol *pss = (_pShell != NULL) ? _pShell->GetSymbol(name.c_str(), TRUE) : NULL;
  if (pss == NULL || pss->ss_pvValue == NULL) return false;
  if (!(pss->ss_ulFlags & SSF_USER)) return false;
  if (pss->ss_ulFlags & SSF_CONSTANT) return false;
  switch (symbol_type(pss)) {
  case STT_INDEX:
    if (!value.is<double>()) return false;
    *(INDEX *)pss->ss_pvValue = (INDEX)value.as<double>();
    return true;
  case STT_FLOAT:
    if (!value.is<double>()) return false;
    *(FLOAT *)pss->ss_pvValue = (FLOAT)value.as<double>();
    return true;
  case STT_STRING:
    if (!value.is<std::string>()) return false;
    *(CTString *)pss->ss_pvValue = value.as<std::string>().c_str();
    return true;
  default:
    return false;
  }
}

static void lua_print(sol::variadic_args va, sol::this_state ts)
{
  sol::state_view L(ts);
  sol::protected_function tostring = L["tostring"];
  std::string str;
  for (size_t i = 0; i < va.size(); i++) {
    if (i > 0) str += "\t";
    sol::protected_function_result r = tostring(va[i]);
    str += r.valid() ? r.get<std::string>() : std::string("?");
  }
  lua_print_line(str);
}

static void build_state(sol::state &L)
{
  L.open_libraries(sol::lib::base, sol::lib::string, sol::lib::table, sol::lib::math);
  SE_LuaBackendOpenBit(L.lua_state());

  // the sandbox: nothing that reads files, loads code or reaches outside
  static const char *astrRemove[] = {
    "dofile", "loadfile", "load", "loadstring", "setfenv", "getfenv", "newproxy",
    "gcinfo", "module", "require", "collectgarbage", "next", "io", "os", "debug", "package", "jit",
  };
  for (size_t i = 0; i < sizeof(astrRemove)/sizeof(astrRemove[0]); i++) L[astrRemove[i]] = sol::lua_nil;
  L["string"]["dump"] = sol::lua_nil;
  lua_register(L.lua_state(), "collectgarbage", &lua_collectgarbage);
  lua_register(L.lua_state(), "require", &lua_require);
  lua_register(L.lua_state(), "items", &lua_items);
  lua_register(L.lua_state(), "pairs", &lua_ordered_pairs);
  lua_State *LS = L.lua_state();
  lua_getglobal(LS, "math");
  lua_pushcfunction(LS, &lua_random);
  lua_setfield(LS, -2, "random");
  lua_pushcfunction(LS, &lua_randomseed);
  lua_setfield(LS, -2, "randomseed");
  lua_pop(LS, 1);
  L["print"] = &lua_print;

  // engine bindings: in `se` and as globals of the same name
  sol::table se = L.create_named_table("se");
  sol::table game = L.create_table();
  game["id"] = std::string(SE_GetGameInfo().id != NULL ? SE_GetGameInfo().id : "");
  const Se1GameInfo &gi = SE_GetGameInfo();
  game["install"] = std::string(gi.install != NULL ? gi.install : "");
  game["name"] = std::string(gi.gameName != NULL ? gi.gameName : "");
  game["first_level"] = std::string(gi.firstLevel != NULL ? gi.firstLevel : "");
  game["intro_level"] = std::string(gi.introLevel != NULL ? gi.introLevel : "");
  game["tech_test_level"] = std::string(gi.techTestLevel != NULL ? gi.techTestLevel : "");
  game["training_level"] = std::string(gi.trainingLevel != NULL ? gi.trainingLevel : "");
  se["game"] = game;
  se["cvar"] = &lua_cvar;
  se["setcvar"] = &lua_setcvar;
  se["tr"] = [](const std::string &str) { return std::string(TranslateConst(str.c_str(), 0)); };
  se["print"] = L["print"];
  for (auto &&kv : se) L[kv.first] = kv.second;
}

// `lua "<code>"` in the console: runs a line in its own environment.
static void lua_shell_command(void *pArgs)
{
  CTString strCode = *NEXTARGUMENT(CTString *);
  sol::state &L = SE_Lua();
  sol::load_result lr = L.load_buffer((const char *)strCode, strCode.Length(), "=console");
  if (!lr.valid()) { sol::error e = lr; SE_LuaReport("console", e.what()); return; }
  sol::protected_function fn = lr;
  sol::environment env(L, sol::create, L.globals());
  env.set_on(fn);
  sol::protected_function_result r = fn();
  if (!r.valid()) { sol::error e = r; SE_LuaReport("console", e.what()); }
}

void SE_LuaInit(void)
{
  if (_pLua != NULL) return;
  _pLua = new sol::state;
  _ptLoaded = new sol::table(_pLua->create_table());
  build_state(*_pLua);
  if (_pShell != NULL) {
    _pShell->DeclareSymbol("user void lua(CTString);", (void *)&lua_shell_command);
  }
}

void SE_LuaShutdown(void)
{
  delete _ptLoaded; _ptLoaded = NULL;
  delete _pLua; _pLua = NULL;
}

sol::state &SE_Lua(void)
{
  if (_pLua == NULL) SE_LuaInit();
  return *_pLua;
}

const char *SE_LuaVmName(void) { return SE_LuaBackendName(); }

// The checksums gameplay data adds to the network file check, by pseudo-file name.
static std::vector<std::pair<std::string, uint32_t> > _aLuaCRCs;

void SE_LuaAddCRC(const char *strName, uint32_t ulCRC)
{
  if (ulCRC == 0) ulCRC = 1;   // 0 asks the table to read a file
  size_t i = 0;
  while (i < _aLuaCRCs.size() && _aLuaCRCs[i].first != strName) i++;
  if (i == _aLuaCRCs.size()) _aLuaCRCs.push_back(std::make_pair(std::string(strName), ulCRC));
  else _aLuaCRCs[i].second = ulCRC;
  const BOOL bOld = CRCT_bGatherCRCs;
  CRCT_bGatherCRCs = TRUE;
  try { CRCT_AddFile_t(CTString(strName), ulCRC); } catch (const char *) {}
  CRCT_bGatherCRCs = bOld;
}

void SE_LuaActivateCRCs(void)
{
  for (size_t i = 0; i < _aLuaCRCs.size(); i++) {
    CRCT_AddFile_t(CTString(_aLuaCRCs[i].first.c_str()), _aLuaCRCs[i].second);
  }
}

void SE_LuaForgetModules(void)
{
  if (_ptLoaded != NULL) *_ptLoaded = SE_Lua().create_table();
}

void SE_LuaAddGameplayLoader(void (*pfnLoad)(void))
{
  if (std::find(_apfnGameplayLoaders.begin(), _apfnGameplayLoaders.end(), pfnLoad) == _apfnGameplayLoaders.end()) {
    _apfnGameplayLoaders.push_back(pfnLoad);
  }
}

static void load_gameplay(bool bCopies)
{
  if (!bCopies) _mapGameplayScripts.clear();
  SE_LuaForgetModules();
  _bUseCopies = bCopies;
  _bRecordScripts = true;
  for (size_t i = 0; i < _apfnGameplayLoaders.size(); i++) _apfnGameplayLoaders[i]();
  _bRecordScripts = false;
  _bUseCopies = false;
  // the code of every gameplay script (hooks too, not only which exist) joins the
  // network file check; line ends don't count, so a checkout's CRLFs match
  ULONG ulCRC;
  CRC_Start(ulCRC);
  for (std::map<std::pair<std::string, int>, ScriptCopy>::const_iterator it = _mapGameplayScripts.begin(); it != _mapGameplayScripts.end(); ++it) {
    const std::string &strKey = it->first.first;
    CRC_AddBlock(ulCRC, (UBYTE *)strKey.c_str(), (ULONG)strKey.size() + 1);
    CRC_AddLONG(ulCRC, it->first.second);
    for (char c : it->second.code) {
      if (c != '\r') CRC_AddBYTE(ulCRC, (UBYTE)c);
    }
  }
  CRC_Finish(ulCRC);
  SE_LuaAddCRC("Scripts\\Lua\\gameplay", ulCRC);
}

void SE_LuaLoadGameplay(void) { load_gameplay(false); }

void SE_LuaWriteGameplay_t(CTStream *pstr)
{
  pstr->WriteID_t("LUAG");
  (*pstr)<<INDEX(_mapGameplayScripts.size());
  for (std::map<std::pair<std::string, int>, ScriptCopy>::const_iterator it = _mapGameplayScripts.begin(); it != _mapGameplayScripts.end(); ++it) {
    (*pstr)<<CTString(it->first.first.c_str())<<INDEX(it->first.second)<<INDEX(it->second.iLayer);
    (*pstr)<<INDEX(it->second.code.size());
    pstr->Write_t(it->second.code.data(), it->second.code.size());
  }
}

void SE_LuaReadGameplay_t(CTStream *pstr)
{
  pstr->ExpectID_t("LUAG");
  INDEX ct;
  (*pstr)>>ct;
  _mapGameplayScripts.clear();
  for (INDEX i = 0; i < ct; i++) {
    CTString strRel;
    INDEX iBelow, iLayer, ctBytes;
    (*pstr)>>strRel>>iBelow>>iLayer>>ctBytes;
    ScriptCopy &sc = _mapGameplayScripts[std::make_pair(std::string((const char *)strRel), (int)iBelow)];
    sc.iLayer = iLayer;
    sc.code.resize(ctBytes);
    if (ctBytes > 0) pstr->Read_t(&sc.code[0], ctBytes);
  }
  load_gameplay(true);
}

bool SE_LuaRunFile(const char *path, sol::object &result)
{
  try {
    sol::protected_function fn = load_script(path != NULL ? path : "");
    sol::protected_function_result r = fn();
    if (!r.valid()) {
      sol::error e = r;
      SE_LuaReport(path, e.what());
      return false;
    }
    result = r.get<sol::object>();
    return true;
  } catch (const std::exception &e) {
    SE_LuaReport(path, e.what());
    return false;
  }
}

// --- self-check ------------------------------------------------------------

static int _ctFailed = 0;

static void check(const char *strCase, bool bOk)
{
  printf("%s lua: %s\n", bOk ? "PASS" : "FAIL", strCase);
  if (!bOk) _ctFailed++;
}

// Runs `code` as a chunk and gives its first result as a string ("" on error,
// with the error in `err`).
static std::string run(const char *code, std::string *err = NULL)
{
  sol::state &L = SE_Lua();
  sol::load_result lr = L.load_buffer(code, strlen(code), "@selftest.lua");
  if (!lr.valid()) { sol::error e = lr; if (err) *err = e.what(); return ""; }
  sol::protected_function fn = lr;
  sol::environment env(L, sol::create, L.globals());
  env.set_on(fn);
  sol::protected_function_result r = fn();
  if (!r.valid()) { sol::error e = r; if (err) *err = e.what(); return ""; }
  sol::object o = r.get<sol::object>();
  return o.is<std::string>() ? o.as<std::string>() : (o.is<bool>() ? (o.as<bool>() ? "true" : "false") : "");
}

static bool write_file(const std::string &path, const char *text)
{
  std::ofstream f(path.c_str(), std::ios::binary);
  f << text;
  return (bool)f;
}

int SE_LuaSelfTest(void)
{
  _ctFailed = 0;
  printf("lua: %s\n", SE_LuaVmName());
  check("io, os, debug, package and jit are nil",
    run("return tostring(io == nil and os == nil and debug == nil and package == nil and jit == nil)") == "true");
  check("loadstring, load, dofile, loadfile, setfenv, getfenv are nil",
    run("return tostring(loadstring == nil and load == nil and dofile == nil and loadfile == nil"
        " and setfenv == nil and getfenv == nil)") == "true");
  check("string.dump is nil", run("return tostring(string.dump == nil)") == "true");
  check("table.pack is nil (no 5.2 extensions)", run("return tostring(table.pack == nil)") == "true");
  check("pairs iterates in a fixed order",
    run("local a, b = {}, {}\n"
        "for _, k in ipairs({ 'zeta', 'alpha', 3, 'mid', 1, true, 2.5 }) do a[k] = 1 end\n"
        "for _, k in ipairs({ 2.5, true, 1, 'mid', 3, 'alpha', 'zeta' }) do b[k] = 1 end\n"
        "local function keys(t) local o = {} for k in pairs(t) do o[#o + 1] = tostring(k) end return table.concat(o, ' ') end\n"
        "return keys(a) == keys(b) and keys(a)") == "1 2.5 3 alpha mid zeta true");
  check("pairs refuses keys with no fixed order", run("return tostring(not pcall(pairs, { [{}] = 1 }))") == "true");
  check("next is nil", run("return tostring(next == nil)") == "true");
  check("math.random is the engine's generator",
    run("math.randomseed(1)\nlocal o = {}\nfor i = 1, 5 do o[i] = math.random(100) end\n"
        "local x = math.random()\nreturn table.concat(o, ' ') .. (x >= 0 and x < 1 and '' or ' bad')") == "1 2 62 8 56");
  check("bit.band works", run("return tostring(bit.band(0xF0, 0x3C) == 0x30)") == "true");
  check("cvar is se.cvar", run("return tostring(cvar == se.cvar and setcvar == se.setcvar and tr == se.tr)") == "true");
  check("a script's globals are its own", run("cvar = 1; return 'x'") == "x" && run("return tostring(cvar == se.cvar)") == "true");
  check("collectgarbage answers only \"count\"",
    run("return tostring(type(collectgarbage('count')) == 'number' and not pcall(collectgarbage, 'collect'))") == "true");
  {
    std::string err;
    run("local x = nil\nreturn x.y", &err);
    check("errors name file:line", err.find("selftest.lua:2:") != std::string::npos);
  }
  check("require refuses paths outside the script path",
    run("return tostring(not pcall(require, '../etc/passwd') and not pcall(require, '/etc/passwd'))") == "true");

  // a shipped module, then the same path from a mod folder, which must win
  check("require finds a shipped script",
    run("return require('scripts.selftest')") == "shipped");
  char achDir[] = "/tmp/se1-lua-selftest-XXXXXX";
  if (mkdtemp(achDir) != NULL) {
    const std::string strDir = achDir;
    mkdir((strDir + "/scripts").c_str(), 0755);
    write_file(strDir + "/scripts/selftest.lua", "return 'mod'\n");
    SE_VfsAddDir(strDir.c_str());
    SE_LuaForgetModules();
    check("a mod folder overrides a shipped script", run("return require('scripts.selftest')") == "mod");
    write_file(strDir + "/scripts/selftest.lua", "return super() .. '+mod'\n");
    SE_LuaForgetModules();
    check("super() gives the shipped version under a mod's", run("return require('scripts.selftest')") == "shipped+mod");
    // items: a mod adds one, takes a shipped one out, and builds on two
    mkdir((strDir + "/scripts/items").c_str(), 0755);
    write_file(strDir + "/scripts/items/added.lua", "return { v = 'added' }\n");
    write_file(strDir + "/scripts/items/b.lua", "return false\n");
    write_file(strDir + "/scripts/items/a.lua",
      "local a = super()\n"
      "return { v = a.v .. '+mod', other = super('scripts.items.c').v, here = here('scripts.items.added').v,"
      " missing = pcall(here, 'scripts.items.c') }\n");
    SE_VfsClear();   // a folder's files are indexed when it is added
    SE_VfsAddDir(strDir.c_str());
    SE_LuaForgetModules();
    check("items() lists every layer, without the ones taken out",
      run("local o = {} for k, v in pairs(require('scripts.selftest_items')) do o[#o + 1] = k .. '=' .. v.v end"
          " return table.concat(o, ' ')") == "a=a+mod added=added c=c");
    check("super(name) and here(name) find another item below and in this layer",
      run("local a = require('scripts.items.a') return tostring(a.other == 'c' and a.here == 'added' and not a.missing)") == "true");
    unlink((strDir + "/scripts/items/added.lua").c_str());
    unlink((strDir + "/scripts/items/b.lua").c_str());
    unlink((strDir + "/scripts/items/a.lua").c_str());
    rmdir((strDir + "/scripts/items").c_str());
    write_file(strDir + "/scripts/compiled.lua", "\x1bLuaQ precompiled");
    SE_VfsClear();
    SE_VfsAddDir(strDir.c_str());
    std::string err;
    run("return require('scripts.compiled')", &err);
    check("precompiled chunks are refused", err.find("precompiled") != std::string::npos);
    unlink((strDir + "/scripts/compiled.lua").c_str());
    unlink((strDir + "/scripts/selftest.lua").c_str());
    rmdir((strDir + "/scripts").c_str());
    rmdir(strDir.c_str());
  } else {
    check("a mod folder overrides a shipped script (temp dir)", false);
  }
  printf("%s lua selftest (%d failed)\n", _ctFailed == 0 ? "PASS" : "FAIL", _ctFailed);
  return _ctFailed;
}
