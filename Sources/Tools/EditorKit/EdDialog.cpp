#include "EdDialog.h"
#include "EdOwnerDraw.h"
#include <wx/xrc/xmlres.h>
#include <wx/spinctrl.h>
#include <wx/slider.h>
#include <wx/xml/xml.h>

wxWindow *CEdDataExchange::Control(const char *strName)
{
  wxWindow *pwnd = m_pDlgWnd->FindWindow(EdCommandId(strName));
  // an XRC "unknown" placeholder holds the control the code attached
  if (pwnd == NULL) pwnd = m_pDlgWnd->FindWindow(wxString(strName) + "_container");
  if (pwnd == NULL && !m_bFailed) {
    fprintf(stderr, "%s: no control %s\n", (const char *)m_pDlgWnd->GetName().utf8_str(), strName);
    m_bFailed = true;
  }
  return pwnd;
}

// the text of a text control, a static text or a combo box
static bool GetText(wxWindow *pwnd, wxString &str)
{
  if (wxTextEntry *pte = dynamic_cast<wxTextEntry *>(pwnd)) { str = pte->GetValue(); return true; }
  if (pwnd != NULL) { str = pwnd->GetLabel(); return true; }
  return false;
}
static void SetText(wxWindow *pwnd, const wxString &str)
{
  if (wxTextEntry *pte = dynamic_cast<wxTextEntry *>(pwnd)) {
    if (pte->GetValue() != str) pte->ChangeValue(str);
  } else if (pwnd != NULL && pwnd->GetLabel() != str) {
    pwnd->SetLabel(str);
  }
}

void EdDDX_Text(CEdDataExchange *pDX, const char *strId, wxString &str)
{
  wxWindow *pwnd = pDX->Control(strId);
  if (pDX->m_bSaveAndValidate) GetText(pwnd, str); else SetText(pwnd, str);
}
void EdDDX_Text(CEdDataExchange *pDX, const char *strId, CTString &str)
{
  wxString s = EdWx(str);
  EdDDX_Text(pDX, strId, s);
  if (pDX->m_bSaveAndValidate) str = EdCT(s);
}
void EdDDX_Text(CEdDataExchange *pDX, const char *strId, INDEX &i)
{
  wxString s = wxString::Format("%d", i);
  EdDDX_Text(pDX, strId, s);
  long l;
  if (pDX->m_bSaveAndValidate && s.Trim().Trim(false).ToLong(&l)) i = (INDEX)l;
}
void EdDDX_Text(CEdDataExchange *pDX, const char *strId, ULONG &ul)
{
  wxString s = wxString::Format("%u", ul);
  EdDDX_Text(pDX, strId, s);
  unsigned long l;
  if (pDX->m_bSaveAndValidate && s.Trim().Trim(false).ToULong(&l)) ul = (ULONG)l;
}
void EdDDX_Text(CEdDataExchange *pDX, const char *strId, DOUBLE &d)
{
  wxString s = wxString::FromCDouble(d, 6);
  // as MFC showed them: no trailing zeros
  if (s.Contains(".")) { while (s.EndsWith("0")) s.RemoveLast(); if (s.EndsWith(".")) s.RemoveLast(); }
  EdDDX_Text(pDX, strId, s);
  double v;
  if (pDX->m_bSaveAndValidate && s.Trim().Trim(false).ToCDouble(&v)) d = v;
}
void EdDDX_Text(CEdDataExchange *pDX, const char *strId, FLOAT &f)
{
  DOUBLE d = f;
  EdDDX_Text(pDX, strId, d);
  if (pDX->m_bSaveAndValidate) f = (FLOAT)d;
}
void EdDDX_Check(CEdDataExchange *pDX, const char *strId, INDEX &i)
{
  wxCheckBox *pchk = wxDynamicCast(pDX->Control(strId), wxCheckBox);
  if (pchk == NULL) return;
  if (pDX->m_bSaveAndValidate) {
    i = pchk->Get3StateValue() == wxCHK_UNDETERMINED ? 2 : pchk->GetValue() ? 1 : 0;
  } else if (pchk->Is3State()) {
    pchk->Set3StateValue(i == 2 ? wxCHK_UNDETERMINED : i ? wxCHK_CHECKED : wxCHK_UNCHECKED);
  } else {
    pchk->SetValue(i != 0);
  }
}
void EdDDX_Radio(CEdDataExchange *pDX, const char *strId, INDEX &i)
{
  wxRadioButton *prb = wxDynamicCast(pDX->Control(strId), wxRadioButton);
  INDEX iAt = 0;
  bool bFound = false;
  while (prb != NULL) {
    if (pDX->m_bSaveAndValidate) {
      if (prb->GetValue()) { i = iAt; bFound = true; }
    } else {
      prb->SetValue(iAt == i);
    }
    prb = prb->GetNextInGroup();
    iAt++;
  }
  if (pDX->m_bSaveAndValidate && !bFound) i = -1;
}
void EdDDX_CBIndex(CEdDataExchange *pDX, const char *strId, INDEX &i)
{
  wxItemContainer *pic = dynamic_cast<wxItemContainer *>(pDX->Control(strId));
  if (pic == NULL) return;
  if (pDX->m_bSaveAndValidate) i = pic->GetSelection(); else pic->SetSelection(i);
}
void EdDDX_Control(CEdDataExchange *pDX, const char *strId, CEdOwnerDrawButton &button)
{
  if (!button.IsAttached() && !button.Attach(pDX->m_pDlgWnd, strId)) pDX->Control(strId);
}

void EdDDX_Slider(CEdDataExchange *pDX, const char *strId, INDEX &i)
{
  wxSlider *psl = wxDynamicCast(pDX->Control(strId), wxSlider);
  if (psl == NULL) return;
  if (pDX->m_bSaveAndValidate) i = psl->GetValue(); else psl->SetValue(i);
}

CEdDialog::CEdDialog(const char *strTemplate, wxWindow *pwndParent) : ed_strTemplate(strTemplate)
{
  LoadTemplate(pwndParent);
}

bool CEdDialog::LoadTemplate(wxWindow *pwndParent)
{
  if (ed_bLoaded) return true;
  if (pwndParent == NULL) pwndParent = wxTheApp != NULL ? wxTheApp->GetTopWindow() : NULL;
  ed_bLoaded = EdLoadDialog(this, pwndParent, ed_strTemplate);
  if (ed_bLoaded) m_hWnd = this;
  if (!ed_bLoaded) {
    fprintf(stderr, "no dialog %s\n", ed_strTemplate);
    return false;
  }
  SetName(ed_strTemplate);
  // the dialog's own commands and their enabled state (its CEdCommandTarget table)
  EdBindCommands(this);
  Bind(wxEVT_BUTTON, &CEdDialog::OnButton, this, wxID_OK);
  Bind(wxEVT_BUTTON, &CEdDialog::OnButton, this, wxID_CANCEL);
  Bind(wxEVT_CLOSE_WINDOW, [this](wxCloseEvent &) { OnCancel(); });
  Bind(wxEVT_CHAR_HOOK, [this](wxKeyEvent &ev) {
    if (ev.GetKeyCode() == WXK_ESCAPE) OnCancel(); else ev.Skip();
  });
  return true;
}

// OK and Cancel go to OnOK/OnCancel (after the table, which may override them)
void CEdDialog::OnButton(wxCommandEvent &ev)
{
  if (EdHandle(ev)) return;
  if (ev.GetId() == wxID_OK) OnOK(); else OnCancel();
}

bool CEdDialog::Create(wxWindow *pwndParent)
{
  if (!LoadTemplate(pwndParent)) return false;
  TransferDataToWindow();
  return true;
}

void CEdDialog::OnOK(void)
{
  if (!UpdateData(TRUE)) return;
  EndModal(wxID_OK);
}

void CEdDialog::OnCancel(void)
{
  EndModal(wxID_CANCEL);
}

int CEdDialog::DoModal(void)
{
  if (!ed_bLoaded) return wxID_CANCEL;
  return ShowModal();
}

BOOL CEdDialog::UpdateData(BOOL bSave)
{
  return bSave ? TransferDataFromWindow() : TransferDataToWindow();
}

bool CEdDialog::TransferDataToWindow(void)
{
  CEdDataExchange dx(this, false);
  DoDataExchange(&dx);
  // InitDialog sends the first transfer; OnInitDialog follows it, as in MFC
  if (!ed_bInitDone) {
    ed_bInitDone = true;
    OnInitDialog();
  }
  return true;
}

bool CEdDialog::TransferDataFromWindow(void)
{
  CEdDataExchange dx(this, true);
  DoDataExchange(&dx);
  return true;
}

wxWindow *CEdDialog::EdGetDlgItem(const char *strName) const
{
  wxWindow *pwnd = FindWindow(EdCommandId(strName));
  if (pwnd == NULL) pwnd = FindWindow(wxString(strName) + "_container");
  return pwnd;
}

bool CEdPropertyPage::LoadTemplate(wxWindow *pwndParent)
{
  if (!wxXmlResource::Get()->LoadPanel(this, pwndParent, ed_strTemplate)) {
    fprintf(stderr, "no page %s\n", ed_strTemplate);
    return false;
  }
  m_hWnd = this;
  Bind(wxEVT_CONTEXT_MENU, [this](wxContextMenuEvent &ev) {
    wxPoint pt = ev.GetPosition();
    if (pt == wxDefaultPosition) pt = ClientToScreen(wxPoint(0, 0));
    OnContextMenu(this, pt);
  });
  SetName(ed_strTemplate);
  // the template's caption names its tab
  if (const wxXmlNode *pnode = wxXmlResource::Get()->GetResourceNode(ed_strTemplate)) {
    for (const wxXmlNode *p = pnode->GetChildren(); p != NULL; p = p->GetNext()) {
      if (p->GetName() == "title") SetLabel(p->GetNodeContent());
    }
  }
  EdBindCommands(this);
  CEdDataExchange dx(this, false);
  DoDataExchange(&dx);
  OnInitDialog();
  return true;
}

BOOL CEdPropertyPage::UpdateData(BOOL bSave)
{
  return bSave ? TransferDataFromWindow() : TransferDataToWindow();
}

bool CEdPropertyPage::TransferDataToWindow(void)
{
  CEdDataExchange dx(this, false);
  DoDataExchange(&dx);
  return true;
}

bool CEdPropertyPage::TransferDataFromWindow(void)
{
  CEdDataExchange dx(this, true);
  DoDataExchange(&dx);
  return true;
}

wxWindow *CEdPropertyPage::EdGetDlgItem(const char *strName) const
{
  wxWindow *pwnd = FindWindow(EdCommandId(strName));
  if (pwnd == NULL) pwnd = FindWindow(wxString(strName) + "_container");
  return pwnd;
}

BOOL EdUpdateData(wxWindow *pwnd, BOOL bSave)
{
  if (CEdDialog *pdlg = dynamic_cast<CEdDialog *>(pwnd)) return pdlg->UpdateData(bSave);
  if (CEdPropertyPage *ppg = dynamic_cast<CEdPropertyPage *>(pwnd)) return ppg->UpdateData(bSave);
  return FALSE;
}
