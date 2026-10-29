#ifndef SE_INCL_EDTREECTRL_H
#define SE_INCL_EDTREECTRL_H

#include "EditorKit.h"
#include "EdWindowCalls.h"
#include <wx/treectrl.h>

// A tree with the calls the MFC editors made on their CTreeCtrl, on wx's tree. It can
// hold several top-level items, as MFC's could: they are children of a hidden root
// (TVI_ROOT), so GetFirstRootItem is MFC's GetRootItem, and a top-level item has no
// parent. An item's data is a number (or a pointer, as size_t).
typedef wxTreeItemId HTREEITEM;
#define TVI_ROOT wxTreeItemId()
#define TVGN_NEXT            0
#define TVGN_PREVIOUS        1
#define TVGN_PARENT          2
#define TVGN_CHILD           3
#define TVGN_NEXTVISIBLE     4
#define TVGN_PREVIOUSVISIBLE 5
#define TVGN_CARET           6
#define TVE_COLLAPSE         1
#define TVE_EXPAND           2
#define TVE_TOGGLE           3
#define TVIS_EXPANDED        0x0020
#define TVIF_STATE           0x0008

class CEdTreeCtrl : public wxTreeCtrl {
public:
  CEdTreeCtrl(wxWindow *pwndParent, wxWindowID id = wxID_ANY, long lStyle = wxTR_HAS_BUTTONS|wxTR_LINES_AT_ROOT);
  ED_MFC_WINDOW_CALLS()
  ED_MFC_CLIENT_RECT()

  // a new last child of hParent (a top-level item for TVI_ROOT), with its icon
  HTREEITEM InsertItem(const char *strText, int iImage, HTREEITEM hParent);
  HTREEITEM InsertItem(const char *strText, int iImage, int iSelectedImage, HTREEITEM hParent);
  size_t GetData(const HTREEITEM &hItem) const;
  void SetData(const HTREEITEM &hItem, size_t ulData);
  void SetItemImages(const HTREEITEM &hItem, int iImage, int iSelectedImage = -1);
  using wxTreeCtrl::SetItemText;
  void SetItemText(const HTREEITEM &hItem, const CTString &str) { wxTreeCtrl::SetItemText(hItem, EdWx(str)); }
  CTString GetItemString(const HTREEITEM &hItem) const { return hItem.IsOk() ? EdCT(GetItemText(hItem)) : CTString(""); }

  // MFC's navigation: an invalid item where MFC gave NULL
  HTREEITEM GetFirstRootItem(void) const { return GetChildItem(GetRootItem()); }
  HTREEITEM GetSelectedItem(void) const { return GetSelection(); }
  HTREEITEM GetParentItem(const HTREEITEM &hItem) const;
  HTREEITEM GetChildItem(const HTREEITEM &hItem) const;
  HTREEITEM GetNextSiblingItem(const HTREEITEM &hItem) const;
  HTREEITEM GetNextItem(const HTREEITEM &hItem, int iCode) const;
  UINT GetItemState(const HTREEITEM &hItem, UINT uiMask) const;
  using wxTreeCtrl::Expand;
  void Expand(const HTREEITEM &hItem, int iCode);
  // sorts the children of hItem (the top-level items for an invalid one) by text
  void SortChildrenOf(const HTREEITEM &hItem);
  // removes every item but the hidden root
  void DeleteAllItems(void) override;
  void SetRedraw(BOOL bRedraw) { if (!bRedraw) Freeze(); else if (IsFrozen()) Thaw(); }
  // whether pt is on the item's icon rather than its label
  BOOL IsOnIcon(const HTREEITEM &hItem, const wxPoint &pt);
};

// DDX_Control on a tree member: the dialog's XRC tree is replaced by a CEdTreeCtrl
// (the first time) with the same style
class CEdDataExchange;
void EdDDX_Control(CEdDataExchange *pDX, const char *strId, CEdTreeCtrl *&pctrl);

#endif  /* include-once check. */
