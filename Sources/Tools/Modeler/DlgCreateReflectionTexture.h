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

#if !defined(AFX_DLGCREATEREFLECTIONTEXTURE_H__AE69A18C_E288_11D2_8535_004095812ACC__INCLUDED_)
#define AFX_DLGCREATEREFLECTIONTEXTURE_H__AE69A18C_E288_11D2_8535_004095812ACC__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// DlgCreateReflectionTexture.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgCreateReflectionTexture dialog

class CDlgCreateReflectionTexture : public CEdDialog
{
// Construction
public:
  BOOL m_bCustomWindowsCreated;
  
  CTString m_strBase;
  CTString m_strExt;
  CPlacement3D m_plPlacement;
  CModelObject m_moModel;
  CTextureObject m_toBackground;

  // the preview and the six side pictures, and the timer that animates the preview
  wxTimer m_tmPreview;
  CEdCallbackCanvas *m_apcnv[7] = {};

  CTextureObject m_toN;
  CTextureObject m_toS;
  CTextureObject m_toE;
  CTextureObject m_toW;
  CTextureObject m_toC;
  CTextureObject m_toF;

	CDlgCreateReflectionTexture(CWnd* pParent = NULL);   // standard constructor
	~CDlgCreateReflectionTexture();
  void OnCanvasMouse( INDEX iwin, wxMouseEvent &ev);
  void CreateReflectionTexture_t( CTFileName fnTexture);  // throw char *
  void PutPicture(CDrawPort *pdp, CTextureObject &to);
  void DrawPreview( CDrawPort *pdp);
  void RenderPreview(void);
  void AutoSetTextures( CTFileName fnFile);

// Dialog Data
	CComboBox	m_comboSizeInPixels;
	CEdColoredButton	m_colorLight;
	CEdColoredButton	m_colorAmbient;
	CEdColoredButton	m_colorReflection;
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

#endif // !defined(AFX_DLGCREATEREFLECTIONTEXTURE_H__AE69A18C_E288_11D2_8535_004095812ACC__INCLUDED_)
