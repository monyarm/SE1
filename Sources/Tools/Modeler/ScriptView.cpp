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

CScriptView::CScriptView(wxWindow *pwndParent, CScriptDoc *pDoc)
  : wxStyledTextCtrl(pwndParent, wxID_ANY), m_pDoc(pDoc)
{
  pDoc->m_pView = this;
  pDoc->ed_apwndViews.push_back(this);
  StyleSetFont(wxSTC_STYLE_DEFAULT, wxFontInfo(10).Family(wxFONTFAMILY_TELETYPE));
  StyleClearAll();
  SetMarginWidth(1, 0);
  Bind(wxEVT_STC_SAVEPOINTLEFT, [this](wxStyledTextEvent &) { m_pDoc->SetModifiedFlag(TRUE); });
  Bind(wxEVT_STC_SAVEPOINTREACHED, [this](wxStyledTextEvent &) { m_pDoc->SetModifiedFlag(FALSE); });
}

ED_BEGIN_COMMANDS(CScriptView)
	ED_COMMAND(ID_SCRIPT_MAKE_MODEL, OnScriptMakeModel)
	ED_COMMAND(ID_SCRIPT_UPDATE_ANIMATIONS, OnScriptUpdateAnimations)
	ED_COMMAND(ID_SCRIPT_UPDATE_MIPMODELS, OnScriptUpdateMipmodels)
ED_END_COMMANDS()

// saves the script and builds its model anew (closing the open one), with the
// textures its .ini lists
void CScriptView::OnScriptMakeModel()
{
  CScriptDoc *pDoc = GetDocument();
  const CTFileName fnScriptName = pDoc->GetPathName();
  const CTFileName fnModelName = fnScriptName.FileDir() + fnScriptName.FileName() + ".mdl";
  pDoc->OnSaveDocument(fnScriptName);
  CModelerDoc *pmdOld = theApp.FindModelDocument(fnModelName);
  if (pmdOld != NULL && !theApp.CloseDocument(pmdOld)) return;

  CModelerDoc *pmd = new CModelerDoc;
  pmd->SetPathName(fnModelName);
  char strError[256];
  if (!pmd->CreateModelFromScriptFile(fnScriptName, strError)) {
    delete pmd;
    EdMessageBox(EdWx(strError), wxOK|wxICON_ERROR);
    return;
  }
  theApp.ShowModelDocument(pmd);
  pmd->m_emEditModel.edm_md.md_bPreparedForRendering = FALSE;
  pmd->SetModifiedFlag();
  try {
    pmd->m_emEditModel.CSerial::Load_t(fnScriptName.NoExt() + ".ini");
  } catch (const char *) {
    // no textures listed
  }
}

// the open model of this script's name
static CModelerView *ScriptModelView(CScriptDoc *pDoc)
{
  const CTFileName fnScriptName = pDoc->GetPathName();
  CModelerDoc *pmd = theApp.FindModelDocument(fnScriptName.FileDir() + fnScriptName.FileName() + ".mdl");
  return pmd != NULL ? pmd->GetFirstView() : NULL;
}

void CScriptView::OnScriptUpdateAnimations()
{
  CModelerView *pModelerView = ScriptModelView(GetDocument());
  if (pModelerView != NULL && pModelerView->UpdateAnimations()) theApp.m_pMainWnd->ActivateView(pModelerView);
}

void CScriptView::OnScriptUpdateMipmodels()
{
  CModelerView *pModelerView = ScriptModelView(GetDocument());
  if (pModelerView != NULL) {
    pModelerView->OnScriptUpdateMipmodels();
    theApp.m_pMainWnd->ActivateView(pModelerView);
  }
}
