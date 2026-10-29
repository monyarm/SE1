#ifndef SE_INCL_EDLISTCTRL_H
#define SE_INCL_EDLISTCTRL_H

#include "EdMfcWindow.h"
#include <wx/listctrl.h>

// A report list of a dialog with the calls the MFC editors made on their CListCtrl,
// on wx's list view (DDX_Control binds it). Items keep a number (or a pointer, as
// size_t) as MFC's item data.
#ifndef LVIS_SELECTED
  #define LVIS_FOCUSED   0x0001
  #define LVIS_SELECTED  0x0002
  #define LVNI_ALL       0x0000
  #define LVNI_FOCUSED   0x0001
  #define LVNI_SELECTED  0x0002
  #define LVCFMT_LEFT    0x0000
  #define LVCFMT_RIGHT   0x0001
  #define LVCFMT_CENTER  0x0002
  #define LVSIL_NORMAL   0
  #define LVSIL_SMALL    1
#endif
// the drop highlight (a selection shown while the list has no focus): wx shows the
// selection anyway, so setting it does nothing and looking for it finds the selection
#ifndef LVIS_DROPHILITED
  #define LVIS_DROPHILITED 0x0008
  #define LVNI_DROPHILITED LVNI_SELECTED
#endif

class CEdListCtrl : public CEdMfcCtrl {
public:
  wxListCtrl *List(void) const { return wxDynamicCast(m_hWnd, wxListCtrl); }
  int InsertColumn(int iColumn, const char *strHeading, int iFormat = LVCFMT_LEFT, int iWidth = -1);
  int GetItemCount(void) const { return List() != NULL ? List()->GetItemCount() : 0; }
  int GetSelectedCount(void) const { return List() != NULL ? List()->GetSelectedItemCount() : 0; }
  BOOL DeleteColumn(int iColumn) { return List() != NULL && iColumn >= 0 && iColumn < List()->GetColumnCount() && List()->DeleteColumn(iColumn); }
  void ScreenToClient(wxPoint *ppt) const { if (m_hWnd != NULL) *ppt = m_hWnd->ScreenToClient(*ppt); }
  int InsertItem(int iItem, const char *strText, int iImage = -1);
  BOOL SetItemText(int iItem, int iColumn, const char *strText);
  CTString GetItemText(int iItem, int iColumn) const;
  BOOL DeleteItem(int iItem) { return List() != NULL && List()->DeleteItem(iItem); }
  BOOL DeleteAllItems(void) { return List() != NULL && List()->DeleteAllItems(); }
  size_t GetItemData(int iItem) const { return List() != NULL ? (size_t)List()->GetItemData(iItem) : 0; }
  BOOL SetItemData(int iItem, size_t ulData) { return List() != NULL && List()->SetItemPtrData(iItem, (wxUIntPtr)ulData); }
  // LVIS_SELECTED and LVIS_FOCUSED
  UINT GetItemState(int iItem, UINT uiMask) const;
  BOOL SetItemState(int iItem, UINT uiState, UINT uiMask);
  // the next item after iItem (-1: the first) with the LVNI_ flags, or -1
  int GetNextItem(int iItem, int iFlags) const;
  BOOL EnsureVisible(int iItem, BOOL bPartialOK = FALSE) { return List() != NULL && List()->EnsureVisible(iItem); }
  void SetRedraw(BOOL bRedraw) { if (m_hWnd == NULL) return; if (!bRedraw) m_hWnd->Freeze(); else if (m_hWnd->IsFrozen()) m_hWnd->Thaw(); }
  void SetFocus(void) { if (m_hWnd != NULL) m_hWnd->SetFocus(); }
  void UpdateWindow(void) { if (m_hWnd != NULL) m_hWnd->Update(); }
  // the item and column at a point of the list, or -1
  int SubItemHitTest(const wxPoint &pt, int *piColumn) const;
  // sorts by comparing item data, as MFC's SortItems did
  BOOL SortItems(int (*pfnCompare)(size_t, size_t, size_t), size_t ulData);
  void SetImages(const wxVector<wxBitmapBundle> &abb) { if (List() != NULL) List()->SetSmallImages(abb); }
};

#endif  /* include-once check. */
