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

// DlgBarTreeView.h: interface for the CDlgBarTreeView class.
//
//////////////////////////////////////////////////////////////////////

#if !defined(AFX_DLGBARTREEVIEW_H__97A19AEB_ACE0_11D5_8AB4_00C0262D9BFE__INCLUDED_)
#define AFX_DLGBARTREEVIEW_H__97A19AEB_ACE0_11D5_8AB4_00C0262D9BFE__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
#include "DlgClient.h"
#include "ModelTreeCtrl.h"
#include "TexView.h"

#define GR_PARENT         0
#define GR_ANIMSET        1
#define GR_COLISION       2
#define GR_LOD            3
#define GR_TEXTURE        4
#define GR_LISTOPTIONS    5
#define GR_SHADERS        6
#define GR_ALLFRAMES_BBOX 7
#define GR_BONE           8

// The tree bar (a pane of the main frame): the selected model instance's name, the
// tree of the root model instance, and under it the panel of the selected item.
class CDlgBarTreeView : public wxPanel, public CEdCommandTarget
{
public:
  CDlgBarTreeView(wxWindow *pwndParent);
  
  NodeInfo &GetNodeInfo(HTREEITEM hItem);
  NodeInfo &GetSelectedNodeInfo();

  void ShowSurfaceShader(MeshSurface *pmsrf,MeshLOD *pmlod,MeshInstance *pmshi);
  void ChangeShaderOnSelectedSurfaces(CTString fnNewShader);
  void ChangeTextureOnSelectedSurfaces(CTString strControlID,CTString strNewTexID);
  void ChangeTextureCoordsOnSelectedSurfaces(CTString strControlID,INDEX iNewTexCoordsIndex);
  void ChangeColorOnSelectedSurfaces(CTString strControlID,COLOR colNewColor);
  void ChangeFloatOnSelectedSurfaces(CTString strControlID,FLOAT fNewFloat);
  void ChangeFlagOnSelectedSurfaces(CTString strControlID,BOOL bChecked,INDEX iFlagIndex);
  BOOL IsSurfaceSelected(MeshSurface &msrf);

  void ChangeColorOnSelectedModel(COLOR colNewColor);

  void UpdateModelInstInfo(CModelInstance *pmi);
  void AddSkeleton(CModelInstance &mi, HTREEITEM hParent);
  void AddMeshInstances(CModelInstance &mi,HTREEITEM hParent);
  void AddSurfaces(CModelInstance &mi,MeshLOD &mlod,HTREEITEM hParent);
  void AddColisionBoxes(CModelInstance &mi,HTREEITEM hParent);
  void AddAllFramesBBox(CModelInstance &mi,HTREEITEM hParent);
  HTREEITEM AddAnimSet(CModelInstance &mi,HTREEITEM hParent);
  HTREEITEM AddModelInst(CModelInstance &mi, CModelInstance *pmiParent, HTREEITEM hParent);
  void ExpandAllModelInstances(HTREEITEM hItem);
  
  void ResetControls();

  void SetCustomTabText(const char *strText);
  // select dialog to show
  void ShowControlGroup(INDEX iGroup);

  // for reselecting an item after refresh
  BOOL RememberSelectedItem(HTREEITEM hParent,HTREEITEM hSelected);
  // find previously selected item
  BOOL ReselectItem(HTREEITEM hParent);
  // check sec per frame control 
  void CheckSecPerFrameCtrl(BOOL bCheck);

  void SelItemChanged(HTREEITEM hSelected);
  void OnItemClick(HTREEITEM hItem,HTREEITEM hLastSelected);
  void OnItemIconClick(HTREEITEM hItem);
  void TogleSurfaceSelection(HTREEITEM hItem);
  void SelectAllSurfaces(HTREEITEM hItem);
  void DeSelectAllSurfaces(HTREEITEM hParent = NULL);
  void SelectMeshSurface(HTREEITEM hItem);
  void DeselectMeshSurface(HTREEITEM hItem);
  void FillBonesToComboBox(CSkeleton *pskl,INDEX iSelectedIndex);
  void FillParentDropDown(CModelInstance *pmi);

  CModelTreeCtrl  &m_TreeCtrl;      // tree view control
  // the icons of the tree (and of the log): res/png/Icons.png, 16 pixels each
  static wxVector<wxBitmapBundle> GetIcons(void);

  // dialogs
  CDlgClient m_dlgParent;
  CDlgClient m_dlgAnimSet;
  CDlgClient m_dlgColision;
  CDlgClient m_dlgAllFrames;
  CDlgClient m_dlgLod;
  CDlgClient m_dlgBone;
  CDlgClient m_dlgTexture;
  CDlgClient m_dlgListOpt;
  CDlgClient m_dlgShader;
  CDlgClient *pdlgCurrent;

  CTexView   *m_ptvTexView;
  wxStaticText *m_plbSelectedMI;
  wxSimplebook *m_pbkPanels;
  wxStaticBoxSizer *m_pszPanels;

  // controls in parent dialog
  CTextBox m_tbOffPosX;
  CTextBox m_tbOffPosY;
  CTextBox m_tbOffPosZ;
  CTextBox m_tbOffRotH;
  CTextBox m_tbOffRotP;
  CTextBox m_tbOffRotB;
  CTextBox m_tbMiName;
  // controls in animset dialog
  CTextBox m_tbTreshold;
  CTextBox m_tbAnimSpeed;
  CTextBox m_tbWalkSpeed;
  CTextBox m_tbWalkLoopSec;
  // controls in colision dialog
  CTextBox m_tbColName;
  CTextBox m_tbColWidth;
  CTextBox m_tbColHeight;
  CTextBox m_tbColLength;
  CTextBox m_tbColPosX;
  CTextBox m_tbColPosY;
  CTextBox m_tbColPosZ;
  // controls in all frames bbox
  CTextBox m_tbAFBBWidth;
  CTextBox m_tbAFBBHeight;
  CTextBox m_tbAFBBLength;
  CTextBox m_tbAFBBPosX;
  CTextBox m_tbAFBBPosY;
  CTextBox m_tbAFBBPosZ;

  // controls in lod dialog
  CTextBox m_tbDistance;
  // controls in texture dialog
  CTextBox m_tbTextureName;

//  CSize m_Size;
	// Generated message map functions

	ED_DECLARE_COMMANDS()

};

#endif // !defined(AFX_DLGBARTREEVIEW_H__97A19AEB_ACE0_11D5_8AB4_00C0262D9BFE__INCLUDED_)
