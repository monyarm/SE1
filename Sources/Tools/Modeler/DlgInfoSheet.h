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

// DlgInfoSheet.h : header file
//

/////////////////////////////////////////////////////////////////////////////
// CDlgInfoSheet

#define IM_NONE    0
#define IM_NORMAL  1
#define IM_MAPPING 2

// The info sheet: the pages for the active view's mode (none, a model, its mapping),
// kept as they were left; a letter key opens a page.
class CDlgInfoSheet : public wxNotebook, public CEdCommandTarget
{
public:
	CUpdateable m_Updateable;
  CModelerView *m_LastViewUpdated;
  INDEX m_InfoMode;
	BOOL OnIdle(LONG lCount);
	CDlgInfoSheet(CWnd* pWndParent);
	virtual ~CDlgInfoSheet();
  void CustomSetActivePage( CEdPropertyPage *pppToActivate);
	CDlgInfoPgNone m_PgInfoNone;
  CDlgInfoPgRendering m_PgInfoRendering;
	CDlgInfoPgGlobal m_PgInfoGlobal;
	CDlgInfoPgMip m_PgInfoMip;
	CDlgInfoPgPos m_PgInfoPos;
	CDlgInfoPgAnim m_PgInfoAnim;
	CDlgPgCollision m_PgInfoCollision;
	CDlgPgInfoAttachingPlacement m_PgAttachingPlacement;
	CDlgPgInfoAttachingSound m_PgAttachingSound;
  // the page shown
  CEdPropertyPage *GetActivePage(void);
  // shows only these pages, then the one at iSelect
  void SetPages( std::initializer_list<CEdPropertyPage *> appg, INDEX iSelect);
  BOOL UpdateData( BOOL bSave = TRUE);
	BOOL PreTranslateMessage(MSG* pMsg);
	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
