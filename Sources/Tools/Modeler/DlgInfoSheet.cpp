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

// DlgInfoSheet.cpp : implementation file
//

#include "StdH.h"


#define INFO_WIDTH 200

/////////////////////////////////////////////////////////////////////////////
// CDlgInfoSheet
#define CALLACTIVEPAGE(function, parameter)         \
  if( pgActivPage == &m_PgInfoGlobal)               \
    m_PgInfoGlobal.function( parameter);            \
  else if( pgActivPage == &m_PgInfoMip)             \
    m_PgInfoMip.function( parameter);               \
  else if( pgActivPage == &m_PgInfoNone)            \
    m_PgInfoNone.function( parameter);              \
  else if( pgActivPage == &m_PgInfoPos)             \
    m_PgInfoPos.function( parameter);               \
  else if( pgActivPage == &m_PgInfoRendering)       \
    m_PgInfoRendering.function( parameter);         \
  else if( pgActivPage == &m_PgInfoAnim)            \
    m_PgInfoAnim.function( parameter);              \
  else if( pgActivPage == &m_PgInfoCollision)       \
    m_PgInfoCollision.function( parameter);         \
  else if( pgActivPage == &m_PgAttachingPlacement)  \
    m_PgAttachingPlacement.function( parameter);    \
  else if( pgActivPage == &m_PgAttachingSound)      \
    m_PgAttachingSound.function( parameter);

CDlgInfoSheet::CDlgInfoSheet(CWnd* pWndParent)
	: wxNotebook( pWndParent, wxID_ANY)
{
  m_LastViewUpdated = NULL;
  m_InfoMode = -1;
  // every page made once, shown as the mode wants
  CEdPropertyPage *appg[] = { &m_PgInfoNone, &m_PgInfoGlobal, &m_PgInfoMip, &m_PgInfoRendering, &m_PgInfoPos,
    &m_PgInfoAnim, &m_PgInfoCollision, &m_PgAttachingPlacement, &m_PgAttachingSound};
  for( CEdPropertyPage *ppg : appg) {
    ppg->LoadTemplate( this);
    ppg->Hide();
  }
  SetPages( { &m_PgInfoNone}, 0);
  Bind( wxEVT_NOTEBOOK_PAGE_CHANGED, [this]( wxBookCtrlEvent &ev) {
    if( GetActivePage() != NULL) {
      GetActivePage()->OnSetActive();
      GetActivePage()->UpdateData( FALSE);
    }
    ev.Skip();
  });
  Bind( wxEVT_CHAR_HOOK, [this]( wxKeyEvent &ev) {
    EdMsg msg = EdMessageOf( ev);
    msg.message = WM_KEYDOWN;
    if( !PreTranslateMessage( &msg)) ev.Skip();
  });
}

CDlgInfoSheet::~CDlgInfoSheet()
{
  // the pages are members: out of the notebook before they go
  while( GetPageCount() > 0) RemovePage( 0);
}

ED_BEGIN_COMMANDS(CDlgInfoSheet)
ED_END_COMMANDS()

CEdPropertyPage *CDlgInfoSheet::GetActivePage(void)
{
  const int iPage = GetSelection();
  return iPage != wxNOT_FOUND ? (CEdPropertyPage *)GetPage( iPage) : NULL;
}

void CDlgInfoSheet::SetPages( std::initializer_list<CEdPropertyPage *> appg, INDEX iSelect)
{
  wxWindow *pwndFocus = wxWindow::FindFocus();
  while( GetPageCount() > 0) RemovePage( 0);
  for( CEdPropertyPage *ppg : appg) AddPage( ppg, ppg->GetLabel());
  SetSelection( iSelect < (INDEX)GetPageCount() ? iSelect : 0);
  if( pwndFocus != NULL) pwndFocus->SetFocus();
}

BOOL CDlgInfoSheet::UpdateData( BOOL bSave)
{
  CEdPropertyPage *ppg = GetActivePage();
  return ppg != NULL ? ppg->UpdateData( bSave) : TRUE;
}

static INDEX iLastNormalPage = 2;
static INDEX iLastMappingPage = 2;

BOOL CDlgInfoSheet::OnIdle(LONG lCount)
{
  CModelerView *pAnyView = CModelerView::GetActiveMappingNormalView();
  CModelerView *pModelerMappingView = CModelerView::GetActiveMappingView();
  INDEX ctPages = GetPageCount();
  if( m_InfoMode == IM_NORMAL) iLastNormalPage = GetSelection();
  if( m_InfoMode == IM_MAPPING) iLastMappingPage = GetSelection();
  // no view: the empty page
  if( pAnyView == NULL)
  {
    if( m_InfoMode != IM_NONE)
    {
      m_InfoMode = IM_NONE;
      m_LastViewUpdated = NULL;
      SetPages( { &m_PgInfoNone}, 0);
    }
    return TRUE;
  }
  // a mapping view: its pages
  else if( pModelerMappingView != NULL)
  {
    if( (m_InfoMode != IM_MAPPING) || (ctPages != 3) )
    {
      m_InfoMode = IM_MAPPING;
      SetPages( { &m_PgInfoGlobal, &m_PgInfoMip, &m_PgInfoRendering}, iLastMappingPage);
    }
  }
  // a model view: all of them
  else if( m_InfoMode != IM_NORMAL)
  {
    m_InfoMode = IM_NORMAL;
    SetPages( { &m_PgInfoGlobal, &m_PgInfoMip, &m_PgInfoRendering, &m_PgInfoPos, &m_PgInfoCollision,
      &m_PgAttachingPlacement, &m_PgAttachingSound, &m_PgInfoAnim}, iLastNormalPage);
  }
  // the page shows the view's data anew when it changed
  BOOL bRefresh = FALSE;
  if( GetActivePage() == &m_PgInfoAnim) bRefresh = TRUE;
  if(m_LastViewUpdated != pAnyView) bRefresh = TRUE;
  m_LastViewUpdated = pAnyView;
  if(!theApp.m_chGlobal.IsUpToDate( m_Updateable)) bRefresh = TRUE;
  if(!pAnyView->m_ModelObject.IsUpToDate( m_Updateable)) bRefresh = TRUE;
  if( bRefresh)
  {
    UpdateData( FALSE);
    m_Updateable.MarkUpdated();
  }
  CEdPropertyPage *pgActivPage = GetActivePage();
  CALLACTIVEPAGE(OnIdle, lCount);
  return TRUE;
}

BOOL CDlgInfoSheet::PreTranslateMessage(MSG* pMsg) 
{
  CMainFrame *pMainFrame = theApp.m_pMainWnd;
  BOOL bAlt = (EdGetKeyState( VK_MENU)&0x8000) != 0;
	if(pMsg->message==WM_KEYDOWN)
  {
    // if any of string edit controls has input
    // keys typed into a text box are its own
    BOOL bEditingString = dynamic_cast<wxTextEntry *>( wxWindow::FindFocus()) != NULL;
      
    if( (pMsg->wParam==VK_SPACE) && !bEditingString)
    {
      return TRUE;
    }
	  else if( pMsg->wParam=='Q' && !bEditingString)
    {
      pMainFrame->ToggleInfoWindow();
      return TRUE;
    }
	  else if( pMsg->wParam=='C' && !bEditingString)
    {
      CustomSetActivePage( &m_PgInfoCollision);
      return FALSE;
    }
	  else if( pMsg->wParam=='R' && !bEditingString)
    {
      CustomSetActivePage( &m_PgInfoRendering);
      return TRUE;
    }
	  else if( pMsg->wParam=='A' && !bEditingString)
    {
      CustomSetActivePage( &m_PgAttachingPlacement);
      return TRUE;
    }
	  else if( pMsg->wParam=='S' && !bEditingString)
    {
      CustomSetActivePage( &m_PgAttachingSound);
      return TRUE;
    }
	  else if( pMsg->wParam=='P' && !bEditingString)
    {
      CustomSetActivePage( &m_PgInfoPos);
      return TRUE;
    }
	  else if( pMsg->wParam=='G' && !bEditingString)
    {
      CustomSetActivePage( &m_PgInfoGlobal);
      return TRUE;
    }
	  else if( pMsg->wParam=='M' && !bEditingString)
    {
      CustomSetActivePage( &m_PgInfoMip);
      return TRUE;
    }
	  else if( pMsg->wParam=='N' && !bEditingString)
    {
      CustomSetActivePage( &m_PgInfoAnim);
      return TRUE;
    }
    
    if( (pMsg->wParam>='A') && (pMsg->wParam<='Z') && !bEditingString)
    {
      return TRUE;
    }
  }
	return FALSE;
}

void CDlgInfoSheet::CustomSetActivePage( CEdPropertyPage *pppToActivate)
{
  if( GetActivePage() == pppToActivate) return;
  const int iPage = FindPage( pppToActivate);
  if( iPage != wxNOT_FOUND) SetSelection( iPage);
}
