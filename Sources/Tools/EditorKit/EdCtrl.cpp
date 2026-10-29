#include "EdCtrl.h"
#include "EdWindowCalls.h"
#include "EdDialog.h"
#include <wx/sizer.h>
#include <wx/checklst.h>
#include <wx/textctrl.h>
#include <wx/combobox.h>
#include <wx/slider.h>
#include <wx/spinbutt.h>
#include <wx/gauge.h>
#include <wx/statbmp.h>

void EdDDX_Control(CEdDataExchange *pDX, const char *strId, CEdCtrl &ctrl)
{
  if (ctrl.m_hWnd == NULL) ctrl.Attach(pDX->Control(strId));
}

void CEdCtrl::SetWindowText(const char *str)
{
  if (wxTextEntry *pte = dynamic_cast<wxTextEntry *>(m_hWnd)) pte->ChangeValue(EdWx(str));
  else if (m_hWnd != NULL) m_hWnd->SetLabel(EdWx(str));
}

int CEdCtrl::GetCheck(void) const
{
  if (wxCheckBox *pchk = wxDynamicCast(m_hWnd, wxCheckBox)) {
    if (pchk->Is3State() && pchk->Get3StateValue() == wxCHK_UNDETERMINED) return 2;
    return pchk->GetValue() ? 1 : 0;
  }
  if (wxRadioButton *prb = wxDynamicCast(m_hWnd, wxRadioButton)) return prb->GetValue() ? 1 : 0;
  return 0;
}

void CEdCtrl::SetCheck(int iCheck)
{
  if (wxCheckBox *pchk = wxDynamicCast(m_hWnd, wxCheckBox)) {
    if (pchk->Is3State()) pchk->Set3StateValue(iCheck == 2 ? wxCHK_UNDETERMINED : iCheck ? wxCHK_CHECKED : wxCHK_UNCHECKED);
    else pchk->SetValue(iCheck != 0);
  } else if (wxRadioButton *prb = wxDynamicCast(m_hWnd, wxRadioButton)) {
    prb->SetValue(iCheck != 0);
  }
}

void CEdCtrl::SetIcon(const wxBitmap &bm)
{
  if (wxAnyButton *pbtn = dynamic_cast<wxAnyButton *>(m_hWnd)) pbtn->SetBitmap(bm);
  else if (wxStaticBitmap *psb = wxDynamicCast(m_hWnd, wxStaticBitmap)) psb->SetBitmap(bm);
}

int CEdCtrl::AddString(const char *str) { return Items() != NULL ? Items()->Append(EdWx(str)) : -1; }
int CEdCtrl::InsertString(int iItem, const char *str)
{
  if (Items() == NULL) return -1;
  if (iItem < 0 || iItem >= (int)Items()->GetCount()) return Items()->Append(EdWx(str));
  return Items()->Insert(EdWx(str), iItem);
}
int CEdCtrl::GetCurSel(void) const { return Items() != NULL ? Items()->GetSelection() : -1; }
void CEdCtrl::SetCurSel(int iItem) { if (Items() != NULL) Items()->SetSelection(iItem); }
void CEdCtrl::ResetContent(void) { if (Items() != NULL) Items()->Clear(); }
int CEdCtrl::GetCount(void) const { return Items() != NULL ? (int)Items()->GetCount() : 0; }
void CEdCtrl::SetItemDataPtr(int iItem, void *pData) { if (Items() != NULL) Items()->SetClientData(iItem, pData); }
void *CEdCtrl::GetItemDataPtr(int iItem) const
{
  // (an item that was given no data has none, as MFC's 0)
  wxItemContainer *pic = Items();
  return pic != NULL && pic->HasClientUntypedData() && iItem >= 0 && iItem < (int)pic->GetCount()
    ? pic->GetClientData(iItem) : NULL;
}

static int FindItem(wxItemContainer *pic, int iStart, const char *str, bool bExact)
{
  if (pic == NULL || str == NULL) return -1;
  const wxString strFind = EdWx(str).Lower();
  const int ct = (int)pic->GetCount();
  for (int i = 0; i < ct; i++) {
    const int iItem = (iStart + 1 + i) % ct;
    const wxString strItem = pic->GetString(iItem).Lower();
    if (bExact ? strItem == strFind : strItem.StartsWith(strFind)) return iItem;
  }
  return -1;
}

int CEdCtrl::FindStringExact(int iStart, const char *str) const { return FindItem(Items(), iStart, str, true); }

int CEdCtrl::SelectString(int iStart, const char *str)
{
  const int iItem = FindItem(Items(), iStart, str, false);
  if (iItem >= 0) SetCurSel(iItem);
  return iItem;
}

CTString CEdCtrl::GetLBText(int iItem) const
{
  if (Items() == NULL || iItem < 0 || iItem >= (int)Items()->GetCount()) return "";
  return EdCT(Items()->GetString(iItem));
}

CTString CEdCtrl::GetWindowText(void) const
{
  if (wxTextEntry *pte = dynamic_cast<wxTextEntry *>(m_hWnd)) return EdCT(pte->GetValue());
  return m_hWnd != NULL ? EdCT(m_hWnd->GetLabel()) : CTString("");
}

int CEdCtrl::GetPos(void) const
{
  if (wxSlider *psl = wxDynamicCast(m_hWnd, wxSlider)) return psl->GetValue();
  if (wxSpinButton *psb = wxDynamicCast(m_hWnd, wxSpinButton)) return psb->GetValue();
  if (wxGauge *pg = wxDynamicCast(m_hWnd, wxGauge)) return pg->GetValue();
  return 0;
}

void CEdCtrl::SetPos(int iPos)
{
  if (wxSlider *psl = wxDynamicCast(m_hWnd, wxSlider)) psl->SetValue(iPos);
  else if (wxSpinButton *psb = wxDynamicCast(m_hWnd, wxSpinButton)) psb->SetValue(iPos);
  else if (wxGauge *pg = wxDynamicCast(m_hWnd, wxGauge)) pg->SetValue(iPos);
}

void CEdCtrl::SetRange(int iMin, int iMax, BOOL bRedraw)
{
  if (wxSlider *psl = wxDynamicCast(m_hWnd, wxSlider)) psl->SetRange(iMin, iMax);
  else if (wxSpinButton *psb = wxDynamicCast(m_hWnd, wxSpinButton)) psb->SetRange(iMin, iMax);
  else if (wxGauge *pg = wxDynamicCast(m_hWnd, wxGauge)) pg->SetRange(iMax);
}

wxWindow *EdReplaceControl(wxWindow *pwndOld, wxWindow *pwndNew)
{
  if (pwndOld == NULL) return pwndNew;
  pwndNew->SetId(pwndOld->GetId());
  pwndNew->SetName(pwndOld->GetName());
  if (wxSizer *psz = pwndOld->GetContainingSizer()) psz->Replace(pwndOld, pwndNew);
  else pwndNew->SetSize(pwndOld->GetRect());
  pwndNew->Show(pwndOld->IsShown());
  pwndOld->Destroy();
  return pwndNew;
}

void CEdCtrl::GetWindowRect(CRect *prc) const
{
  *prc = m_hWnd != NULL ? CRect(m_hWnd->GetScreenPosition(), m_hWnd->GetSize()) : CRect();
}

void CEdCtrl::GetClientRect(CRect *prc) const
{
  *prc = m_hWnd != NULL ? CRect(wxPoint(0, 0), m_hWnd->GetClientSize()) : CRect();
}

void CEdCtrl::ShowDropDown(BOOL bShow)
{
  wxComboBox *pcb = wxDynamicCast(m_hWnd, wxComboBox);
  if (pcb == NULL) return;
  if (bShow) pcb->Popup(); else pcb->Dismiss();
}

void CEdCtrl::ReplaceSel(const char *str, BOOL bCanUndo)
{
  wxTextCtrl *ptc = wxDynamicCast(m_hWnd, wxTextCtrl);
  if (ptc != NULL) ptc->WriteText(EdWx(str));
}

int CEdCtrl::LineFromChar(int iChar) const
{
  wxTextCtrl *ptc = wxDynamicCast(m_hWnd, wxTextCtrl);
  if (ptc == NULL) return -1;
  long lX = 0, lY = 0;
  if (!ptc->PositionToXY(iChar < 0 ? ptc->GetInsertionPoint() : iChar, &lX, &lY)) return -1;
  return (int)lY;
}

int CEdCtrl::GetLineCount(void) const
{
  wxTextCtrl *ptc = wxDynamicCast(m_hWnd, wxTextCtrl);
  return ptc != NULL ? ptc->GetNumberOfLines() : 0;
}

CTString CEdCtrl::GetLine(int iLine) const
{
  wxTextCtrl *ptc = wxDynamicCast(m_hWnd, wxTextCtrl);
  return ptc != NULL ? EdCT(ptc->GetLineText(iLine)) : CTString("");
}

void CEdCtrl::LineScroll(int iLines, int iChars)
{
  // (the old code scrolled to the end)
  wxTextCtrl *ptc = wxDynamicCast(m_hWnd, wxTextCtrl);
  if (ptc != NULL) ptc->ShowPosition(ptc->GetLastPosition());
}

void CEdCtrl::MoveWindow(const CRect &rc, BOOL bRepaint)
{
  if (m_hWnd != NULL) m_hWnd->SetSize(wxRect(rc));
}

int CEdCtrl::GetCheck(int iItem) const
{
  wxCheckListBox *pclb = wxDynamicCast(m_hWnd, wxCheckListBox);
  return pclb != NULL && iItem >= 0 && iItem < (int)pclb->GetCount() && pclb->IsChecked(iItem) ? 1 : 0;
}

void CEdCtrl::SetCheck(int iItem, int iCheck)
{
  wxCheckListBox *pclb = wxDynamicCast(m_hWnd, wxCheckListBox);
  if (pclb != NULL && iItem >= 0 && iItem < (int)pclb->GetCount()) pclb->Check(iItem, iCheck != 0);
}

void CEdCtrl::SetSel(int iStart, int iEnd)
{
  wxTextEntry *pte = dynamic_cast<wxTextEntry *>(m_hWnd);
  if (pte == NULL) return;
  if (iStart < 0) pte->SetInsertionPointEnd();
  else pte->SetSelection(iStart, iEnd < 0 ? -1 : iEnd);
}
