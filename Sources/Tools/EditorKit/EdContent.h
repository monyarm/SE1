#ifndef SE_INCL_EDCONTENT_H
#define SE_INCL_EDCONTENT_H

#include "EditorKit.h"

// The content dialog, the editors' version of the game's content menu: the game's
// folders and archives in load order (a later one wins), each one on or off. The
// base game stays first. OK saves the order for the game (SE_VfsSaveOrder, the same
// file the game reads); the content is mounted at start, so it applies on the next
// start. Returns whether it saved.
bool EdShowContentDialog(wxWindow *pwndParent);

#endif  /* include-once check. */
