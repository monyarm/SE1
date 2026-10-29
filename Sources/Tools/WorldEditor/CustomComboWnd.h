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

#if !defined(AFX_CUSTOMCOMBOWND_H__6C892711_24F7_4340_8D42_6AA0869A266B__INCLUDED_)
#define AFX_CUSTOMCOMBOWND_H__6C892711_24F7_4340_8D42_6AA0869A266B__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// CustomComboWnd.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CCustomComboWnd window

class CComboLine
{
public:
  CTFileName cl_fnmTexture;
  PIXaabbox2D cl_boxIcon;
  CTString cl_strText;
  ULONG cl_ulValue;
  COLOR cl_colText;
};

class CCustomComboWnd : public CEdPopupCanvas
{
// Construction
public:
	// the combo pops up (Initialize) in a popup of its own, and goes with it
	CCustomComboWnd(void);

// Attributes
public:
  CDynamicContainer<CComboLine> m_dcComboLines;
  int m_iTimerID;
  void (*m_pOnSelect)(INDEX iSelected);

  FLOAT *m_pfResult;

// Operations
public:
  // calculate given line box in pixels
  PIXaabbox2D GetLineBBox( INDEX iLine);
  void RenderOneLine( INDEX iLine, PIXaabbox2D rectLine, CDrawPort *pdp, COLOR colFill);
  void GetComboLineSize(PIX &pixMaxWidth, PIX &pixMaxHeight);
  BOOL Initialize(FLOAT *pfResult, void (*pOnSelect)(INDEX iSelected),
    PIX pixX, PIX pixY, BOOL bDown=FALSE);
  INDEX InsertItem( CTString strText, CTFileName fnIcons=CTString(""), 
    MEXaabbox2D boxIcon=MEXaabbox2D( MEX2D(0,0), MEX2D(0,0)));
  void SetItemValue(INDEX iItem, ULONG ulValue);
  void SetItemColor(INDEX iItem, COLOR col);

// Overrides
	// ClassWizard generated virtual function overrides
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);

// Implementation
public:
	virtual ~CCustomComboWnd();

	// Generated message map functions
protected:
	void OnPaint() override;
	void OnKillFocus(CWnd* pNewWnd);
	void OnLButtonDown(UINT nFlags, CPoint point);
	void OnMouseMove(UINT nFlags, CPoint point);
	void OnTimer(UINT_PTR nIDEvent);
	void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) override;
	void OnLButtonUp(UINT nFlags, CPoint point);
	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_CUSTOMCOMBOWND_H__6C892711_24F7_4340_8D42_6AA0869A266B__INCLUDED_)
