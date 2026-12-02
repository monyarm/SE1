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

#include "StdH.h"
#include <Engine/Templates/Stock_CTextureData.h>
#include <wx/progdlg.h>

ENGINE_API extern INDEX snd_iFormat;
BOOL _bApplicationActive = TRUE;

ED_BEGIN_COMMANDS(CMainFrame)
	ED_COMMAND(ID_VIEW_TOOLBAR, OnViewToolbar)
	ED_UPDATE(ID_VIEW_TOOLBAR, OnUpdateViewToolbar)
	ED_COMMAND(ID_VIEW_STATUS_BAR, OnViewStatusBar)
	ED_UPDATE(ID_VIEW_STATUS_BAR, OnUpdateViewStatusBar)
	ED_COMMAND(ID_VIEW_ANIMCONTROL, OnViewAnimControl)
	ED_UPDATE(ID_VIEW_ANIMCONTROL, OnUpdateViewAnimControl)
	ED_UPDATE(ID_VIEW_INFO, OnUpdateShowInfo)
	ED_COMMAND(ID_VIEW_INFO, OnViewInfo)
	ED_COMMAND(ID_VIEW_COLOR_PALETTE, OnViewColorPalette)
	ED_UPDATE(ID_VIEW_COLOR_PALETTE, OnUpdateViewColorPalette)
	ED_COMMAND(ID_FILE_CREATE_TEXTURE, OnFileCreateTexture)
	ED_COMMAND(ID_VIEW_TEXTURECONTROL, OnViewTexturecontrol)
	ED_UPDATE(ID_VIEW_TEXTURECONTROL, OnUpdateViewTexturecontrol)
	ED_COMMAND(ID_VIEW_MIPLIGHTCONTROL, OnViewMiplightcontrol)
	ED_UPDATE(ID_VIEW_MIPLIGHTCONTROL, OnUpdateViewMiplightcontrol)
	ED_COMMAND(ID_VIEW_SCRIPTCONTROL, OnViewScriptcontrol)
	ED_UPDATE(ID_VIEW_SCRIPTCONTROL, OnUpdateViewScriptcontrol)
	ED_COMMAND(ID_VIEW_RENDERCONTROL, OnViewRendercontrol)
	ED_UPDATE(ID_VIEW_RENDERCONTROL, OnUpdateViewRendercontrol)
	ED_COMMAND(ID_VIEW_STAINSCONTROL, OnViewStainscontrol)
	ED_UPDATE(ID_VIEW_STAINSCONTROL, OnUpdateViewStainscontrol)
	ED_COMMAND(ID_STAINS_ADD, OnStainsAdd)
	ED_COMMAND(ID_STAINS_REMOVE, OnStainsRemove)
	ED_COMMAND(ID_VIEW_PATCHES_PALETTE, OnViewPatchesPalette)
	ED_UPDATE(ID_STAINS_REMOVE, OnUpdateStainsRemove)
	ED_COMMAND(ID_VIEW_ROTATE, OnViewRotate)
	ED_UPDATE(ID_VIEW_ROTATE, OnUpdateViewRotate)
	ED_COMMAND(ID_TOGGLE_ALL_BARS, OnToggleAllBars)
	ED_COMMAND(ID_VIEW_MAPPING, OnViewMapping)
	ED_UPDATE(ID_VIEW_MAPPING, OnUpdateViewMapping)
	ED_COMMAND(ID_EDIT_SPECULAR, OnEditSpecular)
	ED_COMMAND(ID_CREATE_REFLECTION_TEXTURE, OnCreateReflectionTexture)
	ED_COMMAND(ID_VIEW_FXCONTROL, OnViewFxcontrol)
	ED_UPDATE(ID_VIEW_FXCONTROL, OnUpdateViewFxcontrol)
	ED_COMMAND(ID_WINDOW_TOGGLEMAX, OnWindowTogglemax)
	ED_COMMAND(ID_TESSELLATE_LESS, OnTessellateLess)
	ED_COMMAND(ID_TESSELLATE_MORE, OnTessellateMore)
	ED_COMMAND(ID_FILE_SAVE, OnFileSave)
	ED_UPDATE(ID_FILE_SAVE, OnUpdateHasDocument)
	ED_COMMAND(ID_FILE_SAVE_AS, OnFileSaveAs)
	ED_UPDATE(ID_FILE_SAVE_AS, OnUpdateHasDocument)
	ED_COMMAND(ID_FILE_CLOSE, OnFileClose)
	ED_COMMAND(ID_WINDOW_CLOSE, OnFileClose)
	ED_UPDATE(ID_FILE_CLOSE, OnUpdateHasDocument)
	ED_COMMAND(ID_APP_EXIT, OnAppExit)
	ED_COMMAND(ID_NEXT_PANE, OnNextPane)
	ED_COMMAND(ID_PREV_PANE, OnPrevPane)
ED_END_COMMANDS()

// the engine's progress reports while a model is made from its script
static void SetProgressMessage( char *strMessage)
{
  CMainFrame *pMainFrame = theApp.m_pMainWnd;
  if( pMainFrame->m_pProgress != NULL) pMainFrame->m_pProgress->Update( 0, EdWx(strMessage));
}
static void SetProgressRange( INDEX iProgresSteps)
{
  CMainFrame *pMainFrame = theApp.m_pMainWnd;
  pMainFrame->m_ctProgressSteps = Max( iProgresSteps, (INDEX)1);
  if( pMainFrame->m_pProgress != NULL) pMainFrame->m_pProgress->SetRange( pMainFrame->m_ctProgressSteps);
}
static void SetProgressState( INDEX iCurrentStep)
{
  CMainFrame *pMainFrame = theApp.m_pMainWnd;
  if( pMainFrame->m_pProgress != NULL) {
    pMainFrame->m_pProgress->Update( Clamp( iCurrentStep, (INDEX)0, pMainFrame->m_ctProgressSteps));
  }
}

void CMainFrame::StartProgress( const char *strTitle)
{
  EndProgress();
  m_ctProgressSteps = 1;
  if( !theApp.ed_bSelfTest) {
    m_pProgress = new wxProgressDialog( EdWx(strTitle), " ", 1, this, wxPD_APP_MODAL|wxPD_AUTO_HIDE);
  }
}

void CMainFrame::EndProgress(void)
{
  if( m_pProgress != NULL) {
    m_pProgress->Destroy();
    m_pProgress = NULL;
  }
}

// a toolbar of Modeler.xrc as a pane: top row, or where its row says
static void AddBar( wxAuiManager &mgr, wxAuiToolBar *ptb, const char *strName, int iRow, int iDirection = wxAUI_DOCK_TOP)
{
  if( ptb == NULL) return;
  mgr.AddPane( ptb, wxAuiPaneInfo().Name( strName).Caption( strName).ToolbarPane().Direction( iDirection).Row( iRow));
}

CMainFrame::CMainFrame()
  : wxFrame( NULL, wxID_ANY, "Modeler", wxDefaultPosition, wxSize( 1280, 900))
{
  m_pInfoFrame = NULL;
  m_ctrlZSpeed = m_ctrlZLoop = NULL;
  m_AnimComboBox = NULL;
  m_SkinComboBox = NULL;
  m_StainsComboBox = NULL;
  m_dlgPaletteDialog = NULL;
  m_dlgPatchesPalette = NULL;
  ProgresRoutines.SetProgressMessage = SetProgressMessage;
  ProgresRoutines.SetProgressRange = SetProgressRange;
  ProgresRoutines.SetProgressState = SetProgressState;

  m_mgr.SetManagedWindow( this);
  m_pNotebook = new wxAuiNotebook( this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
    wxAUI_NB_DEFAULT_STYLE|wxAUI_NB_CLOSE_ON_ACTIVE_TAB);
  m_mgr.AddPane( m_pNotebook, wxAuiPaneInfo().Name( "documents").CenterPane());

  // the toolbars; the animation, texture and stains bars hold edit and combo boxes
  m_wndToolBar = EdLoadToolBar( this, "IDR_MAINFRAME");
  m_AnimToolBar = EdLoadToolBar( this, "IDR_ANIMCONTROL", [this]( wxAuiToolBar *ptb, const char *strId) -> wxControl * {
    if( strcmp( strId, "ID_Z_SPEED") == 0) {
      return m_ctrlZSpeed = new wxTextCtrl( ptb, EdCommandId( strId), "0", wxDefaultPosition, ptb->FromDIP( wxSize( 40, -1)));
    }
    if( strcmp( strId, "ID_Z_LOOP_TIMES") == 0) {
      return m_ctrlZLoop = new wxTextCtrl( ptb, EdCommandId( strId), "4", wxDefaultPosition, ptb->FromDIP( wxSize( 25, -1)));
    }
    if( strcmp( strId, "ID_ANIM_CHOOSE") == 0) return m_AnimComboBox = new CAnimComboBox( ptb, EdCommandId( strId));
    return NULL;
  });
  m_TextureToolBar = EdLoadToolBar( this, "IDR_TEXTURECONTROL", [this]( wxAuiToolBar *ptb, const char *strId) -> wxControl * {
    if( strcmp( strId, "ID_TEXTURE_CHOOSE") == 0) return m_SkinComboBox = new CTextureComboBox( ptb, EdCommandId( strId));
    return NULL;
  });
  m_StainsToolBar = EdLoadToolBar( this, "IDR_STAINSCONTROL", [this]( wxAuiToolBar *ptb, const char *strId) -> wxControl * {
    if( strcmp( strId, "ID_STAINS_CHOOSE") == 0) return m_StainsComboBox = new CStainsComboBox( ptb, EdCommandId( strId));
    return NULL;
  });
  m_FXToolBar = EdLoadToolBar( this, "IDR_FX_CONTROL");
  m_ScriptToolBar = EdLoadToolBar( this, "IDR_SCRIPTCONTROL");
  m_MipAndLightToolBar = EdLoadToolBar( this, "IDR_MIPANDLIGHT");
  m_RenderControlBar = EdLoadToolBar( this, "IDR_RENDERCONTROL");
  m_RotateToolBar = EdLoadToolBar( this, "IDR_ROTATE");
  m_MappingToolBar = EdLoadToolBar( this, "IDR_MAPPING");
  // the layout the MFC frame docked them in
  AddBar( m_mgr, m_wndToolBar, "Main", 0);
  AddBar( m_mgr, m_AnimToolBar, "Animation", 0);
  AddBar( m_mgr, m_FXToolBar, "FX", 0);
  AddBar( m_mgr, m_TextureToolBar, "Texture", 0);
  AddBar( m_mgr, m_ScriptToolBar, "Script", 1);
  AddBar( m_mgr, m_MipAndLightToolBar, "Mip and light", 1);
  AddBar( m_mgr, m_RotateToolBar, "Rotation", 1);
  AddBar( m_mgr, m_MappingToolBar, "Mapping", 1);
  AddBar( m_mgr, m_StainsToolBar, "Stains", 1);
  if( m_RenderControlBar != NULL) {
    m_mgr.AddPane( m_RenderControlBar, wxAuiPaneInfo().Name( "Render").Caption( "Render").ToolbarPane().Left());
  }

  m_wndStatusBar = CreateStatusBar( 2);
  const int aiWidths[] = { -1, FromDIP( 160)};
  m_wndStatusBar->SetStatusWidths( 2, aiWidths);

  m_pmbNone = wxXmlResource::Get()->LoadMenuBar( "IDR_MAINFRAME");
  m_pmbModel = wxXmlResource::Get()->LoadMenuBar( "IDR_MDLDOCTYPE");
  m_pmbScript = wxXmlResource::Get()->LoadMenuBar( "IDR_SCRIPTDOCTYPE");
  UpdateMenuAndShortcuts();

  // the saved layout of the bars
  const std::string strLayout = EdPrefsGetString( "Bar layout");
  m_mgr.Update();
  if( !strLayout.empty()) m_mgr.LoadPerspective( strLayout.c_str());

  // every command, wherever it came from, goes the MFC route
  Bind( wxEVT_MENU, &CMainFrame::OnRoute, this);
  Bind( wxEVT_TOOL, &CMainFrame::OnRoute, this);
  Bind( wxEVT_TEXT, &CMainFrame::OnRoute, this);
  Bind( wxEVT_CHOICE, &CMainFrame::OnRoute, this);
  Bind( wxEVT_UPDATE_UI, &CMainFrame::OnRoute, this);
  Bind( wxEVT_CLOSE_WINDOW, &CMainFrame::OnClose, this);
  Bind( wxEVT_ACTIVATE_APP, [this]( wxActivateEvent &ev) {
    _bApplicationActive = ev.GetActive();
    if( !ev.GetActive()) DisableSound();
    ev.Skip();
  });
  // Q toggles the info sheet, unless a script is being typed
  Bind( wxEVT_CHAR_HOOK, [this]( wxKeyEvent &ev) {
    if( (ev.GetKeyCode() == 'Q' || ev.GetKeyCode() == 'q') && !ev.HasAnyModifiers()
     && dynamic_cast<CScriptView *>( GetActivePage()) == NULL
     && dynamic_cast<wxTextEntry *>( wxWindow::FindFocus()) == NULL) {
      ToggleInfoWindow();
      return;
    }
    ev.Skip();
  });
  m_pNotebook->Bind( wxEVT_AUINOTEBOOK_PAGE_CHANGED, [this]( wxAuiNotebookEvent &ev) {
    UpdateMenuAndShortcuts();
    theApp.m_chGlobal.MarkChanged();
    ev.Skip();
  });
  m_pNotebook->Bind( wxEVT_AUINOTEBOOK_PAGE_CLOSE, [this]( wxAuiNotebookEvent &ev) {
    // the app closes the document (asking to save it), and its pages with it
    ev.Veto();
    wxWindow *pwnd = m_pNotebook->GetPage( ev.GetSelection());
    for( CModelerDoc *pDoc : theApp.m_apmdDocuments) {
      for( wxWindow *pwndView : pDoc->ed_apwndViews) if( pwndView == pwnd) { CallAfter( [pDoc]() { theApp.CloseDocument( pDoc); }); return; }
    }
    for( CScriptDoc *pDoc : theApp.m_apsdScripts) {
      if( pDoc->m_pView == pwnd) { CallAfter( [pDoc]() { theApp.CloseDocument( pDoc); }); return; }
    }
  });
}

CMainFrame::~CMainFrame()
{
  m_mgr.UnInit();
  // the menu bars not in use
  if( GetMenuBar() != m_pmbNone) delete m_pmbNone;
  if( GetMenuBar() != m_pmbModel) delete m_pmbModel;
  if( GetMenuBar() != m_pmbScript) delete m_pmbScript;
}

void CMainFrame::OnRoute( wxEvent &ev)
{
  wxWindow *pwndPage = GetActivePage();
  CEdCommandTarget *pView = dynamic_cast<CEdCommandTarget *>( pwndPage);
  if( !CEdCommandTarget::EdRoute( ev, { pView, GetActiveDocument(), this, &theApp})) ev.Skip();
}

void CMainFrame::OnClose( wxCloseEvent &ev)
{
  // each document asks to be saved
  while( !theApp.m_apmdDocuments.empty()) {
    if( !theApp.CloseDocument( theApp.m_apmdDocuments.back()) && ev.CanVeto()) { ev.Veto(); return; }
  }
  while( !theApp.m_apsdScripts.empty()) {
    if( !theApp.CloseDocument( theApp.m_apsdScripts.back()) && ev.CanVeto()) { ev.Veto(); return; }
  }
  EdPrefsSetString( "Bar layout", (const char *)m_mgr.SavePerspective().utf8_str());
  EdPrefsSave();
  DisableSound();
  Destroy();
}

void CMainFrame::AddDocumentPage( wxWindow *pwndView, CEdDocument *pDoc)
{
  m_pNotebook->AddPage( pwndView, EdWx( pDoc->GetTitle()), true);
  if( dynamic_cast<CModelerView *>( pwndView) != NULL) EdLoadAccelerators( pwndView, { "IDR_MAINFRAME", "IDR_MDLDOCTYPE"});
  UpdateMenuAndShortcuts();
}

void CMainFrame::RemoveDocumentPage( wxWindow *pwndView)
{
  const int iPage = m_pNotebook->GetPageIndex( pwndView);
  if( iPage != wxNOT_FOUND) m_pNotebook->DeletePage( iPage);
  UpdateMenuAndShortcuts();
}

void CMainFrame::ActivateView( wxWindow *pwndView)
{
  const int iPage = pwndView != NULL ? m_pNotebook->GetPageIndex( pwndView) : wxNOT_FOUND;
  if( iPage != wxNOT_FOUND) m_pNotebook->SetSelection( iPage);
  if( pwndView != NULL) pwndView->SetFocus();
}

wxWindow *CMainFrame::GetActivePage(void)
{
  const int iPage = m_pNotebook->GetSelection();
  return iPage != wxNOT_FOUND ? m_pNotebook->GetPage( iPage) : NULL;
}

CModelerView *CMainFrame::GetActiveModelView(void)
{
  return dynamic_cast<CModelerView *>( GetActivePage());
}

CEdDocument *CMainFrame::GetActiveDocument(void)
{
  wxWindow *pwnd = GetActivePage();
  if( CModelerView *pmv = dynamic_cast<CModelerView *>( pwnd)) return pmv->GetDocument();
  if( CScriptView *psv = dynamic_cast<CScriptView *>( pwnd)) return psv->GetDocument();
  return NULL;
}

void CMainFrame::UpdatePageTitles(void)
{
  for( size_t i = 0; i < m_pNotebook->GetPageCount(); i++) {
    wxWindow *pwnd = m_pNotebook->GetPage( i);
    CEdDocument *pDoc = NULL;
    if( CModelerView *pmv = dynamic_cast<CModelerView *>( pwnd)) pDoc = pmv->GetDocument();
    if( CScriptView *psv = dynamic_cast<CScriptView *>( pwnd)) pDoc = psv->GetDocument();
    if( pDoc == NULL) continue;
    const wxString strTitle = EdWx( pDoc->GetTitle()) + (pDoc->IsModified() ? " *" : "");
    if( m_pNotebook->GetPageText( i) != strTitle) m_pNotebook->SetPageText( i, strTitle);
  }
}

// the menu bar and shortcuts of the active page's kind
void CMainFrame::UpdateMenuAndShortcuts(void)
{
  wxWindow *pwnd = GetActivePage();
  wxMenuBar *pmb = m_pmbNone;
  const char *strDoc = NULL;
  if( dynamic_cast<CModelerView *>( pwnd) != NULL) { pmb = m_pmbModel; strDoc = "IDR_MDLDOCTYPE"; }
  if( dynamic_cast<CScriptView *>( pwnd) != NULL) { pmb = m_pmbScript; strDoc = "IDR_SCRIPTDOCTYPE"; }
  // SetMenuBar detaches the old one (this frame keeps all three)
  if( pmb != NULL && GetMenuBar() != pmb) SetMenuBar( pmb);
  // the frame takes the shortcuts with Ctrl or Alt (its edits keep their keys);
  // the model views take them all
  if( strDoc != NULL) EdLoadAccelerators( this, { "IDR_MAINFRAME", strDoc}, EAK_COMMANDS);
  else EdLoadAccelerators( this, "IDR_MAINFRAME", EAK_COMMANDS);
}

void CMainFrame::SetPaneText( int iPane, const char *strText)
{
  if( m_wndStatusBar != NULL) m_wndStatusBar->SetStatusText( EdWx(strText), iPane);
}

BOOL CMainFrame::IsBarShown( wxWindow *pwnd)
{
  return pwnd != NULL && m_mgr.GetPane( pwnd).IsOk() && m_mgr.GetPane( pwnd).IsShown();
}

void CMainFrame::ShowPane( wxWindow *pwnd, BOOL bShow)
{
  if( pwnd == NULL || !m_mgr.GetPane( pwnd).IsOk()) return;
  m_mgr.GetPane( pwnd).Show( bShow != FALSE);
  m_mgr.Update();
}

// MFC's frame did these two itself
void CMainFrame::OnViewToolbar() { ToggleBar( m_wndToolBar); }
void CMainFrame::OnUpdateViewToolbar(EdCmdUI* pCmdUI) { pCmdUI->SetCheck( IsBarShown( m_wndToolBar)); }
void CMainFrame::OnViewStatusBar()
{
  wxStatusBar *psb = GetStatusBar();
  psb->Show( !psb->IsShown());
  SendSizeEvent();
}
void CMainFrame::OnUpdateViewStatusBar(EdCmdUI* pCmdUI) { pCmdUI->SetCheck( GetStatusBar()->IsShown()); }

void CMainFrame::ToggleBar( wxWindow *pwnd)
{
  ShowPane( pwnd, !IsBarShown( pwnd));
}

void CMainFrame::ToggleTool( wxWindow *pwnd, EdCmdUI *pCmdUI)
{
  pCmdUI->SetCheck( IsBarShown( pwnd));
}

void CMainFrame::OnViewAnimControl() { ToggleBar( m_AnimToolBar); }
void CMainFrame::OnUpdateViewAnimControl(EdCmdUI* pCmdUI) { ToggleTool( m_AnimToolBar, pCmdUI); }
void CMainFrame::OnViewTexturecontrol() { ToggleBar( m_TextureToolBar); }
void CMainFrame::OnUpdateViewTexturecontrol(EdCmdUI* pCmdUI) { ToggleTool( m_TextureToolBar, pCmdUI); }
void CMainFrame::OnViewFxcontrol() { ToggleBar( m_FXToolBar); }
void CMainFrame::OnUpdateViewFxcontrol(EdCmdUI* pCmdUI) { ToggleTool( m_FXToolBar, pCmdUI); }
void CMainFrame::OnViewStainscontrol() { ToggleBar( m_StainsToolBar); }
void CMainFrame::OnUpdateViewStainscontrol(EdCmdUI* pCmdUI) { ToggleTool( m_StainsToolBar, pCmdUI); }
void CMainFrame::OnViewMiplightcontrol() { ToggleBar( m_MipAndLightToolBar); }
void CMainFrame::OnUpdateViewMiplightcontrol(EdCmdUI* pCmdUI) { ToggleTool( m_MipAndLightToolBar, pCmdUI); }
void CMainFrame::OnViewScriptcontrol() { ToggleBar( m_ScriptToolBar); }
void CMainFrame::OnUpdateViewScriptcontrol(EdCmdUI* pCmdUI) { ToggleTool( m_ScriptToolBar, pCmdUI); }
void CMainFrame::OnViewRendercontrol() { ToggleBar( m_RenderControlBar); }
void CMainFrame::OnUpdateViewRendercontrol(EdCmdUI* pCmdUI) { ToggleTool( m_RenderControlBar, pCmdUI); }
void CMainFrame::OnViewRotate() { ToggleBar( m_RotateToolBar); }
void CMainFrame::OnUpdateViewRotate(EdCmdUI* pCmdUI) { ToggleTool( m_RotateToolBar, pCmdUI); }
void CMainFrame::OnViewMapping() { ToggleBar( m_MappingToolBar); }
void CMainFrame::OnUpdateViewMapping(EdCmdUI* pCmdUI) { ToggleTool( m_MappingToolBar, pCmdUI); }

void CMainFrame::OnToggleAllBars()
{
  wxWindow *apwnd[] = { m_wndToolBar, m_AnimToolBar, m_TextureToolBar, m_StainsToolBar, m_ScriptToolBar,
    m_MipAndLightToolBar, m_RenderControlBar, m_RotateToolBar, m_MappingToolBar, m_FXToolBar};
  for( wxWindow *pwnd : apwnd) {
    if( pwnd != NULL && m_mgr.GetPane( pwnd).IsOk()) m_mgr.GetPane( pwnd).Show( !m_mgr.GetPane( pwnd).IsShown());
  }
  m_wndStatusBar->Show( !m_wndStatusBar->IsShown());
  m_mgr.Update();
  SendSizeEvent();
}

// one page fills the frame or the pages tile (the MDI maximize toggle)
void CMainFrame::OnWindowTogglemax()
{
  ShowFullScreen( !IsFullScreen(), wxFULLSCREEN_NOBORDER|wxFULLSCREEN_NOCAPTION);
  theApp.m_chGlobal.MarkChanged();
}

void CMainFrame::HideModelessInfoSheet()
{
  ASSERT(m_pInfoFrame != NULL);
  ShowPane( m_pInfoFrame, FALSE);
}

void CMainFrame::OnUpdateShowInfo(EdCmdUI* pCmdUI)
{
  pCmdUI->Enable( TRUE);
  pCmdUI->SetCheck( IsBarShown( m_pInfoFrame));
}

void CMainFrame::OnViewInfo()
{
  ToggleInfoWindow();
}

// the info sheet: a floating pane by the right edge
void CMainFrame::ToggleInfoWindow(void)
{
  if( m_pInfoFrame == NULL)
  {
	  m_pInfoFrame = new CDlgInfoFrame( this);
    m_mgr.AddPane( m_pInfoFrame, wxAuiPaneInfo().Name( "info").Caption( "Tools info").Right().Float()
      .FloatingPosition( GetScreenPosition() + wxPoint( GetSize().x - FromDIP( 420), FromDIP( TOOLS_INIT_TOP)))
      .BestSize( m_pInfoFrame->GetBestSize()).Hide());
  }
  if( !IsBarShown( m_pInfoFrame))
  {
    ShowPane( m_pInfoFrame, TRUE);
    m_pInfoFrame->m_pInfoSheet->SetFocus();
    CModelerView *pModelerView = CModelerView::GetActiveView();
    if( (pModelerView != NULL) && (pModelerView->m_bCollisionMode) )
    {
      m_pInfoFrame->m_pInfoSheet->CustomSetActivePage( &m_pInfoFrame->m_pInfoSheet->m_PgInfoCollision);
    }
  }
  else
  {
    ShowPane( m_pInfoFrame, FALSE);
  }
}

// a palette: a modeless window by the right edge, under the info sheet
template<class T> static void TogglePalette( CMainFrame *pFrame, T *&pdlg, INDEX iBelow)
{
  if( pdlg == NULL)
  {
    pdlg = new T;
    if( !pdlg->Create( pFrame)) { delete pdlg; pdlg = NULL; return; }
    const wxSize sz = pdlg->GetSize();
    pdlg->Move( pFrame->GetScreenPosition() + wxPoint( pFrame->GetSize().x - sz.x - 3, pFrame->FromDIP( TOOLS_INIT_TOP) + iBelow));
  }
  pdlg->Show( !pdlg->IsShown());
}

void CMainFrame::OnViewColorPalette()
{
  const INDEX iBelow = m_pInfoFrame != NULL && IsBarShown( m_pInfoFrame) ? m_pInfoFrame->GetSize().y + 1 : 0;
  TogglePalette( this, m_dlgPaletteDialog, iBelow);
}

void CMainFrame::OnUpdateViewColorPalette(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck( m_dlgPaletteDialog != NULL && m_dlgPaletteDialog->IsShown());
}

void CMainFrame::OnViewPatchesPalette()
{
  INDEX iBelow = m_pInfoFrame != NULL && IsBarShown( m_pInfoFrame) ? m_pInfoFrame->GetSize().y + 1 : 0;
  if( m_dlgPaletteDialog != NULL && m_dlgPaletteDialog->IsShown()) iBelow += m_dlgPaletteDialog->GetSize().y + 1;
  TogglePalette( this, m_dlgPatchesPalette, iBelow);
}

BOOL CMainFrame::OnIdle(LONG lCount)
{
  if( m_AnimComboBox != NULL) m_AnimComboBox->OnIdle( lCount);
  if( m_SkinComboBox != NULL) m_SkinComboBox->OnIdle( lCount);
  if( m_dlgPaletteDialog != NULL) m_dlgPaletteDialog->OnIdle( lCount);
  if( m_pInfoFrame != NULL) m_pInfoFrame->m_pInfoSheet->OnIdle( lCount);
  if( m_dlgPatchesPalette != NULL) m_dlgPatchesPalette->OnIdle( lCount);
  UpdatePageTitles();
  return TRUE;
}

void CMainFrame::OnFileCreateTexture()
{
  CModelerView *pView = CModelerView::GetActiveView();
  CModelerDoc *pDoc = NULL;
  if( pView != NULL)
  {
    pDoc = pView->GetDocument();
    EdPrefsSetString( KEY_NAME_CREATE_TEXTURE_DIR, (const char *)pDoc->GetModelDirectory());
  }
  CTFileName fnCreated = _EngineGUI.CreateTexture();
  if( (fnCreated != "") && pDoc != NULL)
  {
    CTextureDataInfo *pNewTDI;
    try
    {
      pNewTDI = pDoc->m_emEditModel.AddTexture_t( fnCreated,
                pDoc->m_emEditModel.GetWidth(), pDoc->m_emEditModel.GetHeight());
    }
    catch( const char *err_str)
    {
      EdMessageBox( EdWx(err_str), wxOK|wxICON_ERROR);
      pNewTDI = NULL;
    }
    if( pNewTDI != NULL)
    {
      pDoc->SetModifiedFlag();
      pView->m_ptdiTextureDataInfo = pNewTDI;
      pView->OnRendUseTexture();
    }
  }
}

static BOOL _bSoundEnabled = FALSE;
void CMainFrame::EnableSound(void)
{
  if( _bSoundEnabled || !theApp.m_Preferences.ap_bAllowSoundLock) return;
  _bSoundEnabled = TRUE;
  snd_iFormat = Clamp( snd_iFormat, (INDEX)CSoundLibrary::SF_NONE, (INDEX)CSoundLibrary::SF_44100_16);
  _pSound->SetFormat( (enum CSoundLibrary::SoundFormat)snd_iFormat);
}

void CMainFrame::DisableSound(void)
{
  _bSoundEnabled = FALSE;
  _pSound->SetFormat( CSoundLibrary::SF_NONE);
}

void CMainFrame::OnStainsAdd()
{
  CDynamicArray<CTFileName> afnWorkingStains;
  _EngineGUI.FileRequester( "Choose textures to add", FILTER_TEX FILTER_END,
    "Working textures directory", "Textures\\", "", &afnWorkingStains);
  FOREACHINDYNAMICARRAY( afnWorkingStains, CTFileName, itStain)
  {
    theApp.AddModelerWorkingPatch( itStain.Current());
  }
  m_StainsComboBox->Refresh();
}

void CMainFrame::OnStainsRemove()
{
  CWorkingPatch *pWP = NULL;
  int iSelected = m_StainsComboBox->GetSelection();
  if( iSelected != wxNOT_FOUND)
  {
    INDEX iCt = 0;
    FOREACHINLIST( CWorkingPatch, wp_ListNode, theApp.m_WorkingPatches, it)
    {
      if( iCt == iSelected) pWP = &it.Current();
      iCt ++;
    }
  }
  if( pWP == NULL) return;
  pWP->wp_ListNode.Remove();
  _pTextureStock->Release( pWP->wp_TextureData);
  delete pWP;
  m_StainsComboBox->Refresh();
}

void CMainFrame::OnUpdateStainsRemove(EdCmdUI* pCmdUI)
{
  pCmdUI->Enable( !theApp.m_WorkingPatches.IsEmpty());
}

void CMainFrame::OnEditSpecular()
{
  CDlgCreateSpecularTexture dlgEditSpecular;
  dlgEditSpecular.DoModal();
}

void CMainFrame::OnCreateReflectionTexture()
{
  CDlgCreateReflectionTexture dlgEditReflection;
  dlgEditReflection.DoModal();
}

static void SetTessellation( CMainFrame *pFrame, INDEX iDelta)
{
  _pShell->SetINDEX( "gap_bForceTruform", 1); // make sure truform is enabled for all models
  INDEX iTruform = _pShell->GetINDEX( "gap_iTruformLevel");
  iTruform = Clamp( iTruform+iDelta, (INDEX)0, _pGfx->gl_iMaxTessellationLevel);
  _pShell->SetINDEX( "gap_iTruformLevel", iTruform);
  pFrame->SetPaneText( STATUS_LINE_PANE, CTString(0, "Tessellation level = %d", iTruform));
}

void CMainFrame::OnTessellateLess() { SetTessellation( this, -1); }
void CMainFrame::OnTessellateMore() { SetTessellation( this, +1); }

void CMainFrame::OnUpdateHasDocument(EdCmdUI* pCmdUI)
{
  pCmdUI->Enable( GetActiveDocument() != NULL);
}

void CMainFrame::OnFileSave()
{
  CEdDocument *pDoc = GetActiveDocument();
  if( pDoc == NULL) return;
  if( pDoc->GetPathName() == "") { OnFileSaveAs(); return; }
  pDoc->DoFileSave();
}

void CMainFrame::OnFileSaveAs()
{
  CEdDocument *pDoc = GetActiveDocument();
  if( pDoc == NULL) return;
  const BOOL bScript = dynamic_cast<CScriptDoc *>( pDoc) != NULL;
  const CTFileName fnm = _EngineGUI.FileRequester( "Save as",
    bScript ? FILTER_SCR FILTER_END : FILTER_MDL FILTER_END, "Save model directory",
    pDoc->GetPathName().FileDir(), pDoc->GetPathName(), NULL, FALSE);
  if( fnm != "") pDoc->OnSaveDocument( fnm);
}

void CMainFrame::OnFileClose()
{
  CEdDocument *pDoc = GetActiveDocument();
  if( pDoc != NULL) theApp.CloseDocument( pDoc);
}

void CMainFrame::OnAppExit()
{
  Close();
}

void CMainFrame::OnNextPane()
{
  if( m_pNotebook->GetPageCount() > 0) m_pNotebook->AdvanceSelection( true);
}

void CMainFrame::OnPrevPane()
{
  if( m_pNotebook->GetPageCount() > 0) m_pNotebook->AdvanceSelection( false);
}
