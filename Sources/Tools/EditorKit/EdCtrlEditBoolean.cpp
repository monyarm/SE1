#include "EdCtrlEditBoolean.h"
#include "EdWindowCalls.h"

void EdDDX_Control(CEdDataExchange *pDX, const char *strId, CEdCtrlEditBoolean &ctrl)
{
  if (ctrl.m_pCheck == NULL) ctrl.Attach(wxDynamicCast(pDX->Control(strId), wxCheckBox));
}

void CEdCtrlEditBoolean::Attach(wxCheckBox *pCheck)
{
  m_pCheck = pCheck;
  if (m_pCheck != NULL) m_pCheck->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent &ev) { OnClicked(); ev.Skip(); });
}

int CEdCtrlEditBoolean::GetCheck(void) const
{
  if (m_pCheck == NULL) return 0;
  if (m_pCheck->Is3State() && m_pCheck->Get3StateValue() == wxCHK_UNDETERMINED) return 2;
  return m_pCheck->GetValue() ? 1 : 0;
}

void CEdCtrlEditBoolean::SetCheck(int iCheck)
{
  if (m_pCheck == NULL) return;
  if (m_pCheck->Is3State()) m_pCheck->Set3StateValue(iCheck == 2 ? wxCHK_UNDETERMINED : iCheck ? wxCHK_CHECKED : wxCHK_UNCHECKED);
  else m_pCheck->SetValue(iCheck != 0);
}

void CEdCtrlEditBoolean::OnClicked(void)
{
  if (!CanChange()) return;
  // a three-state box working as a two-state one: the third state only shows
  if (GetCheck() == 2) SetCheck(0);
  OnChanged();
  // the dialog takes the value
  if (m_pDialog != NULL) m_pDialog->TransferDataFromWindow();
}

void CEdCtrlEditBoolean::MoveWindow(const CRect &rc, BOOL bRepaint)
{
  if (m_pCheck != NULL) m_pCheck->SetSize(wxRect(rc));
}
