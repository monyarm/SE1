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

#include <EditorKit/EdTreeCtrl.h>

struct NodeInfo
{
  INDEX ni_iType;
  BOOL  ni_bSelected;
  void *ni_pPtr;
  CModelInstance *pmi;
};

class CModelTreeCtrl : public CEdTreeCtrl
{
public:
  CModelTreeCtrl(wxWindow *pwndParent);
  HTREEITEM hLastSelected;
  // while the tree is refilled, selecting does not notify the tree bar
  BOOL m_bQuiet = FALSE;

  // the item's index in theApp.aNodeInfo
  INDEX GetNode(const HTREEITEM &hItem) const { return (INDEX)GetData(hItem); }
  void SetNode(const HTREEITEM &hItem, INDEX iNode) { SetData(hItem, (size_t)iNode); }
  void SetItemImages(const HTREEITEM &hItem, int iImage) { CEdTreeCtrl::SetItemImages(hItem, iImage); }
  HTREEITEM InsertItem(int iImage, HTREEITEM hParent) { return CEdTreeCtrl::InsertItem("", iImage, hParent); }

protected:
  void OnSelChanged(wxTreeEvent &ev);
  void OnLeftDown(wxMouseEvent &ev);
  void OnRightDown(wxMouseEvent &ev);
  void OnKeyDown(wxKeyEvent &ev);
};

#endif  /* include-once check. */
