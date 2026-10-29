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

// ChildFrm.h : interface of the CChildFrame class
//
/////////////////////////////////////////////////////////////////////////////
#ifndef CHILDFRAME_H
#define CHILDFRAME_H 1

#include "ViewSplitter.h"

// A document's page of the main frame (an MDI child before): its views in the
// splitter, and what they share (the master viewer, the grid, the test game).
class CChildFrame : public wxPanel, public CEdCommandTarget
{ 
public:
	CChildFrame(wxWindow *pwndParent, CWorldEditorDoc *pDoc);
  CWorldEditorDoc *m_pDoc;
  CWorldEditorDoc *GetActiveDocument(void) { return m_pDoc; }
  // the view last active in this page
  CWorldEditorView *m_pActiveView = NULL;
  CWorldEditorView *GetActiveView(void) { return m_pActiveView; }
  void SetActiveView(CWorldEditorView *pView) { m_pActiveView = pView; }
  // the page's title follows its document
  void SetWindowText(const char *str);
  // repaints the views
  void Invalidate(BOOL bErase = TRUE);

// Attributes
protected:
	CViewSplitter &m_wndSplitter;
public:
  BOOL m_bDisableVisibilityTweaks;
  BOOL m_bShowVisibilityTweaks;
  BOOL m_bTestGameOn;
  CPlacement3D wo_plStored01;
  CPlacement3D wo_plStored02;
  CPlacement3D wo_plStored03;
  CPlacement3D wo_plStored04;
  FLOAT wo_fStored01;
  FLOAT wo_fStored02;
  FLOAT wo_fStored03;
  FLOAT wo_fStored04;
  BOOL m_bShowTargets;
  BOOL m_bShowEntityNames;

  BOOL m_bShadowsVisible;
  BOOL m_bShadowsCalculate;
  BOOL m_bViewFromEntity;
  BOOL m_bSelectionVisible;  // if selection should be visible
  BOOL m_bLastAutoMipBrushingOn;
  BOOL m_bAutoMipBrushingOn;
  FLOAT m_fManualMipBrushingFactor;
  BOOL m_bAncoredMovingAllowed;
  wxTimer m_tmAnchoredReset;
  BOOL m_bSceneRenderingTime;
  BOOL m_bInfoVisible;
  BOOL m_bRenderViewPictures;
  CMasterViewer m_mvViewer;      // master viewer for all views inside this frame
  // grid on/off flag
  BOOL m_bGridOn;
  // selected configuration
  INDEX m_iSelectedConfiguration;

  CWorldRenderPrefs::ShadowsType m_stShadowType;

// Operations
public:
  // called from view
  void KeyPressed(UINT nChar, UINT nRepCnt, UINT nFlags);
  void RememberChildConfiguration( INDEX iViewConfiguration);
  void SetChildConfiguration( INDEX iViewConfiguration);
  void ApplySettingsFromPerspectiveView( CWorldEditorView *pwedView, INDEX iViewConfiguration);
  void DeleteViewsExcept( CWnd *pwndViewToLeave);
  inline INDEX GetHSplitters(void) {	return m_wndSplitter.GetColumnCount();}
  inline INDEX GetVSplitters(void) {	return m_wndSplitter.GetRowCount();}
  CWorldEditorView *GetPerspectiveView(void);
  void TestGame( BOOL bFullScreen);
  void SetAdjusters(float ratio);

// Overrides
	// ClassWizard generated virtual function overrides
	void ActivateFrame(void);

// Implementation
public:
	virtual ~CChildFrame();

// Generated message map functions
public:
	void OnGridOnOff();
	void OnUpdateGridOnOff(EdCmdUI* pCmdUI);
	void OnTestGameWindowed();
	void OnTestGameFullScreen();
	void OnUpdateTestGame(EdCmdUI* pCmdUI);
	void OnRenderTargets();
	void OnUpdateRenderTargets(EdCmdUI* pCmdUI);
	void OnMoveAnchored();
	void OnUpdateMoveAnchored(EdCmdUI* pCmdUI);
	void OnTimer(void);
	void OnSceneRenderingTime();
	void OnUpdateSceneRenderingTime(EdCmdUI* pCmdUI);
	void OnAutoMipLeveling();
	void OnUpdateAutoMipLeveling(EdCmdUI* pCmdUI);
	void OnWindowClose();
	void OnViewSelection();
	void OnUpdateViewSelection(EdCmdUI* pCmdUI);
	void OnMaximizeView();
	void OnToggleViewPictures();
	void OnUpdateToggleViewPictures(EdCmdUI* pCmdUI);
	void OnViewFromEntity();
	void OnUpdateViewFromEntity(EdCmdUI* pCmdUI);
	void OnViewShadowsOnoff();
	void OnCalculateShadowsOnoff();
	void OnUpdateViewShadowsOnoff(EdCmdUI* pCmdUI);
	void OnUpdateCalculateShadowsOnoff(EdCmdUI* pCmdUI);
	void OnStorePosition01();
	void OnStorePosition02();
	void OnRestorePosition01();
	void OnRestorePosition02();
	void OnToggleEntityNames();
	void OnUpdateToggleEntityNames(EdCmdUI* pCmdUI);
	void OnToggleVisibilityTweaks();
	void OnUpdateToggleVisibilityTweaks(EdCmdUI* pCmdUI);
	void OnEnableVisibilityTweaks();
	void OnUpdateEnableVisibilityTweaks(EdCmdUI* pCmdUI);
	void OnRestorePosition03();
	void OnRestorePosition04();
	void OnStorePosition03();
	void OnStorePosition04();
	void OnKeyB();
	void OnUpdateKeyB(EdCmdUI* pCmdUI);
	void OnKeyG();
	void OnUpdateKeyG(EdCmdUI* pCmdUI);
	void OnKeyY();
	void OnUpdateKeyY(EdCmdUI* pCmdUI);
	void OnKeyCtrlG();
	void OnUpdateKeyCtrlG(EdCmdUI* pCmdUI);
	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
#endif // CHILDFRAME_H
