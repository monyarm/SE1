#include "EdListCtrl.h"

int CEdListCtrl::InsertColumn(int iColumn, const char *strHeading, int iFormat, int iWidth)
{
  if (List() == NULL) return -1;
  const wxListColumnFormat lcf = iFormat == LVCFMT_RIGHT ? wxLIST_FORMAT_RIGHT
                               : iFormat == LVCFMT_CENTER ? wxLIST_FORMAT_CENTRE : wxLIST_FORMAT_LEFT;
  return List()->InsertColumn(iColumn, EdWx(strHeading), lcf, iWidth);
}

int CEdListCtrl::InsertItem(int iItem, const char *strText, int iImage)
{
  if (List() == NULL) return -1;
  return List()->InsertItem(iItem, EdWx(strText), iImage);
}

BOOL CEdListCtrl::SetItemText(int iItem, int iColumn, const char *strText)
{
  return List() != NULL && List()->SetItem(iItem, iColumn, EdWx(strText));
}

CTString CEdListCtrl::GetItemText(int iItem, int iColumn) const
{
  return List() != NULL ? EdCT(List()->GetItemText(iItem, iColumn)) : CTString("");
}

UINT CEdListCtrl::GetItemState(int iItem, UINT uiMask) const
{
  if (List() == NULL) return 0;
  const long lState = List()->GetItemState(iItem, wxLIST_STATE_SELECTED|wxLIST_STATE_FOCUSED);
  UINT uiState = 0;
  if (lState & wxLIST_STATE_SELECTED) uiState |= LVIS_SELECTED;
  if (lState & wxLIST_STATE_FOCUSED) uiState |= LVIS_FOCUSED;
  return uiState & uiMask;
}

BOOL CEdListCtrl::SetItemState(int iItem, UINT uiState, UINT uiMask)
{
  if (List() == NULL) return FALSE;
  long lState = 0, lMask = 0;
  if (uiMask & LVIS_SELECTED) { lMask |= wxLIST_STATE_SELECTED; if (uiState & LVIS_SELECTED) lState |= wxLIST_STATE_SELECTED; }
  if (uiMask & LVIS_FOCUSED) { lMask |= wxLIST_STATE_FOCUSED; if (uiState & LVIS_FOCUSED) lState |= wxLIST_STATE_FOCUSED; }
  return List()->SetItemState(iItem, lState, lMask);
}

int CEdListCtrl::GetNextItem(int iItem, int iFlags) const
{
  if (List() == NULL) return -1;
  int iState = wxLIST_STATE_DONTCARE;
  if (iFlags & LVNI_SELECTED) iState = wxLIST_STATE_SELECTED;
  else if (iFlags & LVNI_FOCUSED) iState = wxLIST_STATE_FOCUSED;
  return (int)List()->GetNextItem(iItem, wxLIST_NEXT_ALL, iState);
}

int CEdListCtrl::SubItemHitTest(const wxPoint &pt, int *piColumn) const
{
  if (piColumn != NULL) *piColumn = -1;
  if (List() == NULL) return -1;
  int iFlags = 0;
  long lColumn = -1;
  const long lItem = List()->HitTest(pt, iFlags, &lColumn);
  // the generic list (GTK) finds the column only from wx 3.2.7 on
  if (lItem >= 0 && lColumn < 0) {
    for (int iCol = 0; iCol < List()->GetColumnCount(); iCol++) {
      wxRect rc;
      if (List()->GetSubItemRect(lItem, iCol, rc) && pt.x >= rc.GetLeft() && pt.x <= rc.GetRight()) {
        lColumn = iCol;
        break;
      }
    }
  }
  if (piColumn != NULL) *piColumn = (int)lColumn;
  return (int)lItem;
}

namespace {
struct CEdSortData {
  int (*esd_pfnCompare)(size_t, size_t, size_t);
  size_t esd_ulData;
};
int wxCALLBACK EdCompareItems(wxIntPtr ip1, wxIntPtr ip2, wxIntPtr ipSort)
{
  const CEdSortData *pesd = (const CEdSortData *)ipSort;
  return pesd->esd_pfnCompare((size_t)ip1, (size_t)ip2, pesd->esd_ulData);
}
}

BOOL CEdListCtrl::SortItems(int (*pfnCompare)(size_t, size_t, size_t), size_t ulData)
{
  if (List() == NULL) return FALSE;
  CEdSortData esd = {pfnCompare, ulData};
  return List()->SortItems(EdCompareItems, (wxIntPtr)&esd);
}
