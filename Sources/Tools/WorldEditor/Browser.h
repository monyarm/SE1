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

// Browser.h : header file
//
#ifndef BROWSER_H
#define BROWSER_H 1

#define VIRTUAL_TREE_VERSION "V008"
#define DIRECTORY_SHORTCT_CT 10

// Constants defining borders, tree and scroll bar sizes
#define H_BORDER      8
#define V_BORDER      8
#define CLOSED_TREE   40
#define OPEN_TREE    200

// The browser (a pane): the virtual directory tree over the thumbnails of the open
// directory's files.
class CBrowser : public CEdPropertyPage
{
public:
  CBrowser();
  // loads the bar's template into the frame, with the tree and the thumbnails
  BOOL Create(wxWindow *pwndParent);
  // lays the tree (m_TreeHeight high) and the thumbnails out
  void Relayout(void);
 
// Attributes
public:
  CTString m_astrVTreeBuffer[DIRECTORY_SHORTCT_CT][32];
  INDEX m_aiSubDirectoriesCt[DIRECTORY_SHORTCT_CT];
  SLONG m_TreeHeight;

  CBrowseWindow *m_BrowseWindow = NULL;
  CVirtualTreeCtrl *m_TreeCtrl = NULL;
  CVirtualTreeNode m_VirtualTree;  // Internal virtual tree structure list head
  BOOL m_bVirtualTreeChanged;

// Operations
  void AddDirectoryRecursiv(CVirtualTreeNode *pOneDirectory, HTREEITEM hParent);
  void LoadVirtualTree_t( CTFileName fnVirtulTree, CVirtualTreeNode *pvtnRoot);
  // separate subdirectory names along current path
  INDEX GetSelectedDirectory( CTString strArray[]);
  // selects sub directory using given path
  void SelectVirtualDirectory( CTString strArray[], INDEX iSubDirsCt);
  HTREEITEM GetVirtualDirectoryItem( CTString strArray[], INDEX iSubDirsCt);
  // functions for finding items inside virtal tree
  void SelectItemDirectory( CTFileName fnItemFileName);
  CVirtualTreeNode *FindItemDirectory( CVirtualTreeNode *pvtnInDirectory, CTFileName fnItem);
  void SaveVirtualTree(CTFileName fnSave, CVirtualTreeNode *pvtn);
  void DeleteDirectory(void);
  CVirtualTreeNode *GetSelectedDirectory(void);
  void OpenSelectedDirectory(void);
  void CloseSelectedDirectory(void);
  void OnLoadVirtualTreeInternal(CTFileName fnVirtulTree, CVirtualTreeNode *pvtnRoot);
  CTFileName GetIOFileName(CTString strTitle, BOOL bSave);

// Overrides
// ClassWizard generated virtual function overrides
 
// Implementation
public:
  void OnUpdateVirtualTreeControl(void);
 
// Generated message map functions
//protected:
	void OnCreateDirectory();
	void OnDeleteDirectory();
	void OnSaveVirtualTree();
	void OnLoadVirtualTree();
	void OnRenameDirectory();
	void OnContextMenu(CWnd* pWnd, CPoint point);
	void OnSaveAsVirtualTree();
	void OnImportVirtualTree();
	void OnExportVirtualTree();
	void OnUpdateImportVirtualTree(EdCmdUI* pCmdUI);
	void OnUpdateExportVirtualTree(EdCmdUI* pCmdUI);
	void OnDumpVt();
    ED_DECLARE_COMMANDS()
};
 
/////////////////////////////////////////////////////////////////////
#endif // BROWSER_H
