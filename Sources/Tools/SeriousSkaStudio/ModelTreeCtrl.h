/* Copyright (c) 2002-2012 Croteam Ltd. 
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation


This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA. */

// The tree of the model instance being edited (the tree bar's): each item's data is
// its index in theApp.aNodeInfo. The calls the old code made on the MFC tree control
// are kept by name, on wx's tree.
#ifndef SE_INCL_MODELTREECTRL_H
#define SE_INCL_MODELTREECTRL_H

#include <wx/treectrl.h>

struct NodeInfo
{
  INDEX ni_iType;
  BOOL  ni_bSelected;
  void *ni_pPtr;
  CModelInstance *pmi;
};

typedef wxTreeItemId HTREEITEM;
#define TVI_ROOT wxTreeItemId()
#define TVGN_NEXTVISIBLE     0
#define TVGN_PREVIOUSVISIBLE 1
#define TVGN_PARENT          2
#define TVGN_CHILD           3
#define TVIS_EXPANDED        0x0020
#define TVIF_STATE           0x0008

class CModelTreeCtrl : public wxTreeCtrl
{
public:
  CModelTreeCtrl(wxWindow *pwndParent);
  HTREEITEM hLastSelected;
  // while the tree is refilled, selecting does not notify the tree bar
  BOOL m_bQuiet = FALSE;

  // a new last child of hParent (the root when hParent is TVI_ROOT), with its icon
  HTREEITEM InsertItem(int iImage, HTREEITEM hParent);
  // the item's index in theApp.aNodeInfo
  INDEX GetNode(const HTREEITEM &hItem) const;
  void SetNode(const HTREEITEM &hItem, INDEX iNode);
  void SetItemImages(const HTREEITEM &hItem, int iImage);
  using wxTreeCtrl::SetItemText;
  void SetItemText(const HTREEITEM &hItem, const CTString &str) { wxTreeCtrl::SetItemText(hItem, EdWx(str)); }

  HTREEITEM GetSelectedItem(void) const { return GetSelection(); }
  HTREEITEM GetParentItem(const HTREEITEM &hItem) const;
  HTREEITEM GetChildItem(const HTREEITEM &hItem) const;
  HTREEITEM GetNextSiblingItem(const HTREEITEM &hItem) const { return GetNextSibling(hItem); }
  HTREEITEM GetNextItem(const HTREEITEM &hItem, int iCode) const;
  UINT GetItemState(const HTREEITEM &hItem, UINT uiMask) const;
  void SetRedraw(BOOL bRedraw) { if (!bRedraw) Freeze(); else if (IsFrozen()) Thaw(); }

protected:
  void OnSelChanged(wxTreeEvent &ev);
  void OnLeftDown(wxMouseEvent &ev);
  void OnRightDown(wxMouseEvent &ev);
  void OnKeyDown(wxKeyEvent &ev);
  // whether pt is on the item's icon (MFC's TVHT_ONITEMICON) or its label
  BOOL IsOnIcon(const HTREEITEM &hItem, const wxPoint &pt);
};

#endif  /* include-once check. */
