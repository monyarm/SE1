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

#ifndef MAINFRM_H
#define MAINFRM_H 1

#define CLOSEST_SURFACE_PANE 0
#define ACTIVE_SURFACE_PANE 1

class wxProgressDialog;

// The Modeler's main window: the documents are pages of a notebook in the middle,
// the toolbars, the info sheet and the palettes are panes around it. The menu bar
// and shortcuts follow the active page's kind (none, model, script), as MFC's
// document templates did. Commands go to the active view, its document, this frame
// and the app, in that order.
class CMainFrame : public wxFrame, public CEdCommandTarget
{
public:
	CMainFrame();
	virtual ~CMainFrame();

  wxAuiManager m_mgr;
  wxAuiNotebook *m_pNotebook;
  // pages: documents and their views
  void AddDocumentPage( wxWindow *pwndView, CEdDocument *pDoc);
  void RemoveDocumentPage( wxWindow *pwndView);
  void ActivateView( wxWindow *pwndView);
  wxWindow *GetActivePage(void);
  class CModelerView *GetActiveModelView(void);
  CEdDocument *GetActiveDocument(void);
  // the page's title follows its document's name and modified state
  void UpdatePageTitles(void);

  // edit control for editing z translation speed
  wxTextCtrl *m_ctrlZSpeed;
  // edit control that controls how many times will animation be played before looping
  wxTextCtrl *m_ctrlZLoop;
  void EnableSound(void);
  void DisableSound(void);
  void ToggleInfoWindow(void);
  void SetPaneText( int iPane, const char *strText);
  wxStatusBar *m_wndStatusBar;

  // creating a model from a script: a progress window the engine reports to
  void StartProgress( const char *strTitle);
  void EndProgress(void);
  wxProgressDialog *m_pProgress = NULL;
  INDEX m_ctProgressSteps = 1;

  CAnimComboBox *m_AnimComboBox;
	CTextureComboBox *m_SkinComboBox;
	CStainsComboBox *m_StainsComboBox;
  BOOL OnIdle(LONG lCount);
	CPaletteDialog *m_dlgPaletteDialog;
  // the info sheet, a pane
  CDlgInfoFrame *m_pInfoFrame;
	void HideModelessInfoSheet();
  CPatchPalette *m_dlgPatchesPalette;

  wxAuiToolBar *m_wndToolBar;
  wxAuiToolBar *m_AnimToolBar;
  wxAuiToolBar *m_TextureToolBar;
  wxAuiToolBar *m_FXToolBar;
  wxAuiToolBar *m_StainsToolBar;
  wxAuiToolBar *m_ScriptToolBar;
  wxAuiToolBar *m_MipAndLightToolBar;
  wxAuiToolBar *m_RenderControlBar;
  wxAuiToolBar *m_RotateToolBar;
  wxAuiToolBar *m_MappingToolBar;

protected:
  // the menu bars of the document kinds ("" none, "model", "script")
  wxMenuBar *m_pmbNone, *m_pmbModel, *m_pmbScript;
  void UpdateMenuAndShortcuts(void);
  void OnRoute( wxEvent &ev);
  void OnClose( wxCloseEvent &ev);
  void ToggleBar( wxWindow *pwnd);
  void OnViewToolbar();
  void OnUpdateViewToolbar(EdCmdUI* pCmdUI);
  void OnViewStatusBar();
  void OnUpdateViewStatusBar(EdCmdUI* pCmdUI);
  BOOL IsBarShown( wxWindow *pwnd);
  void ShowPane( wxWindow *pwnd, BOOL bShow);
  void ToggleTool( wxWindow *pwnd, EdCmdUI *pCmdUI);

public:
	void OnViewAnimControl();
	void OnUpdateViewAnimControl(EdCmdUI* pCmdUI);
	void OnUpdateShowInfo(EdCmdUI* pCmdUI);
	void OnViewInfo();
	void OnViewColorPalette();
	void OnUpdateViewColorPalette(EdCmdUI* pCmdUI);
	void OnFileCreateTexture();
	void OnViewTexturecontrol();
	void OnUpdateViewTexturecontrol(EdCmdUI* pCmdUI);
	void OnViewMiplightcontrol();
	void OnUpdateViewMiplightcontrol(EdCmdUI* pCmdUI);
	void OnViewScriptcontrol();
	void OnUpdateViewScriptcontrol(EdCmdUI* pCmdUI);
	void OnViewRendercontrol();
	void OnUpdateViewRendercontrol(EdCmdUI* pCmdUI);
	void OnViewStainscontrol();
	void OnUpdateViewStainscontrol(EdCmdUI* pCmdUI);
	void OnStainsAdd();
	void OnStainsRemove();
	void OnViewPatchesPalette();
	void OnUpdateStainsRemove(EdCmdUI* pCmdUI);
	void OnViewRotate();
	void OnUpdateViewRotate(EdCmdUI* pCmdUI);
	void OnToggleAllBars();
	void OnViewMapping();
	void OnUpdateViewMapping(EdCmdUI* pCmdUI);
	void OnEditSpecular();
	void OnCreateReflectionTexture();
	void OnViewFxcontrol();
	void OnUpdateViewFxcontrol(EdCmdUI* pCmdUI);
	void OnTessellateLess();
	void OnTessellateMore();
	void OnWindowTogglemax();
	void OnFileSave();
	void OnFileSaveAs();
	void OnFileClose();
	void OnUpdateHasDocument(EdCmdUI* pCmdUI);
	void OnAppExit();
	void OnNextPane();
	void OnPrevPane();
  ED_DECLARE_COMMANDS()
};

#endif // MAINFRM_H
