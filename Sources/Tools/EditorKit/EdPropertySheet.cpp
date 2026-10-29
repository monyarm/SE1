#include "EdPropertySheet.h"
#include <algorithm>

CEdPropertySheet::CEdPropertySheet(wxWindow *pwndParent, wxWindowID id)
  : wxNotebook(pwndParent, id)
{
  Bind(wxEVT_NOTEBOOK_PAGE_CHANGED, [this](wxBookCtrlEvent &ev) {
    if (CEdPropertyPage *ppg = GetActivePage()) {
      ppg->OnSetActive();
      ppg->UpdateData(FALSE);
    }
    ev.Skip();
  });
}

void CEdPropertySheet::AddPage(CEdPropertyPage *ppg)
{
  if (std::find(eps_appgLoaded.begin(), eps_appgLoaded.end(), ppg) == eps_appgLoaded.end()) {
    ppg->LoadTemplate(this);
    eps_appgLoaded.push_back(ppg);
  }
  // (a page RemovePage took out was hidden)
  ppg->Show();
  wxNotebook::AddPage(ppg, ppg->GetLabel());
}

void CEdPropertySheet::RemovePage(int iPage)
{
  if (iPage < 0 || iPage >= (int)GetPageCount()) return;
  wxWindow *pwnd = wxNotebook::GetPage(iPage);
  wxNotebook::RemovePage(iPage);
  pwnd->Hide();
}

void CEdPropertySheet::RemovePage(CEdPropertyPage *ppg)
{
  RemovePage(GetPageIndex(ppg));
}

int CEdPropertySheet::GetPageIndex(CEdPropertyPage *ppg) const
{
  for (int i = 0; i < (int)GetPageCount(); i++) {
    if (wxNotebook::GetPage(i) == ppg) return i;
  }
  return -1;
}

CEdPropertyPage *CEdPropertySheet::GetPage(int iPage) const
{
  if (iPage < 0 || iPage >= (int)GetPageCount()) return NULL;
  return dynamic_cast<CEdPropertyPage *>(wxNotebook::GetPage(iPage));
}

CEdPropertyPage *CEdPropertySheet::GetActivePage(void) const
{
  return GetPage(GetSelection());
}

BOOL CEdPropertySheet::SetActivePage(int iPage)
{
  if (iPage < 0 || iPage >= (int)GetPageCount()) return FALSE;
  SetSelection(iPage);
  return TRUE;
}
