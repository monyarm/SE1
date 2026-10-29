#ifndef SE_INCL_EDCTRLEDITBOOLEAN_H
#define SE_INCL_EDCTRLEDITBOOLEAN_H

#include "EdDialog.h"
#include <wx/checkbox.h>

// A three-state check box of an info page that works as a two-state one (the third
// state shows a mixed selection). A click sets it, has the dialog take the value
// (TransferDataFromWindow) and runs OnChanged, where an editor marks its document
// changed. DDX_Control finds it its check box.
class CEdCtrlEditBoolean {
public:
  virtual ~CEdCtrlEditBoolean(void) {}
  wxCheckBox *m_pCheck = NULL;
  // (the old code tested the box's window handle)
  wxCheckBox *&m_hWnd = m_pCheck;
  // the dialog whose data the box changes
  wxWindow *m_pDialog = NULL;
  void SetDialogPtr(wxWindow *pDialog) { m_pDialog = pDialog; }
  void Attach(wxCheckBox *pCheck);
  // 0, 1, or 2 for the third state
  int GetCheck(void) const;
  void SetCheck(int iCheck);
  void EnableWindow(BOOL bEnable = TRUE) { if (m_pCheck != NULL) m_pCheck->Enable(bEnable != FALSE); }
  void MoveWindow(const struct CRect &rc, BOOL bRepaint = TRUE);
  void ShowWindow(BOOL bShow) { if (m_pCheck != NULL) m_pCheck->Show(bShow != FALSE); }
  BOOL IsWindowVisible(void) const { return m_pCheck != NULL && m_pCheck->IsShown(); }
  void SetWindowText(const char *str) { if (m_pCheck != NULL) m_pCheck->SetLabel(EdWx(str)); }
  void OnClicked(void);
protected:
  // after a click changed the value; false when there is nothing to change (no document)
  virtual bool OnChanged(void) { return true; }
  // whether a click may change anything now (an editor checks it has a document)
  virtual bool CanChange(void) { return true; }
};
void EdDDX_Control(CEdDataExchange *pDX, const char *strId, CEdCtrlEditBoolean &ctrl);

#endif  /* include-once check. */
