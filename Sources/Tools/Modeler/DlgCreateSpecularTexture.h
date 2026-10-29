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

#if !defined(AFX_DLGCREATESPECULARTEXTURE_H__8B415FA3_E1DD_11D2_8534_004095812ACC__INCLUDED_)
#define AFX_DLGCREATESPECULARTEXTURE_H__8B415FA3_E1DD_11D2_8534_004095812ACC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgCreateSpecularTexture.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgCreateSpecularTexture dialog

class CDlgCreateSpecularTexture : public CEdDialog
{                                                 
// Construction
public:
  BOOL m_bCustomWindowsCreated;
  
  CPlacement3D m_plPlacement;
  CModelObject m_moModel;
  CTextureObject m_toBackground;

  // the graph and the preview, and the timer that animates the preview
  wxTimer m_tmPreview;
  CEdCallbackCanvas *m_pGraph = NULL;
  CEdCallbackCanvas *m_pPreview = NULL;

	CDlgCreateSpecularTexture(CWnd* pParent = NULL);   // standard constructor
	~CDlgCreateSpecularTexture();
  void OnPreviewMouse( wxMouseEvent &ev);
  FLOAT GetFactorForPercentage( INDEX iSlider);
  void CreateTexture( CTFileName fnTexture, FLOAT fExp);
  void DrawGraph( CDrawPort *pdp, FLOAT fExp);
  void DrawPreview( CDrawPort *pdp, FLOAT fExp);
  void RenderGraph(void);
  void RenderPreview(void);

// Dialog Data
	CSliderCtrl	m_sliderSpecularExponent;
	CEdColoredButton	m_colorSpecular;
	CComboBox	m_comboSizeInPixels;
	CEdColoredButton	m_colorLight;
	CEdColoredButton	m_colorAmbient;
	CString	m_strNumericalExponent;
	BOOL	m_bAutoRotate;


// Overrides
	// ClassWizard generated virtual function overrides
	public:
	protected:
	virtual void DoDataExchange(CDataExchange* pDX);    // DDX/DDV support

// Implementation
protected:

	// Generated message map functions
	virtual BOOL OnInitDialog();
	void OnAutoRotate();
	void OnSelchangeSizeInPixels();
	virtual void OnOK();
	ED_DECLARE_COMMANDS()
};
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_DLGCREATESPECULARTEXTURE_H__8B415FA3_E1DD_11D2_8534_004095812ACC__INCLUDED_)
