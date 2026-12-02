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

// WorldEditorView.h : interface of the CWorldEditorView class
//
/////////////////////////////////////////////////////////////////////////////
#ifndef WORLDEDITORVIEW_H
#define WORLDEDITORVIEW_H 1


#define MyChooseColor EdChooseColor

#define WM_CHANGE_EDITING_MODE WM_USER
#define GRID_DISCRETE_VALUES (theApp.m_bDecadicGrid ? 10:8)

// mip modes (modes for setting or changing mip switch factors)
#define MM_NONE 0       // not active
#define MM_SETTING 1    // setting mip switch factor for current brush
#define MM_MANUAL 2     // setting manual mip factor

#define OVXF_CLOSEST  (1L<<8)
#define OVXF_SELECTED (1L<<9)

enum InputAction {
  IA_NONE = 0,
  IA_DRAG_VERTEX_ON_PRIMITIVE,
  IA_DRAG_VERTEX_ON_PRIMITIVE_BASE,
  IA_SELECT_SINGLE_BRUSH_VERTEX,
  IA_SELECT_LASSO_BRUSH_VERTEX,
  IA_DRAG_BRUSH_VERTEX_IN_FLOOR_PLANE,
  IA_DRAG_BRUSH_VERTEX_IN_VIEW_PLANE,
  IA_ROTATE_BRUSH_VERTEX,
  IA_STRETCH_BRUSH_VERTEX,
  IA_STRETCHING_PRIMITIVE,
  IA_SHEARING_PRIMITIVE,
  IA_TERRAIN_EDITING_LMB,
  IA_TERRAIN_EDITING_CTRL_LMB,
  IA_MOVING_VIEWER_IN_FLOOR_PLANE,
  IA_MOVING_VIEWER_IN_VIEW_PLANE,
  IA_MOVING_SECOND_LAYER_IN_FLOOR_PLANE,
  IA_MOVING_SECOND_LAYER_IN_VIEW_PLANE,
  IA_MOVING_ENTITY_SELECTION_IN_FLOOR_PLANE,
  IA_MOVING_ENTITY_SELECTION_IN_VIEW_PLANE,
  IA_MOVING_POLYGON_MAPPING,
  IA_ROTATING_VIEWER,
  IA_ROTATING_ENTITY_SELECTION,
  IA_ROTATING_SECOND_LAYER,
  IA_ROTATING_POLYGON_MAPPING,
  IA_MEASURING,
  IA_CUT_MODE,
  IA_MOVING_CUT_LINE_START,
  IA_MOVING_CUT_LINE_END,
  IA_SIZING_SELECT_BY_VOLUME_BOX,
  IA_SELECTING_POLYGONS,
  IA_SELECTING_SECTORS,
  IA_SELECTING_ENTITIES,
  IA_SELECT_LASSO_ENTITY,
  IA_MIP_SETTING,
  IA_MANUAL_MIP_SWITCH_FACTOR_CHANGING,
  IA_CHANGING_RANGE_PROPERTY,
  IA_CHANGING_ANGLE3D_PROPERTY,
};

// A view of a document's world: one of the child frame's (up to four) viewers,
// rendered by the engine into the canvas.
class CWorldEditorView : public CEdMfcCanvas
{
public:
	CWorldEditorView(wxWindow *pwndParent, CWorldEditorDoc *pDoc);
  CWorldEditorDoc *m_pDoc;
  // draws a frame now
  bool Redraw(void) override;
// Attributes
public:
	InputAction m_iaInputAction;
  InputAction m_iaLastInputAction;
  BOOL m_bTestGameOn;

  CBrushMip *m_pbmToSetMipSwitch;
  CTimerValue m_tvLastTime;     // last time view was refreshed
  CViewPrefs m_vpViewPrefs;     // current rendering preferences
  CTextureObject m_toBcgPicture;// used for background texture 
  CTString m_strMeasuring;

  CChangeableRT m_chViewChanged;// when view has been rendered
  BOOL m_bCutMode;              // if we are in cut mode

  // type of view
  enum CSlaveViewer::ProjectionType m_ptProjectionType;
  BOOL m_bWeDeselectedFirstPolygon;
  BOOL m_bWeDeselectedFirstSector;
  CPoint m_ptMouseDown;         // mouse position at mouse down time
  CStaticStackArray<PIX2D> m_avpixLaso; // coordinates for laso
  BOOL m_bRequestVtxClickSelect;    // if vertex select test requested from renderer
  BOOL m_bRequestVtxLassoSelect;    // if vertex laso select test requested from renderer
  BOOL m_bRequestEntityLassoSelect; // if vertex laso select test requested from renderer
  BOOL m_bOnSelectVertexAltDown;    // if alt was down during vertex select start
  BOOL m_bOnSelectVertexShiftDown;  // if shift was down during vertex select start
  BOOL m_bOnSelectEntityAltDown;    // if alt was down during entity lasso select start
  BOOL m_bOnSelectEntityShiftDown;  // if shift was down during entity lasso select start
  FLOAT3D m_vHitOnMouseDown;
	CPoint m_ptMouse;             // current mouse position
  FLOAT m_fpixGridSteep;        // steep in float pixels f of grid line
  FLOAT3D m_f3dRotationOrigin;  // used as rotation origin while changing mapping coordinates
  FLOATplane3D m_plTranslationPlane;  // plane used for polgon mapping translation
  CPlacement3D m_plMouseMove;   // used for continous mouse editting
  CPlacement3D m_plMouseOffset; // used for offseted mouse editting
  CBrushPolygon *m_pbpoTranslationPlane;
  // current grid in meters
  FLOAT m_fGridInMeters;
  FLOAT m_fGridX;
  FLOAT m_fGridY;
  CTString m_strTest;
  
  BOOL m_bEntityHitedOnContext;
  CPlacement3D m_plEntityHitOnContext;
  CEntity *m_penEntityHitOnContext;
  CBrushPolygon *m_pbpoRightClickedPolygon;
  CTString m_strTerrainDataPaneText;

  // index of vertice on primitive base that user is currently dragging
  INDEX m_iDragVertice;
  INDEX m_iDragEdge;
  // index of size control vertice
  INDEX m_iSizeControlVertice;
  FLOAT3D m_vMouseDownSecondLayer;
  // position of vertice on primitive base before drag started
  DOUBLE3D m_vStartDragVertice;
  // position of edge center on primitive base before drag started
  DOUBLE3D m_vStartDragEdge;
  // position of vertice of object 3D before drag started
  DOUBLE3D m_vStartDragO3DVertice;

  // values for primitive are remembered here when LMB is pressed (for latere continous moving)
  CValuesForPrimitive m_VFPMouseDown;
  CDrawPort *m_pdpDrawPort;
  CViewPort *m_pvpViewPort;

	CTFileName m_fnWinBcgTexture;
  COLORREF m_SelectionColor;
	COLORREF m_PaperColor;
	COLORREF m_InkColor;
	BOOL m_IsWinBcgTexture;
// Operations
public:
  // obtain draw port
  inline CDrawPort *GetDrawPort( void) {
    if( theApp.m_bChangeDisplayModeInProgress)
      return NULL;
    else
      return m_pdpDrawPort;
  };
  // obtain view port
  inline CViewPort *GetViewPort( void)
  {
    if( theApp.m_bChangeDisplayModeInProgress)
      return NULL;
    else
      return m_pvpViewPort;
  };
  void GetToolTipText( char *pToolTipText);
  // renders one picture
  void RenderView( CDrawPort *pDP);
  // obtain information about what was hit with mouse
  CCastRay GetMouseHitInformation( CPoint point, BOOL bHitPortals = FALSE,
    BOOL bHitModels = TRUE, BOOL bHitFields = TRUE, CEntity *penSourceEntity = NULL, BOOL bHitBrushes=TRUE);
  FLOAT3D GetMouseHitOnPlane( CPoint point, const FLOATplane3D &plPlane);
  // Start and stop functions that are called for start moving/rotating 
  void ToggleHittedPolygon( CCastRay &crRayHit);
  void ToggleHittedSector( CCastRay &crRayHit);
  void StartMouseInput( CPoint point);
  void StopMouseInput( void);
  void MarkClosestVtxOnPrimitive( BOOL bToggleSelection);
  void MarkClosestVtxAndEdgeOnPrimitiveBase(CPoint point);
  void DragVerticesOnPrimitive(FLOAT fDX,FLOAT fDY,FLOAT fDZ, BOOL bAbsolute, BOOL bSnap=TRUE);
  void DragBrushVertex(FLOAT fDX,FLOAT fDY,FLOAT fDZ);
  void RotateOrStretchBrushVertex(FLOAT fDX, FLOAT fDY, BOOL bRotate);
  // Fills status line's editing data info pane
  void SetEditingDataPaneInfo(BOOL bImidiateRepainting);
	CWorldEditorDoc* GetDocument(void) { return m_pDoc; }
	/* gets pointer to MDIFrameWnd main frame of application */
	CMainFrame *GetMainFrame(void);
  /* set parameters for projection depending on current rendering preferences. */
  void SetProjection(CDrawPort *pDP);
  /* called by document at the beginning of CSG */
  void AtStartCSG(void);
  /* called by document at the end of CSG */
  void AtStopCSG(void);
  /* get pointer to the child frame of this view */
  CChildFrame *GetChildFrame(void);
  /* if delete entity operation is allowed returns true */
  BOOL IsDeleteEntityEnabled(void);
  // remove given entity from linked chain
  void RemoveFromLinkedChain(CEntity *pen);
  /* Returns curently active mip factor (auto or manual one) */
  FLOAT GetCurrentlyActiveMipFactor(void);
  /* obtain point in the world where mouse pointed last time it was moved */
  CPlacement3D GetMouseInWorldPlacement(void);

  void CreatePrimitiveCalledFromPopup();
  void RenderBackdropTexture(CDrawPort *pDP,FLOAT3D v0, FLOAT3D v1, FLOAT3D v2, FLOAT3D v3,
                             CTextureObject &to);
  void OnAlignPrimitive(void);
  void CenterSelected(void);
  void AllignBox( FLOATaabbox3D bbox);
  void AllignPolygon( CBrushPolygon *pbpo);
  void EditCopy( BOOL bAlternative);
  void CopyMapping(CBrushPolygon *pbpo);
  void PasteMappingOnOnePolygon(CBrushPolygon *pbpo, BOOL bAsProjected);
  void PasteMapping(CBrushPolygon *pbpo, BOOL bAsProjected);
  void PasteOneLayerMapping(INDEX iLayer, CMappingDefinition &md,
    FLOATplane3D &pl, CBrushPolygon *pbpo, BOOL bAsProjected);
  void PasteTexture( CBrushPolygon *pbpoPolygon);
  void CopySectorAmbient( CBrushSector *pbscSector);
  void PasteSectorAmbient( CBrushSector *pbscSector);
  void StorePolygonSelection(CBrushPolygonSelection &selPolygons,
                                               CDynamicContainer<CBrushPolygon> &dcPolygons);
  void RestorePolygonSelection(CBrushPolygonSelection &selPolygons,
                                                 CDynamicContainer<CBrushPolygon> &dcPolygons);
  void DiscardShadows( CEntity *penEntity);
  void DiscardShadows( CBrushSector *pbscSector);
  void DiscardShadows( CBrushPolygon *pbpoPolygon);
  void ApplyDefaultMapping(CBrushPolygon *pbpo, BOOL bRotation, BOOL bOffset, BOOL bStretch);

  // get current brush mip of current csg target brush
  CBrushMip *GetCurrentBrushMip(void);
  void SetMipBrushFactor(void);
  void OnAddMorePreciseMip(BOOL bClone);
  void OnAddRougherMipLevel(BOOL bClone);
  
  void OnNextPolygon(void);
  void OnPreviousPolygon(void);
  void Rotate( FLOAT fAngleLR, FLOAT fAngleUD, BOOL bSmooth=FALSE);
  void MultiplyMappingOnPolygon( FLOAT fFactor);
  void CallPopupMenu(CPoint point);
  void DrawArrowAndTypeText( CProjection3D &prProjection,
    const FLOAT3D &v0, const FLOAT3D &v1, COLOR colColor, CTString strText);
  void DrawAxis( const PIX2D &pixC, PIX len, COLOR colColor, COLOR colTextColor, CTString strU, CTString strV);
  
  void SnapVector(FLOAT3D &vToSnap);
  void SnapVector(DOUBLE3D &vToSnap);
  FLOAT3D ProjectVectorToWorldSpace(FLOAT fDX,FLOAT fDY,FLOAT fDZ);
  FLOAT3D Get3DCoordinateFrom2D( const CPoint &pt);
  CPoint Get2DCoordinateFrom3D( FLOAT3D vPoint);
  BOOL IsCutEnabled(CTString &strError);
  void SelectAllTargetsOfEntity(CEntity *pen);
  void SelectAllTargetsOfSelectedEntities(void);
  BOOL IsSelectClonesOnContextEnabled( void);
  BOOL IsSelectOfSameClassOnContextEnabled( void);
  void ApplyFreeModeControls( CPlacement3D &pl, ANGLE3D &a, FLOAT &fSpeedMultiplier, BOOL bPrescan);
  // fly mode (OnAlternativeMovingMode): the engine's input has the view's keys and
  // mouse, and the view draws a frame each time the app is idle
  CEdEngineInput *m_pFlyInput = NULL;
  struct FlyMode {
    CViewPrefs fm_vpOrg;
    BOOL fm_bAutoMipBrushingBefore, fm_bDisableVisibilityTweaksBefore;
    INDEX fm_iAllowMouseAcceleration, fm_iFilterMouse;
    INDEX fm_iLastTick;
    CTimerValue fm_tvStart;
  } m_fmFly;
  BOOL IsFlying(void) const { return m_pFlyInput != NULL; }
  void FlyModeKey(MSG *pMsg);
  void OnFlyIdle(wxIdleEvent &ev);
  void StopFlyMode(void);
  void SelectWhoTargets( CDynamicContainer<CEntity> &dcTargetedEntities);
	void OnRemainSelectedByOrientation(BOOL bBothSides);
  void OnDropMarker(CPlacement3D plMarker);
  // functions for mapping fitting
  void AutoFitMapping(CBrushPolygon *pbpo, BOOL bInvert=FALSE, BOOL bFitBoth=FALSE);
  void AutoFitMappingOnPolygon(CBrushPolygon &bpo, BOOL bInvert=FALSE, BOOL bFitBoth=FALSE);
  void SetAsCsgTarget(CEntity *pen);
  void ShowLinkTree(CEntity *pen, BOOL bWhoTargets=FALSE, BOOL bPropertyNames=FALSE);
  BOOL SaveAutoTexture(FLOATaabbox3D boxBrush, CTFileName &fnTex);
  void AutoApplyTexture(FLOATaabbox3D boxBrush, CTFileName &fnTex);
  void AutoApplyTextureOntoPolygon(CBrushPolygon &bpo, FLOATaabbox3D boxBrush, CTFileName &fnTex);
  BOOL SetAutoTextureBoxParams(FLOATaabbox3D boxBrush, CTFileName &fnTex);
  void Align(BOOL bX,BOOL bY,BOOL bZ,BOOL bH,BOOL bP,BOOL bB);
  void PolygonsToBrush(CBrushPolygonSelection &selPolygons, BOOL bDeleteSectors, BOOL bZoning);
  void SnapSelectedVerticesToPlane(void);
  void RenderAndApplyTerrainEditBrush(FLOAT3D vHit);
  void InvokeSelectLayerCombo(void);
  void OnIdle(void);
  void UpdateCursor(void);

// Overrides
	// ClassWizard generated virtual function overrides
  // what MFC sent the view: a key before the others saw it, activation, the
  // document's change (pSender NULL: from the document)
	BOOL PreTranslateMessage(MSG* pMsg);
	void OnActivateView(BOOL bActivate);
	void OnInitialUpdate(void);
	void OnUpdate(CWorldEditorView* pSender);

// Implementation
public:
	virtual ~CWorldEditorView();

protected:

// Generated message map functions
protected:
public:
	void OnSize(UINT nType, int cx, int cy);
	void OnKillFocus(CWnd* pNewWnd);
	void OnLButtonDown(UINT nFlags, CPoint point);
	void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	void OnKeyUp(UINT nChar, UINT nRepCnt, UINT nFlags);
	void OnMouseMove(UINT nFlags, CPoint point);
	void OnRButtonDown(UINT nFlags, CPoint point);
	void OnLButtonUp(UINT nFlags, CPoint point);
	void OnRButtonUp(UINT nFlags, CPoint point);
	void OnDropFiles(const wxArrayString &astrFiles, wxPoint pt);
	void OnIsometricFront();
	void OnIsometricBack();
	void OnIsometricBottom();
	void OnIsometricLeft();
	void OnIsometricRight();
	void OnIsometricTop();
	void OnPerspective();
	void OnZoomLess();
	void OnZoomMore();
	void OnMoveDown();
	void OnMoveUp();
	void OnLButtonDblClk(UINT nFlags, CPoint point);
	void OnMeasurementTape();
	void OnUpdateMeasurementTape(EdCmdUI* pCmdUI);
	void OnCircleModes();
	void OnUpdateCircleModes(EdCmdUI* pCmdUI);
	void OnDeselectAll();
	void OnDeleteEntities();
	void OnUpdateDeleteEntities(EdCmdUI* pCmdUI);
	BOOL OnSetCursor(void);
	void OnTakeSs();
	void OnUpdateEntityMode(EdCmdUI* pCmdUI);
	void OnSectorMode();
	void OnUpdateSectorMode(EdCmdUI* pCmdUI);
	void OnPolygonMode();
	void OnUpdatePolygonMode(EdCmdUI* pCmdUI);
	void OnEditPaste();
	void OnEditCopy();
	void OnCloneCSG();
	void OnUpdateCloneCsg(EdCmdUI* pCmdUI);
	void OnMeasureOn();
	void OnUpdateMeasureOn(EdCmdUI* pCmdUI);
	void OnResetViewer();
	void OnCopyTexture();
	void OnPasteTexture();
	void OnCenterEntity();
	void OnFunction();
	void OnUpdateCenterEntity(EdCmdUI* pCmdUI);
	void OnDropMarker();
	void OnUpdateDropMarker(EdCmdUI* pCmdUI);
	void OnTestConnections();
	void OnUpdateTestConnections(EdCmdUI* pCmdUI);
	void OnAlignVolume();
	void OnUpdateAlignVolume(EdCmdUI* pCmdUI);
	void OnCurrentViewProperties();
	void OnDeleteMip();
	void OnUpdateDeleteMip(EdCmdUI* pCmdUI);
	void OnPreviousMipBrush();
	void OnUpdatePreviousMipBrush(EdCmdUI* pCmdUI);
	void OnNextMipBrush();
	void OnUpdateNextMipBrush(EdCmdUI* pCmdUI);
	void OnCrossroadForC();
	void OnChooseColor();
	void OnUpdateChooseColor(EdCmdUI* pCmdUI);
	void OnMenuCopyMapping();
	void OnMenuPasteMapping();
	void OnSetAsCsgTarget();
	void OnKeyPaste();
	void OnRButtonDblClk(UINT nFlags, CPoint point);
	void OnSelectByTextureAdjacent();
	void OnSelectByTextureInSector();
	void OnSelectByColorInSector();
	void OnConusPrimitive();
	void OnTorusPrimitive();
	void OnTerrainPrimitive();
	void OnSpherePrimitive();
	void OnStaircasePrimitive();
	void OnUpdateConusPrimitive(EdCmdUI* pCmdUI);
	void OnUpdateSpherePrimitive(EdCmdUI* pCmdUI);
	void OnUpdateTerrainPrimitive(EdCmdUI* pCmdUI);
	void OnUpdateTorusPrimitive(EdCmdUI* pCmdUI);
	void OnUpdateStaircasePrimitive(EdCmdUI* pCmdUI);
	void OnPopupConus();
	void OnPopupSphere();
	void OnPopupStairs();
	void OnPopupTerrain();
	void OnPopupTorus();
	void OnUpdateMoveDown(EdCmdUI* pCmdUI);
	void OnUpdateMoveUp(EdCmdUI* pCmdUI);
	void OnSelectLights();
	void OnDiscardShadows();
	void OnCopySectorAmbient();
	void OnPasteSectorAmbient();
	void OnSelectAllPolygons();
	void OnCopySectors();
	void OnDeleteSectors();
	void OnPasteSectors();
	void OnCenterBcgViewer();
	void OnMenuPasteAsProjectedMapping();
	void OnKeyPasteAsProjected();
	void OnSelectAllEntitiesInSectors();
	void OnSelectAllSectors();
	void OnLastPrimitive();
	void OnUpdateLastPrimitive(EdCmdUI* pCmdUI);
	void OnCloneToMorePreciseMip();
	void OnCloneToRougherMipLevel();
	void OnCreateEmptyMorePreciseMip();
	void OnCreateEmptyRougherMip();
	void OnUpdateCloneToMorePreciseMip(EdCmdUI* pCmdUI);
	void OnUpdateCloneToRougherMipLevel(EdCmdUI* pCmdUI);
	void OnUpdateCreateEmptyMorePreciseMip(EdCmdUI* pCmdUI);
	void OnUpdateCreateEmptyRougherMip(EdCmdUI* pCmdUI);
	void OnEditPasteAlternative();
	void OnSelectAllEntitiesInWorld();
	void OnUpdateEditPasteAlternative(EdCmdUI* pCmdUI);
	void OnEntityMode();
	void OnFindTexture();
	void OnSelectSectorsWithSameName();
	void OnSelectSectorsArroundEntity();
	void OnSelectSectorsArroundEntityOnContext();
	void OnInsertVertex();
	void OnDeleteVertex();
	void OnSavePicturesForEnvironment();
	void OnUpdateSavePicturesForEnvironment(EdCmdUI* pCmdUI);
	void OnCsgSelectSector();
	void OnMenuAlignMappingU();
	void OnMenuAlignMappingV();
	void OnFallDown();
	void OnPrevious();
	void OnNext();
	void OnUpdatePrevious(EdCmdUI* pCmdUI);
	void OnUpdateNext(EdCmdUI* pCmdUI);
	void OnRemoveUnusedTextures();
	void OnRotate();
	void OnRotateBack();
	void OnSelectVisibleSectors();
	void OnEditCopyAlternative();
	void OnRotateLeft();
	void OnRotateRight();
	void OnRotateUp();
	void OnRotateDown();
	void OnSelectWhoTargets();
	void OnSelectInvalidTris();
	void OnTestConnectionsBack();
	void OnUpdateTestConnectionsBack(EdCmdUI* pCmdUI);
	BOOL OnMouseWheel(UINT nFlags, short zDelta, CPoint pt);
	void OnSelectSectorsOtherSide();
	void OnSelectLinksToSector();
	void OnRemainSelectedByOrientation();
	void OnDeselectByOrientation();
	void OnVertexMode();
	void OnReoptimizeBrushes();
	void OnMergeVertices();
	void OnExportDisplaceMap();
	void OnCutMode();
	void OnUpdateCutMode(EdCmdUI* pCmdUI);
	void OnSelectAllTargets();
	void OnSelectAllTargetsOnContext();
	void OnSelectClones();
	void OnSelectClonesOnContext();
	void OnUpdateSelectClones(EdCmdUI* pCmdUI);
	void OnSelectAllVertices();
	void OnSelectOfSameClass();
	void OnSelectOfSameClassOnContext();
	void OnAlternativeMovingMode();
	void OnReTriple();
	void OnSelectWhoTargetsOnContext();
	void OnClearAllTargets();
	void OnSelectCsgTarget();
	void OnUpdateSelectCsgTarget(EdCmdUI* pCmdUI);
	void OnRemainSelectedbyOrientationSingle();
	void OnUpdateReTriple(EdCmdUI* pCmdUI);
	void OnTriangularizePolygon();
	void OnEntityContextHelp();
	void OnPopupAutoFitMapping();
	void OnTriangularizeSelection();
	void OnUpdateTriangularizeSelection(EdCmdUI* pCmdUI);
	void OnPopupAutoFitMappingSmall();
	void OnPopupAutoFitMappingBoth();
	void OnResetMappingOffset();
	void OnResetMappingRotation();
	void OnResetMappingStretch();
	void OnCrossroadForL();
	void OnSelectUsingTargetTree();
	void OnTargetTree();
	void OnUpdateTargetTree(EdCmdUI* pCmdUI);
	void OnSwapLayers12();
	void OnSwapLayers23();
	void OnSelectDescendants();
	void OnCrossroadForCtrlF();
	void OnRotateToTargetCenter();
	void OnRotateToTargetOrigin();
	void OnCopyOrientation();
	void OnCopyPlacement();
	void OnCopyPosition();
	void OnPasteOrientation();
	void OnPastePlacement();
	void OnPastePosition();
	void OnAlignB();
	void OnAlignH();
	void OnAlignP();
	void OnAlignX();
	void OnAlignY();
	void OnAlignZ();
	void OnAutotexturizeMips();
	void OnUpdateAutotexturizeMips(EdCmdUI* pCmdUI);
	void OnRandomOffsetU();
	void OnRandomOffsetV();
	void OnStretchRelativeOffset();
	void OnDeselectHidden();
	void OnSelectHidden();
	void OnSectorsToBrush();
	void OnPolygonsToBrush();
	void OnClonePolygons();
	void OnDeletePolygons();
	void OnKeyU();
	void OnKeyD();
	void OnFlipPolygon();
	void OnTerrainMode();
	void OnUpdateTerrainMode(EdCmdUI* pCmdUI);
	void OnKeyM();
	void OnKeyBackslash();
	void OnSelectBrush();
	void OnSelectTerrain();
	void OnAltitudeEditMode();
	void OnLayerTextureEditMode();
	void OnTbrushAltitude();
	void OnTbrushEquilaze();
	void OnTbrushErase();
	void OnTbrushNoise();
	void OnTbrushSmooth();
	void OnOptimizeTerrain();
	void OnRecalculateTerrainShadows();
	void OnViewHeightmap();
	void OnImportHeightmap();
	void OnExportHeightmap();
	void OnImportHeightmap16();
	void OnExportHeightmap16();
	void OnSelectLayer();
	void OnPickLayer();
	void OnKeyO();
	void OnUpdateKeyO(EdCmdUI* pCmdUI);
	void OnPosterize();
	void OnFlatten();
	void OnApplyFilter();
	void OnTeSmooth();
	void OnEditTerrainPrefs();
	void OnUpdateEditTerrainPrefs(EdCmdUI* pCmdUI);
	void OnKeyCtrlShiftE();
	void OnKeyCtrlShiftG();
	void OnUpdateKeyCtrlShiftG(EdCmdUI* pCmdUI);
	void OnTerrainLayerOptions();
	void OnUpdateTerrainLayerOptions(EdCmdUI* pCmdUI);
	void OnKeyCtrlShiftK();
	void OnApplyContinousNoise();
	void OnApplyMinimum();
	void OnApplyMaximum();
	void OnApplyFlatten();
	void OnApplyPosterize();
	void OnOptimizeLayers();
	void OnTbrushContinousNoise();
	void OnTbrushFilter();
	void OnTbrushFlatten();
	void OnTbrushMaximum();
	void OnTbrushMinimum();
	void OnTbrushPosterize();
	void OnTerrainProperties();

  void OnKeyBuffer(UINT nID);
  void OnKeyEditBuffer(UINT nID); 
  void OnBufferNo(int iBuffer);
  void OnEditBufferNo(int iBuffer);
	
  ED_DECLARE_COMMANDS()
};


/////////////////////////////////////////////////////////////////////////////
#endif // WORLDEDITORVIEW_H
