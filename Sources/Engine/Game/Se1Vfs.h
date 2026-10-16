#ifndef SE_INCL_SE1VFS_H
#define SE_INCL_SE1VFS_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/Base.h>

// Ordered, last-wins content registry for the unified SE1 engine.
// Entries are kept in the order they were added; later entries override
// earlier ones once the engine consumes the list in order.
ENGINE_API void SE_VfsClear(void);

// Recursively scans a directory, adding every *.gro found within.
// Scan order is deterministic: within each directory archives are added in
// sorted order, then subdirectories are visited depth-first in sorted order.
ENGINE_API void SE_VfsAddDir(const char *dir);

// Adds a single archive to the registry.
ENGINE_API void SE_VfsAddGro(const char *file);

// Number of registered entries.
ENGINE_API int SE_VfsCount(void);

// Resolved content path/archive at index i, or "" if out of range.
ENGINE_API const char *SE_VfsEntry(int i);

#endif
