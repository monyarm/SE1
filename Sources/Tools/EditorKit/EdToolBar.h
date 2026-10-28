#ifndef SE_INCL_EDTOOLBAR_H
#define SE_INCL_EDTOOLBAR_H

#include "EditorKit.h"
#include <wx/aui/auibar.h>
#include <functional>

// Builds the wxAuiToolBar <name>_TOOLBAR from its XRC (tools/rc2xrc.py): its tools
// with their icons and tooltips. fnControl may put a control in a tool's place (the
// MFC toolbars had edit boxes and combo boxes over placeholder buttons): it gets the
// tool's old name and returns the control (made with the toolbar as its parent), or
// NULL to keep the tool.
wxAuiToolBar *EdLoadToolBar(wxWindow *pwndParent, const char *strName,
  const std::function<wxControl *(wxAuiToolBar *, const char *strId)> &fnControl = nullptr);

// a PNG of the embedded resources ("memory:<editor>/<file>.png")
wxBitmap EdLoadBitmap(const wxString &strPath);

// Tools show MFC's checked state: every tool can be checked, and one whose update
// handler never checks it is unchecked again after a click (call from the click).
void EdToolClicked(wxAuiToolBar *ptb, int iId);
// records that an update handler checked or unchecked a command
void EdNoteCheckable(int iId);

#endif  /* include-once check. */
