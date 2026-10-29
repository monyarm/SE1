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
#include <Engine/Templates/Stock_CModelData.h>
#include <Engine/Templates/Stock_CTextureData.h>
#include <wx/filename.h>

extern void SE1Embed_Modeler(void);

ED_IMPLEMENT_APP(CModelerApp, "Modeler");

// the old "Modeler prefs" registry values, kept in the editor's preferences
#define INI_READ( strname, def)  strIni = theApp.GetProfileString( "Modeler prefs", strname, def)
#define GET_FLAG( var)           var = (strIni == "YES")
#define GET_COLOR( var)          sscanf( strIni, "%x", &var)
#define GET_INDEX( var)          sscanf( strIni, "%d", &var)
#define GET_FLOAT( var)          sscanf( strIni, "%f", &var)
#define SET_FLAG( var)           strIni = (var) ? "YES" : "NO"
#define SET_COLOR( var)          strIni.PrintF( "0X%08X", var)
#define SET_INDEX( var)          strIni.PrintF( "%d", var)
#define SET_FLOAT( var)          strIni.PrintF( "%f", var)
#define INI_WRITE( strname)      theApp.WriteProfileString( "Modeler prefs", strname, strIni)

BOOL GetFlagFromProfile( CTString strVarName, BOOL bDefault)
{
  return theApp.GetProfileString( "Modeler prefs", strVarName, bDefault ? "YES" : "NO") == "YES";
}

void SetFlagToProfile( CTString strVarName, BOOL bValue)
{
  theApp.WriteProfileString( "Modeler prefs", strVarName, bValue ? "YES" : "NO");
}

INDEX GetIndexFromProfile( CTString strVarName, INDEX iDefault)
{
  return theApp.GetProfileInt( "Modeler prefs", strVarName, iDefault);
}

void SetIndexToProfile( CTString strVarName, INDEX iValue)
{
  theApp.WriteProfileInt( "Modeler prefs", strVarName, iValue);
}

COLOR GetColorFromProfile( CTString strVarName, COLOR colDefault)
{
  const CTString strTemp = theApp.GetProfileString( "Modeler prefs", strVarName, CTString(0, "0x%08x", colDefault));
  COLOR colValue = colDefault;
  sscanf( strTemp, "%x", &colValue);
  return colValue;
}

void SetColorToProfile( CTString strVarName, COLOR colValue)
{
  theApp.WriteProfileString( "Modeler prefs", strVarName, CTString(0, "0x%08x", colValue));
}

ED_BEGIN_COMMANDS(CModelerApp)
	ED_COMMAND(ID_APP_ABOUT, OnAppAbout)
	ED_COMMAND(ID_FILE_NEW, OnFileNew)
	ED_COMMAND(ID_FILE_OPEN, OnFileOpen)
	ED_COMMAND(ID_FILE_PREFERENCES, OnFilePreferences)
ED_END_COMMANDS()

CBcgTexture::CBcgTexture()
{
  wt_TextureData = NULL;
}

CBcgTexture::~CBcgTexture()
{
}

CModelerApp::CModelerApp()
{
  m_bRefreshPatchPalette = FALSE;
  m_bFirstTimeStarted = FALSE;
  m_OnIdlePaused = FALSE;
  m_bChangeDisplayModeInProgress = FALSE;
  m_pLampModelData = NULL;
  m_LampModelObject = NULL;
  m_pFloorModelData = NULL;
  m_pFloorModelObject = NULL;
  m_pCollisionBoxModelData = NULL;
  m_pCollisionBoxModelObject = NULL;
  m_ptdCollisionBoxTexture = NULL;
  m_ptdLamp = NULL;
  m_ptdFloorTexture = NULL;
  m_pfntFont = NULL;
  m_iApi = GAT_OGL;
}

CModelerApp::~CModelerApp()
{
}

// the editor models (lamp, floor, collision box): an object with its texture
static void LoadEditorModel_t( const char *strModel, const char *strTexture,
  CModelData *&pmd, CModelObject *&pmo, CTextureData *&ptd)
{
  pmd = _pModelStock->Obtain_t( CTString(strModel));
  pmo = new CModelObject;
  pmo->SetData( pmd);
  pmo->SetAnim( 0);
  ptd = _pTextureStock->Obtain_t( CTString(strTexture));
  pmo->mo_toTexture.SetData( ptd);
}

static void ReleaseEditorModel( CModelData *&pmd, CModelObject *&pmo, CTextureData *&ptd)
{
  if( pmo != NULL) { delete pmo; pmo = NULL; }
  if( pmd != NULL) { _pModelStock->Release( pmd); pmd = NULL; }
  if( ptd != NULL) { _pTextureStock->Release( ptd); ptd = NULL; }
}

bool CModelerApp::EdInit(void)
{
  if( !EdLoadResources( SE1Embed_Modeler, "Modeler", "Modeler.xrc")) return false;
  _pShell->Execute( "include \"Scripts\\Modeler_startup.ini\"");
  m_iApi = GetProfileInt( "Display modes", "SED Gfx API", GAT_OGL);
  m_bFirstTimeStarted = GetProfileInt( "Modeler prefs", "Started before", 0) == 0;
  WriteProfileInt( "Modeler prefs", "Started before", 1);
  m_Preferences.ReadFromIniFile();

  CTString strIni;
  INDEX iWorkingTexturesCt = GetProfileInt( "Modeler prefs", "Modeler working textures count", -1);
  for( INDEX i=0; i<iWorkingTexturesCt; i++) {
    INI_READ( CTString(0, "Working texture %02d", i), "");
    if( strIni != "") AddModelerWorkingTexture( strIni);
  }
  INDEX iWorkingPatchesCt = GetProfileInt( "Modeler prefs", "Modeler working patches count", -1);
  for( INDEX i=0; i<iWorkingPatchesCt; i++) {
    INI_READ( CTString(0, "Working patch %02d", i), "");
    if( strIni != "") AddModelerWorkingPatch( strIni);
  }

  try {
    LoadEditorModel_t( "Models\\Editor\\Lamp.mdl", "Models\\Editor\\SpotLight.tex",
                       m_pLampModelData, m_LampModelObject, m_ptdLamp);
    LoadEditorModel_t( "Models\\Editor\\CollisionBox.mdl", "Models\\Editor\\CollisionBox.tex",
                       m_pCollisionBoxModelData, m_pCollisionBoxModelObject, m_ptdCollisionBoxTexture);
    LoadEditorModel_t( "Models\\Editor\\Floor.mdl", "Models\\Editor\\Floor.tex",
                       m_pFloorModelData, m_pFloorModelObject, m_ptdFloorTexture);
    _toSimpleModelShadow.SetData_t( CTString("Textures\\Effects\\Shadow\\SimpleModelShadow.tex"));
  } catch( const char *err_str) {
    // report it and carry on without them
    EdMessageBox( EdWx(err_str), wxOK|wxICON_ERROR);
    ReleaseEditorModel( m_pCollisionBoxModelData, m_pCollisionBoxModelObject, m_ptdCollisionBoxTexture);
    ReleaseEditorModel( m_pLampModelData, m_LampModelObject, m_ptdLamp);
    ReleaseEditorModel( m_pFloorModelData, m_pFloorModelObject, m_ptdFloorTexture);
  }
  m_pfntFont = _pfdDisplayFont;

  m_pMainWnd = new CMainFrame;
  SetTopWindow( m_pMainWnd);
  m_pMainWnd->m_StainsComboBox->Refresh();
  m_pMainWnd->Maximize( !ed_bSelfTest);
  m_pMainWnd->Show();
  Bind( wxEVT_IDLE, &CModelerApp::OnIdle, this);

  // the documents on the command line
  for( const std::string &strFile : EdFlagValues( "--open")) OpenDocument( CTString(strFile.c_str()));
  for( const std::string &strFile : EdFlagValues( "--create")) CreateNewDocument( CTString(strFile.c_str()));
  if( m_bFirstTimeStarted && !ed_bSelfTest) CallAfter( [this]() { OnFilePreferences(); });
  return true;
}

void CModelerApp::EdExit(void)
{
  m_Preferences.WriteToIniFile();
  WriteProfileInt( "Display modes", "SED Gfx API", m_iApi);
  while( !m_apmdDocuments.empty()) CloseDocument( m_apmdDocuments.back(), FALSE);
  while( !m_apsdScripts.empty()) CloseDocument( m_apsdScripts.back(), FALSE);
  ReleaseEditorModel( m_pLampModelData, m_LampModelObject, m_ptdLamp);
  ReleaseEditorModel( m_pCollisionBoxModelData, m_pCollisionBoxModelObject, m_ptdCollisionBoxTexture);
  ReleaseEditorModel( m_pFloorModelData, m_pFloorModelObject, m_ptdFloorTexture);
  FORDELETELIST( CBcgTexture, wt_ListNode, m_WorkingTextures, litTex) {
    _pTextureStock->Release( litTex->wt_TextureData);
    delete &litTex.Current();
  }
  FORDELETELIST( CWorkingPatch, wp_ListNode, m_WorkingPatches, litPatch) {
    _pTextureStock->Release( litPatch->wp_TextureData);
    delete &litPatch.Current();
  }
}

// --self-test: with a --open model, it is loaded and shown (the canvas test renders it)
int CModelerApp::EdSelfTest(void)
{
  const size_t ctAsked = EdFlagValues( "--open").size() + EdFlagValues( "--create").size();
  if( ctAsked != m_apmdDocuments.size() + m_apsdScripts.size()) {
    fprintf( stderr, "Modeler self-test: %d of %d documents opened\n",
             (int)(m_apmdDocuments.size() + m_apsdScripts.size()), (int)ctAsked);
    return 1;
  }
  INDEX iFailed = 0;
  for( CModelerDoc *pDoc : m_apmdDocuments) {
    const CModelData &md = pDoc->m_emEditModel.edm_md;
    printf( "Modeler self-test: %s, %d frames, %d animations, %d attachments, %d collision boxes\n",
            (const char *)pDoc->GetPathName(), md.md_FramesCt, md.GetAnimsCt(),
            pDoc->m_emEditModel.edm_aamAttachedModels.Count(), md.md_acbCollisionBox.Count());
    // saved and loaded again, the model is the same (only into a scratch --folder)
    if( !EdSelfTestCanWrite()) continue;
    try {
      const CTFileName fnmTemp = CTString( "Temp\\ModelerSelfTest.mdl");
      pDoc->m_emEditModel.Save_t( fnmTemp);
      CEditModel emLoaded;
      emLoaded.Load_t( fnmTemp);
      const CModelData &mdLoaded = emLoaded.edm_md;
      if( mdLoaded.md_FramesCt != md.md_FramesCt || mdLoaded.md_VerticesCt != md.md_VerticesCt
       || mdLoaded.md_MipCt != md.md_MipCt || mdLoaded.GetAnimsCt() != md.GetAnimsCt()) {
        fprintf( stderr, "Modeler self-test: %s differs after saving and loading it\n", (const char *)pDoc->GetPathName());
        iFailed++;
      }
    } catch( const char *strError) {
      fprintf( stderr, "Modeler self-test: %s\n", strError);
      iFailed++;
    }
  }
  return iFailed;
}

class CAboutDlg : public CEdDialog
{
public:
  CAboutDlg() : CEdDialog( "IDD_ABOUTBOX") {}
};

void CModelerApp::OnAppAbout()
{
	CAboutDlg aboutDlg;
	aboutDlg.DoModal();
}

static TIME timeLastTick=TIME(0);
extern BOOL _bApplicationActive;

// the engine's clock, then each model document's views and the main frame's bars
void CModelerApp::OnIdle(wxIdleEvent &ev)
{
  ev.Skip();
  if( _pTimer == NULL || m_pMainWnd == NULL) return;
  TIME timeCurrentTick = _pTimer->GetRealTimeTick();
  if( (timeCurrentTick > timeLastTick) && !m_OnIdlePaused)
  {
    _pTimer->SetCurrentTick( timeCurrentTick);
    timeLastTick = timeCurrentTick;
    for( CModelerDoc *pmdCurrent : m_apmdDocuments) pmdCurrent->OnIdle();
    m_pMainWnd->OnIdle( 0);
  }
  // animations keep the idle ticks coming while the app is active
  if( _bApplicationActive) ev.RequestMore();
}

CModelerDoc *CModelerApp::FindModelDocument( const CTFileName &fnm)
{
  for( CModelerDoc *pDoc : m_apmdDocuments) {
    if( pDoc->GetPathName() == fnm) return pDoc;
  }
  return NULL;
}

CModelerView *CModelerApp::ShowModelDocument( CModelerDoc *pDoc)
{
  m_apmdDocuments.push_back( pDoc);
  CModelerView *pView = new CModelerView( m_pMainWnd->m_pNotebook, pDoc);
  m_pMainWnd->AddDocumentPage( pView, pDoc);
  pView->OnInitialUpdate();
  return pView;
}

BOOL CModelerApp::CloseDocument( CEdDocument *pDoc, BOOL bAsk)
{
  if( bAsk && pDoc->IsModified()) {
    const int iAnswer = EdMessageBoxA( CTString(0, "Save changes to %s?", (const char *)pDoc->GetTitle()),
                                       "Modeler", MB_YESNOCANCEL|MB_ICONQUESTION);
    if( iAnswer == IDCANCEL) return FALSE;
    if( iAnswer == IDYES && !pDoc->DoFileSave()) return FALSE;
  }
  // the pages go first: the views refer to their document
  std::vector<wxWindow *> apwndViews = pDoc->ed_apwndViews;
  for( wxWindow *pwnd : apwndViews) m_pMainWnd->RemoveDocumentPage( pwnd);
  m_apmdDocuments.erase( std::remove( m_apmdDocuments.begin(), m_apmdDocuments.end(), pDoc), m_apmdDocuments.end());
  m_apsdScripts.erase( std::remove( m_apsdScripts.begin(), m_apsdScripts.end(), pDoc), m_apsdScripts.end());
  delete pDoc;
  return TRUE;
}

BOOL CModelerApp::OpenDocument( CTFileName fnFile)
{
  if( fnFile.FileExt() == ".scr")
  {
    CScriptDoc *pDoc = new CScriptDoc;
    CScriptView *pView = new CScriptView( m_pMainWnd->m_pNotebook, pDoc);
    if( !pDoc->OnOpenDocument( fnFile)) {
      pView->Destroy();
      delete pDoc;
      return FALSE;
    }
    m_apsdScripts.push_back( pDoc);
    m_pMainWnd->AddDocumentPage( pView, pDoc);
    return TRUE;
  }
  CModelerDoc *pDoc = FindModelDocument( fnFile);
  if( pDoc != NULL) {
    m_pMainWnd->ActivateView( pDoc->GetFirstView());
    return TRUE;
  }
  pDoc = new CModelerDoc;
  if( !pDoc->OnOpenDocument( fnFile)) {
    delete pDoc;
    return FALSE;
  }
  pDoc->SetModifiedFlag( FALSE);
  ShowModelDocument( pDoc);
  return TRUE;
}

// a new model from a 3D object (making its script first) or from a script
void CModelerApp::CreateNewDocument( CTFileName fnRequestedFile)
{
  CTFileName fnMdlFile    = fnRequestedFile.FileDir() + fnRequestedFile.FileName() + ".mdl";
  CTFileName fnScriptFile = fnRequestedFile.FileDir() + fnRequestedFile.FileName() + ".scr";
  if( fnRequestedFile.FileExt() != ".scr")
  {
    if( FileExists( fnScriptFile))
    {
      if( EdMessageBoxA( "Script file allready exists, do you want to overwrite it?",
                         "Warning !", MB_YESNO | MB_ICONWARNING) != IDYES) return;
    }
    CEditModel em;
    try
    {
      em.CreateScriptFile_t( fnRequestedFile);
    }
    catch( const char *err_str)
    {
      EdMessageBox( EdWx(err_str), wxOK|wxICON_ERROR);
      return;
    }
  }
  else if( FileExists( fnMdlFile))
  {
    if( EdMessageBoxA( "Model file allready exists, do you want to overwrite it and loose all possible data "
                       "describing mapping, colored polygons, patch positions, ... ?",
                       "Warning !", MB_YESNO | MB_ICONWARNING) != IDYES) return;
  }
  CModelerDoc *pDoc = new CModelerDoc;
  pDoc->SetPathName( fnMdlFile);
  char strError[ 256];
  if( !pDoc->CreateModelFromScriptFile( fnScriptFile, strError))
  {
    delete pDoc;
    EdMessageBox( EdWx(strError), wxOK|wxICON_ERROR);
    return;
  }
  pDoc->SetModifiedFlag();
  ShowModelDocument( pDoc);
}

void CModelerApp::OnFileNew()
{
  CDynamicArray<CTFileName> afnCreateModel;
  _EngineGUI.FileRequester( "Create new model from 3D or script file",
    "3D objects and scripts\0*.lwo;*.obj;*.3ds;*.scr\0"
    FILTER_3DOBJ FILTER_LWO FILTER_OBJ FILTER_3DS FILTER_SCR FILTER_ALL FILTER_END,
    "Create model directory", "Models\\", "", &afnCreateModel);
  FOREACHINDYNAMICARRAY( afnCreateModel, CTFileName, itModel)
  {
    CreateNewDocument( itModel.Current());
  }
}

void CModelerApp::OnFileOpen()
{
  CDynamicArray<CTFileName> afnOpenModel;
  _EngineGUI.FileRequester( "Open model or script file",
    "Model files (*.mdl)\0*.mdl\0"
    "Script files (*.scr)\0*.scr\0"
    "Model or script files (*.mdl; *.scr)\0*.mdl;*.scr\0"
    "All files (*.*)\0*.*\0\0",
    "Open model directory", "Models\\", "", &afnOpenModel);
  FOREACHINDYNAMICARRAY( afnOpenModel, CTFileName, itModel)
  {
    OpenDocument( itModel.Current());
  }
}

void CModelerApp::OnFilePreferences()
{
  CDlgPreferences dlg;
  if( dlg.DoModal() == IDOK)
  {
    m_Preferences = dlg.m_Prefs;
    CModelerView *pModelerView = CModelerView::GetActiveView();
    if( pModelerView != NULL) {
      pModelerView->m_fnBcgTexture = dlg.m_Prefs.ap_DefaultWinBcgTexture;
    }
    pModelerView = CModelerView::GetActiveMappingNormalView();
    if( pModelerView != NULL) {
      pModelerView->GetDocument()->UpdateAllViews( NULL);
    }
  }
}

BOOL CModelerApp::AddModelerWorkingTexture( CTFileName fnTexName)
{
  CBcgTexture *pNewWT = new CBcgTexture;

  pNewWT->wt_FileName = fnTexName;
  try
  {
    pNewWT->wt_TextureData = _pTextureStock->Obtain_t( fnTexName);
  }
  catch( const char *err_str)
  {
    EdMessageBoxA( err_str, "Warning!", MB_OK|MB_ICONHAND|MB_SYSTEMMODAL);
    if( pNewWT != NULL) delete pNewWT;
    return FALSE;
  }
  pNewWT->wt_toTexture.SetData( pNewWT->wt_TextureData);

  m_WorkingTextures.AddTail( pNewWT->wt_ListNode);
  return TRUE;
}

BOOL CModelerApp::AddModelerWorkingPatch( CTFileName fnPatchName)
{
  FOREACHINLIST( CWorkingPatch, wp_ListNode, m_WorkingPatches, itPatch)
  {
    if( itPatch->wp_FileName == fnPatchName)
    {
      char achrMessage[ 256];
      sprintf( achrMessage, "Working patch \"%s\" already exists.", (const char *)fnPatchName);
      EdMessageBox(EdWx(achrMessage), wxOK|wxICON_ERROR);
      return FALSE;
    }
  }

  CWorkingPatch *pNewWP = new CWorkingPatch;
  pNewWP->wp_FileName = fnPatchName;
  try
  {
    pNewWP->wp_TextureData = _pTextureStock->Obtain_t( pNewWP->wp_FileName);
  }
  catch( const char *err_str)
  {
    EdMessageBoxA( err_str, "Warning!", MB_OK|MB_ICONHAND|MB_SYSTEMMODAL);
    delete pNewWP;
    return FALSE;
  }
  m_WorkingPatches.AddTail( pNewWP->wp_ListNode);
  return TRUE;
}

const CTextureObject *CModelerApp::GetValidBcgTexture( CTFileName fnTexName)
{
	const CTextureObject *ptoResult = NULL;
  FOREACHINLIST( CBcgTexture, wt_ListNode, m_WorkingTextures, it_wt)
  {
    if( it_wt->wt_FileName == fnTexName)
    {
      return &it_wt->wt_toTexture;
    }
  }
  if( !m_WorkingTextures.IsEmpty())
  {
    ptoResult = &(LIST_HEAD( m_WorkingTextures, CBcgTexture, wt_ListNode)->wt_toTexture);
  }
  return ptoResult;
}

const CTFileName CModelerApp::NextPrevBcgTexture( CTFileName fnTexName, INDEX iNextPrev)
{
  INDEX ctTextures = m_WorkingTextures.Count();
  ASSERT( ctTextures > 1);

  CStaticArray<CTFileName> afnTemp;
  afnTemp.New( ctTextures);
  
  INDEX iCurrent = -1;
  INDEX iIter = 0;
  // add textures to static array and remember current texture's index by name
  FOREACHINLIST( CBcgTexture, wt_ListNode, m_WorkingTextures, it_wt)
  {
    afnTemp[iIter] = it_wt->wt_FileName;
    if( it_wt->wt_FileName == fnTexName)
    {
      iCurrent = iIter;
    }
    iIter++;
  }
  // texture must be found
  ASSERT( iCurrent != -1);
  // return 
  return( afnTemp[(iCurrent+ctTextures+iNextPrev) % ctTextures]);
}

/////////////////////////////////////////////////////////////////////////////
// CAppPrefs routines

CAppPrefs::~CAppPrefs()
{
}

void CAppPrefs::ReadFromIniFile()
{
  CTString strIni;
  
  INI_READ( "Copy existing window preferences", "NO");
  GET_FLAG( ap_CopyExistingWindowPrefs);
  INI_READ( "Floor is visible by default", "YES");
  GET_FLAG( ap_bIsFloorVisibleByDefault);
  INI_READ( "Bcg is visible by default", "YES");
  GET_FLAG( ap_bIsBcgVisibleByDefault);
  INI_READ( "Set default colors", "YES");
  GET_FLAG( ap_SetDefaultColors);
  INI_READ( "Auto maximize window", "YES");
  GET_FLAG( ap_AutoMaximizeWindow);
  INI_READ( "Auto window fit", "YES");
  GET_FLAG( ap_AutoWindowFit);
  INI_READ( "Allways see lamp", "NO");
  GET_FLAG( ap_AllwaysSeeLamp);
  INI_READ( "Allow sound lock", "NO");
  GET_FLAG( ap_bAllowSoundLock);
  
  INI_READ( "Default ambient color", "0X3F3F3FFF");
  GET_COLOR( ap_colDefaultAmbientColor);

  INI_READ( "Default model heading", "180.0");
  GET_FLOAT( ap_fDefaultHeading);
  INI_READ( "Default model pitch", "0.0");
  GET_FLOAT( ap_fDefaultHeading);
  INI_READ( "Default model banking", "0.0");
  GET_FLOAT( ap_fDefaultBanking);
  INI_READ( "Default FOW", "90.0");
  GET_FLOAT( ap_fDefaultFOW);

  INI_READ( "Normal view ink color", "0X00000000");
  GET_COLOR( ap_DefaultInkColor);
  INI_READ( "Normal view paper color", "0XAAAAAAAA");
  GET_COLOR( ap_DefaultPaperColor);
  INI_READ( "Mapping view active surface color", "0X00000000");
  GET_COLOR( ap_MappingActiveSurfaceColor);
  INI_READ( "Mapping view inactive surface color", "0X80808000");
  GET_COLOR( ap_MappingInactiveSurfaceColor);
  INI_READ( "Mapping view paper color", "0XFFFFFFFF");
  GET_COLOR( ap_MappingPaperColor);
  INI_READ( "Mapping view win bcg color", "0XAAAAAAAA");
  GET_COLOR( ap_MappingWinBcgColor);

  INI_READ( "Default background texture", "");
  ap_DefaultWinBcgTexture = strIni;
  
}

// Modeler ini write function for preferences
void CAppPrefs::WriteToIniFile()
{
  CTString strIni;
  
  SET_FLAG( ap_CopyExistingWindowPrefs);
  INI_WRITE( "Copy existing window preferences");
  SET_FLAG( ap_bIsFloorVisibleByDefault);
  INI_WRITE( "Floor is visible by default");
  SET_FLAG( ap_bIsBcgVisibleByDefault);
  INI_WRITE( "Bcg is visible by default");
  SET_FLAG( ap_SetDefaultColors);
  INI_WRITE( "Set default colors");
  SET_FLAG( ap_AutoMaximizeWindow);
  INI_WRITE( "Auto maximize window");
  SET_FLAG( ap_AutoWindowFit);
  INI_WRITE( "Auto window fit");
  SET_FLAG( ap_AllwaysSeeLamp);
  INI_WRITE( "Allways see lamp");
  SET_FLAG( ap_bAllowSoundLock);
  INI_WRITE( "Allow sound lock");

  SET_COLOR( ap_colDefaultAmbientColor);
  INI_WRITE( "Default ambient color");

  SET_FLOAT( ap_fDefaultHeading);
  INI_WRITE( "Default model heading");
  SET_FLOAT( ap_fDefaultHeading);
  INI_WRITE( "Default model pitch");
  SET_FLOAT( ap_fDefaultBanking);
  INI_WRITE( "Default model banking");
  SET_FLOAT( ap_fDefaultFOW);
  INI_WRITE( "Default FOW");

  SET_COLOR( ap_DefaultInkColor);
  INI_WRITE( "Normal view ink color");
  SET_COLOR( ap_DefaultPaperColor);
  INI_WRITE( "Normal view paper color");
  SET_COLOR( ap_MappingActiveSurfaceColor);
  INI_WRITE( "Mapping view active surface color");
  SET_COLOR( ap_MappingInactiveSurfaceColor);
  INI_WRITE( "Mapping view inactive surface color");
  SET_COLOR( ap_MappingPaperColor);
  INI_WRITE( "Mapping view paper color");
  SET_COLOR( ap_MappingWinBcgColor);
  INI_WRITE( "Mapping view win bcg color");

  strIni = ap_DefaultWinBcgTexture;
  INI_WRITE( "Default background texture");
  
  // Now for working textures
  INDEX iWorkingTexturesCt = theApp.m_WorkingTextures.Count();
  theApp.WriteProfileInt( "Modeler prefs", "Modeler working textures count",
                         iWorkingTexturesCt);
  INDEX iWTCt = 0;
  FOREACHINLIST( CBcgTexture, wt_ListNode, theApp.m_WorkingTextures, it_wt)
  {
    char strWTName[ 128];
    sprintf( strWTName, "Working texture %02d", iWTCt);
    theApp.WriteProfileString( "Modeler prefs", CString(strWTName), CString(it_wt->wt_FileName));
    iWTCt++;
  }
  
  // And now for patches....
  INDEX iWorkingPatchesCt = theApp.m_WorkingPatches.Count();
  theApp.WriteProfileInt( "Modeler prefs", "Modeler working patches count",
                         iWorkingPatchesCt);
  INDEX iWPCt = 0;
  FOREACHINLIST( CWorkingPatch, wp_ListNode, theApp.m_WorkingPatches, it_wp)
  {
    char strWPName[ 128];
    sprintf( strWPName, "Working patch %02d", iWPCt);
    theApp.WriteProfileString( "Modeler prefs", CString(strWPName), CString(it_wp->wp_FileName));
    iWPCt++;
  }
}

CModelerView* CModelerApp::GetActiveView(void)
{
  return m_pMainWnd != NULL ? m_pMainWnd->GetActiveModelView() : NULL;
}

CModelerDoc *CModelerApp::GetDocument()
{
  CModelerView *pModelerView = GetActiveView();
  return pModelerView != NULL ? pModelerView->GetDocument() : NULL;
}
