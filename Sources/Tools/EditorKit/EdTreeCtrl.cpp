#include "EdTreeCtrl.h"
#include "EdDialog.h"
#include "EdCtrl.h"

namespace {
class CEdTreeData : public wxTreeItemData {
public:
  CEdTreeData(size_t ulData) : etd_ulData(ulData) {}
  size_t etd_ulData;
};
}

CEdTreeCtrl::CEdTreeCtrl(wxWindow *pwndParent, wxWindowID id, long lStyle)
  : wxTreeCtrl(pwndParent, id, wxDefaultPosition, wxDefaultSize, lStyle|wxTR_HIDE_ROOT)
{
  AddRoot("");
}

HTREEITEM CEdTreeCtrl::InsertItem(const char *strText, int iImage, HTREEITEM hParent)
{
  return InsertItem(strText, iImage, iImage, hParent);
}

HTREEITEM CEdTreeCtrl::InsertItem(const char *strText, int iImage, int iSelectedImage, HTREEITEM hParent)
{
  return AppendItem(hParent.IsOk() ? hParent : GetRootItem(), EdWx(strText), iImage, iSelectedImage);
}

size_t CEdTreeCtrl::GetData(const HTREEITEM &hItem) const
{
  CEdTreeData *ptd = hItem.IsOk() ? (CEdTreeData *)wxTreeCtrl::GetItemData(hItem) : NULL;
  return ptd != NULL ? ptd->etd_ulData : 0;
}

void CEdTreeCtrl::SetData(const HTREEITEM &hItem, size_t ulData)
{
  wxTreeCtrl::SetItemData(hItem, new CEdTreeData(ulData));
}

void CEdTreeCtrl::SetItemImages(const HTREEITEM &hItem, int iImage, int iSelectedImage)
{
  SetItemImage(hItem, iImage, wxTreeItemIcon_Normal);
  SetItemImage(hItem, iSelectedImage >= 0 ? iSelectedImage : iImage, wxTreeItemIcon_Selected);
}

HTREEITEM CEdTreeCtrl::GetParentItem(const HTREEITEM &hItem) const
{
  if (!hItem.IsOk()) return HTREEITEM();
  HTREEITEM hParent = GetItemParent(hItem);
  return hParent == GetRootItem() ? HTREEITEM() : hParent;
}

HTREEITEM CEdTreeCtrl::GetChildItem(const HTREEITEM &hItem) const
{
  const HTREEITEM hParent = hItem.IsOk() ? hItem : GetRootItem();
  wxTreeItemIdValue cookie;
  return GetFirstChild(hParent, cookie);
}

HTREEITEM CEdTreeCtrl::GetNextSiblingItem(const HTREEITEM &hItem) const
{
  return hItem.IsOk() ? GetNextSibling(hItem) : HTREEITEM();
}

HTREEITEM CEdTreeCtrl::GetNextItem(const HTREEITEM &hItem, int iCode) const
{
  if (iCode == TVGN_CARET) return GetSelection();
  if (!hItem.IsOk()) return iCode == TVGN_CHILD ? GetFirstRootItem() : HTREEITEM();
  switch (iCode) {
  case TVGN_NEXT: return GetNextSibling(hItem);
  case TVGN_PREVIOUS: return GetPrevSibling(hItem);
  case TVGN_PARENT: return GetParentItem(hItem);
  case TVGN_CHILD: return GetChildItem(hItem);
  case TVGN_NEXTVISIBLE: return IsVisible(hItem) ? GetNextVisible(hItem) : HTREEITEM();
  case TVGN_PREVIOUSVISIBLE: return IsVisible(hItem) ? GetPrevVisible(hItem) : HTREEITEM();
  }
  return HTREEITEM();
}

UINT CEdTreeCtrl::GetItemState(const HTREEITEM &hItem, UINT uiMask) const
{
  UINT uiState = 0;
  if (hItem.IsOk() && ItemHasChildren(hItem) && IsExpanded(hItem)) uiState |= TVIS_EXPANDED;
  return uiState & uiMask;
}

void CEdTreeCtrl::Expand(const HTREEITEM &hItem, int iCode)
{
  if (!hItem.IsOk() || !ItemHasChildren(hItem)) return;
  if (iCode == TVE_EXPAND) wxTreeCtrl::Expand(hItem);
  else if (iCode == TVE_COLLAPSE) Collapse(hItem);
  else if (iCode == TVE_TOGGLE) Toggle(hItem);
}

void CEdTreeCtrl::SortChildrenOf(const HTREEITEM &hItem)
{
  SortChildren(hItem.IsOk() ? hItem : GetRootItem());
}

void CEdTreeCtrl::DeleteAllItems(void)
{
  DeleteChildren(GetRootItem());
}

BOOL CEdTreeCtrl::IsOnIcon(const HTREEITEM &hItem, const wxPoint &pt)
{
  wxRect rcLabel;
  if (!GetBoundingRect(hItem, rcLabel, true)) return FALSE;
  return pt.x < rcLabel.x && pt.x >= rcLabel.x - FromDIP(18);
}

void EdDDX_Control(CEdDataExchange *pDX, const char *strId, CEdTreeCtrl *&pctrl)
{
  if (pctrl != NULL) return;
  wxWindow *pwndOld = pDX->Control(strId);
  if (pwndOld == NULL) return;
  const long lStyle = pwndOld->GetWindowStyleFlag() & (wxTR_HAS_BUTTONS|wxTR_LINES_AT_ROOT|wxTR_NO_LINES|wxTR_FULL_ROW_HIGHLIGHT|wxTR_SINGLE|wxTR_MULTIPLE|wxBORDER_MASK);
  pctrl = new CEdTreeCtrl(pwndOld->GetParent(), wxID_ANY, lStyle);
  EdReplaceControl(pwndOld, pctrl);
}
