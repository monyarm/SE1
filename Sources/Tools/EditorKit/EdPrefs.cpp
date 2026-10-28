#include "EdApp.h"
#include "EdPrefs.h"
#include <Engine/Game/Se1Config.h>
// the engine's toml++ settings (Se1Config.cpp): the editors export their symbols, so
// both must build its inline code the same way
#define TOML_EXCEPTIONS 0
#include <toml++/toml.hpp>
#include <fstream>
#include <sstream>
#include <filesystem>

static toml::table _tblPrefs;
static bool _bLoaded = false;

static std::string PrefsPath(void) { return SE_ConfigDir() + "/editors.toml"; }

// this editor's table
static toml::table &Section(void)
{
  if (!_bLoaded) {
    _bLoaded = true;
    // missing or malformed: start empty
    toml::parse_result res = toml::parse_file(PrefsPath());
    if (res) _tblPrefs = std::move(res).table();
  }
  const char *strName = EdApp().EdName();
  if (!_tblPrefs.contains(strName) || !_tblPrefs[strName].is_table()) {
    _tblPrefs.insert_or_assign(strName, toml::table{});
  }
  return *_tblPrefs[strName].as_table();
}

std::string EdPrefsGetString(const char *strKey, const std::string &strDefault)
{
  return Section()[strKey].value_or(strDefault);
}
long long EdPrefsGetInt(const char *strKey, long long iDefault)
{
  return Section()[strKey].value_or(iDefault);
}
double EdPrefsGetFloat(const char *strKey, double fDefault)
{
  return Section()[strKey].value_or(fDefault);
}
bool EdPrefsGetBool(const char *strKey, bool bDefault)
{
  return Section()[strKey].value_or(bDefault);
}
void EdPrefsSetString(const char *strKey, const std::string &strValue) { Section().insert_or_assign(strKey, strValue); }
void EdPrefsSetInt(const char *strKey, long long iValue) { Section().insert_or_assign(strKey, iValue); }
void EdPrefsSetFloat(const char *strKey, double fValue) { Section().insert_or_assign(strKey, fValue); }
void EdPrefsSetBool(const char *strKey, bool bValue) { Section().insert_or_assign(strKey, bValue); }

bool EdPrefsSave(void)
{
  if (!_bLoaded) return true;
  std::error_code ec;
  std::filesystem::create_directories(SE_ConfigDir(), ec);
  std::ofstream f(PrefsPath());
  if (!f) return false;
  f << _tblPrefs << "\n";
  return (bool)f;
}
