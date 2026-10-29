#ifndef SE_INCL_EDCTRL_H
#define SE_INCL_EDCTRL_H

#include "EditorKit.h"

// A dialog's control as the old code held it (a CButton, CComboBox, CEdit, ...
// member, bound by DDX_Control): the control by its name, with the few calls the
// editors make on such members, mapped to wx.
class CEdCtrl {
public:
  virtual ~CEdCtrl(void) {}
  wxWindow *m_hWnd = NULL;  // the control, NULL until DDX_Control binds it
  // binds the control (DDX_Control does it the first time); a ported control class
  // hooks its events in OnAttached
  void Attach(wxWindow *pwnd) { m_hWnd = pwnd; if (pwnd != NULL) OnAttached(); }
  virtual void OnAttached(void) {}
  wxWindow *GetWindow(void) const { return m_hWnd; }

  void EnableWindow(BOOL bEnable = TRUE) { if (m_hWnd != NULL) m_hWnd->Enable(bEnable != FALSE); }
  void ShowWindow(BOOL bShow) { if (m_hWnd != NULL) m_hWnd->Show(bShow != FALSE); }
  void SetWindowText(const char *str);
  void SetFocus(void) { if (m_hWnd != NULL) m_hWnd->SetFocus(); }
  void Invalidate(BOOL bErase = TRUE) { if (m_hWnd != NULL) m_hWnd->Refresh(false); }
  BOOL IsWindowVisible(void) const { return m_hWnd != NULL && m_hWnd->IsShown(); }
  BOOL IsWindowEnabled(void) const { return m_hWnd != NULL && m_hWnd->IsEnabled(); }
  void MoveWindow(int x, int y, int w, int h, BOOL bRepaint = TRUE) { if (m_hWnd != NULL) m_hWnd->SetSize(x, y, w, h); }
  void MoveWindow(const struct CRect &rc, BOOL bRepaint = TRUE);
  void GetWindowRect(struct CRect *prc) const;
  void GetClientRect(struct CRect *prc) const;
  void GetWindowText(CTString &str) const { str = GetWindowText(); }
  int InsertString(int iItem, const char *str);
  // check boxes and radio buttons
  int GetCheck(void) const;
  void SetCheck(int iCheck);
  // a check list box's item
  int GetCheck(int iItem) const;
  void SetCheck(int iItem, int iCheck);
  void SetIcon(const wxBitmap &bm);
  // combo boxes and list boxes; -1 is MFC's CB_ERR/LB_ERR
  int AddString(const char *str);
  int GetCurSel(void) const;
  void SetCurSel(int iItem);
  void ResetContent(void);
  int GetCount(void) const;
  // the item of that text (FindStringExact) or starting with it (SelectString, which
  // selects it), case-insensitive, at or after iStart+1; -1 when none
  int FindStringExact(int iStart, const char *str) const;
  int SelectString(int iStart, const char *str);
  CTString GetLBText(int iItem) const;
  void GetLBText(int iItem, CTString &str) const { str = GetLBText(iItem); }
  // a combo box's list: shown or not
  void ShowDropDown(BOOL bShow = TRUE);
  // a multi-line edit: lines, the caret's line, the selection replaced, scrolling
  void ReplaceSel(const char *str, BOOL bCanUndo = FALSE);
  int LineFromChar(int iChar = -1) const;
  int GetLineCount(void) const;
  CTString GetLine(int iLine) const;
  void LineScroll(int iLines, int iChars = 0);
  // an edit's selection (-1 as the start: none, the caret at the end)
  void SetSel(int iStart, int iEnd);
  void SetDroppedWidth(int iWidth) {}
  // an edit's text, a button's or label's caption
  CTString GetWindowText(void) const;
  void SetItemData(int iItem, size_t ulData) { SetItemDataPtr(iItem, (void *)ulData); }
  size_t GetItemData(int iItem) const { return (size_t)GetItemDataPtr(iItem); }
  void SetItemDataPtr(int iItem, void *pData);
  void *GetItemDataPtr(int iItem) const;
  // sliders, spin buttons, gauges
  int GetPos(void) const;
  void SetPos(int iPos);
  void SetRange(int iMin, int iMax, BOOL bRedraw = FALSE);
private:
  wxItemContainer *Items(void) const { return dynamic_cast<wxItemContainer *>(m_hWnd); }
};
// Puts pwndNew in place of pwndOld (a control of an XRC dialog): its position, size,
// name and id, in its sizer if it has one; pwndOld is destroyed. Returns pwndNew.
wxWindow *EdReplaceControl(wxWindow *pwndOld, wxWindow *pwndNew);

// a control the old code reached through its dialog's GetDlgItem
inline CEdCtrl EdCtl(wxWindow *pwnd) { CEdCtrl ctrl; ctrl.m_hWnd = pwnd; return ctrl; }

void EdDDX_Control(class CEdDataExchange *pDX, const char *strId, CEdCtrl &ctrl);

#endif  /* include-once check. */
