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

#ifndef SE_INCL_SKA_MAINFRM_H
#define SE_INCL_SKA_MAINFRM_H

// The main window: the documents' views as pages, the tree bar on the left, the log
// at the bottom and the three toolbars, all AUI panes.
class CMainFrame : public wxFrame, public CEdCommandTarget
{
public:
  CMainFrame();
  virtual ~CMainFrame();

  wxAuiManager m_mgr;
  wxAuiNotebook *m_pNotebook;
  void AddDocumentPage(wxWindow *pwndView, CEdDocument *pDoc);
  void RemoveDocumentPage(wxWindow *pwndView);
  wxWindow *GetActivePage(void);
  // the page's title follows its document's name and modified state
  void UpdatePageTitles(void);

  wxStatusBar *m_wndStatusBar;
  void SetPaneText(int iPane, const char *strText);
  wxAuiToolBar *m_wndToolBar;
  wxAuiToolBar *m_wndNavigationToolBar;
  wxAuiToolBar *m_wndToolBarManage;
  // edit control for model instance stretch
  wxTextCtrl *m_ctrlMIStretch;
  // the log: its panel and its list
  wxWindow *m_pdlgErrorList;
  wxListCtrl *m_plcErrorList;

  BOOL IsBarShown(wxWindow *pwnd);
  void ShowPane(wxWindow *pwnd, BOOL bShow);
  CTString CreateTexture();

protected:
  // the menu bars with and without a document
  wxMenuBar *m_pmbNone, *m_pmbDocument;
  void UpdateMenuAndShortcuts(void);
  void OnRoute(wxEvent &ev);
  void OnClose(wxCloseEvent &ev);

public:
	void OnViewTreeview();
	void OnUpdateViewTreeview(EdCmdUI* pCmdUI);
	void OnViewToolbar();
	void OnUpdateViewToolbar(EdCmdUI* pCmdUI);
	void OnViewStatusBar();
	void OnUpdateViewStatusBar(EdCmdUI* pCmdUI);
	void OnFileCreateTexture();
	void OnBtClose();
	void OnBtClear();
	void OnViewErrorlist();
	void OnUpdateViewErrorlist(EdCmdUI* pCmdUI);
	void OnFileClose();
	void OnUpdateHasDocument(EdCmdUI* pCmdUI);
	void OnAppExit();
	ED_DECLARE_COMMANDS()
};

#endif  /* include-once check. */
