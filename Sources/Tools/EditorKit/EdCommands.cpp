#include "EdCommands.h"
#include "EdToolBar.h"
#include <wx/xrc/xmlres.h>
#include <wx/xml/xml.h>
#include <map>
#include <wx/checklst.h>
#include <wx/combobox.h>
#include <wx/listctrl.h>
#include <wx/treectrl.h>
#include <string>

// the stock wx IDs the XRC uses for these names (as tools/rc2xrc.py's STOCK)
static const std::map<std::string, int> &StockIds(void)
{
  static const std::map<std::string, int> map = {
    {"IDOK", wxID_OK}, {"IDCANCEL", wxID_CANCEL}, {"IDYES", wxID_YES}, {"IDNO", wxID_NO},
    {"IDHELP", wxID_HELP}, {"IDABORT", wxID_ABORT}, {"IDRETRY", wxID_RETRY},
    {"IDIGNORE", wxID_IGNORE}, {"IDCLOSE", wxID_CLOSE},
    {"ID_APP_EXIT", wxID_EXIT}, {"ID_APP_ABOUT", wxID_ABOUT},
    {"ID_FILE_NEW", wxID_NEW}, {"ID_FILE_OPEN", wxID_OPEN}, {"ID_FILE_SAVE", wxID_SAVE},
    {"ID_FILE_SAVE_AS", wxID_SAVEAS}, {"ID_FILE_CLOSE", wxID_CLOSE},
    {"ID_EDIT_UNDO", wxID_UNDO}, {"ID_EDIT_REDO", wxID_REDO}, {"ID_EDIT_CUT", wxID_CUT},
    {"ID_EDIT_COPY", wxID_COPY}, {"ID_EDIT_PASTE", wxID_PASTE},
  };
  return map;
}

int EdCommandId(const char *strName)
{
  const std::map<std::string, int> &map = StockIds();
  auto it = map.find(strName);
  if (it != map.end()) return it->second;
  // an XRC name that already is a stock ID
  if (strncmp(strName, "wxID_", 5) == 0) return wxXmlResource::GetXRCID(strName);
  return wxXmlResource::GetXRCID(strName);
}

void EdCmdUI::SetCheck(int iCheck)
{
  EdNoteCheckable(ecu_ev.GetId());
  if (!ecu_ev.IsCheckable()) {
    // MFC checked any menu item; wx only checkable ones, so the item becomes one
    wxMenu *pmenu = wxDynamicCast(ecu_ev.GetEventObject(), wxMenu);
    wxMenuItem *pitem = pmenu != NULL ? pmenu->FindItem(ecu_ev.GetId()) : NULL;
    if (pitem != NULL && !pitem->IsSeparator() && !pitem->IsSubMenu()) {
      pitem->SetCheckable(true);
      pitem->Check(iCheck != 0);
    }
    return;
  }
  ecu_ev.Check(iCheck != 0);
}

const std::vector<EdCommandEntry> &CEdCommandTarget::EdCommands(void) const
{
  static const std::vector<EdCommandEntry> aec;
  return aec;
}

static const wxEventType _aetClicks[] = {wxEVT_MENU, wxEVT_TOOL, wxEVT_BUTTON, wxEVT_CHECKBOX, wxEVT_RADIOBUTTON};
static const wxEventType _aetControls[] = {wxEVT_TEXT, wxEVT_CHOICE, wxEVT_COMBOBOX, wxEVT_LISTBOX, wxEVT_LISTBOX_DCLICK,
  wxEVT_LIST_ITEM_ACTIVATED, wxEVT_LIST_COL_CLICK, wxEVT_LIST_ITEM_RIGHT_CLICK, wxEVT_LIST_ITEM_SELECTED,
  wxEVT_TREE_ITEM_ACTIVATED, wxEVT_TREE_SEL_CHANGED, wxEVT_SLIDER};

void CEdCommandTarget::EdBindCommands(wxWindow *pwnd)
{
  // Bind wants each event type's typed tag
  auto fn = [this](wxCommandEvent &ev) { if (!EdHandle(ev)) ev.Skip(); };
  pwnd->Bind(wxEVT_MENU, fn);
  pwnd->Bind(wxEVT_TOOL, fn);
  pwnd->Bind(wxEVT_BUTTON, fn);
  pwnd->Bind(wxEVT_CHECKBOX, fn);
  pwnd->Bind(wxEVT_RADIOBUTTON, fn);
  pwnd->Bind(wxEVT_TEXT, fn);
  pwnd->Bind(wxEVT_CHOICE, fn);
  pwnd->Bind(wxEVT_COMBOBOX, fn);
  pwnd->Bind(wxEVT_LISTBOX, fn);
  pwnd->Bind(wxEVT_LISTBOX_DCLICK, fn);
  pwnd->Bind(wxEVT_LIST_ITEM_ACTIVATED, fn);
  pwnd->Bind(wxEVT_LIST_COL_CLICK, fn);
  pwnd->Bind(wxEVT_LIST_ITEM_RIGHT_CLICK, fn);
  pwnd->Bind(wxEVT_LIST_ITEM_SELECTED, fn);
  pwnd->Bind(wxEVT_TREE_ITEM_ACTIVATED, fn);
  pwnd->Bind(wxEVT_TREE_SEL_CHANGED, fn);
  pwnd->Bind(wxEVT_SLIDER, fn);
  pwnd->Bind(wxEVT_UPDATE_UI, [this](wxUpdateUIEvent &ev) { if (!EdHandle(ev)) ev.Skip(); });
}

void CEdCommandTarget::EdBindReflected(wxWindow *pwnd)
{
  for (const EdCommandEntry &ece : EdCommands()) {
    if (ece.ece_strId == NULL || ece.ece_strId[0] != 0 || !ece.ece_fnCommand) continue;
    auto fn = ece.ece_fnCommand;
    auto fnCommand = [this, fn](wxCommandEvent &ev) { fn(this); ev.Skip(); };
    auto fnFocus = [this, fn](wxFocusEvent &ev) { fn(this); ev.Skip(); };
    for (wxEventType et : ece.ece_aetControl) {
      // Bind wants each event type's typed tag
      if (et == wxEVT_KILL_FOCUS) pwnd->Bind(wxEVT_KILL_FOCUS, fnFocus);
      else if (et == wxEVT_SET_FOCUS) pwnd->Bind(wxEVT_SET_FOCUS, fnFocus);
      else if (et == wxEVT_TEXT) pwnd->Bind(wxEVT_TEXT, fnCommand);
      else if (et == wxEVT_TEXT_ENTER) pwnd->Bind(wxEVT_TEXT_ENTER, fnCommand);
      else if (et == wxEVT_CHOICE) pwnd->Bind(wxEVT_CHOICE, fnCommand);
      else if (et == wxEVT_COMBOBOX) pwnd->Bind(wxEVT_COMBOBOX, fnCommand);
      else if (et == wxEVT_COMBOBOX_DROPDOWN) pwnd->Bind(wxEVT_COMBOBOX_DROPDOWN, fnCommand);
      else if (et == wxEVT_BUTTON) pwnd->Bind(wxEVT_BUTTON, fnCommand);
      else if (et == wxEVT_CHECKBOX) pwnd->Bind(wxEVT_CHECKBOX, fnCommand);
      else if (et == wxEVT_RADIOBUTTON) pwnd->Bind(wxEVT_RADIOBUTTON, fnCommand);
      else if (et == wxEVT_LISTBOX) pwnd->Bind(wxEVT_LISTBOX, fnCommand);
      else if (et == wxEVT_LISTBOX_DCLICK) pwnd->Bind(wxEVT_LISTBOX_DCLICK, fnCommand);
      else if (et == wxEVT_CHECKLISTBOX) pwnd->Bind(wxEVT_CHECKLISTBOX, fnCommand);
    }
  }
}

bool CEdCommandTarget::EdHandle(wxEvent &ev)
{
  const wxEventType et = ev.GetEventType();
  const bool bUpdate = et == wxEVT_UPDATE_UI;
  bool bCommand = false, bControl = false;
  for (wxEventType e : _aetClicks) bCommand |= et == e;
  for (wxEventType e : _aetControls) bControl |= et == e;
  if (!bUpdate && !bCommand && !bControl) return false;
  for (const EdCommandEntry &ece : EdCommands()) {
    // a control's own notifications are bound on it (EdBindReflected)
    if (ece.ece_strId != NULL && ece.ece_strId[0] == 0) continue;
    if (!ece.ece_aetControl.empty()) {
      if (!bControl || EdCommandId(ece.ece_strId) != ev.GetId()) continue;
      for (wxEventType e : ece.ece_aetControl) {
        if (e != et) continue;
        if (ece.ece_fnNotify) {
          NMHDR nm;
          nm.pev = &ev;
          if (wxListEvent *plev = dynamic_cast<wxListEvent *>(&ev)) {
            nm.iItem = plev->GetIndex();
            nm.iSubItem = plev->GetColumn();
          }
          LRESULT lResult = 0;
          ece.ece_fnNotify(this, &nm, &lResult);
        } else {
          ece.ece_fnCommand(this);
        }
        return true;
      }
      continue;
    }
    if (bControl) continue;
    if (ece.ece_fnRange) {
      if (!bCommand) continue;
      for (int i = ece.ece_iFirst; i <= ece.ece_iLast; i++) {
        if (EdCommandId(CTString(0, "%s%d", ece.ece_strId, i)) == ev.GetId()) {
          ece.ece_fnRange(this, i);
          return true;
        }
      }
      continue;
    }
    if (EdCommandId(ece.ece_strId) != ev.GetId()) continue;
    if (bCommand && ece.ece_fnCommand) {
      ece.ece_fnCommand(this);
      return true;
    }
    if (bUpdate && ece.ece_fnUpdate) {
      EdCmdUI ui(static_cast<wxUpdateUIEvent &>(ev));
      ece.ece_fnUpdate(this, &ui);
      return true;
    }
  }
  return false;
}

bool CEdCommandTarget::EdRoute(wxEvent &ev, std::initializer_list<CEdCommandTarget *> apTargets)
{
  for (CEdCommandTarget *pTarget : apTargets) {
    if (pTarget != NULL && pTarget->EdHandle(ev)) return true;
  }
  return false;
}

// a key that types into an edit or moves in a list: no Ctrl or Alt, not a function key
static bool IsTypingKey(const wxAcceleratorEntry &ae)
{
  if (ae.GetFlags() & (wxACCEL_CTRL|wxACCEL_ALT|wxACCEL_RAW_CTRL)) return false;
  return !(ae.GetKeyCode() >= WXK_F1 && ae.GetKeyCode() <= WXK_F24);
}

bool EdLoadAccelerators(wxWindow *pwnd, std::initializer_list<const char *> astrNames, EdAccelKeys eak)
{
  // se1Accelerators objects are read here, never instantiated by XRC
  wxXmlResource *pres = wxXmlResource::Get();
  std::vector<wxAcceleratorEntry> aae;
  for (const char *strName : astrNames) {
  const wxXmlNode *pnode = pres->GetResourceNode(wxString(strName) + "_ACCEL");
  if (pnode == NULL) continue;
  for (const wxXmlNode *pchild = pnode->GetChildren(); pchild != NULL; pchild = pchild->GetNext()) {
    if (pchild->GetName() != "accel") continue;
    wxAcceleratorEntry ae;
    if (!ae.FromString(pchild->GetAttribute("key"))) continue;
    ae.Set(ae.GetFlags(), ae.GetKeyCode(), EdCommandId(pchild->GetNodeContent().utf8_str()));
    if (eak == EAK_COMMANDS && IsTypingKey(ae)) continue;
    aae.push_back(ae);
  }
  }
  if (aae.empty()) {
    pwnd->SetAcceleratorTable(wxNullAcceleratorTable);
    return false;
  }
  pwnd->SetAcceleratorTable(wxAcceleratorTable((int)aae.size(), &aae[0]));
  return true;
}

UINT EdMouseFlags(const wxMouseState &ms)
{
  UINT ul = 0;
  if (ms.LeftIsDown()) ul |= MK_LBUTTON;
  if (ms.RightIsDown()) ul |= MK_RBUTTON;
  if (ms.MiddleIsDown()) ul |= MK_MBUTTON;
  if (ms.ShiftDown()) ul |= MK_SHIFT;
  if (ms.ControlDown()) ul |= MK_CONTROL;
  return ul;
}

wxMenu *EdLoadPopupMenu(const char *strName)
{
  wxMenuBar *pmb = wxXmlResource::Get()->LoadMenuBar(strName);
  if (pmb == NULL || pmb->GetMenuCount() == 0) {
    delete pmb;
    return NULL;
  }
  wxMenu *pmenu = pmb->Remove(0);
  delete pmb;
  return pmenu;
}

void EdEnableMenuItem(wxMenu *pmenu, const char *strId, BOOL bEnable)
{
  wxMenuItem *pitem = pmenu->FindItem(EdCommandId(strId));
  if (pitem != NULL) pitem->Enable(bEnable != FALSE);
}

void EdCheckMenuItem(wxMenu *pmenu, const char *strId, BOOL bCheck)
{
  wxMenuItem *pitem = pmenu->FindItem(EdCommandId(strId));
  if (pitem == NULL) return;
  if (!pitem->IsCheckable()) pitem->SetCheckable(true);
  pitem->Check(bCheck != FALSE);
}

void EdTrackPopupMenu(wxMenu *pmenu, wxWindow *pwnd, wxPoint pt, wxWindow *pwndRoute)
{
  const int iId = pwnd->GetPopupMenuSelectionFromUser(*pmenu, pt);
  delete pmenu;
  if (iId != wxID_NONE && pwndRoute != NULL) {
    wxCommandEvent ev(wxEVT_MENU, iId);
    // what the route doesn't take goes to the main frame's
    if (!pwndRoute->GetEventHandler()->ProcessEvent(ev) && wxTheApp->GetTopWindow() != NULL && wxTheApp->GetTopWindow() != pwndRoute) {
      wxCommandEvent ev2(wxEVT_MENU, iId);
      wxTheApp->GetTopWindow()->GetEventHandler()->ProcessEvent(ev2);
    }
  }
}

void EdPostCommand(wxWindow *pwndRoute, const char *strId)
{
  wxCommandEvent *pev = new wxCommandEvent(wxEVT_MENU, EdCommandId(strId));
  pwndRoute->GetEventHandler()->QueueEvent(pev);
}
