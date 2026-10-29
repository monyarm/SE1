#ifndef SE_INCL_EDHELP_H
#define SE_INCL_EDHELP_H

#include "EditorKit.h"

// An editor's HTML help book (an HTML Help Workshop project: .hhp, its contents and
// index, the pages), embedded by se1_embed(... HELP <dir>) as "memory:<editor>/help/".
// strBook is its .hhp there ("WorldEditor/help/WorldEditor.hhp"). Shows it at a page
// (its path in the book, "html/CSG.html") or its default topic; false when the book
// isn't there.
bool EdShowHelpBook(const char *strBook, const char *strPage = NULL);
// loads the book without showing it (the self-tests check it is whole)
bool EdLoadHelpBook(const char *strBook);

#endif  /* include-once check. */
