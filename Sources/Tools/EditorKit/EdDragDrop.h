#ifndef SE_INCL_EDDRAGDROP_H
#define SE_INCL_EDDRAGDROP_H

#include "EditorKit.h"
#include <wx/dnd.h>
#include <functional>
#include <vector>

// Dragging content files between the editors' windows (what MFC's CF_HDROP did):
// the drag carries the files' game-relative names, and their paths on disk for other
// programs where they are loose files.
void EdDragFiles(wxWindow *pwndSource, const std::vector<CTFileName> &afnm);

// A window (pwnd, which SetDropTarget(this)s it) that takes dropped content files: from an editor (their game-relative
// names), or files from elsewhere (made game-relative where they are under the
// application's path). fnDrop gets them and the drop point in client pixels.
class CEdFileDropTarget : public wxDropTarget {
public:
  CEdFileDropTarget(wxWindow *pwnd, const std::function<void(const std::vector<CTFileName> &, wxPoint)> &fnDrop);
  wxDragResult OnData(wxCoord x, wxCoord y, wxDragResult def) override;
  wxDragResult OnDragOver(wxCoord x, wxCoord y, wxDragResult def) override { return wxDragCopy; }
private:
  wxWindow *efdt_pwnd;
  std::function<void(const std::vector<CTFileName> &, wxPoint)> efdt_fnDrop;
  wxDataObjectComposite *efdt_pdo;
  wxCustomDataObject *efdt_pdoContent;
  wxFileDataObject *efdt_pdoFiles;
};

// MFC's DragAcceptFiles: content files dropped on pwnd (a CEdFileDropTarget) go to
// fnDrop as their game-relative names
void EdAcceptFiles(wxWindow *pwnd, const std::function<void(const wxArrayString &)> &fnDrop);

#endif  /* include-once check. */
