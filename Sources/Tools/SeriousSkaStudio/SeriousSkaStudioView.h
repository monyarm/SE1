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

// SeriousSkaStudioView.h : interface of the CSeriousSkaStudioView class
//
/////////////////////////////////////////////////////////////////////////////

#if !defined(AFX_SERIOUSSKASTUDIOVIEW_H__49B41950_735D_4A07_AAF6_29D528FBF35C__INCLUDED_)
#define AFX_SERIOUSSKASTUDIOVIEW_H__49B41950_735D_4A07_AAF6_29D528FBF35C__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000


// A document's view: the model instance rendered, the camera and light moved by
// the mouse.
class CSeriousSkaStudioView : public CEdCanvas, public CEdCommandTarget
{
public:
	CSeriousSkaStudioView(wxWindow *pwndParent, CSeriousSkaStudioDoc *pDoc);
	CSeriousSkaStudioDoc* GetDocument() { return m_pDoc; }
  CSeriousSkaStudioDoc *m_pDoc;
  bool Redraw(void) override;

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	void OnActivateView(BOOL bActivate);

// Implementation
public:
	virtual ~CSeriousSkaStudioView();
  void RenderView(CDrawPort *pdp);
  void RenderLightModels(CDrawPort *pdp,CPlacement3D &pl);
  INDEX TestRayCastHit(CPoint &pt);
  void SetProjectionData( CPerspectiveProjection3D &prProjection, CDrawPort *pDP);
  void FastZoomIn();
  void FastZoomOut();
  void AddTexture(CTFileName &fnFull);
  void BrowseTexture(CTString strTextureDir);


public:
	void OnIdle(void);
  CDrawPort *m_pdpDrawPort;
  CViewPort *m_pvpViewPort;
  CPoint m_pntLastMouse;
  FLOAT m_fFOV;
  ANGLE3D m_angViewerOrientation;
  FLOAT   m_fTargetDistance;
  FLOAT3D m_vTarget;
  ANGLE3D m_angModelAngle;
  FLOAT   m_fLightDistance;
  CPlacement3D m_plLightPlacement;

  INDEX   m_iViewSize;
  
#ifdef _DEBUG
#endif

protected:

// Generated message map functions
private:
  void OnMouseEvent(wxMouseEvent &ev);
  void OnKeyEvent(wxKeyEvent &ev);
	void OnMouseMove(UINT nFlags, CPoint point);
	void OnLButtonDown(UINT nFlags, CPoint point);
	void OnLButtonUp(UINT nFlags, CPoint point);
	void OnRButtonDown(UINT nFlags, CPoint point);
	void OnRButtonUp(UINT nFlags, CPoint point);
	void OnResetView();
	void OnShowWireframe();
	void OnShowSkeleton();
	void OnShowTexture();
	void OnAddMeshlod();
	void OnAddAnimation();
	void OnAddSkeletonlod();
	void OnDeleteselected();
	void OnAddAnimset();
	BOOL OnAddMeshlist();
	void OnAddSkeletonlist();
	void OnAddTexture();
	void OnAddChildModelInstance();
	void OnAddColisionbox();
	void OnAnimStop();
	void OnAnimSync();
	void OnAutoMiping();
	void OnUpdateAutoMiping(EdCmdUI* pCmdUI);
	void OnShowGround();
	void OnUpdateShowGround(EdCmdUI* pCmdUI);
	void OnUpdateShowSkeleton(EdCmdUI* pCmdUI);
	void OnUpdateShowTexture(EdCmdUI* pCmdUI);
	void OnUpdateShowWireframe(EdCmdUI* pCmdUI);
	void OnShowAnimQueue();
	void OnUpdateShowAnimQueue(EdCmdUI* pCmdUI);
	void OnFileSaveModel();
	void OnShowNormals();
	void OnUpdateShowNormals(EdCmdUI* pCmdUI);
	void OnShowLights();
	void OnUpdateShowLights(EdCmdUI* pCmdUI);
	void OnChangeAmbientcolor();
	void OnChangeLightcolor();
	void OnAnimLoop();
	void OnUpdateAnimLoop(EdCmdUI* pCmdUI);
	void OnAnimPause();
	void OnUpdateAnimPause(EdCmdUI* pCmdUI);
	void OnShowColision();
	void OnUpdateShowColision(EdCmdUI* pCmdUI);
	void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags);
	void OnLButtonDblClk(UINT nFlags, CPoint point);
	void OnRButtonDblClk(UINT nFlags, CPoint point);
	void OnFileSavemiAs();
	void OnFileRecreatetexture();
	void OnUpdateFileRecreatetexture(EdCmdUI* pCmdUI);
	void OnVkDown();
	void OnVkUp();
	void OnVkEscape();
	void OnCreateAddTexture();
	void OnAddTextureBump();
	void OnAddTextureReflection();
	void OnAddTextureSpecular();
	void OnShowActiveSkeleton();
	void OnUpdateShowActiveSkeleton(EdCmdUI* pCmdUI);
	void OnShowAllFramesBbox();
	void OnUpdateShowAllFramesBbox(EdCmdUI* pCmdUI);
	void OnModelinstanceSavewithoffset();
	void OnVkLeft();
	void OnVkRight();
	void OnVkLeftWithCtrl();
	void OnVkRightWithCtrl();
	void OnConvertSelected();
	void OnResetColisionbox();
	void OnAllFramesRecalc();
	void OnReloadTexture();
	void OnRecreateTexture();
	void OnBrowseTexture();
	ED_DECLARE_COMMANDS()
};



/////////////////////////////////////////////////////////////////////////////
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_SERIOUSSKASTUDIOVIEW_H__49B41950_735D_4A07_AAF6_29D528FBF35C__INCLUDED_)
