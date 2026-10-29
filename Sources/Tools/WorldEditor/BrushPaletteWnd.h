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

#if !defined(AFX_BRUSHPALETTEWND_H__E0E5728A_563A_43BA_AD10_187D83BE8E55__INCLUDED_)
#define AFX_BRUSHPALETTEWND_H__E0E5728A_563A_43BA_AD10_187D83BE8E55__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// BrushPaletteWnd.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CBrushPaletteWnd window

class CBrushPaletteWnd : public CEdPopupCanvas
{
// Construction
public:
	// it pops up (Initialize) on its own
	CBrushPaletteWnd(void);
	void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) override;

// Attributes
public:
  int m_iTimerID;

// Operations
public:
  // calculate given color's box in pixels
  PIXaabbox2D GetBrushBBox( INDEX iBrush);

// Overrides
	// ClassWizard generated virtual function overrides
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);

// Implementation
public:
	virtual ~CBrushPaletteWnd();

	// Generated message map functions
protected:
	void OnPaint() override;
	void OnKillFocus(CWnd* pNewWnd);
	void OnLButtonDown(UINT nFlags, CPoint point);
	void OnRButtonDown(UINT nFlags, CPoint point);
	void OnMouseMove(UINT nFlags, CPoint point);
	void OnDestroy();
	void OnTimer(UINT_PTR nIDEvent);
	void OnLButtonUp(UINT nFlags, CPoint point);
	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_BRUSHPALETTEWND_H__E0E5728A_563A_43BA_AD10_187D83BE8E55__INCLUDED_)
