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

// DlgInfoPgPos.cpp : implementation file
//

#include "StdH.h"



/////////////////////////////////////////////////////////////////////////////
// CDlgInfoPgPos property page
CDlgInfoPgPos::CDlgInfoPgPos() : CEdPropertyPage("IDD_INFO_POSITION")
{
	m_fLightDist = 0.0f;
	m_fHeading = 0.0f;
	m_fPitch = 0.0f;
	m_fBanking = 0.0f;
	m_fX = 0.0f;
	m_fY = 0.0f;
	m_fZ = 0.0f;
	m_fFOW = 0.0f;

  theApp.m_pPgInfoPos = this;
}

CDlgInfoPgPos::~CDlgInfoPgPos()
{
}

void CDlgInfoPgPos::DoDataExchange(CDataExchange* pDX)
{
  CModelerView *pModelerView = CModelerView::GetActiveView();
  if(pModelerView == NULL) return;
  
  if( !pDX->m_bSaveAndValidate) {
    m_fHeading = DegAngle(pModelerView->m_plModelPlacement.pl_OrientationAngle(1));
    m_fPitch   = DegAngle(pModelerView->m_plModelPlacement.pl_OrientationAngle(2));
    m_fBanking = DegAngle(pModelerView->m_plModelPlacement.pl_OrientationAngle(3));

    m_fX = (FLOAT)(pModelerView->m_plModelPlacement.pl_PositionVector(1));
    m_fY = (FLOAT)(pModelerView->m_plModelPlacement.pl_PositionVector(2));
    m_fZ = -(FLOAT)(pModelerView->m_plModelPlacement.pl_PositionVector(3));
    
    m_fLightDist = pModelerView->m_LightDistance;
    m_fFOW = pModelerView->m_fFOW;
    // mark that the values have been updated to reflect the state of the view
    m_udAllValues.MarkUpdated();
  }
	DDX_Text(pDX, IDC_EDIT_LIGHT_DISTANCE, m_fLightDist);
	DDV_MinMaxFloat(pDX, m_fLightDist, 0.5f, 40.f);
	DDX_SkyFloat(pDX, IDC_EDIT_HEADING, m_fHeading);
	DDX_SkyFloat(pDX, IDC_EDIT_PITCH, m_fPitch);
	DDX_SkyFloat(pDX, IDC_EDIT_BANKING, m_fBanking);
	DDX_SkyFloat(pDX, IDC_EDIT_X, m_fX);
	DDX_SkyFloat(pDX, IDC_EDIT_Y, m_fY);
	DDX_SkyFloat(pDX, IDC_EDIT_Z, m_fZ);
	DDX_Text(pDX, IDC_EDIT_FOW, m_fFOW);
	DDV_MinMaxFloat(pDX, m_fFOW, 1.f, 179.f);

  if( pDX->m_bSaveAndValidate) {
    pModelerView->m_plModelPlacement.pl_OrientationAngle(1) = AngleDeg( (FLOAT)m_fHeading);
    pModelerView->m_plModelPlacement.pl_OrientationAngle(2) = AngleDeg( (FLOAT)m_fPitch);
    pModelerView->m_plModelPlacement.pl_OrientationAngle(3) = AngleDeg( (FLOAT)m_fBanking);
    pModelerView->m_plModelPlacement.pl_PositionVector(1) = (FLOAT)m_fX;
    pModelerView->m_plModelPlacement.pl_PositionVector(2) = (FLOAT)m_fY;
    pModelerView->m_plModelPlacement.pl_PositionVector(3) = -(FLOAT)m_fZ;
    pModelerView->m_LightDistance = m_fLightDist;
    pModelerView->m_fFOW = m_fFOW;
    pModelerView->m_plModelPlacement.pl_PositionVector(3) = -(FLOAT)m_fZ;
    pModelerView->Invalidate( FALSE);
  }
}


ED_BEGIN_COMMANDS(CDlgInfoPgPos)
	ED_TEXT_CHANGE(IDC_EDIT_HEADING, OnChangeEditHeading)
	ED_TEXT_CHANGE(IDC_EDIT_BANKING, OnChangeEditBanking)
	ED_TEXT_CHANGE(IDC_EDIT_PITCH, OnChangeEditPitch)
	ED_TEXT_CHANGE(IDC_EDIT_X, OnChangeEditX)
	ED_TEXT_CHANGE(IDC_EDIT_Y, OnChangeEditY)
	ED_TEXT_CHANGE(IDC_EDIT_Z, OnChangeEditZ)
	ED_TEXT_CHANGE(IDC_EDIT_LIGHT_DISTANCE, OnChangeEditLightDistance)
	ED_TEXT_CHANGE(IDC_EDIT_FOW, OnChangeEditFow)
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CDlgInfoPgPos message handlers

BOOL CDlgInfoPgPos::OnIdle(LONG lCount)
{
  CModelerView *pModelerView = CModelerView::GetActiveView();
  ASSERT(pModelerView != NULL);

  if (!theApp.m_chGlobal.IsUpToDate(m_udAllValues) ||
      !theApp.m_chPlacement.IsUpToDate(m_udAllValues) ||
      !pModelerView->m_ModelObject.IsUpToDate(m_udAllValues)) {
    UpdateData(FALSE);
  }

  // refresh info frame size
  return TRUE;   
}

void CDlgInfoPgPos::OnChangeEditHeading() 
{
	UpdateData(TRUE);	
}

void CDlgInfoPgPos::OnChangeEditBanking() 
{
	UpdateData(TRUE);	
}

void CDlgInfoPgPos::OnChangeEditPitch() 
{
	UpdateData(TRUE);	
}

void CDlgInfoPgPos::OnChangeEditX() 
{
	UpdateData(TRUE);	
}

void CDlgInfoPgPos::OnChangeEditY() 
{
	UpdateData(TRUE);	
}

void CDlgInfoPgPos::OnChangeEditZ() 
{
	UpdateData(TRUE);	
}

void CDlgInfoPgPos::OnChangeEditLightDistance() 
{
	UpdateData(TRUE);	
}

void CDlgInfoPgPos::OnChangeEditFow() 
{
	UpdateData(TRUE);	
}
