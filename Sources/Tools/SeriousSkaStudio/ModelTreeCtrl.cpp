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

#include "StdH.h"
#include "SeriousSkaStudio.h"

namespace {
// an item's index in theApp.aNodeInfo
class CNodeData : public wxTreeItemData {
public:
  CNodeData(INDEX iNode) : nd_iNode(iNode) {}
  INDEX nd_iNode;
};
}

CModelTreeCtrl::CModelTreeCtrl(wxWindow *pwndParent)
  : wxTreeCtrl(pwndParent, wxID_ANY, wxDefaultPosition, wxDefaultSize,
               wxTR_HAS_BUTTONS|wxTR_LINES_AT_ROOT|wxTR_FULL_ROW_HIGHLIGHT|wxBORDER_SUNKEN)
{
  hLastSelected = NULL;
  Bind(wxEVT_TREE_SEL_CHANGED, &CModelTreeCtrl::OnSelChanged, this);
  Bind(wxEVT_LEFT_DOWN, &CModelTreeCtrl::OnLeftDown, this);
  Bind(wxEVT_LEFT_DCLICK, &CModelTreeCtrl::OnLeftDown, this);
  Bind(wxEVT_RIGHT_DOWN, &CModelTreeCtrl::OnRightDown, this);
  Bind(wxEVT_RIGHT_DCLICK, &CModelTreeCtrl::OnRightDown, this);
  Bind(wxEVT_KEY_DOWN, &CModelTreeCtrl::OnKeyDown, this);
}

HTREEITEM CModelTreeCtrl::InsertItem(int iImage, HTREEITEM hParent)
{
  if (!hParent.IsOk()) return AddRoot("", iImage, iImage);
  return AppendItem(hParent, "", iImage, iImage);
}

INDEX CModelTreeCtrl::GetNode(const HTREEITEM &hItem) const
{
  CNodeData *pnd = hItem.IsOk() ? (CNodeData *)wxTreeCtrl::GetItemData(hItem) : NULL;
  return pnd != NULL ? pnd->nd_iNode : 0;
}

void CModelTreeCtrl::SetNode(const HTREEITEM &hItem, INDEX iNode)
{
  wxTreeCtrl::SetItemData(hItem, new CNodeData(iNode));
}

void CModelTreeCtrl::SetItemImages(const HTREEITEM &hItem, int iImage)
{
  SetItemImage(hItem, iImage, wxTreeItemIcon_Normal);
  SetItemImage(hItem, iImage, wxTreeItemIcon_Selected);
}

HTREEITEM CModelTreeCtrl::GetParentItem(const HTREEITEM &hItem) const
{
  if (!hItem.IsOk()) return HTREEITEM();
  return GetItemParent(hItem);
}

HTREEITEM CModelTreeCtrl::GetChildItem(const HTREEITEM &hItem) const
{
  if (!hItem.IsOk()) return HTREEITEM();
  wxTreeItemIdValue cookie;
  return GetFirstChild(hItem, cookie);
}

HTREEITEM CModelTreeCtrl::GetNextItem(const HTREEITEM &hItem, int iCode) const
{
  if (!hItem.IsOk()) return HTREEITEM();
  switch (iCode) {
  case TVGN_NEXTVISIBLE: return GetNextVisible(hItem);
  case TVGN_PREVIOUSVISIBLE: return GetPrevVisible(hItem);
  case TVGN_PARENT: return GetParentItem(hItem);
  case TVGN_CHILD: return GetChildItem(hItem);
  }
  return HTREEITEM();
}

UINT CModelTreeCtrl::GetItemState(const HTREEITEM &hItem, UINT uiMask) const
{
  UINT uiState = 0;
  if (hItem.IsOk() && ItemHasChildren(hItem) && IsExpanded(hItem)) uiState |= TVIS_EXPANDED;
  return uiState & uiMask;
}

void CModelTreeCtrl::OnSelChanged(wxTreeEvent &ev)
{
  if (m_bQuiet) return;
  HTREEITEM hSelected = GetSelectedItem();
  if (hLastSelected != hSelected) {
    hLastSelected = hSelected;
    if (hSelected.IsOk()) theApp.m_dlgBarTreeView->SelItemChanged(hSelected);
  }
}

BOOL CModelTreeCtrl::IsOnIcon(const HTREEITEM &hItem, const wxPoint &pt)
{
  wxRect rcLabel;
  if (!GetBoundingRect(hItem, rcLabel, true)) return FALSE;
  const int iIcon = FromDIP(18);
  return pt.x < rcLabel.x && pt.x >= rcLabel.x - iIcon;
}

// a click on a label: the item's click (a surface toggles, an animation restarts);
// on an icon: the icon's click (a surface's selection)
void CModelTreeCtrl::OnLeftDown(wxMouseEvent &ev)
{
  int iFlags = 0;
  HTREEITEM hClicked = HitTest(ev.GetPosition(), iFlags);
  if (!hClicked.IsOk() || (iFlags & wxTREE_HITTEST_ONITEMBUTTON)) {
    ev.Skip();
    return;
  }
  NodeInfo &niClicked = theApp.m_dlgBarTreeView->GetNodeInfo(hClicked);
  if (IsOnIcon(hClicked, ev.GetPosition())) {
    theApp.m_dlgBarTreeView->OnItemIconClick(hClicked);
    return;
  }
  ev.Skip();
  const HTREEITEM hLast = hLastSelected;
  CallAfter([this, hClicked, hLast]() {
    theApp.m_dlgBarTreeView->OnItemClick(hClicked, hLast);
    NodeInfo &ni = theApp.m_dlgBarTreeView->GetNodeInfo(hClicked);
    // a click on the animation already selected plays it again
    if (ni.ni_iType == NT_ANIMATION && hLast == hClicked) {
      theApp.m_dlgBarTreeView->SelItemChanged(hClicked);
      hLastSelected = hClicked;
    }
  });
  (void)niClicked;
}

// the context menu of the item's kind (IDR_POPUP_MENU), sent to the active view
void CModelTreeCtrl::OnRightDown(wxMouseEvent &ev)
{
  int iFlags = 0;
  const wxPoint pt = ev.GetPosition();
  HTREEITEM hClicked = HitTest(pt, iFlags);
  if (!hClicked.IsOk()) return;
  NodeInfo &ni = theApp.m_dlgBarTreeView->GetNodeInfo(hClicked);
  if (IsOnIcon(hClicked, pt) && ni.ni_iType == NT_MESHSURFACE) {
    SelectItem(hClicked);
    theApp.m_dlgBarTreeView->SelectAllSurfaces(hClicked);
  }
  INDEX iMenuIndex = -1;
  switch (ni.ni_iType) {
    case NT_MODELINSTANCE  : iMenuIndex = 0; break;
    case NT_MESHLODLIST    : iMenuIndex = 1; break;
    case NT_MESHLOD        : iMenuIndex = 7; break;
    case NT_TEXINSTANCE    : iMenuIndex = 4; break;
    case NT_SKELETONLODLIST: iMenuIndex = 2; break;
    case NT_SKELETONLOD    : iMenuIndex = 9; break;
    case NT_ANIMSET        : iMenuIndex = 3; break;
    case NT_ANIMATION      : iMenuIndex = 8; break;
    case NT_COLISIONBOX    : iMenuIndex = 5; break;
    case NT_ALLFRAMESBBOX  : iMenuIndex = 6; break;
  }
  CSeriousSkaStudioView *pSKAView = theApp.GetActiveView();
  if (iMenuIndex < 0 || pSKAView == NULL) return;
  SelectItem(hClicked);
  wxMenuBar *pmb = wxXmlResource::Get()->LoadMenuBar("IDR_POPUP_MENU");
  if (pmb == NULL) return;
  wxMenu *pmenu = iMenuIndex < (INDEX)pmb->GetMenuCount() ? pmb->Remove(iMenuIndex) : NULL;
  delete pmb;
  if (pmenu == NULL) return;
  const int iId = GetPopupMenuSelectionFromUser(*pmenu, pt);
  delete pmenu;
  if (iId != wxID_NONE) {
    wxCommandEvent evCmd(wxEVT_MENU, iId);
    pSKAView->EdHandle(evCmd);
  }
}

void CModelTreeCtrl::OnKeyDown(wxKeyEvent &ev)
{
  const BOOL bControl = ev.ControlDown();
  switch (ev.GetKeyCode()) {
  case WXK_F5:
    theApp.ReloadRootModelInstance();
    theApp.NotificationMessage("Document reloaded");
    return;
  case 'R':
    if (bControl) {
      theApp.ReloadRootModelInstance();
      theApp.NotificationMessage("Document reloaded");
      return;
    }
    break;
  case WXK_DELETE:
    if (CSeriousSkaStudioView *pView = theApp.GetActiveView()) {
      wxCommandEvent evCmd(wxEVT_MENU, EdCommandId("ID_DELETESELECTED"));
      pView->EdHandle(evCmd);
    }
    return;
  }
  ev.Skip();
}
