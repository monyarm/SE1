#include "EdToolBar.h"
#include "EdCommands.h"
#include <wx/xrc/xmlres.h>
#include <wx/xml/xml.h>
#include <wx/filesys.h>
#include <memory>
#include <set>

static std::set<int> _setCheckable;

void EdNoteCheckable(int iId) { _setCheckable.insert(iId); }

void EdToolClicked(wxAuiToolBar *ptb, int iId)
{
  if (ptb != NULL && _setCheckable.count(iId) == 0) ptb->ToggleTool(iId, false);
}

// a PNG from wx's file systems (the memory one, where se1_embed puts them)
wxBitmap EdLoadBitmap(const wxString &strPath)
{
  wxFileSystem fs;
  std::unique_ptr<wxFSFile> pfile(fs.OpenFile(strPath));
  if (!pfile) return wxBitmap();
  wxImage img(*pfile->GetStream(), wxBITMAP_TYPE_PNG);
  return img.IsOk() ? wxBitmap(img) : wxBitmap();
}

static wxString Child(const wxXmlNode *pnode, const char *strName)
{
  for (const wxXmlNode *p = pnode->GetChildren(); p != NULL; p = p->GetNext()) {
    if (p->GetName() == strName) return p->GetNodeContent();
  }
  return wxString();
}

wxAuiToolBar *EdLoadToolBar(wxWindow *pwndParent, const char *strName,
  const std::function<wxControl *(wxAuiToolBar *, const char *strId)> &fnControl)
{
  const wxXmlNode *pnode = wxXmlResource::Get()->GetResourceNode(wxString(strName) + "_TOOLBAR");
  if (pnode == NULL) {
    fprintf(stderr, "no toolbar %s\n", strName);
    return NULL;
  }
  wxAuiToolBar *ptb = new wxAuiToolBar(pwndParent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
                                       wxAUI_TB_DEFAULT_STYLE|wxAUI_TB_HORZ_LAYOUT);
  ptb->SetName(strName);
  for (const wxXmlNode *p = pnode->GetChildren(); p != NULL; p = p->GetNext()) {
    if (p->GetName() != "object") continue;
    const wxString strClass = p->GetAttribute("class");
    if (strClass == "separator") {
      ptb->AddSeparator();
      continue;
    }
    if (strClass != "tool") continue;
    const wxString strId = p->GetAttribute("name");
    const int iId = EdCommandId(strId.utf8_str());
    wxControl *pctrl = fnControl ? fnControl(ptb, strId.utf8_str()) : NULL;
    if (pctrl != NULL) {
      ptb->AddControl(pctrl, Child(p, "label"));
      continue;
    }
    ptb->AddTool(iId, Child(p, "label"), EdLoadBitmap(Child(p, "bitmap")), Child(p, "tooltip"), wxITEM_CHECK);
    ptb->SetToolLongHelp(iId, Child(p, "longhelp"));
  }
  ptb->Realize();
  ptb->Bind(wxEVT_TOOL, [ptb](wxCommandEvent &ev) {
    ev.Skip();
    // after the command ran (the frame routes it): untoggle a plain button
    ptb->CallAfter([ptb, iId = ev.GetId()]() { EdToolClicked(ptb, iId); });
  });
  return ptb;
}
