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

// SeriousSkaStudioDoc.cpp : implementation of the CSeriousSkaStudioDoc class
//

#include "StdH.h"
#include "SeriousSkaStudio.h"

#include "SeriousSkaStudioDoc.h"


/////////////////////////////////////////////////////////////////////////////
// CSeriousSkaStudioDoc
ED_BEGIN_COMMANDS(CSeriousSkaStudioDoc)
ED_END_COMMANDS()

/////////////////////////////////////////////////////////////////////////////
// CSeriousSkaStudioDoc construction/destruction

CSeriousSkaStudioDoc::CSeriousSkaStudioDoc()
{
  m_ModelInstance = NULL;
  m_bModelInstanceChanged = FALSE;
  m_fSpeedZ = 0;
  m_fLoopSecends = 5;
  bAutoMiping = TRUE;
  bShowGround = TRUE;
  bAnimLoop = TRUE;
  fCustomMeshLodDist = 0;
  fCustomSkeletonLodDist = 0;
  m_tvStart.tv_llValue=-1;
  m_tvPauseStart.tv_llValue=-1;
  m_tvPauseTime.tv_llValue=0;
  m_bViewPaused = FALSE;
  bShowColisionBox = FALSE;
  bShowAllFramesBBox = FALSE;

  m_colAmbient = 0x404040FF;
  m_colLight = 0x505050FF;
  m_vLightDir = FLOAT3D(145,-45,0);
  bShowLights = FALSE;
}

CSeriousSkaStudioDoc::~CSeriousSkaStudioDoc()
{
}

// set flag that this document has changed and need to be saved
void CSeriousSkaStudioDoc::MarkAsChanged()
{
  // theApp.ErrorMessage("MarkAsChanged");
  m_bModelInstanceChanged = TRUE;
  if(theApp.m_pMainWnd!=NULL) theApp.m_pMainWnd->UpdatePageTitles();
}

void CSeriousSkaStudioDoc::SetModifiedFlag(BOOL bModified)
{
  CEdDocument::SetModifiedFlag(bModified);
  m_bModelInstanceChanged = bModified;
  if(theApp.m_pMainWnd!=NULL) theApp.m_pMainWnd->UpdatePageTitles();
}

// the views on screen draw a frame (the others are pages behind the active one)
void CSeriousSkaStudioDoc::OnIdle(void)
{
  for (wxWindow *pwndView : ed_apwndViews) {
    CSeriousSkaStudioView *pmvCurrent = (CSeriousSkaStudioView *)pwndView;
    if(pmvCurrent->IsShownOnScreen()) pmvCurrent->OnIdle();
  }
}

// Set timer for this document
void CSeriousSkaStudioDoc::SetTimerForDocument()
{
  if( _pTimer != NULL)
  {
    CTimerValue tvNow = _pTimer->GetHighPrecisionTimer();
    if (m_tvStart.tv_llValue==-1) {
      m_tvStart = tvNow;
    }
    // if paused
    if(m_bViewPaused) {
      // set current time as time when paused
      tvNow = m_tvPauseStart - m_tvPauseTime;
    } else {
      // substract time in pause from timer to get continues animation
      tvNow -= m_tvPauseTime;
    }
    CTimerValue tvDelta = tvNow-m_tvStart;
    double dSecs = tvDelta.GetSeconds();
    INDEX ctTicks = floor(dSecs/_pTimer->TickQuantum);
    TIME tmTick = ctTicks*_pTimer->TickQuantum;
    FLOAT fFactor = (dSecs-tmTick)/_pTimer->TickQuantum;
    _pTimer->SetCurrentTick( tmTick );
    _pTimer->SetLerp( fFactor );
  }
}

INDEX CSeriousSkaStudioDoc::BeforeDocumentClose()
{
  // if model instance was changed
  if(m_ModelInstance != NULL && m_bModelInstanceChanged) {
    CTString strText = CTString(0,"Save changes for '%s'",(const char*)m_ModelInstance->mi_fnSourceFile);
    // ask to save changes
    int iRet = AfxMessageBox(strText,MB_YESNOCANCEL);
    // do not close doc
    if(iRet == IDCANCEL) {
      return FALSE;
    // save model instance
    } else if(iRet == IDYES) {
      // get current error count
      // save root model instance
      theApp.SaveRootModel(this);
      // else close doc
      return TRUE;
    // IDNO - close doc without saving
    } else {
      m_bModelInstanceChanged = FALSE;
      return TRUE;
    }
  }
  return TRUE;
}

// save current model instnce and clear tree view
void CSeriousSkaStudioDoc::OnCloseDocument()
{
  if(theApp.m_dlgBarTreeView!=NULL) {
    theApp.m_dlgBarTreeView->UpdateModelInstInfo(NULL);
    theApp.m_dlgBarTreeView->ResetControls();
  }
  pmiSelected = NULL;
  if(m_ModelInstance!=NULL) {
    m_ModelInstance->Clear();
    delete m_ModelInstance;
  }
  m_ModelInstance = NULL;
  // flush stale caches
  _pShell->Execute("FreeUnusedStock();");
}
