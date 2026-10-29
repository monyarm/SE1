#ifndef SE_INCL_EDPROPERTYSHEET_H
#define SE_INCL_EDPROPERTYSHEET_H

#include "EdDialog.h"
#include <wx/notebook.h>

// MFC's property sheet on a notebook: AddPage loads the page's template the first
// time and adds its tab; RemovePage takes the tab away and keeps the page. A page
// gets OnSetActive and its data shown when its tab is chosen.
class CEdPropertySheet : public wxNotebook {
public:
  CEdPropertySheet(wxWindow *pwndParent, wxWindowID id = wxID_ANY);
  ED_MFC_WINDOW_CALLS()
  ED_MFC_CLIENT_RECT()
  void AddPage(CEdPropertyPage *ppg);
  void RemovePage(int iPage);
  void RemovePage(CEdPropertyPage *ppg);
  int GetPageIndex(CEdPropertyPage *ppg) const;
  CEdPropertyPage *GetPage(int iPage) const;
  CEdPropertyPage *GetActivePage(void) const;
  int GetActiveIndex(void) const { return GetSelection(); }
  BOOL SetActivePage(int iPage);
  BOOL SetActivePage(CEdPropertyPage *ppg) { return SetActivePage(GetPageIndex(ppg)); }
private:
  using wxNotebook::AddPage;
  using wxNotebook::RemovePage;
  using wxNotebook::GetPage;
  std::vector<CEdPropertyPage *> eps_appgLoaded;
};

#endif  /* include-once check. */
