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

// MainFrm.h : interface of the CMainFrame class
//
/////////////////////////////////////////////////////////////////////////////
#ifndef MAINFRAME_H
#define MAINFRAME_H 1

#define STATUS_LINE_PANE 0
#define EDITING_MODE_ICON_PANE 1
#define EDITING_MODE_PANE 2
#define GRID_PANE 3
#define POSITION_PANE 4

#define DOCK_UP 0
#define DOCK_DOWN 1
#define DOCK_LEFT 2
#define DOCK_RIGHT 3

// get pressed key buffer (keys 0-9)
extern INDEX TestKeyBuffers(void);

// macro used for writing text into status line
#define STATUS_LINE_MESASGE( message) if(theApp.m_bShowStatusInfo){\
  CMainFrame *pMainFrame = theApp.m_pMainWnd; \
  ASSERT( pMainFrame != NULL); \
  pMainFrame->m_wndStatusBar.SetPaneText( STATUS_LINE_PANE, message, TRUE);};

// the frame's status bar as the old code reached it
class CWedStatusBar {
public:
  wxStatusBar *sb_psb = NULL;
  void SetPaneText(int iPane, const char *strText, BOOL bUpdate = TRUE);
  CTString GetPaneText(int iPane) const;
  // an icon in a pane (the editing mode's), kept in place as the bar resizes
  void SetPaneIcon(int iPane, const wxBitmap &bm);
private:
  wxStaticBitmap *sb_pIcon = NULL;
  int sb_iIconPane = -1;
};

// The main window: the documents' pages in a notebook, the browser and the entity
// properties as panes, the info sheet, the toolbars and the status bar.
class CMainFrame : public wxFrame, public CEdCommandTarget
{
public:
	CMainFrame();
  wxAuiManager m_mgr;
  wxAuiNotebook *m_pNotebook;
  // pages: each document's child frame
  void AddDocumentPage(class CChildFrame *pChild);
  void RemoveDocumentPage(class CChildFrame *pChild);
  void ActivatePage(class CChildFrame *pChild);
  class CChildFrame *GetActiveFrame(void);
  // every document's page
  std::vector<class CChildFrame *> GetFrames(void);
  // the page titles follow their documents' names and modified state
  void UpdatePageTitles(void);
  void RecalcLayout(void) { m_mgr.Update(); }
  BOOL IsBarShown(wxWindow *pwnd);
  void ShowPane(wxWindow *pwnd, BOOL bShow);
  void ToggleBar(wxWindow *pwnd);
  // the tool at iTool shows image iImage of its bar's strip (<strIDR>_<iImage>.png)
  void SetToolImage(wxAuiToolBar *ptb, int iTool, const char *strIDR, int iImage);

  CWedStatusBar m_wndStatusBar;
	wxAuiToolBar *m_wndToolBar;
	wxAuiToolBar *m_wndWorkTools;
  wxAuiToolBar *m_wndCSGTools;
  wxAuiToolBar *m_wndMipTools;
  wxAuiToolBar *m_wndProjections;
  wxAuiToolBar *m_wndSettingsAndUtility;
  wxAuiToolBar *m_wndShadowsAndTexture;
  wxAuiToolBar *m_wndSelectEntity;
  wxAuiToolBar *m_wndViewTools;
  wxAuiToolBar *m_wndViewTools2;

  // the toolbars' combo boxes and edit
  CCSGDesitnationCombo *m_pCSGDesitnationCombo = NULL;
  CTriangularisationCombo *m_pTriangularisationCombo = NULL;
  CEditMipSwitchDistance *m_pctrlEditMipSwitchDistance = NULL;
  // the panes
  CBrowser &m_Browser;
  CPropertyComboBar &m_PropertyComboBar;
  CInfoFrame *m_pInfoFrame;
  CTFileName m_fnLastVirtualTree;
  CColorPaletteWnd *m_pColorPalette;
  CToolTipWnd *m_pwndToolTip;
public:
  BOOL OnIdle(LONG lCount);
  // toggle info window
  void ToggleInfoWindow();
  // shows info window
  void ShowInfoWindow();
  // reset info window pos
  void ResetInfoWindowPos();
  // hides info window
  void HideInfoWindow();
  // startes application
  void StartApplication( CTString strApplicationToRun);
  // store or restore given virtual shortcut
  void ApplyTreeShortcut( INDEX iVDirBuffer, BOOL bCtrl);
  // call custom color picker at given coordinates
  void CustomColorPicker( PIX pixX, PIX pixY);
  void ManualToolTipOn( PIX pixManualX, PIX pixManualY);
  void ManualToolTipUpdate( void);
  void SetStatusBarMessage( CTString strMessage, INDEX iPane, FLOAT fTime);

// Overrides
	// ClassWizard generated virtual function overrides
  // keys before the focused window: the old PreTranslateMessage
	BOOL PreTranslateMessage(MSG* pMsg);
protected:
  wxMenuBar *m_pmbNone, *m_pmbDocument;
public:
  // the recent worlds (the File menus' list)
  CEdRecentFiles m_rfRecent;
protected:
  void UpdateMenuAndShortcuts(void);
  void OnRoute(wxEvent &ev);
  void OnCloseEvent(wxCloseEvent &ev);

// Implementation
public:
	virtual ~CMainFrame();

// Generated message map functions
public:
	void OnVirtualTree();
	void OnViewToolbar();
	void OnUpdateViewToolbar(EdCmdUI* pCmdUI);
	void OnViewStatusBar();
	void OnUpdateViewStatusBar(EdCmdUI* pCmdUI);
	void OnViewPropertyCombo();
	void OnUpdateViewPropertyCombo(EdCmdUI* pCmdUI);
	void OnViewBrowser();
	void OnUpdateViewBrowser(EdCmdUI* pCmdUI);
	void OnClose();
	void OnViewInfowindow();
	void OnFileSave();
	void OnFileSaveAs();
	void OnFileClose();
	void OnUpdateHasDocument(EdCmdUI* pCmdUI);
	void OnUpdateViewInfowindow(EdCmdUI* pCmdUI);
	void OnViewCsgtools();
	void OnUpdateViewCsgtools(EdCmdUI* pCmdUI);
	void OnViewProjectionsBar();
	void OnUpdateViewProjectionsBar(EdCmdUI* pCmdUI);
	void OnViewWorkBar();
	void OnUpdateViewWorkBar(EdCmdUI* pCmdUI);
	void OnActivateApp(BOOL bActive);
	void OnCreateTexture();
	void OnCallModeler();
	void OnCallTexmaker();
	void OnViewSettingsAndUtilityBar();
	void OnUpdateViewSettingsAndUtilityBar(EdCmdUI* pCmdUI);
	void OnViewShadowsAndTextureBar();
	void OnUpdateViewShadowsAndTextureBar(EdCmdUI* pCmdUI);
	void OnViewSelectEntityBar();
	void OnUpdateViewSelectEntityBar(EdCmdUI* pCmdUI);
	void OnViewViewToolsBar();
	void OnUpdateViewViewToolsBar(EdCmdUI* pCmdUI);
	void OnViewViewToolsBar2();
	void OnUpdateViewViewToolsBar2(EdCmdUI* pCmdUI);
	void OnGameAudio();
	void OnGameVideo();
	void OnGamePlayer();
	void OnGameSelectPlayer();
	void OnShowTreeShortcuts();
	void OnMenuShortcut01();
	void OnMenuShortcut02();
	void OnMenuShortcut03();
	void OnMenuShortcut04();
	void OnMenuShortcut05();
	void OnMenuShortcut06();
	void OnMenuShortcut07();
	void OnMenuShortcut08();
	void OnMenuShortcut09();
	void OnMenuShortcut10();
	void OnStoreMenuShortcut01();
	void OnStoreMenuShortcut02();
	void OnStoreMenuShortcut03();
	void OnStoreMenuShortcut04();
	void OnStoreMenuShortcut05();
	void OnStoreMenuShortcut06();
	void OnStoreMenuShortcut07();
	void OnStoreMenuShortcut08();
	void OnStoreMenuShortcut09();
	void OnStoreMenuShortcut10();
	void OnConsole();
	void OnViewMipToolsBar();
	void OnUpdateViewMipToolsBar(EdCmdUI* pCmdUI);
	void OnToolRecreateTexture();
	void OnRecreateCurrentTexture();
	void OnLightAnimation();
	void OnTimer(void);
  wxTimer m_tmStatus;
  // when it fires, the tooltip of what the mouse is over shows
  wxTimer m_tmToolTip;
	void OnHelpFinder();
	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
#endif // MAINFRAME_H
