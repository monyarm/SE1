#ifndef SE_INCL_EDCOMMANDS_H
#define SE_INCL_EDCOMMANDS_H

#include "EditorKit.h"
#include <functional>
#include <wx/checklst.h>
#include <wx/combobox.h>

// Commands the way the MFC editors handled them: a table per class of what each
// command ID runs (ED_COMMAND) and how its menu item or tool shows (ED_UPDATE), and
// a route that offers a command to the active view, then its document, then the
// frame, then the app (CEdCommandTarget::EdRoute, called by the frame).

// the wx ID of an old resource name ("ID_ANIM_PLAY"): the stock ID where the XRC uses
// one (tools/rc2xrc.py maps the same names), else its XRCID
int EdCommandId(const char *strName);

// an XRC popup menu (a menu bar whose first menu is the popup, as MFC's were): NULL
// when there is none; EdTrackPopupMenu shows it at pt (pwnd's client coordinates),
// deletes it and sends the chosen command to pwndRoute's route (then the main
// frame's, if the route doesn't take it)
wxMenu *EdLoadPopupMenu(const char *strName);
void EdEnableMenuItem(wxMenu *pmenu, const char *strId, BOOL bEnable);
void EdCheckMenuItem(wxMenu *pmenu, const char *strId, BOOL bCheck);
void EdTrackPopupMenu(wxMenu *pmenu, wxWindow *pwnd, wxPoint pt, wxWindow *pwndRoute);
// MFC's PostMessage(WM_COMMAND, ID): the command runs later through pwndRoute's route
void EdPostCommand(wxWindow *pwndRoute, const char *strId);

// what an ON_UPDATE_COMMAND_UI handler sets, on a menu item or a tool
class EdCmdUI {
public:
  EdCmdUI(wxUpdateUIEvent &ev) : ecu_ev(ev) {}
  void Enable(BOOL bOn = TRUE) { ecu_ev.Enable(bOn != FALSE); }
  void SetCheck(int iCheck = 1);
  void SetRadio(BOOL bOn = TRUE) { SetCheck(bOn != FALSE); }
  void SetText(const char *str) { ecu_ev.SetText(EdWx(str)); }
  int GetID(void) const { return ecu_ev.GetId(); }
  wxUpdateUIEvent &ecu_ev;
};

// a control's notification as MFC's ON_NOTIFY handlers took it (ED_NOTIFY): the
// item and column of a list's event (NM_LISTVIEW's), and the wx event itself
struct NMHDR {
  UINT code = 0;
  int iItem = -1, iSubItem = -1;
  wxEvent *pev = NULL;
};
typedef NMHDR NM_LISTVIEW;
typedef NMHDR NMLISTVIEW;
typedef LONG LRESULT;

class CEdCommandTarget;
struct EdCommandEntry {
  const char *ece_strId;
  std::function<void(CEdCommandTarget *)> ece_fnCommand;          // or empty
  std::function<void(CEdCommandTarget *, EdCmdUI *)> ece_fnUpdate;  // or empty
  int ece_iFirst = 0, ece_iLast = -1;  // ED_COMMAND_RANGE: by number
  std::function<void(CEdCommandTarget *, int)> ece_fnRange;
  // ED_CONTROL: these event types run ece_fnCommand instead of a click
  std::vector<wxEventType> ece_aetControl;
  // ED_NOTIFY: runs on those event types instead, with the notification
  std::function<void(CEdCommandTarget *, NMHDR *, LRESULT *)> ece_fnNotify;
};

class CEdCommandTarget {
public:
  virtual ~CEdCommandTarget(void) {}
  // this class's table (ED_DECLARE_COMMANDS / ED_BEGIN_COMMANDS)
  virtual const std::vector<EdCommandEntry> &EdCommands(void) const;
  // runs or updates the command here; false when this table doesn't have it
  bool EdHandle(wxEvent &ev);
  // binds the events EdHandle takes on wnd to it (dialogs, pages, frames)
  void EdBindCommands(wxWindow *pwnd);
  // binds this table's ED_REFLECT entries on the control pwnd
  void EdBindReflected(wxWindow *pwnd);
  // the targets after this one in the route (the frame: view, document, itself, app)
  static bool EdRoute(wxEvent &ev, std::initializer_list<CEdCommandTarget *> apTargets);
};

#define ED_DECLARE_COMMANDS() \
  public: const std::vector<EdCommandEntry> &EdCommands(void) const override;

#define ED_BEGIN_COMMANDS(cls) \
  const std::vector<EdCommandEntry> &cls::EdCommands(void) const { \
    typedef cls ThisClass; \
    static const std::vector<EdCommandEntry> _aec = {

// a menu item, tool, button, check box or radio button (ON_COMMAND, ON_BN_CLICKED)
#define ED_COMMAND(id, fn) \
      {#id, [](CEdCommandTarget *p) { static_cast<ThisClass *>(p)->fn(); }, nullptr},
#define ED_UPDATE(id, fn) \
      {#id, nullptr, [](CEdCommandTarget *p, EdCmdUI *pui) { static_cast<ThisClass *>(p)->fn(pui); }},
// a range of numbered commands: <prefix>0 .. <prefix>N, fn(i)
#define ED_COMMAND_RANGE(prefix, first, last, fn) \
      {prefix, nullptr, nullptr, first, last, [](CEdCommandTarget *p, int i) { static_cast<ThisClass *>(p)->fn(i); }},

// a control's notification: ED_TEXT_CHANGE (ON_EN_CHANGE), ED_SELCHANGE
// (ON_CBN_SELCHANGE, a wxChoice or wxComboBox), ED_DBLCLK (ON_LBN_DBLCLK)
#define ED_CONTROL(id, fn, ...) \
      {#id, [](CEdCommandTarget *p) { static_cast<ThisClass *>(p)->fn(); }, nullptr, 0, -1, nullptr, {__VA_ARGS__}},
// a control's own notification, MFC's ON_CONTROL_REFLECT: the table of a control
// class (CEdMfcCtrl), bound on its control when it is attached
#define ED_REFLECT(code, fn) \
      {"", [](CEdCommandTarget *p) { static_cast<ThisClass *>(p)->fn(); }, nullptr, 0, -1, nullptr, {code}},
// MFC's notification codes, as the wx events that carry them
#ifndef EN_CHANGE
  #define EN_CHANGE      wxEVT_TEXT
  #define EN_UPDATE      wxEVT_TEXT
  #define EN_KILLFOCUS   wxEVT_KILL_FOCUS
  #define EN_SETFOCUS    wxEVT_SET_FOCUS
  #define CBN_SELCHANGE  wxEVT_CHOICE, wxEVT_COMBOBOX
  #define CBN_SELENDOK   wxEVT_CHOICE, wxEVT_COMBOBOX
  #define CBN_EDITCHANGE wxEVT_TEXT
  #define CBN_DROPDOWN   wxEVT_COMBOBOX_DROPDOWN
  #define CBN_KILLFOCUS  wxEVT_KILL_FOCUS
  #define BN_CLICKED     wxEVT_BUTTON, wxEVT_CHECKBOX, wxEVT_RADIOBUTTON
  #define BN_DOUBLECLICKED wxEVT_BUTTON
  #define LBN_SELCHANGE  wxEVT_LISTBOX
  #define LBN_DBLCLK     wxEVT_LISTBOX_DCLICK
  #define CLBN_CHKCHANGE wxEVT_CHECKLISTBOX
#endif
// a list's or tree's notification, MFC's ON_NOTIFY: fn(NMHDR *, LRESULT *) on the
// wx events given (NM_DBLCLK is wxEVT_LIST_ITEM_ACTIVATED or wxEVT_TREE_ITEM_ACTIVATED,
// LVN_COLUMNCLICK wxEVT_LIST_COL_CLICK, NM_RCLICK wxEVT_LIST_ITEM_RIGHT_CLICK, ...)
#define ED_NOTIFY(id, fn, ...) \
      {#id, nullptr, nullptr, 0, -1, nullptr, {__VA_ARGS__}, \
       [](CEdCommandTarget *p, NMHDR *pnm, LRESULT *pr) { static_cast<ThisClass *>(p)->fn(pnm, pr); }},
#define ED_TEXT_CHANGE(id, fn) ED_CONTROL(id, fn, wxEVT_TEXT)
#define ED_SELCHANGE(id, fn)   ED_CONTROL(id, fn, wxEVT_CHOICE, wxEVT_COMBOBOX, wxEVT_LISTBOX)
#define ED_DBLCLK(id, fn)      ED_CONTROL(id, fn, wxEVT_LISTBOX_DCLICK)

#define ED_END_COMMANDS() \
    }; \
    return _aec; \
  }

// Builds an accelerator table from the se1Accelerators XRC object <name>_ACCEL
// (tools/rc2xrc.py) and sets it on wnd; false when there is none.
// With several names, their tables are merged (a frame's own and its document's).
// EAK_COMMANDS leaves out the keys that type or move (no Ctrl or Alt, not a function
// key): a frame takes those, so its edits and lists keep their keys, and its views
// take every key (EAK_ALL), as MFC's dialog bars kept theirs.
enum EdAccelKeys { EAK_ALL, EAK_COMMANDS };
bool EdLoadAccelerators(wxWindow *pwnd, std::initializer_list<const char *> astrNames, EdAccelKeys eak = EAK_ALL);
inline bool EdLoadAccelerators(wxWindow *pwnd, const char *strName, EdAccelKeys eak = EAK_ALL) { return EdLoadAccelerators(pwnd, {strName}, eak); }

// old Windows mouse flags (MK_*), from a wx mouse event
#ifndef MK_LBUTTON
  #define MK_LBUTTON  0x0001
  #define MK_RBUTTON  0x0002
  #define MK_SHIFT    0x0004
  #define MK_CONTROL  0x0008
  #define MK_MBUTTON  0x0010
#endif
UINT EdMouseFlags(const wxMouseState &ms);

#endif  /* include-once check. */
