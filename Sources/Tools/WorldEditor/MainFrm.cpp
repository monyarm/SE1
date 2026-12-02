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


// MainFrm.cpp : implementation of the CMainFrame class
//

#include "StdH.h"
#include <wx/stdpaths.h>
#include <wx/filename.h>
#include <wx/utils.h>
#include "MainFrm.h"
#include <Engine/Templates/Stock_CTextureData.h>
extern COLOR acol_ColorizePallete[];
FLOAT _fLastNumKeyDownTime=-1;
FLOAT _fLastTimePressureApplied=-1;
#define BRUSH_PRESSURE_DELAY 0.25f
#define BRUSH_PRESSURE_SUB_DELAY 0.5f 

#define GET_COLOR_FROM_INI(iColor, strColorIndex) \
  {char chrColor[ 16];\
  COLOR colResult;\
  sprintf( chrColor, "0x%08x", acol_ColorizePallete[iColor]);\
  strcpy( chrColor, CStringA(theApp.GetProfileString( "Custom picker colors", "Color" strColorIndex, CString(chrColor))));\
  sscanf( chrColor, "0x%08x", &colResult);\
  acol_ColorizePallete[iColor] = colResult;}

#define SET_COLOR_TO_INI(iColor, strColorIndex) \
  {char chrColor[ 16];\
  sprintf( chrColor, "0x%08x", acol_ColorizePallete[iColor]);\
  theApp.WriteProfileString( "Custom picker colors", "Color" strColorIndex, CString(chrColor));}

/////////////////////////////////////////////////////////////////////////////
// CMainFrame
ED_BEGIN_COMMANDS(CMainFrame)
	ED_COMMAND(ID_FILE_SAVE, OnFileSave)
	ED_UPDATE(ID_FILE_SAVE, OnUpdateHasDocument)
	ED_COMMAND(ID_FILE_SAVE_AS, OnFileSaveAs)
	ED_UPDATE(ID_FILE_SAVE_AS, OnUpdateHasDocument)
	ED_COMMAND(ID_FILE_CLOSE, OnFileClose)
	ED_UPDATE(ID_FILE_CLOSE, OnUpdateHasDocument)
	ED_COMMAND(ID_VIEW_TOOLBAR, OnViewToolbar)
	ED_UPDATE(ID_VIEW_TOOLBAR, OnUpdateViewToolbar)
	ED_COMMAND(ID_VIEW_STATUS_BAR, OnViewStatusBar)
	ED_UPDATE(ID_VIEW_STATUS_BAR, OnUpdateViewStatusBar)
	ED_COMMAND(ID_VIEW_PROPERTYCOMBO, OnViewPropertyCombo)
	ED_UPDATE(ID_VIEW_PROPERTYCOMBO, OnUpdateViewPropertyCombo)
	ED_COMMAND(ID_VIEW_BROWSEDIALOGBAR, OnViewBrowser)
	ED_UPDATE(ID_VIEW_BROWSEDIALOGBAR, OnUpdateViewBrowser)
	// ED_WM ON_WM_CREATE()
	ED_COMMAND(ID_VIRTUAL_TREE, OnVirtualTree)
	// ED_WM ON_WM_CLOSE()
	// ED_WM ON_WM_CANCELMODE()
	// ED_WM ON_WM_INITMENU()
	ED_COMMAND(ID_VIEW_INFOWINDOW, OnViewInfowindow)
	ED_UPDATE(ID_VIEW_INFOWINDOW, OnUpdateViewInfowindow)
	ED_COMMAND(ID_VIEW_CSGTOOLS, OnViewCsgtools)
	ED_UPDATE(ID_VIEW_CSGTOOLS, OnUpdateViewCsgtools)
	ED_COMMAND(ID_VIEW_PROJECTIONS_BAR, OnViewProjectionsBar)
	ED_UPDATE(ID_VIEW_PROJECTIONS_BAR, OnUpdateViewProjectionsBar)
	ED_COMMAND(ID_VIEW_WORK_BAR, OnViewWorkBar)
	ED_UPDATE(ID_VIEW_WORK_BAR, OnUpdateViewWorkBar)
	// ED_WM ON_WM_ACTIVATEAPP()
	ED_COMMAND(ID_CREATE_TEXTURE, OnCreateTexture)
	ED_COMMAND(ID_CALL_MODELER, OnCallModeler)
	ED_COMMAND(ID_CALL_TEXMAKER, OnCallTexmaker)
	ED_COMMAND(ID_VIEW_SETTINGS_AND_UTILITY_BAR, OnViewSettingsAndUtilityBar)
	ED_UPDATE(ID_VIEW_SETTINGS_AND_UTILITY_BAR, OnUpdateViewSettingsAndUtilityBar)
	ED_COMMAND(ID_VIEW_SHADOWS_AND_TEXTURE_BAR, OnViewShadowsAndTextureBar)
	ED_UPDATE(ID_VIEW_SHADOWS_AND_TEXTURE_BAR, OnUpdateViewShadowsAndTextureBar)
	ED_COMMAND(ID_VIEW_SELECT_ENTITY_BAR, OnViewSelectEntityBar)
	ED_UPDATE(ID_VIEW_SELECT_ENTITY_BAR, OnUpdateViewSelectEntityBar)
	ED_COMMAND(ID_VIEW_VIEW_TOOLS_BAR, OnViewViewToolsBar)
	ED_UPDATE(ID_VIEW_VIEW_TOOLS_BAR, OnUpdateViewViewToolsBar)
	ED_COMMAND(ID_VIEW_VIEW_TOOLS_BAR2, OnViewViewToolsBar2)
	ED_UPDATE(ID_VIEW_VIEW_TOOLS_BAR2, OnUpdateViewViewToolsBar2)
	ED_COMMAND(ID_GAME_AUDIO, OnGameAudio)
	ED_COMMAND(ID_GAME_VIDEO, OnGameVideo)
	ED_COMMAND(ID_GAME_PLAYER, OnGamePlayer)
	ED_COMMAND(ID_GAME_SELECT_PLAYER, OnGameSelectPlayer)
	ED_COMMAND(ID_SHOW_TREE_SHORTCUTS, OnShowTreeShortcuts)
	ED_COMMAND(ID_MENU_SHORTCUT01, OnMenuShortcut01)
	ED_COMMAND(ID_MENU_SHORTCUT02, OnMenuShortcut02)
	ED_COMMAND(ID_MENU_SHORTCUT03, OnMenuShortcut03)
	ED_COMMAND(ID_MENU_SHORTCUT04, OnMenuShortcut04)
	ED_COMMAND(ID_MENU_SHORTCUT05, OnMenuShortcut05)
	ED_COMMAND(ID_MENU_SHORTCUT06, OnMenuShortcut06)
	ED_COMMAND(ID_MENU_SHORTCUT07, OnMenuShortcut07)
	ED_COMMAND(ID_MENU_SHORTCUT08, OnMenuShortcut08)
	ED_COMMAND(ID_MENU_SHORTCUT09, OnMenuShortcut09)
	ED_COMMAND(ID_MENU_SHORTCUT10, OnMenuShortcut10)
	ED_COMMAND(ID_STORE_MENU_SHORTCUT01, OnStoreMenuShortcut01)
	ED_COMMAND(ID_STORE_MENU_SHORTCUT02, OnStoreMenuShortcut02)
	ED_COMMAND(ID_STORE_MENU_SHORTCUT03, OnStoreMenuShortcut03)
	ED_COMMAND(ID_STORE_MENU_SHORTCUT04, OnStoreMenuShortcut04)
	ED_COMMAND(ID_STORE_MENU_SHORTCUT05, OnStoreMenuShortcut05)
	ED_COMMAND(ID_STORE_MENU_SHORTCUT06, OnStoreMenuShortcut06)
	ED_COMMAND(ID_STORE_MENU_SHORTCUT07, OnStoreMenuShortcut07)
	ED_COMMAND(ID_STORE_MENU_SHORTCUT08, OnStoreMenuShortcut08)
	ED_COMMAND(ID_STORE_MENU_SHORTCUT09, OnStoreMenuShortcut09)
	ED_COMMAND(ID_STORE_MENU_SHORTCUT10, OnStoreMenuShortcut10)
	ED_COMMAND(ID_CONSOLE, OnConsole)
	ED_COMMAND(ID_VIEW_MIP_TOOLS_BAR, OnViewMipToolsBar)
	ED_UPDATE(ID_VIEW_MIP_TOOLS_BAR, OnUpdateViewMipToolsBar)
	ED_COMMAND(ID_TOOL_RECREATE_TEXTURE, OnToolRecreateTexture)
	ED_COMMAND(ID_RECREATE_CURRENT_TEXTURE, OnRecreateCurrentTexture)
	ED_COMMAND(ID_LIGHT_ANIMATION, OnLightAnimation)
	// ED_WM ON_WM_TIMER()
	ED_COMMAND(ID_HELP_FINDER, OnHelpFinder)
	// Global help commands - modified to use html-help
	//ON_COMMAND(ID_HELP_FINDER, CMDIFrameWnd::OnHelpFinder)
	//ON_COMMAND(ID_HELP, OnHelpFinder)
	ED_COMMAND(ID_CONTEXT_HELP, OnHelpFinder)
ED_END_COMMANDS()

// test buffer keys, return pressed buffer number
extern INDEX TestKeyBuffers(void)
{
  INDEX iResult = -1;
  if( (GetKeyState( '1') & 128) != 0) iResult = 0;
  if( (GetKeyState( '2') & 128) != 0) iResult = 1;
  if( (GetKeyState( '3') & 128) != 0) iResult = 2;
  if( (GetKeyState( '4') & 128) != 0) iResult = 3;
  if( (GetKeyState( '5') & 128) != 0) iResult = 4;
  if( (GetKeyState( '6') & 128) != 0) iResult = 5;
  if( (GetKeyState( '7') & 128) != 0) iResult = 6;
  if( (GetKeyState( '8') & 128) != 0) iResult = 7;
  if( (GetKeyState( '9') & 128) != 0) iResult = 8;
  if( (GetKeyState( '0') & 128) != 0) iResult = 9;
  return iResult;
}

/////////////////////////////////////////////////////////////////////////////
// CMainFrame construction/destruction

// a toolbar of the XRC as a pane, in a row of the top dock
static void AddBar( wxAuiManager &mgr, wxAuiToolBar *ptb, const char *strName, int iRow)
{
  if( ptb == NULL) return;
  mgr.AddPane( ptb, wxAuiPaneInfo().Name( strName).Caption( strName).ToolbarPane().Top().Row( iRow));
}

void CWedStatusBar::SetPaneText(int iPane, const char *strText, BOOL bUpdate)
{
  if( sb_psb != NULL && iPane < sb_psb->GetFieldsCount()) sb_psb->SetStatusText( EdWx(strText), iPane);
}

void CWedStatusBar::SetPaneIcon(int iPane, const wxBitmap &bm)
{
  if( sb_psb == NULL || iPane >= sb_psb->GetFieldsCount()) return;
  if( sb_pIcon == NULL) {
    sb_pIcon = new wxStaticBitmap( sb_psb, wxID_ANY, bm);
    sb_psb->Bind( wxEVT_SIZE, [this]( wxSizeEvent &ev) {
      wxRect rc;
      if( sb_iIconPane >= 0 && sb_psb->GetFieldRect( sb_iIconPane, rc)) {
        const wxSize sz = sb_pIcon->GetSize();
        sb_pIcon->Move( rc.x + (rc.width-sz.x)/2, rc.y + (rc.height-sz.y)/2);
      }
      ev.Skip();
    });
  } else {
    sb_pIcon->SetBitmap( bm);
  }
  sb_iIconPane = iPane;
  // place it now
  wxSizeEvent ev( sb_psb->GetSize());
  sb_psb->GetEventHandler()->ProcessEvent( ev);
}

CTString CWedStatusBar::GetPaneText(int iPane) const
{
  return sb_psb != NULL && iPane < sb_psb->GetFieldsCount() ? EdCT( sb_psb->GetStatusText( iPane)) : CTString("");
}

CMainFrame::CMainFrame()
  : wxFrame( NULL, wxID_ANY, "WorldEditor", wxDefaultPosition, wxSize( 1280, 900)),
    m_Browser( *new CBrowser), m_PropertyComboBar( *new CPropertyComboBar)
{
  m_pInfoFrame = NULL;
  m_pColorPalette = NULL;
  m_pwndToolTip = NULL;
  CWorldEditorApp *pApp = &theApp;

  m_mgr.SetManagedWindow( this);
  m_pNotebook = new wxAuiNotebook( this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
    wxAUI_NB_DEFAULT_STYLE|wxAUI_NB_CLOSE_ON_ACTIVE_TAB);
  m_mgr.AddPane( m_pNotebook, wxAuiPaneInfo().Name( "documents").CenterPane());

  // the toolbars; the CSG bar holds two combos, the mip bar an edit box
  m_wndToolBar = EdLoadToolBar( this, "IDR_MAINFRAME");
  m_wndWorkTools = EdLoadToolBar( this, "IDR_WORK_TOOLS");
  m_wndCSGTools = EdLoadToolBar( this, "IDR_CSG_TOOLS", [this]( wxAuiToolBar *ptb, const char *strId) -> wxControl * {
    if( strcmp( strId, "ID_CSG_DESTINATION") == 0) {
      wxChoice *pch = new wxChoice( ptb, EdCommandId( strId), wxDefaultPosition, ptb->FromDIP( wxSize( 128, -1)));
      m_pCSGDesitnationCombo = new CCSGDesitnationCombo;
      m_pCSGDesitnationCombo->Attach( pch);
      return pch;
    }
    if( strcmp( strId, "ID_TRIANGULARIZE") == 0) {
      wxChoice *pch = new wxChoice( ptb, EdCommandId( strId), wxDefaultPosition, ptb->FromDIP( wxSize( 100, -1)));
      m_pTriangularisationCombo = new CTriangularisationCombo;
      m_pTriangularisationCombo->Attach( pch);
      return pch;
    }
    return NULL;
  });
  m_wndMipTools = EdLoadToolBar( this, "IDR_MIP_TOOLS", [this]( wxAuiToolBar *ptb, const char *strId) -> wxControl * {
    if( strcmp( strId, "ID_EDIT_MIP_SWITCH_DISTANCE") == 0) {
      wxTextCtrl *pte = new wxTextCtrl( ptb, EdCommandId( strId), "", wxDefaultPosition,
                                        ptb->FromDIP( wxSize( 64, -1)), wxTE_PROCESS_ENTER);
      m_pctrlEditMipSwitchDistance = new CEditMipSwitchDistance;
      m_pctrlEditMipSwitchDistance->Attach( pte);
      return pte;
    }
    return NULL;
  });
  m_wndProjections = EdLoadToolBar( this, "IDR_PROJECTIONS");
  m_wndSettingsAndUtility = EdLoadToolBar( this, "IDR_SETTINGS_AND_UTILITY");
  m_wndShadowsAndTexture = EdLoadToolBar( this, "IDR_SHADOWS_AND_TEXTURE");
  m_wndSelectEntity = EdLoadToolBar( this, "IDR_SELECT_ENTITY");
  m_wndViewTools = EdLoadToolBar( this, "IDR_VIEW_TOOLS");
  m_wndViewTools2 = EdLoadToolBar( this, "IDR_VIEW_TOOLS2");
  AddBar( m_mgr, m_wndToolBar, "File tools", 0);
  AddBar( m_mgr, m_wndWorkTools, "Work tools", 0);
  AddBar( m_mgr, m_wndProjections, "Projections", 0);
  AddBar( m_mgr, m_wndSettingsAndUtility, "Settings and utility", 0);
  AddBar( m_mgr, m_wndShadowsAndTexture, "Shadows and texture", 1);
  AddBar( m_mgr, m_wndSelectEntity, "Select entity", 1);
  AddBar( m_mgr, m_wndViewTools, "View tools", 1);
  AddBar( m_mgr, m_wndViewTools2, "View tools 2", 1);
  AddBar( m_mgr, m_wndCSGTools, "CSG tools", 2);
  AddBar( m_mgr, m_wndMipTools, "Mip tools", 2);

  // the browser on the left, the entity properties on the right
  m_Browser.Create( this);
  m_mgr.AddPane( &m_Browser, wxAuiPaneInfo().Name( "browser").Caption( "Browser").Left()
    .BestSize( FromDIP( wxSize( 240, 500))).MinSize( FromDIP( wxSize( 160, 200))));
  m_fnLastVirtualTree = CTString( CStringA(pApp->GetProfileString("World editor",
    "Last virtual tree", "VirtualTrees\\BasicVirtualTree.vrt")));
  if( m_fnLastVirtualTree != "")
  {
    try
    {
      m_Browser.LoadVirtualTree_t( m_fnLastVirtualTree, NULL);
    }
    catch (const char *strError)
    {
      (void) strError;
      CTString strMessage;
      strMessage.PrintF("Error reading virtual tree file:\n%s.\n\nSwitching to empty virtual tree.", (const char *)m_fnLastVirtualTree);
      EdMessageBox(EdWx(strMessage), wxOK|wxICON_ERROR);
      m_Browser.m_VirtualTree.MakeRoot();
      m_Browser.OnUpdateVirtualTreeControl();
    }
  }
  m_PropertyComboBar.Create( this);
  m_mgr.AddPane( &m_PropertyComboBar, wxAuiPaneInfo().Name( "properties").Caption( "Entity properties").Right()
    .BestSize( FromDIP( wxSize( 260, 200))).MinSize( FromDIP( wxSize( 200, 120))));

  // the status bar: the status line, the editing mode's icon and name, the grid,
  // the position
  wxStatusBar *psb = CreateStatusBar( 5);
  const int aiWidths[] = { -1, FromDIP( 32), FromDIP( 170), FromDIP( 120), FromDIP( 200)};
  psb->SetStatusWidths( 5, aiWidths);
  m_wndStatusBar.sb_psb = psb;

  GET_COLOR_FROM_INI( 0, "00");
  GET_COLOR_FROM_INI( 1, "01");
  GET_COLOR_FROM_INI( 2, "02");
  GET_COLOR_FROM_INI( 3, "03");
  GET_COLOR_FROM_INI( 4, "04");
  GET_COLOR_FROM_INI( 5, "05");
  GET_COLOR_FROM_INI( 6, "06");
  GET_COLOR_FROM_INI( 7, "07");
  GET_COLOR_FROM_INI( 8, "08");
  GET_COLOR_FROM_INI( 9, "09");
  GET_COLOR_FROM_INI(10, "10");
  GET_COLOR_FROM_INI(11, "11");
  GET_COLOR_FROM_INI(12, "12");
  GET_COLOR_FROM_INI(13, "13");
  GET_COLOR_FROM_INI(14, "14");
  GET_COLOR_FROM_INI(15, "15");
  GET_COLOR_FROM_INI(16, "16");
  GET_COLOR_FROM_INI(17, "17");
  GET_COLOR_FROM_INI(18, "18");
  GET_COLOR_FROM_INI(19, "19");
  GET_COLOR_FROM_INI(20, "20");
  GET_COLOR_FROM_INI(21, "21");
  GET_COLOR_FROM_INI(22, "22");
  GET_COLOR_FROM_INI(23, "23");
  GET_COLOR_FROM_INI(24, "24");
  GET_COLOR_FROM_INI(25, "25");
  GET_COLOR_FROM_INI(26, "26");
  GET_COLOR_FROM_INI(27, "27");
  GET_COLOR_FROM_INI(28, "28");
  GET_COLOR_FROM_INI(29, "29");
  GET_COLOR_FROM_INI(30, "30");
  GET_COLOR_FROM_INI(31, "31");

  // set distance for brush vertex selecting
  PIX pixResolutionWidth = wxSystemSettings::GetMetric( wxSYS_SCREEN_X);
  _pixDeltaAroundVertex = pixResolutionWidth/128;

  m_pmbNone = wxXmlResource::Get()->LoadMenuBar( "IDR_MAINFRAME");
  m_pmbDocument = wxXmlResource::Get()->LoadMenuBar( "IDR_WEDTYPE");
  // the recent worlds in both File menus
  m_rfRecent.AttachMenuBar( m_pmbNone);
  m_rfRecent.AttachMenuBar( m_pmbDocument);
  UpdateMenuAndShortcuts();

  // the saved layout of the bars
  const std::string strLayout = EdPrefsGetString( "Bar layout");
  m_mgr.Update();
  if( !strLayout.empty()) m_mgr.LoadPerspective( strLayout.c_str());

  // every command, wherever it came from, goes the MFC route
  Bind( wxEVT_MENU, &CMainFrame::OnRoute, this);
  Bind( wxEVT_TOOL, &CMainFrame::OnRoute, this);
  Bind( wxEVT_UPDATE_UI, &CMainFrame::OnRoute, this);
  Bind( wxEVT_CLOSE_WINDOW, &CMainFrame::OnCloseEvent, this);
  Bind( wxEVT_ACTIVATE_APP, [this]( wxActivateEvent &ev) { OnActivateApp( ev.GetActive()); ev.Skip(); });
  // keys for the views go through the old PreTranslateMessage first (MFC's dialog
  // bars kept theirs: the browser, the properties, the info sheet)
  Bind( wxEVT_CHAR_HOOK, [this]( wxKeyEvent &ev) {
    wxWindow *pwndFocus = wxWindow::FindFocus();
    if( dynamic_cast<CWorldEditorView *>( pwndFocus) == NULL && pwndFocus != this && pwndFocus != m_pNotebook) {
      ev.Skip();
      return;
    }
    EdMsg msg = EdMessageOf( ev);
    msg.message = ev.AltDown() && !ev.ControlDown() ? WM_SYSKEYDOWN : WM_KEYDOWN;
    // a view in fly mode takes its keys itself (and the engine's input gets them)
    CWorldEditorView *pViewFocus = dynamic_cast<CWorldEditorView *>( pwndFocus);
    if( pViewFocus != NULL && pViewFocus->IsFlying()) {
      pViewFocus->FlyModeKey( &msg);
      ev.Skip();
      return;
    }
    // test play: the game has the keys
    if( _pInput->IsInputEnabled()) {
      ev.Skip();
      return;
    }
    if( !PreTranslateMessage( &msg)) ev.Skip();
  });
  // a double click where no world is open opens one
  m_pNotebook->Bind( wxEVT_AUINOTEBOOK_BG_DCLICK, [this]( wxAuiNotebookEvent &) { theApp.OnFileOpen(); });
  m_tmToolTip.Bind( wxEVT_TIMER, [this]( wxTimerEvent &) { OnTimer(); });
  m_pNotebook->Bind( wxEVT_AUINOTEBOOK_PAGE_CHANGED, [this]( wxAuiNotebookEvent &ev) {
    UpdateMenuAndShortcuts();
    if( CChildFrame *pChild = GetActiveFrame()) theApp.ActivateDocument( pChild->m_pDoc);
    ev.Skip();
  });
  m_pNotebook->Bind( wxEVT_AUINOTEBOOK_PAGE_CLOSE, [this]( wxAuiNotebookEvent &ev) {
    // the app closes the document (asking to save it), and its page with it
    ev.Veto();
    CChildFrame *pChild = dynamic_cast<CChildFrame *>( m_pNotebook->GetPage( ev.GetSelection()));
    if( pChild != NULL) {
      CWorldEditorDoc *pDoc = pChild->m_pDoc;
      CallAfter( [pDoc]() { theApp.CloseDocument( pDoc); });
    }
  });
}

void CMainFrame::OnRoute( wxEvent &ev)
{
  // a recent world: opened (and out of the list when it isn't there any more)
  if( ev.GetEventType() == wxEVT_MENU && CEdRecentFiles::IsRecentFile( ev.GetId())) {
    const CTFileName fnm = m_rfRecent.GetRecentFile( ev.GetId());
    if( fnm != "" && !theApp.OpenDocument( fnm)) m_rfRecent.RemoveRecentFile( fnm);
    return;
  }
  CChildFrame *pChild = GetActiveFrame();
  CWorldEditorView *pView = pChild != NULL ? pChild->GetActiveView() : NULL;
  CWorldEditorDoc *pDoc = pChild != NULL ? pChild->m_pDoc : NULL;
  if( !CEdCommandTarget::EdRoute( ev, { pView, pDoc, pChild, this, &theApp})) ev.Skip();
}

void CMainFrame::AddDocumentPage( CChildFrame *pChild)
{
  m_pNotebook->AddPage( pChild, EdWx( pChild->m_pDoc->GetTitle()), true);
  UpdateMenuAndShortcuts();
}

void CMainFrame::RemoveDocumentPage( CChildFrame *pChild)
{
  const int iPage = m_pNotebook->GetPageIndex( pChild);
  if( iPage != wxNOT_FOUND) m_pNotebook->DeletePage( iPage);
  UpdateMenuAndShortcuts();
}

void CMainFrame::ActivatePage( CChildFrame *pChild)
{
  const int iPage = m_pNotebook->GetPageIndex( pChild);
  if( iPage != wxNOT_FOUND) m_pNotebook->SetSelection( iPage);
}

CChildFrame *CMainFrame::GetActiveFrame(void)
{
  const int iPage = m_pNotebook->GetSelection();
  return iPage != wxNOT_FOUND ? dynamic_cast<CChildFrame *>( m_pNotebook->GetPage( iPage)) : NULL;
}

std::vector<CChildFrame *> CMainFrame::GetFrames(void)
{
  std::vector<CChildFrame *> apChildren;
  for( size_t i=0; i<m_pNotebook->GetPageCount(); i++) {
    if( CChildFrame *pChild = dynamic_cast<CChildFrame *>( m_pNotebook->GetPage( i))) apChildren.push_back( pChild);
  }
  return apChildren;
}

void CMainFrame::UpdatePageTitles(void)
{
  for( size_t i=0; i<m_pNotebook->GetPageCount(); i++) {
    CChildFrame *pChild = dynamic_cast<CChildFrame *>( m_pNotebook->GetPage( i));
    if( pChild == NULL) continue;
    const wxString strTitle = EdWx( pChild->m_pDoc->GetTitle()) + (pChild->m_pDoc->IsModified() ? " *" : "");
    if( m_pNotebook->GetPageText( i) != strTitle) m_pNotebook->SetPageText( i, strTitle);
  }
}

// the menu bar of whether a world is open; the frame takes the shortcuts with Ctrl
// or Alt (the bars' edits keep their keys), the views take them all
void CMainFrame::UpdateMenuAndShortcuts(void)
{
  wxMenuBar *pmb = GetActiveFrame() != NULL ? m_pmbDocument : m_pmbNone;
  if( pmb != NULL && GetMenuBar() != pmb) SetMenuBar( pmb);
  if( GetActiveFrame() != NULL) EdLoadAccelerators( this, { "IDR_MAINFRAME", "IDR_WEDTYPE"}, EAK_COMMANDS);
  else                          EdLoadAccelerators( this, "IDR_MAINFRAME", EAK_COMMANDS);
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

void CMainFrame::SetToolImage( wxAuiToolBar *ptb, int iTool, const char *strIDR, int iImage)
{
  if( ptb == NULL || iTool >= (int)ptb->GetToolCount()) return;
  // only when it changes (update handlers call this all the time)
  wxAuiToolBarItem *pti = ptb->FindToolByIndex( iTool);
  if( pti == NULL || pti->GetUserData() == iImage+1) return;
  pti->SetUserData( iImage+1);
  pti->SetBitmap( EdLoadBitmap( wxString::Format( "memory:WorldEditor/%s_%d.png", strIDR, iImage)));
  ptb->Refresh( false);
}

void CMainFrame::ToggleBar( wxWindow *pwnd)
{
  ShowPane( pwnd, !IsBarShown( pwnd));
}

CMainFrame::~CMainFrame()
{
  // info frame window will be destroyed trough auto destroy object mechanism

  theApp.WriteProfileString("World editor", "Last virtual tree", CString(m_fnLastVirtualTree));
  // the worlds go before the windows they use (however the frame was closed)
  while( !theApp.m_apDocuments.empty()) theApp.CloseDocument( theApp.m_apDocuments.back(), FALSE);
  theApp.m_pMainWnd = NULL;
  m_mgr.UnInit();
  // the menu bar not shown is this frame's to delete
  if( GetMenuBar() != m_pmbNone) delete m_pmbNone;
  if( GetMenuBar() != m_pmbDocument) delete m_pmbDocument;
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
void CMainFrame::OnViewPropertyCombo() { ToggleBar( &m_PropertyComboBar); }
void CMainFrame::OnUpdateViewPropertyCombo(EdCmdUI* pCmdUI) { pCmdUI->SetCheck( IsBarShown( &m_PropertyComboBar)); }
void CMainFrame::OnViewBrowser() { ToggleBar( &m_Browser); }
void CMainFrame::OnUpdateViewBrowser(EdCmdUI* pCmdUI) { pCmdUI->SetCheck( IsBarShown( &m_Browser)); }

void CMainFrame::OnVirtualTree()
{
  if( m_Browser.m_TreeCtrl->m_bIsOpen)
  {
    m_Browser.m_TreeCtrl->CloseTreeCtrl();
  }
  else
  {
    m_Browser.m_TreeCtrl->OpenTreeCtrl();
  }
  m_Browser.m_TreeCtrl->SetFocus();
}

void CMainFrame::OnCloseEvent( wxCloseEvent &ev)
{
  if( ev.CanVeto() && !theApp.SaveAllModified()) {
    ev.Veto();
    return;
  }
  OnClose();
  m_Browser.CloseSelectedDirectory();
  Destroy();
}

void CMainFrame::OnClose()
{
  EdPrefsSetString( "Bar layout", std::string( m_mgr.SavePerspective().utf8_str()));

  // save custom picker colors to registry
  SET_COLOR_TO_INI( 0, "00");
  SET_COLOR_TO_INI( 1, "01");
  SET_COLOR_TO_INI( 2, "02");
  SET_COLOR_TO_INI( 3, "03");
  SET_COLOR_TO_INI( 4, "04");
  SET_COLOR_TO_INI( 5, "05");
  SET_COLOR_TO_INI( 6, "06");
  SET_COLOR_TO_INI( 7, "07");
  SET_COLOR_TO_INI( 8, "08");
  SET_COLOR_TO_INI( 9, "09");
  SET_COLOR_TO_INI(10, "10");
  SET_COLOR_TO_INI(11, "11");
  SET_COLOR_TO_INI(12, "12");
  SET_COLOR_TO_INI(13, "13");
  SET_COLOR_TO_INI(14, "14");
  SET_COLOR_TO_INI(15, "15");
  SET_COLOR_TO_INI(16, "16");
  SET_COLOR_TO_INI(17, "17");
  SET_COLOR_TO_INI(18, "18");
  SET_COLOR_TO_INI(19, "19");
  SET_COLOR_TO_INI(20, "20");
  SET_COLOR_TO_INI(21, "21");
  SET_COLOR_TO_INI(22, "22");
  SET_COLOR_TO_INI(23, "23");
  SET_COLOR_TO_INI(24, "24");
  SET_COLOR_TO_INI(25, "25");
  SET_COLOR_TO_INI(26, "26");
  SET_COLOR_TO_INI(27, "27");
  SET_COLOR_TO_INI(28, "28");
  SET_COLOR_TO_INI(29, "29");
  SET_COLOR_TO_INI(30, "30");
  SET_COLOR_TO_INI(31, "31");

}

void CMainFrame::CustomColorPicker( PIX pixX, PIX pixY)
{
  // calculate palette window's rectangle
  CRect rectWindow;
  rectWindow.left = pixX;
  rectWindow.top = pixY;
  rectWindow.right = rectWindow.left + 100;
  rectWindow.bottom = rectWindow.top + 200;

  COLOR colIntersectingColor;
  // obtain document
  CWorldEditorDoc *pDoc = theApp.GetDocument();
  // must not be null
  if( pDoc == NULL) return;
  // if polygon mode
  if( pDoc->m_iMode == POLYGON_MODE)
  {
    // polygon selection must contain selected polygons
    ASSERT(pDoc->m_selPolygonSelection.Count() != 0);
    // obtain intersecting color
    // for each of the selected polygons
    FOREACHINDYNAMICCONTAINER(pDoc->m_selPolygonSelection, CBrushPolygon, itbpo)
    {
      // if this is first polygon in dynamic container
      if( pDoc->m_selPolygonSelection.Pointer(0) == itbpo)
      {
        // it is, get color as one that others will compare with
        colIntersectingColor = itbpo->bpo_colColor;
      }
      else
      {
        // if selected polygon's color is not same as testing color
        if( colIntersectingColor != itbpo->bpo_colColor)
        {
          // set invalid color
          colIntersectingColor = MAX_ULONG;
          break;
        }
      }
    }
  }
  else if( pDoc->m_iMode == SECTOR_MODE)
  {
    // we must be in sector mode
    // sector selection must contain selected sectors
    ASSERT(pDoc->m_selSectorSelection.Count() != 0);
    // obtain intersecting color
    // for each of the selected sectors
    FOREACHINDYNAMICCONTAINER(pDoc->m_selSectorSelection, CBrushSector, itbsc)
    {
      // if this is first sector in dynamic container
      if( pDoc->m_selSectorSelection.Pointer(0) == itbsc)
      {
        // it is, get color as one that others will compare with
        colIntersectingColor = itbsc->bsc_colColor;
      }
      else
      {
        // if selected sector's color is not same as testing color
        if( colIntersectingColor != itbsc->bsc_colColor)
        {
          // set invalid color
          colIntersectingColor = MAX_ULONG;
          break;
        }
      }
    }
  }
  else
  {
    return;
  }

  INDEX iSelectedColor = -1;
  for( INDEX iColTab = 0; iColTab < 32; iColTab++)
  {
    if( colIntersectingColor == acol_ColorizePallete[ iColTab])
    {
      iSelectedColor = iColTab;
      break;
    }
  }

  _pcolColorToSet = NULL;
  // the palette pops up where it was asked to
  m_pColorPalette = CColorPaletteWnd::Popup( wxPoint( rectWindow.left, rectWindow.top), this);
  if( m_pColorPalette != NULL) m_pColorPalette->m_iSelectedColor = iSelectedColor;
}

BOOL CMainFrame::OnIdle(LONG lCount)
{
  // Call OnIdle() for info frame's property sheet
  if( m_pInfoFrame != NULL)
  {
    m_pInfoFrame->m_pInfoSheet->OnIdle( lCount);
  }
  // call on idle for combo boxes
  if( m_pCSGDesitnationCombo != NULL) m_pCSGDesitnationCombo->OnIdle( lCount);
  if( m_pTriangularisationCombo != NULL) m_pTriangularisationCombo->OnIdle( lCount);
  if( m_pctrlEditMipSwitchDistance != NULL) m_pctrlEditMipSwitchDistance->OnIdle( lCount);
  // call on idle for property combo bar
  m_PropertyComboBar.OnIdle( lCount);
  UpdatePageTitles();
  return TRUE;
}

/*
 * toggles info window
 */
void CMainFrame::ToggleInfoWindow(void)
{
  // toggle info state
  OnViewInfowindow();
}

/*
 * shows info window
 */
void CMainFrame::ShowInfoWindow()
{
  // if it doesn't exist or is not visible
  if( (m_pInfoFrame == NULL) || !IsBarShown( m_pInfoFrame))
  {
    // create it or toggle info state (to visible)
    OnViewInfowindow();
  }
}

/*
 * reset info window pos
 */
void CMainFrame::ResetInfoWindowPos()
{
  // it floats at the lower left of the screen
  if( m_pInfoFrame == NULL || !IsBarShown( m_pInfoFrame)) return;
  wxAuiPaneInfo &pane = m_mgr.GetPane( m_pInfoFrame);
  const wxSize sz = m_pInfoFrame->GetBestSize();
  pane.Float().FloatingPosition( 0, wxSystemSettings::GetMetric( wxSYS_SCREEN_Y)-sz.y);
  m_mgr.Update();
}

/*
 * hides info window
 */
void CMainFrame::HideInfoWindow()
{
  // if it exist and is visible
  if( (m_pInfoFrame != NULL) && IsBarShown( m_pInfoFrame))
  {
    // toggle info state (to hidden)
    OnViewInfowindow();
  }
}

void CMainFrame::OnViewInfowindow()
{
  // the first time, the info sheet's pane, floating
  if( m_pInfoFrame == NULL)
  {
    m_pInfoFrame = new CInfoFrame( this);
    m_mgr.AddPane( m_pInfoFrame, wxAuiPaneInfo().Name( "info").Caption( "Tools info").Float()
      .FloatingSize( m_pInfoFrame->GetBestSize()+FromDIP( wxSize( 8, 32))).Hide());
  }
  const BOOL bShow = !IsBarShown( m_pInfoFrame);
  ShowPane( m_pInfoFrame, bShow);
  if( bShow) m_pInfoFrame->m_pInfoSheet->SetFocus();
}

void CMainFrame::OnUpdateViewInfowindow(EdCmdUI* pCmdUI)
{
  BOOL bInfoVisible = IsBarShown( m_pInfoFrame);
  pCmdUI->SetCheck( bInfoVisible);
}

void CMainFrame::ApplyTreeShortcut( INDEX iVDirBuffer, BOOL bCtrl)
{
  // if control key pressed
  if( bCtrl)
  {
    // remember current virtual directory into buffer
    INDEX iSubDirsCt;
    iSubDirsCt = m_Browser.GetSelectedDirectory( m_Browser.m_astrVTreeBuffer[iVDirBuffer]);
    m_Browser.m_aiSubDirectoriesCt[ iVDirBuffer] = iSubDirsCt;
    // mark that virtual tree has changed
    m_Browser.m_bVirtualTreeChanged = TRUE;
  }
  else
  {
    // get current directory
    CVirtualTreeNode *pVTN = m_Browser.GetSelectedDirectory();
    m_Browser.m_BrowseWindow->CloseDirectory( pVTN);
    // try to select directory
    INDEX iSubDirsCt;
    iSubDirsCt = m_Browser.m_aiSubDirectoriesCt[ iVDirBuffer];
    m_Browser.SelectVirtualDirectory( m_Browser.m_astrVTreeBuffer[iVDirBuffer], iSubDirsCt);
    // obtain newly selected directory
    pVTN = m_Browser.GetSelectedDirectory();
    // and open it
    m_Browser.m_BrowseWindow->OpenDirectory( pVTN);
  }
}

BOOL CMainFrame::PreTranslateMessage(MSG* pMsg)
{
  BOOL bAltPressed = (GetKeyState( VK_MENU)&0x8000) != 0;
  // alt is pressed (as a key of its own: the old Alt-F4 check)
  BOOL bAlt = pMsg->message==WM_SYSKEYDOWN;

	// if we caught key down message or alt key is pressed
  if( (pMsg->message==WM_KEYDOWN) || bAlt)
  {
    int iVirtKey = (int) pMsg->wParam;
    // if ctrl pressed
    BOOL bCtrl = (GetKeyState( VK_CONTROL)&0x8000) != 0;
    // if left shift pressed
    BOOL bShift = (GetKeyState( VK_SHIFT)&0x8000) != 0;

    // if alt+shift+S pressed, we want to engage "Spawn flags" entity property
    if( bShift && bAltPressed && (iVirtKey=='S') )
    {
      CPropertyComboBox *pPropertyCombo = &m_PropertyComboBar.m_PropertyComboBox;
      // for all members in properties combo box
      for( INDEX iMember = 0; iMember<pPropertyCombo->GetCount(); iMember++)
      {
        CPropertyID *ppidPropertyID = (CPropertyID *) pPropertyCombo->GetItemData( iMember);
        // if this is valid property
        if( (ppidPropertyID != NULL) && (ppidPropertyID->pid_strName == "Spawn flags (Alt+Shift+S)") )
        {
          // select spawn flags
          pPropertyCombo->SetCurSel( iMember);
          // update property controls (show/hide) depending upon property type
          pPropertyCombo->SelectProperty();
        }
      }
    }

    // if alt+shift+A pressed, we want to engage "Parent" entity property
    if( bShift && bAltPressed && (iVirtKey=='A') )
    {
      CPropertyComboBox *pPropertyCombo = &m_PropertyComboBar.m_PropertyComboBox;
      // for all members in properties combo box
      for( INDEX iMember = 0; iMember<pPropertyCombo->GetCount(); iMember++)
      {
        CPropertyID *ppidPropertyID = (CPropertyID *) pPropertyCombo->GetItemData( iMember);
        // if this is valid property
        if( (ppidPropertyID != NULL) && (ppidPropertyID->pid_strName == "Parent (Alt+Shift+A)") )
        {
          // select spawn flags
          pPropertyCombo->SetCurSel( iMember);
          // update property controls (show/hide) depending upon property type
          pPropertyCombo->SelectProperty();
        }
      }
    }

    // if shift pressed, we want to engage entity property shortcut
    if( bShift && !bAltPressed)
    {
      CPropertyComboBox *pPropertyCombo = &m_PropertyComboBar.m_PropertyComboBox;
      // for all members in properties combo box
      for( INDEX iMember = 0; iMember<pPropertyCombo->GetCount(); iMember++)
      {
        CPropertyID *ppidPropertyID = (CPropertyID *) pPropertyCombo->GetItemData( iMember);
        // if this is valid property
        if( ppidPropertyID != NULL)
        {
          // if virtual key-code is same as shortcut for observing property
          if( iVirtKey == ppidPropertyID->pid_chrShortcutKey)
          {
            // select observing entity property
            pPropertyCombo->SetCurSel( iMember);
            // update property controls (show/hide) depending upon property type
            pPropertyCombo->SelectProperty();
          }
        }
      }
    }
    else if( (iVirtKey == 'Q') && !bAltPressed)
    {
      ToggleInfoWindow();
    }
    else
    {
      // remap key ID to number 0-9
      INDEX iNum=-1;
      if( iVirtKey == '0') iNum = 9;
      else                 iNum = iVirtKey-'1';
      if( (iNum>=0) && (iNum<=9) && !bAlt)
      {
        CWorldEditorDoc *pDoc = theApp.GetDocument();
        if( pDoc != NULL && pDoc->GetEditingMode()==TERRAIN_MODE)
        {
          FLOAT fCurrentTime = _pTimer->GetRealTimeTick();
          if(_fLastNumKeyDownTime==-1)
          {
            _fLastNumKeyDownTime = fCurrentTime;
            return TRUE;
          }
          else if( fCurrentTime-_fLastNumKeyDownTime>BRUSH_PRESSURE_DELAY)
          {
            _fLastNumKeyDownTime = -2;
            ApplyTreeShortcut( iNum, bCtrl);
            return TRUE;
          }
        }
        else
        {
          _fLastNumKeyDownTime = -2;
          ApplyTreeShortcut( iNum, bCtrl);
          return TRUE;
        }
      }
    }
  }
  if( pMsg->message==WM_KEYUP)
  {
    // remap key ID to number 0-9
    INDEX iNum=-1;
    int iVirtKey = (int) pMsg->wParam;
    if( iVirtKey == '0') iNum = 9;
    else                 iNum = iVirtKey-'1';
    if( (iNum>=0) && (iNum<=9) && !bAlt)
    {
      CWorldEditorDoc *pDoc = theApp.GetDocument();
      if( pDoc != NULL && pDoc->GetEditingMode()==TERRAIN_MODE)
      {
        FLOAT fCurrentTime = _pTimer->GetRealTimeTick();
        if( fCurrentTime-_fLastNumKeyDownTime<BRUSH_PRESSURE_DELAY)
        {
          if( fCurrentTime-_fLastTimePressureApplied<BRUSH_PRESSURE_SUB_DELAY)
          {
            INDEX iTens=floor((theApp.m_fTerrainBrushPressure-1.0f)/1024.0f*10.0f+0.5f);
            if(iNum==9) iNum=-1;
            INDEX iResult=(iTens*10+iNum+1)%100;
            theApp.m_fTerrainBrushPressure=(iResult)/100.0f*1024.0f+1;
            _fLastTimePressureApplied=-1.0f;
          }
          else
          {
            theApp.m_fTerrainBrushPressure=(iNum+1)*10/100.0f*1024.0f+1;
            _fLastTimePressureApplied=fCurrentTime;
          }
          theApp.m_ctTerrainPageCanvas.MarkChanged();
        }
      }
    }
    _fLastNumKeyDownTime = -1;
  }

  return FALSE;
}

void CMainFrame::OnViewCsgtools()
{
  ToggleBar( m_wndCSGTools);
}

void CMainFrame::OnUpdateViewCsgtools(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck( IsBarShown( m_wndCSGTools));
}

void CMainFrame::OnViewProjectionsBar()
{
  ToggleBar( m_wndProjections);
}

void CMainFrame::OnUpdateViewProjectionsBar(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck( IsBarShown( m_wndProjections));
}

void CMainFrame::OnViewWorkBar()
{
  ToggleBar( m_wndWorkTools);
}

void CMainFrame::OnUpdateViewWorkBar(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck( IsBarShown( m_wndWorkTools));
}

void CMainFrame::OnViewMipToolsBar()
{
  ToggleBar( m_wndMipTools);
}

void CMainFrame::OnUpdateViewMipToolsBar(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck( IsBarShown( m_wndMipTools));
}

void CMainFrame::OnActivateApp(BOOL bActive)
{
  // if application is activated right now
  if( bActive)
  {
    // refresh the browser and all of the application's documents
    m_Browser.Refresh( false);
    theApp.RefreshAllDocuments();
  }
}

void CMainFrame::OnCreateTexture()
{
  // call create texture dialog
  _EngineGUI.CreateTexture();
}

void CMainFrame::StartApplication( CTString strApplicationToRun)
{
  // the other tools are beside this one ("Modeler.exe" is the Modeler there)
  wxFileName fnmExe( wxStandardPaths::Get().GetExecutablePath());
  fnmExe.SetName( EdWx( CTFileName(strApplicationToRun).FileName()));
  if( !wxFileExists( fnmExe.GetFullPath()) || wxExecute( "\"" + fnmExe.GetFullPath() + "\"", wxEXEC_ASYNC) == 0)
  {
    WarningMessage( "WorldEditor was unable to run \"%s\"", (const char *)fnmExe.GetFullPath().utf8_str());
  }
}

void CMainFrame::OnCallModeler()
{
  StartApplication( "Modeler.exe");
}


void CMainFrame::OnCallTexmaker()
{
  StartApplication( "TexMaker.exe");
}


void CMainFrame::OnViewSettingsAndUtilityBar()
{
  ToggleBar( m_wndSettingsAndUtility);
}

void CMainFrame::OnUpdateViewSettingsAndUtilityBar(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck( IsBarShown( m_wndSettingsAndUtility));
}

void CMainFrame::OnViewShadowsAndTextureBar()
{
  ToggleBar( m_wndShadowsAndTexture);
}

void CMainFrame::OnUpdateViewShadowsAndTextureBar(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck( IsBarShown( m_wndShadowsAndTexture));
}

void CMainFrame::OnViewSelectEntityBar()
{
  ToggleBar( m_wndSelectEntity);
}

void CMainFrame::OnUpdateViewSelectEntityBar(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck( IsBarShown( m_wndSelectEntity));
}

void CMainFrame::OnViewViewToolsBar()
{
  ToggleBar( m_wndViewTools);
}

void CMainFrame::OnUpdateViewViewToolsBar(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck( IsBarShown( m_wndViewTools));
}

void CMainFrame::OnViewViewToolsBar2()
{
  ToggleBar( m_wndViewTools2);
}

void CMainFrame::OnUpdateViewViewToolsBar2(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck( IsBarShown( m_wndViewTools2));
}

void CMainFrame::OnGameAudio()
{
  _pGameGUI->OnAudioQuality();
}

void CMainFrame::OnGameVideo()
{
  _pGameGUI->OnVideoQuality();
}

void CMainFrame::OnGamePlayer()
{
  _pGameGUI->OnPlayerSettings();
}

void CMainFrame::OnGameSelectPlayer()
{
  _pGameGUI->OnSelectPlayerAndControls();
}


void CMainFrame::OnShowTreeShortcuts()
{
  CDlgTreeShortcuts dlgTreeShortcuts;
  dlgTreeShortcuts.DoModal();

  _fLastNumKeyDownTime = -1;
  BOOL bCtrl = (GetKeyState( VK_CONTROL)&0x8000) != 0;
  if( dlgTreeShortcuts.m_iPressedShortcut != -1)
  {
    ApplyTreeShortcut( dlgTreeShortcuts.m_iPressedShortcut, bCtrl);
  }
}

#define ON_MENU_SHORTCUT( function, index) \
  void CMainFrame::function() { /*ApplyTreeShortcut( index, FALSE);*/ }
#define ON_STORE_MENU_SHORTCUT( function, index) \
  void CMainFrame::function() { /*ApplyTreeShortcut( index, TRUE);*/ }

ON_MENU_SHORTCUT( OnMenuShortcut01, 0);
ON_STORE_MENU_SHORTCUT( OnStoreMenuShortcut01, 0);
ON_MENU_SHORTCUT( OnMenuShortcut02, 1);
ON_STORE_MENU_SHORTCUT( OnStoreMenuShortcut02, 1);
ON_MENU_SHORTCUT( OnMenuShortcut03, 2);
ON_STORE_MENU_SHORTCUT( OnStoreMenuShortcut03, 2);
ON_MENU_SHORTCUT( OnMenuShortcut04, 3);
ON_STORE_MENU_SHORTCUT( OnStoreMenuShortcut04, 3);
ON_MENU_SHORTCUT( OnMenuShortcut05, 4);
ON_STORE_MENU_SHORTCUT( OnStoreMenuShortcut05, 4);
ON_MENU_SHORTCUT( OnMenuShortcut06, 5);
ON_STORE_MENU_SHORTCUT( OnStoreMenuShortcut06, 5);
ON_MENU_SHORTCUT( OnMenuShortcut07, 6);
ON_STORE_MENU_SHORTCUT( OnStoreMenuShortcut07, 6);
ON_MENU_SHORTCUT( OnMenuShortcut08, 7);
ON_STORE_MENU_SHORTCUT( OnStoreMenuShortcut08, 7);
ON_MENU_SHORTCUT( OnMenuShortcut09, 8);
ON_STORE_MENU_SHORTCUT( OnStoreMenuShortcut09, 8);
ON_MENU_SHORTCUT( OnMenuShortcut10, 9);
ON_STORE_MENU_SHORTCUT( OnStoreMenuShortcut10, 9);

void CMainFrame::OnConsole()
{
  _pGameGUI->OnInvokeConsole();
}


void CMainFrame::OnToolRecreateTexture()
{
  CTFileName fnTextureToRecreate = _EngineGUI.BrowseTexture(
    CTString(""), KEY_NAME_CREATE_TEXTURE_DIR, "Browse texture to recreate");
  if( fnTextureToRecreate != "")
  {
    _EngineGUI.CreateTexture( fnTextureToRecreate);
  }
}

void CMainFrame::OnRecreateCurrentTexture()
{
  // there must be valid texture
  if( theApp.m_ptdActiveTexture == NULL) return;
  CTextureData *pTD = theApp.m_ptdActiveTexture;
  CTFileName fnTextureName = pTD->GetName();
  // call recreate texture dialog
  _EngineGUI.CreateTexture( fnTextureName);
  // try to
  CTextureData *ptdTextureToReload;
  try {
    // obtain texture
    ptdTextureToReload = _pTextureStock->Obtain_t( fnTextureName);
  }
  catch( const char *err_str) {
    EdMessageBox(EdWx(err_str), wxOK|wxICON_ERROR);
    return;
  }
  // reload the texture
  ptdTextureToReload->Reload();
  // release the texture
  _pTextureStock->Release( ptdTextureToReload);
  // refresh the browser
  if( m_Browser.m_BrowseWindow != NULL) m_Browser.m_BrowseWindow->Refresh();
  // obtain document
  CWorldEditorDoc *pDoc = theApp.GetDocument();
  if( pDoc != NULL)
  {
    // and refresh all views
    pDoc->UpdateAllViews( NULL);
  }
}

void CMainFrame::OnLightAnimation()
{
  CDlgLightAnimationEditor dlgEditLightAnimation;
  dlgEditLightAnimation.DoModal();
}

// character matrix
static char achrToolTip[ 256*82+1];

void CMainFrame::ManualToolTipOn( PIX pixManualX, PIX pixManualY)
{
  CCustomToolTip &ctt = theApp.m_cttToolTips;
  ctt.cct_pCallback( ctt.cct_pThis, achrToolTip);
  //ASSERT( CTString(achrToolTip) != "");
  if( CTString(achrToolTip) == "") return;

  m_pwndToolTip = new CToolTipWnd( this);
  m_pwndToolTip->m_strText = achrToolTip;
  m_pwndToolTip->m_bManualControl = TRUE;
  m_pwndToolTip->m_pixManualX = pixManualX;
  m_pwndToolTip->m_pixManualY = pixManualY;
  m_pwndToolTip->SetupWindowSizeAndPosition();
  m_pwndToolTip->Show();
}

void CMainFrame::ManualToolTipUpdate( void)
{
  CCustomToolTip &ctt = theApp.m_cttToolTips;
  ctt.cct_pCallback( ctt.cct_pThis, achrToolTip);
  ASSERT( CTString(achrToolTip) != "");
  if( CTString(achrToolTip) == "") return;
  
  if( m_pwndToolTip == NULL) return;

  m_pwndToolTip->m_strText = achrToolTip;
  m_pwndToolTip->ManualUpdate();
}

// the tooltip timer (CCustomToolTip::MouseMoveNotify starts it): if the mouse is
// still over the window that asked, its tooltip shows
void CMainFrame::OnTimer(void)
{
  CCustomToolTip &ctt = theApp.m_cttToolTips;
  if( m_pwndToolTip != NULL) return;
  wxPoint ptMouseUnused;
  wxWindow *pwndUnderMouse = wxFindWindowAtPointer( ptMouseUnused);
  BOOL bOverCaller = FALSE;
  for( wxWindow *pwnd = pwndUnderMouse; pwnd != NULL; pwnd = pwnd->GetParent()) {
    if( pwnd == ctt.cct_hwndCaller) bOverCaller = TRUE;
  }
  // if game is on, disable tool tips
  if( !bOverCaller || _pInput->IsInputEnabled()) return;
  ctt.cct_pCallback( ctt.cct_pThis, achrToolTip);
  if( CTString(achrToolTip) == "") return;
  m_pwndToolTip = new CToolTipWnd( this);
  m_pwndToolTip->m_strText = achrToolTip;
  m_pwndToolTip->m_bManualControl = FALSE;
  m_pwndToolTip->SetupWindowSizeAndPosition();
  m_pwndToolTip->Show();
}



void CMainFrame::OnHelpFinder() 
{
  CWorldEditorDoc *pDoc = theApp.GetDocument();
  // must not be null
  if( pDoc != NULL) 
  {
    // if entity mode
    if( pDoc->m_iMode == ENTITY_MODE)
    {
      // if only one entity selected
      if( pDoc->m_selEntitySelection.Count() == 1)
      {
        CEntity *pen = pDoc->m_selEntitySelection.GetFirstInSelection();  
        CTFileName fnecl = pen->GetClass()->GetName();
        theApp.DisplayHelp(fnecl, 0, 0);
        return;
      }
    }
  }
  // the game's own default help, else the editor's book
  if( FileExists( CTFILENAME("Help\\SeriousEditorDefault.hlk"))) {
    theApp.DisplayHelp(CTFILENAME("Help\\SeriousEditorDefault.hlk"), 0, 0);
  } else if( !EdShowHelpBook( WED_HELP_BOOK)) {
    WarningMessage( "No help available.");
  }
}

void CMainFrame::SetStatusBarMessage( CTString strMessage, INDEX iPane, FLOAT fTime)
{
  // obtain stop time
  m_wndStatusBar.SetPaneText( iPane, CString(strMessage), TRUE);
  FLOAT tmNow = _pTimer->GetHighPrecisionTimer().GetSeconds();
  theApp.m_tmStartStatusLineInfo=tmNow + fTime;
}

// what MFC's CDocument did: save (as) and close the active world
void CMainFrame::OnFileSave()
{
  CChildFrame *pChild = GetActiveFrame();
  if( pChild == NULL) return;
  if( pChild->m_pDoc->GetPathName() == "") { OnFileSaveAs(); return; }
  pChild->m_pDoc->DoFileSave();
  UpdatePageTitles();
}

void CMainFrame::OnFileSaveAs()
{
  CChildFrame *pChild = GetActiveFrame();
  if( pChild == NULL) return;
  CWorldEditorDoc *pDoc = pChild->m_pDoc;
  CTFileName fnm = _EngineGUI.FileRequester( "Save world as", FILTER_WLD FILTER_END, "Save world directory",
    pDoc->GetPathName().FileDir(), pDoc->GetPathName(), NULL, FALSE);
  if( fnm == "") return;
  if( fnm.FileExt() == "") fnm += ".wld";
  if( pDoc->OnSaveDocument( fnm)) {
    pDoc->SetPathName( fnm);
    m_rfRecent.AddRecentFile( fnm);
  }
  UpdatePageTitles();
}

void CMainFrame::OnFileClose()
{
  CChildFrame *pChild = GetActiveFrame();
  if( pChild != NULL) theApp.CloseDocument( pChild->m_pDoc);
}

void CMainFrame::OnUpdateHasDocument(EdCmdUI* pCmdUI)
{
  pCmdUI->Enable( GetActiveFrame() != NULL);
}
