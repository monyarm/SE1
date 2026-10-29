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

// InfoFrame.cpp : implementation file
//

#include "StdH.h"
#include "InfoFrame.h"


/////////////////////////////////////////////////////////////////////////////
// CInfoFrame
CInfoFrame::CInfoFrame(wxWindow *pwndParent)
  : wxPanel(pwndParent, wxID_ANY)
{
  // the sheet fills the pane
	m_pInfoSheet = new CInfoSheet(this);
  wxBoxSizer *psizer = new wxBoxSizer( wxVERTICAL);
  psizer->Add( m_pInfoSheet, 1, wxEXPAND);
  SetSizer( psizer);
  // as big as its biggest page
  m_PageWidth = m_pInfoSheet->GetBestSize().x;
  m_PageHeight = m_pInfoSheet->GetBestSize().y;
  SetMinSize( m_pInfoSheet->GetBestSize());
}

CInfoFrame::~CInfoFrame()
{
}

ED_BEGIN_COMMANDS(CInfoFrame)
ED_END_COMMANDS()
