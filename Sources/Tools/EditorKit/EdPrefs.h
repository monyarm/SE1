#ifndef SE_INCL_EDPREFS_H
#define SE_INCL_EDPREFS_H

#include <string>

// Editor preferences (what MFC kept in the registry): editors.toml in the user
// config directory (SE_ConfigDir), one table per editor, [<EdName>]. Read on first
// use, written by EdPrefsSave (and on exit).
std::string EdPrefsGetString(const char *strKey, const std::string &strDefault = "");
long long EdPrefsGetInt(const char *strKey, long long iDefault = 0);
double EdPrefsGetFloat(const char *strKey, double fDefault = 0.0);
bool EdPrefsGetBool(const char *strKey, bool bDefault = false);
void EdPrefsSetString(const char *strKey, const std::string &strValue);
void EdPrefsSetInt(const char *strKey, long long iValue);
void EdPrefsSetFloat(const char *strKey, double fValue);
void EdPrefsSetBool(const char *strKey, bool bValue);
bool EdPrefsSave(void);

#endif  /* include-once check. */
