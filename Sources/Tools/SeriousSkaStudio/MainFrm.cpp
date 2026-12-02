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
#include "SeriousSkaStudio.h"

BOOL _bApplicationActive = TRUE;

ED_BEGIN_COMMANDS(CMainFrame)
	ED_COMMAND(ID_VIEW_TREEVIEW, OnViewTreeview)
	ED_UPDATE(ID_VIEW_TREEVIEW, OnUpdateViewTreeview)
	ED_COMMAND(ID_VIEW_TOOLBAR, OnViewToolbar)
	ED_UPDATE(ID_VIEW_TOOLBAR, OnUpdateViewToolbar)
	ED_COMMAND(ID_VIEW_STATUS_BAR, OnViewStatusBar)
	ED_UPDATE(ID_VIEW_STATUS_BAR, OnUpdateViewStatusBar)
	ED_COMMAND(ID_FILE_CREATE_TEXTURE, OnFileCreateTexture)
	ED_COMMAND(IDC_BT_CLOSE, OnBtClose)
	ED_COMMAND(IDC_BT_CLEAR, OnBtClear)
	ED_COMMAND(ID_VIEW_ERRORLIST, OnViewErrorlist)
	ED_UPDATE(ID_VIEW_ERRORLIST, OnUpdateViewErrorlist)
	ED_COMMAND(ID_FILE_CLOSE, OnFileClose)
	ED_UPDATE(ID_FILE_CLOSE, OnUpdateHasDocument)
	ED_COMMAND(ID_WINDOW_CLOSE, OnFileClose)
	ED_COMMAND(ID_APP_EXIT, OnAppExit)
ED_END_COMMANDS()

// a toolbar of the XRC as a pane of the top row
static void AddBar(wxAuiManager &mgr, wxAuiToolBar *ptb, const char *strName)
{
  if (ptb == NULL) return;
  mgr.AddPane(ptb, wxAuiPaneInfo().Name(strName).Caption(strName).ToolbarPane().Top().Row(0));
}

CMainFrame::CMainFrame()
  : wxFrame(NULL, wxID_ANY, "SeriousSkaStudio", wxDefaultPosition, wxSize(1280, 900))
{
  m_mgr.SetManagedWindow(this);
  m_pNotebook = new wxAuiNotebook(this, wxID_ANY, wxDefaultPosition, wxDefaultSize,
    wxAUI_NB_DEFAULT_STYLE|wxAUI_NB_CLOSE_ON_ACTIVE_TAB);
  m_mgr.AddPane(m_pNotebook, wxAuiPaneInfo().Name("documents").CenterPane());

  // the toolbars; the navigation bar's last tool is the model stretch's edit box
  m_ctrlMIStretch = NULL;
  m_wndToolBar = EdLoadToolBar(this, "IDR_MAINFRAME");
  m_wndNavigationToolBar = EdLoadToolBar(this, "IDR_NAVIGATION", [this](wxAuiToolBar *ptb, const char *strId) -> wxControl * {
    if (strcmp(strId, "ID_MI_STRETCH") == 0) {
      return m_ctrlMIStretch = new wxTextCtrl(ptb, EdCommandId(strId), "1", wxDefaultPosition,
                                              ptb->FromDIP(wxSize(40, -1)), wxTE_PROCESS_ENTER);
    }
    return NULL;
  });
  m_wndToolBarManage = EdLoadToolBar(this, "IDR_MANAGE");
  AddBar(m_mgr, m_wndToolBar, "Main");
  AddBar(m_mgr, m_wndNavigationToolBar, "Navigation");
  AddBar(m_mgr, m_wndToolBarManage, "Manage");

  // the tree bar and the log
  theApp.m_dlgBarTreeView = new CDlgBarTreeView(this);
  m_mgr.AddPane(theApp.m_dlgBarTreeView, wxAuiPaneInfo().Name("treeview").Caption("Tree view")
    .Left().Layer(1).BestSize(FromDIP(wxSize(300, 600))).MinSize(FromDIP(wxSize(200, 300))).CloseButton(true));
  m_pdlgErrorList = wxXmlResource::Get()->LoadPanel(this, "IDD_ERROR_LIST");
  m_plcErrorList = m_pdlgErrorList != NULL ? XRCCTRL(*m_pdlgErrorList, "IDC_LC_ERROR_LIST", wxListCtrl) : NULL;
  if (m_plcErrorList != NULL) {
    m_plcErrorList->InsertColumn(0, "Error");
    m_plcErrorList->SetSmallImages(CDlgBarTreeView::GetIcons());
    // the list fills the panel, the buttons beside it
    wxBoxSizer *pszButtons = new wxBoxSizer(wxVERTICAL);
    for (const char *strButton : {"IDC_BT_CLOSE", "IDC_BT_CLEAR"}) {
      if (wxWindow *pwnd = m_pdlgErrorList->FindWindow(strButton)) pszButtons->Add(pwnd, 0, wxEXPAND|wxBOTTOM, FromDIP(4));
    }
    wxBoxSizer *psz = new wxBoxSizer(wxHORIZONTAL);
    psz->Add(m_plcErrorList, 1, wxEXPAND|wxALL, FromDIP(4));
    psz->Add(pszButtons, 0, wxALL, FromDIP(4));
    m_pdlgErrorList->SetSizer(psz);
    EdBindCommands(m_pdlgErrorList);
  }
  if (m_pdlgErrorList != NULL) {
    m_mgr.AddPane(m_pdlgErrorList, wxAuiPaneInfo().Name("log").Caption("Log").Bottom()
      .BestSize(FromDIP(wxSize(600, 140))).CloseButton(true).Hide());
  }

  m_wndStatusBar = CreateStatusBar(2);
  const int aiWidths[] = { -2, -1};
  m_wndStatusBar->SetStatusWidths(2, aiWidths);

  m_pmbNone = wxXmlResource::Get()->LoadMenuBar("IDR_MAINFRAME");
  m_pmbDocument = wxXmlResource::Get()->LoadMenuBar("IDR_SERIOUTYPE");
  UpdateMenuAndShortcuts();

  // the saved layout of the bars
  const std::string strLayout = EdPrefsGetString("Bar layout");
  m_mgr.Update();
  if (!strLayout.empty()) m_mgr.LoadPerspective(strLayout.c_str());

  // every command, wherever it came from, goes the MFC route
  Bind(wxEVT_MENU, &CMainFrame::OnRoute, this);
  Bind(wxEVT_TOOL, &CMainFrame::OnRoute, this);
  Bind(wxEVT_BUTTON, &CMainFrame::OnRoute, this);
  Bind(wxEVT_UPDATE_UI, &CMainFrame::OnRoute, this);
  Bind(wxEVT_CLOSE_WINDOW, &CMainFrame::OnClose, this);
  Bind(wxEVT_ACTIVATE_APP, [](wxActivateEvent &ev) {
    _bApplicationActive = ev.GetActive();
    ev.Skip();
  });
  m_pNotebook->Bind(wxEVT_AUINOTEBOOK_PAGE_CHANGED, [this](wxAuiNotebookEvent &ev) {
    UpdateMenuAndShortcuts();
    // the tree shows the active document's model
    theApp.ReloadRootModelInstance();
    ev.Skip();
  });
  m_pNotebook->Bind(wxEVT_AUINOTEBOOK_PAGE_CLOSE, [this](wxAuiNotebookEvent &ev) {
    // the app closes the document (asking to save it), and its page with it
    ev.Veto();
    wxWindow *pwnd = m_pNotebook->GetPage(ev.GetSelection());
    for (CSeriousSkaStudioDoc *pDoc : theApp.m_apDocuments) {
      for (wxWindow *pwndView : pDoc->ed_apwndViews) {
        if (pwndView == pwnd) { CallAfter([pDoc]() { theApp.CloseDocument(pDoc); }); return; }
      }
    }
  });
}

CMainFrame::~CMainFrame()
{
  // the documents go before the windows they use (however the frame was closed)
  while (!theApp.m_apDocuments.empty()) theApp.CloseDocument(theApp.m_apDocuments.back(), FALSE);
  theApp.m_dlgBarTreeView = NULL;
  theApp.m_pMainWnd = NULL;
  m_mgr.UnInit();
  // the menu bar not shown is this frame's to delete
  if (GetMenuBar() != m_pmbNone) delete m_pmbNone;
  if (GetMenuBar() != m_pmbDocument) delete m_pmbDocument;
}

void CMainFrame::OnRoute(wxEvent &ev)
{
  CEdCommandTarget *pView = dynamic_cast<CEdCommandTarget *>(GetActivePage());
  CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  if (!CEdCommandTarget::EdRoute(ev, {pView, pDoc, this, &theApp})) ev.Skip();
}

void CMainFrame::AddDocumentPage(wxWindow *pwndView, CEdDocument *pDoc)
{
  m_pNotebook->AddPage(pwndView, EdWx(pDoc->GetTitle()), true);
  EdLoadAccelerators(pwndView, "IDR_MAINFRAME");
  UpdateMenuAndShortcuts();
}

void CMainFrame::RemoveDocumentPage(wxWindow *pwndView)
{
  const int iPage = m_pNotebook->GetPageIndex(pwndView);
  if (iPage != wxNOT_FOUND) m_pNotebook->DeletePage(iPage);
  UpdateMenuAndShortcuts();
}

wxWindow *CMainFrame::GetActivePage(void)
{
  const int iPage = m_pNotebook->GetSelection();
  return iPage != wxNOT_FOUND ? m_pNotebook->GetPage(iPage) : NULL;
}

void CMainFrame::UpdatePageTitles(void)
{
  for (size_t i = 0; i < m_pNotebook->GetPageCount(); i++) {
    CSeriousSkaStudioView *pView = dynamic_cast<CSeriousSkaStudioView *>(m_pNotebook->GetPage(i));
    if (pView == NULL) continue;
    CSeriousSkaStudioDoc *pDoc = pView->GetDocument();
    const wxString strTitle = EdWx(pDoc->GetTitle()) + (pDoc->m_bModelInstanceChanged ? " *" : "");
    if (m_pNotebook->GetPageText(i) != strTitle) m_pNotebook->SetPageText(i, strTitle);
  }
}

// the menu bar of whether a document is open; the frame takes the shortcuts with
// Ctrl or Alt (the tree and the edits keep their keys), the views take them all
void CMainFrame::UpdateMenuAndShortcuts(void)
{
  wxMenuBar *pmb = GetActivePage() != NULL ? m_pmbDocument : m_pmbNone;
  if (pmb != NULL && GetMenuBar() != pmb) SetMenuBar(pmb);
  EdLoadAccelerators(this, "IDR_MAINFRAME", EAK_COMMANDS);
}

void CMainFrame::SetPaneText(int iPane, const char *strText)
{
  if (m_wndStatusBar != NULL) m_wndStatusBar->SetStatusText(EdWx(strText), iPane);
}

BOOL CMainFrame::IsBarShown(wxWindow *pwnd)
{
  return pwnd != NULL && m_mgr.GetPane(pwnd).IsOk() && m_mgr.GetPane(pwnd).IsShown();
}

void CMainFrame::ShowPane(wxWindow *pwnd, BOOL bShow)
{
  if (pwnd == NULL || !m_mgr.GetPane(pwnd).IsOk()) return;
  if (m_mgr.GetPane(pwnd).IsShown() == (bShow != FALSE)) return;
  m_mgr.GetPane(pwnd).Show(bShow != FALSE);
  m_mgr.Update();
}

void CMainFrame::OnClose(wxCloseEvent &ev)
{
  // try to save all documents before closing them
  for (CSeriousSkaStudioDoc *pDoc : theApp.m_apDocuments) {
    if (ev.CanVeto() && !pDoc->BeforeDocumentClose()) {
      ev.Veto();
      return;
    }
  }
  EdPrefsSetString("Bar layout", std::string(m_mgr.SavePerspective().utf8_str()));
  Destroy();
}

// Show/hide treeview
void CMainFrame::OnViewTreeview()
{
  const BOOL bShow = !IsBarShown(theApp.m_dlgBarTreeView);
  ShowPane(theApp.m_dlgBarTreeView, bShow);
  if (bShow) theApp.m_dlgBarTreeView->m_TreeCtrl.SetFocus();
}
void CMainFrame::OnUpdateViewTreeview(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck(IsBarShown(theApp.m_dlgBarTreeView));
}

// Show/hide error dlg
void CMainFrame::OnViewErrorlist()
{
  theApp.ShowErrorDlg(!theApp.IsErrorDlgVisible());
}
void CMainFrame::OnUpdateViewErrorlist(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck(theApp.IsErrorDlgVisible());
}

// show/hide toolbars
void CMainFrame::OnViewToolbar()
{
  const BOOL bVisible = IsBarShown(m_wndToolBar) && IsBarShown(m_wndNavigationToolBar) && IsBarShown(m_wndToolBarManage);
  for (wxWindow *pwnd : {(wxWindow *)m_wndToolBar, (wxWindow *)m_wndNavigationToolBar, (wxWindow *)m_wndToolBarManage}) {
    if (pwnd != NULL && m_mgr.GetPane(pwnd).IsOk()) m_mgr.GetPane(pwnd).Show(!bVisible);
  }
  m_mgr.Update();
}
// MFC's frame did this itself
void CMainFrame::OnViewStatusBar()
{
  wxStatusBar *psb = GetStatusBar();
  psb->Show( !psb->IsShown());
  SendSizeEvent();
}
void CMainFrame::OnUpdateViewStatusBar(EdCmdUI* pCmdUI) { pCmdUI->SetCheck( GetStatusBar()->IsShown()); }

void CMainFrame::OnUpdateViewToolbar(EdCmdUI* pCmdUI)
{
  pCmdUI->SetCheck(IsBarShown(m_wndToolBar) && IsBarShown(m_wndNavigationToolBar) && IsBarShown(m_wndToolBarManage));
}

CTString CMainFrame::CreateTexture()
{
  // call create texture dialog
  CTFileName fnCreated = _EngineGUI.CreateTexture();
  return fnCreated;
}

void CMainFrame::OnFileCreateTexture()
{
  CreateTexture();
}

void CMainFrame::OnBtClose()
{
  theApp.ShowErrorDlg(FALSE);
}

void CMainFrame::OnBtClear()
{
  if (m_plcErrorList != NULL) m_plcErrorList->DeleteAllItems();
  OnBtClose();
}

void CMainFrame::OnFileClose()
{
  CSeriousSkaStudioDoc *pDoc = theApp.GetDocument();
  if (pDoc != NULL) theApp.CloseDocument(pDoc);
}

void CMainFrame::OnUpdateHasDocument(EdCmdUI* pCmdUI)
{
  pCmdUI->Enable(theApp.GetDocument() != NULL);
}

void CMainFrame::OnAppExit()
{
  Close();
}
