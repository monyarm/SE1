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

// BrowseWindow.h : header file
//
#ifndef BROWSEWINDOW_H
#define BROWSEWINDOW_H 1

/////////////////////////////////////////////////////////////////////////////
// CBrowseWindow window

#define STRING_HEIGHT 16


class CBrowseWindow : public CEdMfcCanvas
{
// Construction
public:
	BOOL AttachToControl( CWnd *pwndParent);
	CBrowseWindow(wxWindow *pwndParent);
  void SetBrowserPtr( CBrowser *pBrowser);

// Attributes
public:
  INDEX m_iLastHittedItem;
  BOOL m_bDirectoryOpen;    // If directory is opened (valid)
  CBrowser *m_pBrowser;
  CListHead m_IconsList;
  INDEX m_IconsInLine;
  INDEX m_IconsInColumn;
  INDEX m_IconsVisible;
  PIX m_IconWidth;
  PIX m_IconHeight;
  PIX m_BrowseWndWidth;
  PIX m_BrowseWndHeight;
  // its vertical scroll bar (beside it) and MFC's calls on it
  wxScrollBar *m_psbVert = NULL;
  int GetScrollPos( int iBar) const;
  void SetScrollPos( int iBar, int iPos);
  void GetScrollRange( int iBar, int *piMin, int *piMax) const;
  void SetScrollRange( int iBar, int iMin, int iMax);
  // the item a click may drag out, and where the click was; where files dropped
  CTFileName m_fnDrag;
  CPoint m_ptDragStart, m_ptDrop;

// Operations
public:
  void OpenDirectory( CVirtualTreeNode *pVTN);
  void CloseDirectory( CVirtualTreeNode *pVTN);
  void InsertItem( CTFileName fnItem, CPoint pt);
	void DeleteSelectedItems();
  CVirtualTreeNode *GetItem( INDEX iItem) const;
  INDEX GetItemNo( CVirtualTreeNode *pVTN);
  void SetItemSize( PIX pixWidth, PIX pixHeight);
  INDEX HitItem( CPoint pt, FLOAT &fHitXOffset, FLOAT &fHitYOffset) const;
  void Refresh();
  void SelectByTextures( BOOL bInSelectedSectors, BOOL bExceptSelected);

// Overrides
	// ClassWizard generated virtual function overrides

// Implementation
public:

	virtual ~CBrowseWindow();
	void OnContextMenu( CPoint point);
  void GetToolTipText( char *pToolTipText);

	
  // Generated message map functions
	void OnVScroll(UINT nSBCode, UINT nPos, CScrollBar* pScrollBar);
	void OnPaint() override;
	void OnDropFiles(const wxArrayString &astrFiles);
	void OnSize(UINT nType, int cx, int cy);
	void OnInsertItems();
	void OnLButtonDown(UINT nFlags, CPoint point);
	void OnDeleteItems();
	void OnBigIcons();
	void OnMediumIcons();
	void OnSmallIcons();
	void OnShowDescription();
	void OnShowFilename();
	void OnLButtonDblClk(UINT nFlags, CPoint point);
	void OnRecreateTexture(); 
	void OnCreateAndAddTexture();
	void OnSelectByTextureInSelectedSectors();
	void OnSelectByTextureInWorld();
	void OnSelectForDropMarker();
	void OnSetAsCurrentTexture();
	void OnConvertClass();
	void OnMouseMove(UINT nFlags, CPoint point);
	void OnMicroIcons();
	void OnSelectExceptTextures();
	void OnAddTexturesFromWorld();
	void OnShowTreeShortcuts();
	void OnExportTexture();
	void OnBrowserContextHelp();
	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
#endif // BROWSEWINDOW_H
