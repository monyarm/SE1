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

// ModelerView.h : interface of the CModelerView class
//
/////////////////////////////////////////////////////////////////////////////
#ifndef MODELERVIEW_H
#define MODELERVIEW_H 1
extern BOOL MyChooseColor( COLORREF &clrNewColor, wxWindow &wndOwner);
class CMainFrame;

#define STATUS_LINE_PANE 0
// macro used for writing text into status line
#define STATUS_LINE_MESSAGE( message) {\
  CMainFrame *pMainFrame = theApp.m_pMainWnd; \
  ASSERT( pMainFrame != NULL); \
  pMainFrame->SetPaneText( STATUS_LINE_PANE, message);};

enum AxisType {
  AT_NONE = 0,
  AT_MAIN,
  AT_ALL,
};

enum InputAction {
  IA_NONE = 0,
  // model placement
  IA_MOVING_VIEWER,
  IA_ZOOMING_VIEWER,
  IA_ROTATING_VIEWER,
  // model placement
  IA_MOVING_MODEL,
  IA_ZOOMING_MODEL,
  IA_ROTATING_MODEL,
  // mapping placement
  IA_MOVING_MAPPING,
  IA_ZOOMING_MAPPING,
  // patch positions
  IA_MOVING_PATCH,
  IA_ZOOMING_PATCH,
  // light placement
  IA_ZOOMING_LIGHT,
  IA_ROTATING_LIGHT,
  // mip ranging
  IA_MIP_RANGING,
  // context menu
  IA_CONTEXT_MENU,
  // measure vertex
  IA_MOVING_MEASURE_VERTEX,
  IA_ZOOMING_MEASURE_VERTEX,
};

// A view of a model document: the engine renders the model into it.
class CModelerView : public CEdCanvas, public CEdCommandTarget
{
public:
	CModelerView( wxWindow *pwndParent, CModelerDoc *pDoc);
  CModelerDoc *m_pDoc;
// Attributes
public:
  BOOL m_bViewMeasureVertex;
  FLOAT3D m_vViewMeasureVertex;
  AxisType m_atAxisType;
  TIME m_timeLastTick;
  FLOAT m_fFOW;
  BOOL m_bTileMappingBCG;
  BOOL m_bAnyKeyPressed;
  CPoint m_MousePosition;
  BOOL m_bPrintSurfaceNumbers;
  BOOL m_bFrameRate;
  BOOL m_LightModeOn;
  BOOL m_bCollisionMode;
  BOOL m_bMappingMode;
  BOOL m_ShowAllSurfaces;
	BOOL m_FloorOn;
	BOOL m_bDollyViewer;
	BOOL m_bRenderMappingInSurfaceColors;
	FLOAT m_fDollySpeedMipModeling;
	BOOL m_bDollyMipModeling;
  BOOL m_bDollyLight;
  BOOL m_bDollyLightColor;
  PIX m_offx, m_offy;
  FLOAT m_MagnifyFactor;
  FLOAT m_LightDistance;
  COLOR m_LightColor;
  COLOR m_colAmbientColor;
  CTextureDataInfo *m_ptdiTextureDataInfo;
	COLORREF m_PaperColor;
	COLORREF m_InkColor;
	BOOL m_IsWinBcgTexture;
	CTFileName m_fnBcgTexture;
	CModelRenderPrefs m_RenderPrefs;
	InputAction m_InputAction;
	BOOL m_bOnColorMode;
	BOOL m_IsMappingBcgTexture;
	INDEX m_iChoosedColor;
  INDEX m_iActivePatchBitIndex;
  CPlacement3D m_plLightPlacement;
  CPlacement3D m_plModelPlacement;
	FLOAT m_fTargetDistance;
	FLOAT3D m_vTarget;
	ANGLE3D m_angViewerOrientation;
  CModelObject m_ModelObject;

  CUpdateable m_udViewPicture;

  ModelTextureVertex *m_pmtvClosestVertex;

  INDEX m_iClossestSurface;
  float m_fCurrentMipFactor;
  INDEX m_iCurrentFrame;
	BOOL m_AutoRotating;
  BOOL m_bAutoMipModelingBeforeMapping;
	CPoint m_MouseDownLocation;
  CPoint m_BoxStart;

  CDrawPort *m_pDrawPort;
  CViewPort *m_pViewPort;

// Operations
public:
	void OnIdle(void);
  void ClearBcg( COLOR color, CDrawPort *pDrawPort);
  void RenderView( CDrawPort *pDrawPort);
  static CModelerView *GetActiveView(void);
  static CModelerView *GetActiveMappingView(void);
  static CModelerView *GetActiveMappingNormalView(void);
  void SetProjectionData( CPerspectiveProjection3D &prProjection, CDrawPort *pDP);
  INDEX GetClosestVertex(FLOAT3D &vClosestVertex);
  void ResetViewerPosition(void);
  void MagnifyMapping(CPoint point, FLOAT fMagnification);
  void FastZoomIn( CPoint point);
  void FastZoomOut( void);
  BOOL AssureValidTDI();
	/* gets pointer to MDIFrameWnd main frame of application */
	CMainFrame *GetMainFrame();
	CModelerDoc *GetDocument(void);
  BOOL UpdateAnimations(void);
  
  void FillThumbnailSettings( CThumbnailSettings &tsToReceive);
  void ApplyThumbnailSettings( CThumbnailSettings &tsToApply);
  void SaveThumbnail();

  void RenderAxis( CPerspectiveProjection3D &prProjection, CPlacement3D &pl, FLOAT fSize);
  void DrawArrowAndTypeText(CPerspectiveProjection3D &prProjection,
    const FLOAT3D &v0, const FLOAT3D &v1, COLOR colColor, CTString strText);
  void RenderAxisOfAllAttachments(CPerspectiveProjection3D &prProjection, CPlacement3D &plParent, CModelObject &mo);
  FLOAT GetModelToViewerDistance(void);

	void OnDraw(void);  // locks, renders and swaps the view
	BOOL PreTranslateMessage(EdMsg* pMsg);
	bool Redraw(void) override;
	void OnInitialUpdate();
	void OnActivateView(BOOL bActivate);
	void OnUpdate(void);
	virtual ~CModelerView();
  // the wx events, as the MFC handlers took them
  void OnMouseEvent( wxMouseEvent &ev);
  void OnKeyEvent( wxKeyEvent &ev);
  void OnSizeEvent( wxSizeEvent &ev);
  void OnInvalidate(void) { Refresh( false); }
  void Invalidate( BOOL bErase = TRUE) { Refresh( false); }

// Generated message map functions
public:
	void OnDestroy();
	void OnMouseMove(UINT nFlags, CPoint point);
	void OnLButtonDown(UINT nFlags, CPoint point);
	void OnAnimPlay();
	void OnAnimPrevAnim();
	void OnAnimNextAnim();
	void OnAnimNextFrame();
	void OnAnimPrevFrame();
	void OnRButtonDown(UINT nFlags, CPoint point);
	void OnUpdateAnimPlay(EdCmdUI* pCmdUI);
	void OnUpdateAnimNextframe(EdCmdUI* pCmdUI);
	void OnUpdateAnimPrevframe(EdCmdUI* pCmdUI);
	void OnAnimChoose();
	void OnAnimMipPrecize();
	void OnAnimMipRough();
	void OnUpdateAnimMipPrecize(EdCmdUI* pCmdUI);
	void OnUpdateAnimMipRough(EdCmdUI* pCmdUI);
	void OnOptAutoMipModeling();
	void OnUpdateOptAutoMipModeling(EdCmdUI* pCmdUI);
	void OnAnimRotation();
	void OnUpdateAnimRotation(EdCmdUI* pCmdUI);
	void OnLButtonUp(UINT nFlags, CPoint point);
	void OnRButtonUp(UINT nFlags, CPoint point);
	void OnSize(UINT nType, int cx, int cy);
	void OnContextMenu(CWnd* pWnd, CPoint point);
	void OnPrefsChangeInk();
	void OnPrefsChangePaper();
	void OnFileRemoveTexture();
	void OnScriptOpen();
	void OnScriptUpdateAnimations();
	void OnScriptUpdateMipmodels();
	void OnLightOn();
	void OnLightColor();
	void OnUpdateLightOn(EdCmdUI* pCmdUI);
	void OnRendBboxAll();
	void OnRendBboxFrame();
	void OnRendWireOnoff();
	void OnRendHiddenLines();
	void OnRendNoTexture();
	void OnRendOnColors();
	void OnRendOffColors();
	void OnRendSurfaceColors();
	void OnRendWhiteTexture();
	void OnRendUseTexture();
	void OnUpdateLightColor(EdCmdUI* pCmdUI);
	void OnUpdateMappingOn(EdCmdUI* pCmdUI);
	void OnUpdateScriptOpen(EdCmdUI* pCmdUI);
	void OnUpdateScriptUpdateAnimations(EdCmdUI* pCmdUI);
	void OnUpdateScriptUpdateMipmodels(EdCmdUI* pCmdUI);
	void OnUpdateAnimNextanim(EdCmdUI* pCmdUI);
	void OnUpdateAnimPrevanim(EdCmdUI* pCmdUI);
	void OnUpdateAnimChoose(EdCmdUI* pCmdUI);
	void OnUpdateFileRemoveTexture(EdCmdUI* pCmdUI);
	void OnMagnifyLess();
	void OnMagnifyMore();
	void OnWindowFit();
	void OnWindowCenter();
	void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
	void OnViewAllSurfaces();
	void OnBackgroundTexture();
	void OnUpdateRendHiddenLines(EdCmdUI* pCmdUI);
	void OnUpdateRendWireOnoff(EdCmdUI* pCmdUI);
	void OnUpdateRendNoTexture(EdCmdUI* pCmdUI);
	void OnUpdateRendWhiteTexture(EdCmdUI* pCmdUI);
	void OnUpdateRendSurfaceColors(EdCmdUI* pCmdUI);
	void OnUpdateRendOnColors(EdCmdUI* pCmdUI);
	void OnUpdateRendOffColors(EdCmdUI* pCmdUI);
	void OnUpdateRendUseTexture(EdCmdUI* pCmdUI);
	void OnUpdateRendBboxAll(EdCmdUI* pCmdUI);
	void OnUpdateRendBboxFrame(EdCmdUI* pCmdUI);
	void OnTakeScreenShoot();
	void OnKillFocus(CWnd* pNewWnd);
	void OnBackgPicture();
	void OnBackgColor();
	void OnRendFloor();
	void OnUpdateRendFloor(EdCmdUI* pCmdUI);
	void OnStainsInsert();
	void OnStainsDelete();
	void OnUpdateStainsDelete(EdCmdUI* pCmdUI);
	void OnStainsPreviousStain();
	void OnStainsNextStain();
	void OnUpdateStainsInsert(EdCmdUI* pCmdUI);
	void OnUpdateStainsNextStain(EdCmdUI* pCmdUI);
	void OnUpdateStainsPreviousStain(EdCmdUI* pCmdUI);
	void OnShadowWorse();
	void OnShadowBetter();
	void OnFallDown();
	void OnLButtonDblClk(UINT nFlags, CPoint point);
	void OnSaveThumbnail();
	void OnUpdateSaveThumbnail(EdCmdUI* pCmdUI);
	void OnRestartAnimations();
	void OnFrameRate();
	void OnUpdateFrameRate(EdCmdUI* pCmdUI);
	void OnHeading();
	void OnPitch();
	void OnBanking();
	void OnUpdateCollisionBox(EdCmdUI* pCmdUI);
	void OnCollisionBox();
	void OnResetViewer();
	void OnUpdateResetViewer(EdCmdUI* pCmdUI);
	void OnDollyViewer();
	void OnUpdateDollyViewer(EdCmdUI* pCmdUI);
	void OnDollyLight();
	void OnUpdateDollyLight(EdCmdUI* pCmdUI);
	void OnDollyLightColor();
	void OnUpdateDollyLightColor(EdCmdUI* pCmdUI);
	void OnNextTexture();
	void OnUpdateNextTexture(EdCmdUI* pCmdUI);
	void OnPreviousTexture();
	void OnUpdatePreviousTexture(EdCmdUI* pCmdUI);
	void OnRecreateTexture();
	void OnUpdateRecreateTexture(EdCmdUI* pCmdUI);
	void OnCreateMipModels();
	void OnPickVertex();
	void OnUpdatePickVertex(EdCmdUI* pCmdUI);
	void OnDollyMipModeling();
	void OnUpdateDollyMipModeling(EdCmdUI* pCmdUI);
	void OnAnimPlayOnce();
	void OnUpdateAnimPlayOnce(EdCmdUI* pCmdUI);
	void OnTileTexture();
	void OnUpdateTileTexture(EdCmdUI* pCmdUI);
	void OnAddReflectionTexture();
	void OnAddSpecular();
	void OnRemoveReflection();
	void OnUpdateRemoveReflection(EdCmdUI* pCmdUI);
	void OnRemoveSpecular();
	void OnUpdateRemoveSpecular(EdCmdUI* pCmdUI);
	void OnAddBumpTexture();
	void OnRemoveBumpMap();
	void OnUpdateRemoveBumpMap(EdCmdUI* pCmdUI);
	void OnMappingOn();
	void OnSkinTexture();
	void OnUpdateSkinTexture(EdCmdUI* pCmdUI);
	void OnRButtonDblClk(UINT nFlags, CPoint point);
	void OnSurfaceNumbers();
	void OnUpdateSurfaceNumbers(EdCmdUI* pCmdUI);
	void OnExportSurfaces();
	void OnPreviousBcgTexture();
	void OnNextBcgTexture();
	void OnUpdatePreviousBcgTexture(EdCmdUI* pCmdUI);
	void OnUpdateNextBcgTexture(EdCmdUI* pCmdUI);
	void OnWindowTogglemax();
	void OnExportForSkining();
	void OnRenderSurfacesInColors();
	void OnUpdateRenderSurfacesInColors(EdCmdUI* pCmdUI);
	void OnViewAxis();
	void OnUpdateViewAxis(EdCmdUI* pCmdUI);
	void OnViewInfo();
	void OnListAnimations();
	void OnUpdateListAnimations(EdCmdUI* pCmdUI);
	void OnChangeAmbient();
	void OnUpdateChangeAmbient(EdCmdUI* pCmdUI);
	void OnToggleAllSurfaces();
	void OnUpdateToggleAllSurfaces(EdCmdUI* pCmdUI);
	void OnKeyA();
	void OnKeyT();
	void OnAnimFirst();
	void OnUpdateAnimFirst(EdCmdUI* pCmdUI);
	void OnAnimLast();
	void OnUpdateAnimLast(EdCmdUI* pCmdUI);
	void OnToggleMeasureVtx();
	void OnUpdateToggleMeasureVtx(EdCmdUI* pCmdUI);
	void OnFirstFrame();
	void OnLastFrame();
	ED_DECLARE_COMMANDS()
};

inline CModelerDoc* CModelerView::GetDocument()
   { return m_pDoc; }

#endif // MODELERVIEW_H
/////////////////////////////////////////////////////////////////////////////
