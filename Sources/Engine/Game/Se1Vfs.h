#ifndef SE_INCL_SE1VFS_H
#define SE_INCL_SE1VFS_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/Base.h>
#include <string>
#include <vector>

// Ordered, last-wins content registry for the unified SE1 engine.
// Entries are kept in the order they were added; later entries override
// earlier ones once the engine consumes the list in order. An entry is either
// one archive or one folder that serves its loose (non-.gro) files.
ENGINE_API void SE_VfsClear(void);

// Recursively scans a directory, adding every *.gro found within, then the
// directory itself as a folder source when it holds any loose files (so its
// loose files override its own archives, as the retail loose-before-zip lookup
// does). Scan order is deterministic: within each directory archives are added
// in sorted order, then subdirectories are visited depth-first in sorted order.
ENGINE_API void SE_VfsAddDir(const char *dir);

// Adds a single archive to the registry.
ENGINE_API void SE_VfsAddGro(const char *file);

// Number of registered entries.
ENGINE_API int SE_VfsCount(void);

// Resolved content path/archive at index i, or "" if out of range.
ENGINE_API const char *SE_VfsEntry(int i);

// True when entry i is a folder source (else an archive).
ENGINE_API bool SE_VfsIsFolder(int i);

// Disabled entries stay listed (the content menu shows them) but are not mounted.
ENGINE_API bool SE_VfsEnabled(int i);
ENGINE_API void SE_VfsSetEnabled(int i, bool bEnabled);

// Moves entry i to position iTo (both in range).
ENGINE_API void SE_VfsMove(int i, int iTo);

// Index of the archive or folder with this path, or -1.
ENGINE_API int SE_VfsFind(const char *path);

// Separators: named dividers the content menu keeps between entries. They are
// never mounted and hold nothing; SE_VfsEntry gives their name.
ENGINE_API bool SE_VfsIsSeparator(int i);
ENGINE_API void SE_VfsInsertSeparator(int i, const char *name);   // at i (0..count)
ENGINE_API void SE_VfsSetName(int i, const char *name);           // separators only
ENGINE_API void SE_VfsRemove(int i);                              // separators only

// The base game: the archives named in the profile's `base_gro` and the folder
// holding them, moved to the top of the list (in their order) and kept there.
ENGINE_API void SE_VfsMarkBase(const std::vector<std::string> &astrGroNames);
ENGINE_API bool SE_VfsIsBase(int i);
ENGINE_API int SE_VfsBaseCount(void);   // they are entries 0..count-1

// Loose files of folder entry i, relative to the folder, '/'-separated, as on disk.
ENGINE_API const std::vector<std::string> &SE_VfsFolderFiles(int i);

// The highest-ranked enabled folder holding `rel` (case-insensitive, either slash)
// with rank above `iAboveRank`: its full path goes to `full` and its rank is
// returned; -1 when none. Rank = entry index + 1, the same scale the archives are
// mounted with, so a folder and an archive compare directly.
ENGINE_API int SE_VfsFindLoose(const char *rel, int iAboveRank, std::string &full);

// Reads the saved load order (`<game>-content.toml` beside the config) and applies
// it: saved entries that still exist take their saved place and enabled flag,
// entries the file does not know are appended in their current order. No file
// keeps the order given.
ENGINE_API void SE_VfsApplySavedOrder(const char *gameId);
// Writes the current order and enabled flags for SE_VfsApplySavedOrder.
ENGINE_API bool SE_VfsSaveOrder(const char *gameId);

#endif
