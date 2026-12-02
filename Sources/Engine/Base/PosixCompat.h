#ifndef SE_INCL_POSIXCOMPAT_H
#define SE_INCL_POSIXCOMPAT_H

// MinGW only (PLATFORM_MINGW): the engine's sources that don't include it (Se1Vfs,
// Se1Config) include this themselves.
#if (defined _WIN32) && (defined __GNUC__)
#include <direct.h>
#include <io.h>
#include <sys/stat.h>
#include <stdlib.h>
#include <stddef.h>

// the POSIX calls the SDL port makes that Windows' C library hasn't (or has under
// another name); symbolic links don't come up on Windows
inline int mkdir(const char *strPath, int iMode) { (void)iMode; return _mkdir(strPath); }
inline int lstat(const char *strPath, struct stat *pst) { return stat(strPath, pst); }
#ifndef S_ISLNK
  #define S_ISLNK(m) 0
#endif
inline char *realpath(const char *strPath, char *strResolved) { return _fullpath(strResolved, strPath, _MAX_PATH); }
inline long readlink(const char *strPath, char *strBuffer, size_t ctSize) { (void)strPath; (void)strBuffer; (void)ctSize; return -1; }
inline int setenv(const char *strName, const char *strValue, int bOverwrite)
{
  if (!bOverwrite && getenv(strName) != NULL) return 0;
  return _putenv_s(strName, strValue);
}

#endif
#endif  /* include-once check. */
