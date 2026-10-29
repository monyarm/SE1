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

// InfoFrame.h : header file
//
#ifndef INFOFRAME_H
#define INFOFRAME_H 1

/////////////////////////////////////////////////////////////////////////////
// CInfoFrame frame

// The info sheet's pane (a floating mini frame before).
class CInfoFrame : public wxPanel, public CEdCommandTarget
{
protected:

// Attributes
public:
  CInfoSheet *m_pInfoSheet;
  int m_PageWidth;
  int m_PageHeight;

// Operations
public:
	CInfoFrame(wxWindow *pwndParent);
  void Invalidate(BOOL bErase = TRUE) { Refresh(false); }
	virtual ~CInfoFrame();

// Overrides
	// ClassWizard generated virtual function overrides

// Implementation
protected:
public:

	// Generated message map functions
	ED_DECLARE_COMMANDS()
};

/////////////////////////////////////////////////////////////////////////////
#endif // INFOFRAME_H
