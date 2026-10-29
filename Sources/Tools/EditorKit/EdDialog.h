#ifndef SE_INCL_EDDIALOG_H
#define SE_INCL_EDDIALOG_H

#include "EditorKit.h"
#include "EdCommands.h"
#include "EdWindowCalls.h"

// A dialog (or a property page) loaded from XRC by its old template name, whose
// DoDataExchange moves values between members and controls as the MFC code did:
// wx's TransferDataToWindow/FromWindow run it, and UpdateData(bSave) calls those.
// Controls are found by their old IDC_ names (DDX_* and GetDlgItem stringize the
// ID, so resource.h is not needed).
class CEdDataExchange {
public:
  CEdDataExchange(wxWindow *pwnd, bool bSave) : m_pDlgWnd(pwnd), m_bSaveAndValidate(bSave) {}
  wxWindow *m_pDlgWnd;
  bool m_bSaveAndValidate;
  bool m_bFailed = false;
  // the control NAME, or NULL (reported once)
  wxWindow *Control(const char *strName);
};

// the DDX_* the editors use; the value types they use them with
void EdDDX_Text(CEdDataExchange *pDX, const char *strId, CTString &str);
void EdDDX_Text(CEdDataExchange *pDX, const char *strId, wxString &str);
void EdDDX_Text(CEdDataExchange *pDX, const char *strId, INDEX &i);
void EdDDX_Text(CEdDataExchange *pDX, const char *strId, ULONG &ul);
void EdDDX_Text(CEdDataExchange *pDX, const char *strId, FLOAT &f);
void EdDDX_Text(CEdDataExchange *pDX, const char *strId, DOUBLE &d);
// BOOL is INDEX: 0, 1, or 2 for a three-state box's third state
void EdDDX_Check(CEdDataExchange *pDX, const char *strId, INDEX &i);
// the selected one of the radio buttons from strId to the next wxRB_GROUP
void EdDDX_Radio(CEdDataExchange *pDX, const char *strId, INDEX &i);
void EdDDX_CBIndex(CEdDataExchange *pDX, const char *strId, INDEX &i);
void EdDDX_Slider(CEdDataExchange *pDX, const char *strId, INDEX &i);
// the control itself, into a typed pointer
template<class T> void EdDDX_Control(CEdDataExchange *pDX, const char *strId, T *&pctrl)
{
  pctrl = wxDynamicCast(pDX->Control(strId), T);
}
// an owner-drawn member button: put in its placeholder's place
void EdDDX_Control(CEdDataExchange *pDX, const char *strId, class CEdOwnerDrawButton &button);
#define DDX_Text(pDX, id, var)    EdDDX_Text(pDX, #id, var)
#define DDX_Check(pDX, id, var)   EdDDX_Check(pDX, #id, var)
#define DDX_Radio(pDX, id, var)   EdDDX_Radio(pDX, #id, var)
#define DDX_CBIndex(pDX, id, var) EdDDX_CBIndex(pDX, #id, var)
#define DDX_Slider(pDX, id, var)  EdDDX_Slider(pDX, #id, var)
#define DDX_Control(pDX, id, var) EdDDX_Control(pDX, #id, var)
// MFC's range checks: values are clamped, as the edits accepted them
#define DDV_MinMaxFloat(pDX, var, lo, hi) ((void)((pDX)->m_bSaveAndValidate && ((var) = Clamp((FLOAT)(var), (FLOAT)(lo), (FLOAT)(hi)))))
#define DDV_MinMaxUInt(pDX, var, lo, hi)  ((void)((pDX)->m_bSaveAndValidate && ((var) = Clamp((ULONG)(var), (ULONG)(lo), (ULONG)(hi)))))
#define DDV_MinMaxInt(pDX, var, lo, hi)   ((void)((pDX)->m_bSaveAndValidate && ((var) = Clamp((INDEX)(var), (INDEX)(lo), (INDEX)(hi)))))
typedef CEdDataExchange CDataExchange;

class CEdDialog : public wxDialog, public CEdCommandTarget {
public:
  // a modal dialog: Create loads the XRC template; ShowModal runs it
  CEdDialog(const char *strTemplate, wxWindow *pwndParent = NULL);
  // loads the template (done by the constructor); false when it is missing
  bool LoadTemplate(wxWindow *pwndParent);
  bool IsLoaded(void) const { return ed_bLoaded; }
  // a modeless dialog: the controls filled (and OnInitDialog run); Show it after
  bool Create(wxWindow *pwndParent = NULL);

  // MFC-style hooks: OnInitDialog runs once before the dialog shows (after the first
  // DoDataExchange), OnOK and OnCancel when those buttons or keys end it
  virtual BOOL OnInitDialog(void) { return TRUE; }
  virtual void DoDataExchange(CDataExchange *pDX) {}
  virtual void OnOK(void);
  virtual void OnCancel(void);
  // runs the dialog: wxID_OK/IDOK, wxID_CANCEL/IDCANCEL or EndDialog's value
  int DoModal(void);
  // the dialog's caption, and a modeless dialog's calls, as the old code made them
  ED_MFC_WINDOW_CALLS()
  ED_MFC_CLIENT_RECT()
  void CenterWindow(void) { CentreOnParent(); }
  // the dialog once its template is loaded (the old code tested its window handle)
  wxWindow *m_hWnd = NULL;
  void DestroyWindow(void) { Destroy(); }
  void EndDialog(int iResult) { EndModal(iResult); }
  BOOL UpdateData(BOOL bSave = TRUE);

  // the control by its old name
  wxWindow *EdGetDlgItem(const char *strName) const;

  bool TransferDataToWindow(void) override;
  bool TransferDataFromWindow(void) override;

protected:
  const char *ed_strTemplate;
  bool ed_bLoaded = false;
  bool ed_bInitDone = false;
  void OnButton(wxCommandEvent &ev);
};

// a property page of a property sheet: a panel from an XRC template, the same data
// exchange; OnSetActive when its tab is shown
class CEdPropertyPage : public wxPanel, public CEdCommandTarget {
public:
  CEdPropertyPage(const char *strTemplate) : ed_strTemplate(strTemplate) {}
  // loads the template into the sheet's notebook
  bool LoadTemplate(wxWindow *pwndParent);
  virtual BOOL OnInitDialog(void) { return TRUE; }
  virtual void DoDataExchange(CDataExchange *pDX) {}
  virtual BOOL OnSetActive(void) { return TRUE; }
  // a right click on the page (point on the screen)
  virtual void OnContextMenu(wxWindow *pwnd, wxPoint point) {}
  // MFC's modified flag of a page (an apply button the sheets don't have)
  void SetModified(BOOL bChanged = TRUE) {}
  BOOL UpdateData(BOOL bSave = TRUE);
  ED_MFC_WINDOW_CALLS()
  ED_MFC_CLIENT_RECT()
  // the page once its template is loaded (the old code tested its window handle)
  wxWindow *m_hWnd = NULL;
  wxWindow *EdGetDlgItem(const char *strName) const;
  bool TransferDataToWindow(void) override;
  bool TransferDataFromWindow(void) override;
protected:
  const char *ed_strTemplate;
};

#define GetDlgItem(id) EdGetDlgItem(#id)

// UpdateData on a window that is a dialog or a page (the old code kept either as a
// CWnd *); FALSE when it is neither
BOOL EdUpdateData(wxWindow *pwnd, BOOL bSave = TRUE);
#ifndef IDOK
  #define IDOK     wxID_OK
  #define IDCANCEL wxID_CANCEL
  #define IDYES    wxID_YES
  #define IDNO     wxID_NO
#endif

#endif  /* include-once check. */
