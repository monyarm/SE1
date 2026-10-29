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

// InfoSheet.h : header file
//
#ifndef INFOSHEET_H
#define INFOSHEET_H 1

/////////////////////////////////////////////////////////////////////////////
// CInfoSheet

class CInfoFrame;

enum ModeID {
  INFO_MODE_ALL = 0,
  INFO_MODE_GLOBAL,
  INFO_MODE_POSITION,
  INFO_MODE_PRIMITIVE,
  INFO_MODE_POLYGON,
  INFO_MODE_SECTOR,
  INFO_MODE_TERRAIN,
};

// The info sheet: the pages of what is selected, which change with the editing mode.
class CInfoSheet : public CEdPropertySheet, public CEdCommandTarget
{
// Construction
public:
	CInfoSheet(CWnd* pWndParent);
	BOOL OnIdle(LONG lCount);
  // functions for dealing with pages
  // removes every page (they stay loaded)
  void RemoveAllPages();
  void SetInfoModeGlobal(void);
  void SetInfoModePosition(void);
  void SetInfoModePrimitive(void);
  void SetInfoModePolygon(void);
  void SetInfoModeSector(void);
  void SetInfoModeTerrain(void);
  void SoftSetActivePage( INDEX iActivePage);
// Attributes
public:
	ModeID m_ModeID;
  CDlgPgGlobal m_PgGlobal;
  CDlgPgTerrain m_PgTerrain;
  CDlgPgPosition m_PgPosition;
  CDlgPgPrimitive m_PgPrimitive;
  CDlgPgRenderingStatistics m_PgRenderingStatistics;
  CDlgPgPolygon m_PgPolygon;
  CDlgPgShadow m_PgShadow;
  CDlgPgSector m_PgSector;
  CDlgPgTexture m_PgTexture;

// Operations
public:

// Overrides
	// ClassWizard generated virtual function overrides
	BOOL PreTranslateMessage(MSG* pMsg);
  // the active page's data, to or from its controls
  BOOL UpdateData(BOOL bSave = TRUE);

// Implementation
public:
	virtual ~CInfoSheet();

	// Generated message map functions
protected:
	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
#endif // INFOSHEET_H
