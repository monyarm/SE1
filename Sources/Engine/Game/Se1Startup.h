#ifndef SE_INCL_SE1STARTUP_H
#define SE_INCL_SE1STARTUP_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/Base.h>

// The game and content a program runs, from its command line, the same for SE1 and
// every tool:
//   <name>          a game: an install, `[game.<name>]` in the user config (its `type`,
//                   its data `folders` in load order, its `gro` archives, its settings)
//   --game <type>   the game type, a shipped `[type.<type>]`; over an install's own
//   --folder <dir>  content on top (recursive, includes *.gro); repeatable, last wins
//   --gro <file>    one archive on top; repeatable, last wins
// With neither a game nor --game, the type is detected from the working directory,
// else from the first --folder.
//
// `valueFlags` (NULL-terminated, may be NULL) are the program's own flags that take a
// value, so the value is never read as the game's name; `+switch`es are never names.
struct Se1StartupArgs {
  const char *game;         // the positional install name, or NULL
  const char *type;         // --game, or NULL
  const char *firstFolder;  // the first --folder, or NULL
};
ENGINE_API void SE_StartupParse(int argc, char **argv, const char *const *valueFlags,
                                Se1StartupArgs &out);

// Loads the config and makes the command line's game the active one (type, install,
// startup data). Returns false after saying why on stderr.
ENGINE_API bool SE_StartupResolve(int argc, char **argv, const char *const *valueFlags);

// Builds the content VFS: the install's folders and archives (else the --folder ones,
// else the detected install or the working directory), then --folder/--gro in order,
// the type's own archives as the base, then the saved order.
ENGINE_API void SE_StartupBuildVfs(int argc, char **argv, const char *const *valueFlags);

#endif  /* include-once check. */
