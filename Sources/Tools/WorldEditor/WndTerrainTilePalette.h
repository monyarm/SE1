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

#if !defined(AFX_WNDTERRAINTILEPALETTE_H__C3228E4D_AEA7_4300_B202_77149FD3B92C__INCLUDED_)
#define AFX_WNDTERRAINTILEPALETTE_H__C3228E4D_AEA7_4300_B202_77149FD3B92C__INCLUDED_

#if _MSC_VER > 1000
#pragma once
#endif // _MSC_VER > 1000
// WndTerrainTilePalette.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CWndTerrainTilePalette window

class CWndTerrainTilePalette : public CEdPopupCanvas
{
// Construction
public:
	// it pops up (Initialize) on its own
	CWndTerrainTilePalette(void);
	void OnKeyDown(UINT nChar, UINT nRepCnt, UINT nFlags) override;

// Attributes
public:
  CTextureData *m_ptd;
  INDEX m_ctPaletteTilesH;
  INDEX m_ctTilesPerRaw;
  CDynamicContainer<CTileInfo> m_dcTileInfo;
  INDEX m_iTimerID;

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	public:
	virtual BOOL PreTranslateMessage(MSG* pMsg);

// Implementation
public:
	virtual ~CWndTerrainTilePalette();
  BOOL Initialize(PIX pixX, PIX pixY, CTextureData *ptd, BOOL bCenter=TRUE);
  PIXaabbox2D GetTileBBox( INDEX iTile);

	// Generated message map functions
protected:
	void OnPaint() override;
	void OnKillFocus(CWnd* pNewWnd);
	void OnLButtonDown(UINT nFlags, CPoint point);
	void OnTimer(UINT_PTR nIDEvent);
	void OnLButtonUp(UINT nFlags, CPoint point);
	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
// Microsoft Visual C++ will insert additional declarations immediately before the previous line.

#endif // !defined(AFX_WNDTERRAINTILEPALETTE_H__C3228E4D_AEA7_4300_B202_77149FD3B92C__INCLUDED_)
