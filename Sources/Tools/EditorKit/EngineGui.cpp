// The engine GUI's dialogs (the old EngineGui DLL): select mode, choose texture type
// and create a normal, animated or effect texture. Layouts are in EngineGui.xrc.
#include "EngineGui.h"
#include "EdApp.h"
#include "EdPrefs.h"
#include "EdTextureView.h"
#include <wx/xrc/xmlres.h>
#include <wx/display.h>
#include <Engine/Templates/Stock_CTextureData.h>
#include <Engine/Graphics/TextureEffects.h>
#include <Engine/Graphics/ImageInfo.h>
#include <Engine/Graphics/DrawPort.h>
#include <Engine/Graphics/Font.h>
#include <Engine/Base/Timer.h>
#include <Engine/Game/Se1Vfs.h>

extern void SE1Embed_EngineGui(void);

CEngineGUI _EngineGUI;

#define TEMPORARY_SCRIPT_NAME "Temp\\Temp.scr"
#define TEMPORARY_TEXTURE_NAME "Temp\\Temp.tex"

// the dialogs' layouts, embedded in every editor, loaded on first use
static void LoadEngineGuiResources(void)
{
  static bool bLoaded = false;
  if (!bLoaded) {
    bLoaded = EdApp().EdLoadResources(SE1Embed_EngineGui, "EngineGui", "EngineGui.xrc");
  }
}

// copies a file of the content to a writable place, through the engine's streams
static void CopyContentFile_t(const CTFileName &fnmFrom, const CTFileName &fnmTo)
{
  CTFileStream strmFrom;
  strmFrom.Open_t(fnmFrom);
  const SLONG slSize = strmFrom.GetStreamSize();
  std::vector<UBYTE> aub(slSize > 0 ? slSize : 1);
  strmFrom.Read_t(&aub[0], slSize);
  strmFrom.Close();
  CTFileStream strmTo;
  strmTo.Create_t(fnmTo);
  strmTo.Write_t(&aub[0], slSize);
  strmTo.Close();
}

static wxString ErrorText(const char *str) { return EdWx(str); }

// a dialog from EngineGui.xrc, its texture view in place of IDC_TEXTURE_PREVIEW_WINDOW
class CEdTextureDialog : public wxDialog {
public:
  CEdTextureView *etd_pview = NULL;
  bool Load(const char *strName)
  {
    LoadEngineGuiResources();
    if (!EdLoadDialog(this, wxGetActiveWindow(), strName)) return false;
    // an XRC "unknown" placeholder is a window named <name>_container
    if (FindWindow("IDC_TEXTURE_PREVIEW_WINDOW_container") != NULL) {
      etd_pview = new CEdTextureView(this);
      wxXmlResource::Get()->AttachUnknownControl("IDC_TEXTURE_PREVIEW_WINDOW", etd_pview, this);
    }
    if (wxCheckBox *pchk = EDCTRL_OPT(this, "IDC_CHEQUERED_ALPHA", wxCheckBox)) {
      pchk->SetValue(true);
      pchk->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent &ev) {
        if (etd_pview != NULL) etd_pview->etv_bChequeredAlpha = ev.IsChecked();
      });
    }
    return true;
  }
  void SetText(const char *strName, const wxString &str)
  {
    if (wxStaticText *pctrl = EDCTRL_OPT(this, strName, wxStaticText)) pctrl->SetLabel(str);
  }
};

/////////////////////////////////////////////////////////////////////////////
// Select mode

static void DrawGradient(CDrawPort *pdp, COLOR colStart, COLOR colEnd, PIX pixI0, PIX pixJ0, PIX pixI1, PIX pixJ1)
{
  colStart |= CT_OPAQUE;
  colEnd |= CT_OPAQUE;
  pdp->Fill(pixI0, pixJ0, pixI1-pixI0, pixJ1-pixJ0, colStart, colEnd, colStart, colEnd);
}

// the test screen: gradients, colour swatches and text in every shade
class CEdTestModeCanvas : public CEdCanvas {
public:
  CEdTestModeCanvas(wxWindow *pwnd) : CEdCanvas(pwnd) {}
protected:
  void Render(CDrawPort *pdp) override
  {
    const PIX w = pdp->GetWidth(), h = pdp->GetHeight();
    pdp->Fill(C_WHITE|CT_OPAQUE);
    pdp->Fill(2, 2, w-4, h-4, C_BLACK|CT_OPAQUE);
    static const COLOR acolRows[][2] = {
      {C_WHITE, C_RED}, {C_BLACK, C_GREEN}, {C_WHITE, C_BLUE},
    };
    for (INDEX i = 0; i < 3; i++) {
      DrawGradient(pdp, acolRows[i][0], acolRows[i][1], w/8, (1+i)*h/16, w/2, (2+i)*h/16);
      DrawGradient(pdp, acolRows[i][1], acolRows[i][0] == C_WHITE ? C_BLACK : C_WHITE, w/2, (1+i)*h/16, 7*w/8, (2+i)*h/16);
    }
    static const COLOR acolRows2[][2] = {
      {C_BLACK, C_CYAN}, {C_WHITE, C_MAGENTA}, {C_BLACK, C_YELLOW},
    };
    for (INDEX i = 0; i < 3; i++) {
      DrawGradient(pdp, acolRows2[i][0], acolRows2[i][1], w/8, PIX((4.5f+i)*h/16), w/2, PIX((5.5f+i)*h/16));
      DrawGradient(pdp, acolRows2[i][1], acolRows2[i][0] == C_WHITE ? C_BLACK : C_WHITE, w/2, PIX((4.5f+i)*h/16), 7*w/8, PIX((5.5f+i)*h/16));
    }
    DrawGradient(pdp, C_WHITE, C_BLACK, w/8, 8*h/16, 7*w/8, 10*h/16);
    static const COLOR acolSwatches[][3] = {
      {C_dRED, C_RED, C_lRED}, {C_dGREEN, C_GREEN, C_lGREEN}, {C_dBLUE, C_BLUE, C_lBLUE},
      {C_dCYAN, C_CYAN, C_lCYAN}, {C_dMAGENTA, C_MAGENTA, C_lMAGENTA}, {C_dYELLOW, C_YELLOW, C_lYELLOW},
      {C_dGRAY, C_GRAY, C_lGRAY}, {C_dORANGE, C_ORANGE, C_lORANGE}, {C_dBROWN, C_BROWN, C_lBROWN},
      {C_dPINK, C_PINK, C_lPINK},
    };
    for (INDEX iCol = 0; iCol < 10; iCol++) {
      for (INDEX iShade = 0; iShade < 3; iShade++) {
        pdp->Fill(PIX((1.5f + iCol*0.5f)/8*w), PIX((10.5f + iShade*0.5f)/16*h), w/16, h/32,
                  acolSwatches[iCol][iShade]|CT_OPAQUE);
      }
    }
    if (_pfdDisplayFont != NULL) {
      pdp->SetFont(_pfdDisplayFont);
      static const COLOR acolText[][3] = {
        {C_dRED, C_RED, C_lRED}, {C_dGREEN, C_GREEN, C_lGREEN}, {C_dBLUE, C_BLUE, C_lBLUE}, {C_dGRAY, C_GRAY, C_lGRAY},
      };
      for (INDEX iRow = 0; iRow < 4; iRow++) {
        for (INDEX iCol = 0; iCol < 3; iCol++) {
          pdp->PutTextC("test screen", (1+iCol)*w/4, PIX((12.5f + iRow*0.5f)/16*h), acolText[iRow][iCol]|CT_OPAQUE);
        }
      }
      const CTString strMode(0, "%d x %d", w, h);
      pdp->PutTextC(strMode, w/2+2, h/2+2, C_dGRAY|CT_OPAQUE);
      pdp->PutTextC(strMode, w/2, h/2, C_WHITE|CT_OPAQUE);
    }
  }
};

class CDlgSelectMode : public CEdTextureDialog {
public:
  CDlgSelectMode(CDisplayMode &dm, GfxAPIType &gat) : dsm_dm(dm), dsm_gat(gat)
  {
    dsm_pdmModes = _pGfx->EnumDisplayModes(dsm_ctModes);
    Load("IDD_SELECT_MODE_DIALOG");
    SetText("IDC_CURRENT_MODE", wxString::Format("%d x %d x %s", dm.dm_pixSizeI, dm.dm_pixSizeJ,
                                                 EdWx(dm.DepthString())));
    SetText("IDC_CURRENT_DRIVER", gat == GAT_OGL ? "OpenGL" : "none");
    wxChoice *papi = XRCCTRL(*this, "IDC_API", wxChoice);
    papi->Append("OpenGL");
    papi->SetSelection(0);
    wxChoice *pres = XRCCTRL(*this, "IDC_RESOLUTIONS", wxChoice);
    int iSelect = 0;
    for (INDEX i = 0; i < dsm_ctModes; i++) {
      const PIX pixI = dsm_pdmModes[i].dm_pixSizeI, pixJ = dsm_pdmModes[i].dm_pixSizeJ;
      const wxString str = wxString::Format("%d x %d", pixI, pixJ);
      if (pres->FindString(str) != wxNOT_FOUND) continue;
      const int iAt = pres->Append(str, (void *)(intptr_t)((pixI<<16)|pixJ));
      if (pixI == dm.dm_pixSizeI && pixJ == dm.dm_pixSizeJ) iSelect = iAt;
    }
    if (pres->GetCount() > 0) pres->SetSelection(iSelect);
    const char *astrColor[] = {"IDC_COLOR_DEFAULT", "IDC_COLOR_HIGH", "IDC_COLOR_TRUE"};
    const int iColor = dm.dm_ddDepth == DD_16BIT ? 1 : dm.dm_ddDepth == DD_32BIT ? 2 : 0;
    XRCCTRL(*this, astrColor[iColor], wxRadioButton)->SetValue(true);
    Bind(wxEVT_BUTTON, &CDlgSelectMode::OnTest, this, XRCID("ID_TEST_BUTTON"));
    Bind(wxEVT_BUTTON, [this](wxCommandEvent &) { Apply(dsm_dm, dsm_gat); EndModal(wxID_OK); }, wxID_OK);
  }

private:
  CDisplayMode &dsm_dm;
  GfxAPIType &dsm_gat;
  CDisplayMode *dsm_pdmModes;
  INDEX dsm_ctModes = 0;

  void Apply(CDisplayMode &dm, GfxAPIType &gat)
  {
    gat = GAT_OGL;
    DisplayDepth dd = DD_DEFAULT;
    if (XRCCTRL(*this, "IDC_COLOR_HIGH", wxRadioButton)->GetValue()) dd = DD_16BIT;
    if (XRCCTRL(*this, "IDC_COLOR_TRUE", wxRadioButton)->GetValue()) dd = DD_32BIT;
    wxChoice *pres = XRCCTRL(*this, "IDC_RESOLUTIONS", wxChoice);
    if (pres->GetSelection() == wxNOT_FOUND) return;
    const ULONG ulRes = (ULONG)(intptr_t)pres->GetClientData(pres->GetSelection());
    dm.dm_pixSizeI = ulRes>>16;
    dm.dm_pixSizeJ = ulRes&0xFFFF;
    dm.dm_ddDepth = dd;
  }

  // the test screen full-screen in the chosen mode for 5 seconds
  void OnTest(wxCommandEvent &)
  {
    CDisplayMode dm = dsm_dm;
    GfxAPIType gat;
    Apply(dm, gat);
    wxDisplay display(wxDisplay::GetFromWindow(this) == wxNOT_FOUND ? 0u : (unsigned)wxDisplay::GetFromWindow(this));
    const bool bChanged = display.ChangeMode(wxVideoMode(dm.dm_pixSizeI, dm.dm_pixSizeJ));
    wxFrame *pfr = new wxFrame(this, wxID_ANY, "Test mode", wxDefaultPosition, wxDefaultSize, wxSTAY_ON_TOP);
    CEdTestModeCanvas *pcnv = new CEdTestModeCanvas(pfr);
    pfr->ShowFullScreen(true);
    const wxLongLong llEnd = wxGetLocalTimeMillis() + 5000;
    while (wxGetLocalTimeMillis() < llEnd) {
      pcnv->Redraw();
      wxYield();
      wxMilliSleep(50);
    }
    pfr->Destroy();
    if (bChanged) display.ResetMode();
    if (EdMessageBox("Did you see the test screen correctly?", wxYES_NO|wxICON_QUESTION) == wxYES) {
      FindWindow(wxID_OK)->SetFocus();
    } else {
      EdMessageBox("The mode is not valid; choose another one.");
    }
  }
};

void CEngineGUI::SelectMode(CDisplayMode &dm, GfxAPIType &gat)
{
  CDlgSelectMode dlg(dm, gat);
  if (dlg.ShowModal() == wxID_OK) SetFullScreenModeToRegistry("Display modes", dm, gat);
}

void CEngineGUI::GetFullScreenModeFromRegistry(CTString strSectionName, CDisplayMode &dm, GfxAPIType &gat)
{
  dm.dm_pixSizeI = 640;
  dm.dm_pixSizeJ = 480;
  dm.dm_ddDepth = DD_DEFAULT;
  const std::string strKey = std::string((const char *)strSectionName) + ".Full screen mode";
  CTString strResult = EdPrefsGetString(strKey.c_str(), "640 x 480 x 0").c_str();
  INDEX iDepth = 0;
  strResult.ScanF("%d x %d x %d", &dm.dm_pixSizeI, &dm.dm_pixSizeJ, &iDepth);
  dm.dm_ddDepth = (DisplayDepth)iDepth;
  if (dm.dm_ddDepth < DD_DEFAULT || dm.dm_ddDepth > DD_32BIT) dm.dm_ddDepth = DD_DEFAULT;
  gat = GAT_OGL;
}

void CEngineGUI::SetFullScreenModeToRegistry(CTString strSectionName, CDisplayMode dm, GfxAPIType gat)
{
  const std::string strKey = std::string((const char *)strSectionName) + ".Full screen mode";
  EdPrefsSetString(strKey.c_str(), (const char *)CTString(0, "%d x %d x %d", dm.dm_pixSizeI, dm.dm_pixSizeJ, (INDEX)dm.dm_ddDepth));
  EdPrefsSave();
}

/////////////////////////////////////////////////////////////////////////////
// Create normal texture

#define MAX_ALLOWED_MEX_SIZE_NORMAL 32*1024*1024

class CDlgCreateNormalTexture : public CEdTextureDialog {
public:
  bool m_bSourcePictureValid = false;
  CTFileName m_fnCreatedFileName;

  CDlgCreateNormalTexture(const CTFileName &fnInputFile)
  {
    m_fnSourceFileName = fnInputFile;
    m_fnCreatedFileName = fnInputFile.FileDir() + fnInputFile.FileName() + ".tex";
    bool bMipmaps = EdPrefsGetBool("Creating textures.Create mipmaps", true);
    MEX mexWidth = (MEX)EdPrefsGetInt("Creating textures.Mex width", -1);
    bool bForce32 = false;
    try {
      CImageInfo ii;
      if (ii.GetGfxFileInfo_t(m_fnSourceFileName) == UNSUPPORTED_FILE) {
        ThrowF_t("File '%s' has unsupported file format", (const char *)m_fnSourceFileName);
      }
      m_pixSourceWidth = ii.ii_Width;
      m_pixSourceHeight = ii.ii_Height;
      if ((1<<((int)Log2(m_pixSourceWidth))) != m_pixSourceWidth || (1<<((int)Log2(m_pixSourceHeight))) != m_pixSourceHeight) {
        ThrowF_t("Picture %s has wrong dimensions (%d,%d).\nBoth width and height must be a power of 2.",
                 (const char *)m_fnSourceFileName, m_pixSourceWidth, m_pixSourceHeight);
      }
    } catch (const char *strError) {
      EdMessageBox(ErrorText(strError), wxOK|wxICON_ERROR);
      return;
    }
    m_bSourcePictureValid = true;
    // the settings of the texture with that name, if there is one
    try {
      CTextureData *ptd = _pTextureStock->Obtain_t(m_fnCreatedFileName);
      ptd->Reload();
      bMipmaps = ptd->td_ctFineMipLevels > 1;
      mexWidth = ptd->GetWidth();
      bForce32 = (ptd->td_ulFlags & TEX_32BIT) != 0;
      _pTextureStock->Release(ptd);
    } catch (const char *) {
    }

    Load("IDD_CREATE_NORMAL_TEXTURE");
    etd_pview->etv_bForce32 = bForce32;
    SetText("IDC_CREATED_TEXTURE_NAME", EdWx(m_fnCreatedFileName));
    SetText("IDC_SIZE_IN_PIXELS", wxString::Format("%d x %d", m_pixSourceWidth, m_pixSourceHeight));
    XRCCTRL(*this, "IDC_CREATE_MIPMAPS", wxCheckBox)->SetValue(bMipmaps);
    wxCheckBox *pchkForce32 = XRCCTRL(*this, "IDC_FORCE32", wxCheckBox);
    pchkForce32->SetValue(bForce32);
    pchkForce32->Bind(wxEVT_CHECKBOX, [this](wxCommandEvent &ev) {
      etd_pview->etv_bForce32 = ev.IsChecked();
      RefreshCreatedTexture();
    });
    wxChoice *pmex = XRCCTRL(*this, "IDC_MEX_SIZE", wxChoice);
    int iSelect = 0;
    for (INDEX iPow = 0;; iPow++) {
      const MEX mexW = m_pixSourceWidth*(1<<iPow), mexH = m_pixSourceHeight*(1<<iPow);
      if (mexW > MAX_ALLOWED_MEX_SIZE_NORMAL || mexH > MAX_ALLOWED_MEX_SIZE_NORMAL) break;
      pmex->Append(wxString::Format("%.2f x %.2f", METERS_MEX(mexW), METERS_MEX(mexH)), (void *)(intptr_t)mexW);
      if (mexW == mexWidth) iSelect = iPow;
    }
    pmex->SetSelection(iSelect);
    Bind(wxEVT_BUTTON, &CDlgCreateNormalTexture::OnCreate, this, XRCID("ID_CREATE_TEXTURE"));
    RefreshCreatedTexture();
  }
  ~CDlgCreateNormalTexture(void) { ReleaseCreatedTexture(); }

private:
  CTFileName m_fnSourceFileName;
  PIX m_pixSourceWidth = 0, m_pixSourceHeight = 0;
  CTextureData *m_ptdCreated = NULL;

  void ReleaseCreatedTexture(void)
  {
    if (m_ptdCreated != NULL) {
      if (etd_pview != NULL) etd_pview->etv_toTexture.SetData(NULL);
      _pTextureStock->Release(m_ptdCreated);
      m_ptdCreated = NULL;
    }
    _iTexForcedQuality = 0;
  }
  // the preview: the picture as a texture, in the quality chosen
  void RefreshCreatedTexture(void)
  {
    ReleaseCreatedTexture();
    _iTexForcedQuality = etd_pview->etv_bForce32 ? 32 : 16;
    try {
      CreateTexture_t(m_fnSourceFileName, CTString(TEMPORARY_TEXTURE_NAME), m_pixSourceWidth, MAX_MEX_LOG2+1, FALSE);
      m_ptdCreated = _pTextureStock->Obtain_t(CTString(TEMPORARY_TEXTURE_NAME));
      m_ptdCreated->Reload();
    } catch (const char *strError) {
      EdMessageBox(ErrorText(strError), wxOK|wxICON_ERROR);
      return;
    }
    etd_pview->etv_toTexture.SetData(m_ptdCreated);
  }
  void OnCreate(wxCommandEvent &)
  {
    wxChoice *pmex = XRCCTRL(*this, "IDC_MEX_SIZE", wxChoice);
    const MEX mexWidth = (MEX)(intptr_t)pmex->GetClientData(pmex->GetSelection());
    const bool bMipmaps = XRCCTRL(*this, "IDC_CREATE_MIPMAPS", wxCheckBox)->GetValue();
    try {
      CreateTexture_t(m_fnSourceFileName, m_fnCreatedFileName, mexWidth, bMipmaps ? 16 : 1, etd_pview->etv_bForce32);
    } catch (const char *strError) {
      EdMessageBox(ErrorText(strError), wxOK|wxICON_ERROR);
      return;
    }
    EdPrefsSetBool("Creating textures.Create mipmaps", bMipmaps);
    EdPrefsSetInt("Creating textures.Mex width", mexWidth);
    EdPrefsSave();
    EndModal(wxID_OK);
  }
};

/////////////////////////////////////////////////////////////////////////////
// Create animated texture (from a script)

class CDlgCreateAnimatedTexture : public CEdTextureDialog {
public:
  CTFileName m_fnCreatedFileName;

  CDlgCreateAnimatedTexture(CDynamicArray<CTFileName> &afnPictures)
  {
    afnPictures.Lock();
    const CTFileName fnInputFile = afnPictures[0];
    afnPictures.Unlock();
    m_fnSourceFileName = fnInputFile;
    m_fnCreatedFileName = fnInputFile.FileDir() + fnInputFile.FileName() + ".tex";
    const CTString strExt = fnInputFile.FileExt();
    m_strCreatedTextureName = (strExt == ".tex" || strExt == ".scr")
      ? CTString(fnInputFile.FileDir() + fnInputFile.FileName() + ".tex") : CTString("Unnamed");

    Load("IDD_CREATE_ANIMATED_TEXTURE");
    SetText("IDC_TEXTURE_NAME", EdWx(m_strCreatedTextureName));
    wxTextCtrl *pscript = XRCCTRL(*this, "IDC_EDIT_SCRIPT", wxTextCtrl);
    if (strExt == ".scr") {
      try {
        CTFileStream strm;
        strm.Open_t(m_fnSourceFileName);
        const SLONG slSize = strm.GetStreamSize();
        std::vector<char> ach(slSize + 1, 0);
        strm.Read_t(&ach[0], slSize);
        pscript->SetValue(EdWx(&ach[0]));
      } catch (const char *) {
      }
    } else {
      PIX pixWidth = 0;
      try {
        CImageInfo ii;
        if (ii.GetGfxFileInfo_t(m_fnSourceFileName) == UNSUPPORTED_FILE) {
          ThrowF_t("File '%s' has unsupported file format", (const char *)m_fnSourceFileName);
        }
        pixWidth = ii.ii_Width;
      } catch (const char *strError) {
        EdMessageBox(ErrorText(strError), wxOK|wxICON_ERROR);
      }
      // a script that plays the pictures in order
      CTString strScript(0,
        ";* Texture description\n"
        "TEXTURE_WIDTH %.4f\n"
        "TEXTURE_MIPMAPS 8\n"
        "ANIM_START\n"
        "DIRECTORY %s\n\n"
        ";* Animations\n"
        "ANIMATION Default_Animation\n"
        "SPEED 0.1\n"
        "FRAMES %d\n",
        METERS_MEX(pixWidth*(1<<5)), (const char *)m_fnCreatedFileName.FileDir(), afnPictures.Count());
      FOREACHINDYNAMICARRAY(afnPictures, CTFileName, itPicture) {
        strScript += CTString(0, "    %s%s\n", (const char *)itPicture->FileName(), (const char *)itPicture->FileExt());
      }
      strScript += "ANIM_END\nEND\n";
      pscript->SetValue(EdWx(strScript));
    }
    Bind(wxEVT_BUTTON, [this](wxCommandEvent &) { RefreshTexture(); }, XRCID("ID_REFRESH_TEXTURE"));
    Bind(wxEVT_BUTTON, &CDlgCreateAnimatedTexture::OnCreate, this, XRCID("ID_CREATE_TEXTURE"));
    XRCCTRL(*this, "IDC_TEXTURE_ANIMATIONS", wxChoice)->Bind(wxEVT_CHOICE, [this](wxCommandEvent &ev) {
      if (m_ptdCreated != NULL) etd_pview->etv_toTexture.SetAnim(ev.GetSelection());
    });
    RefreshTexture();
  }
  ~CDlgCreateAnimatedTexture(void) { ReleaseCreatedTexture(); }

private:
  CTFileName m_fnSourceFileName;
  CTString m_strCreatedTextureName;
  CTextureData *m_ptdCreated = NULL;

  void ReleaseCreatedTexture(void)
  {
    if (m_ptdCreated != NULL) {
      if (etd_pview != NULL) etd_pview->etv_toTexture.SetData(NULL);
      _pTextureStock->Release(m_ptdCreated);
      m_ptdCreated = NULL;
    }
  }
  // runs the script into the temporary texture and shows it
  void RefreshTexture(void)
  {
    try {
      CTFileStream strmScript;
      strmScript.Create_t(CTString(TEMPORARY_SCRIPT_NAME));
      const CTString strScript = EdCT(XRCCTRL(*this, "IDC_EDIT_SCRIPT", wxTextCtrl)->GetValue());
      strmScript.WriteRawChunk_t((void *)(const char *)strScript, strlen(strScript) + 1);
      strmScript.Close();
      ProcessScript_t(CTString(TEMPORARY_SCRIPT_NAME));
      ReleaseCreatedTexture();
      m_ptdCreated = _pTextureStock->Obtain_t(CTString(TEMPORARY_TEXTURE_NAME));
      m_ptdCreated->Reload();
      etd_pview->etv_toTexture.SetData(m_ptdCreated);
      SetText("IDC_SIZE_IN_PIXELS", wxString::Format("%d x %d",
        m_ptdCreated->td_mexWidth>>m_ptdCreated->td_iFirstMipLevel,
        m_ptdCreated->td_mexHeight>>m_ptdCreated->td_iFirstMipLevel));
    } catch (const char *strError) {
      EdMessageBox(ErrorText(strError), wxOK|wxICON_ERROR);
    }
    wxChoice *panims = XRCCTRL(*this, "IDC_TEXTURE_ANIMATIONS", wxChoice);
    panims->Clear();
    if (m_ptdCreated != NULL) {
      CAnimInfo ai;
      for (INDEX i = 0; i < m_ptdCreated->GetAnimsCt(); i++) {
        m_ptdCreated->GetAnimInfo(i, ai);
        panims->Append(EdWx(ai.ai_AnimName));
      }
    } else {
      panims->Append("None");
    }
    panims->SetSelection(0);
  }
  void OnCreate(wxCommandEvent &)
  {
    RefreshTexture();
    CTFileName fnSaveName;
    if (m_strCreatedTextureName == "Unnamed") {
      // the pictures' directory names the texture
      CTString strDir = m_fnSourceFileName.FileDir();
      if (strDir.Length() > 0) ((char *)(const char *)strDir)[strDir.Length()-1] = 0;
      const CTString strLastSubDir = CTFileName(strDir).FileName();
      fnSaveName = _EngineGUI.BrowseTexture(CTString(strLastSubDir + ".tex"), KEY_NAME_CREATE_ANIMATED_TEXTURE_DIR,
                                            "Choose texture name", FALSE);
      if (fnSaveName == "") return;
    } else {
      fnSaveName = m_strCreatedTextureName;
    }
    try {
      CopyContentFile_t(CTString(TEMPORARY_SCRIPT_NAME), fnSaveName.FileDir() + fnSaveName.FileName() + ".scr");
      CopyContentFile_t(CTString(TEMPORARY_TEXTURE_NAME), fnSaveName);
    } catch (const char *strError) {
      EdMessageBox(ErrorText(strError), wxOK|wxICON_ERROR);
      return;
    }
    m_fnCreatedFileName = fnSaveName;
    EndModal(wxID_OK);
  }
};

/////////////////////////////////////////////////////////////////////////////
// Create effect texture

#define MAX_ALLOWED_MEX_SIZE_EFFECT 1024*1024

class CDlgCreateEffectTexture : public CEdTextureDialog {
public:
  CTFileName m_fnCreatedTextureName;

  CDlgCreateEffectTexture(const CTFileName &fnInputFile = CTString(""))
  {
    bool bCreateNew = true;
    if (fnInputFile != "") {
      m_fnCreatedTextureName = fnInputFile;
      try {
        m_tdCreated.Load_t(m_fnCreatedTextureName);
        m_mexWidth = m_tdCreated.GetWidth();
        m_pixWidth = m_tdCreated.GetPixWidth();
        m_pixHeight = m_tdCreated.GetPixHeight();
        bCreateNew = false;
      } catch (const char *) {
      }
    } else {
      m_fnCreatedTextureName = CTString("Unnamed");
    }
    if (bCreateNew) {
      CTextureData *ptdBase = NULL;
      try {
        ptdBase = _pTextureStock->Obtain_t(CTFILENAME("Textures\\Editor\\Default.tex"));
      } catch (const char *strError) {
        FatalError("%s", strError);
      }
      m_tdCreated.CreateEffectTexture(m_pixWidth, m_pixHeight, m_mexWidth, ptdBase, 0);
      _pTextureStock->Release(ptdBase);
    }

    Load("IDD_CREATE_EFFECT_TEXTURE");
    etd_pview->etv_toTexture.SetData(&m_tdCreated);
    SetText("IDC_CREATED_TEXTURE_NAME", EdWx(m_fnCreatedTextureName));
    etd_pview->etv_fnRenderTime = [this](double dMS) { SetText("IDC_REND_SPEED", wxString::Format("Rendering speed: %.2f ms", dMS)); };
    // drawing effect sources with the mouse
    etd_pview->etv_fnLeftDown = [this](PIX u, PIX v) { m_pixStartU = u; m_pixStartV = v; };
    etd_pview->etv_fnLeftUp = [this](PIX u, PIX v) { AddSource(m_pixStartU, m_pixStartV, u, v); };
    etd_pview->etv_fnRightDown = [this](PIX u, PIX v) { AddSource(u, v, u, v); };
    etd_pview->etv_fnRightDrag = [this](PIX u, PIX v) { AddSource(u, v, u, v); };

    for (const char *strCombo : {"IDC_PIX_WIDTH", "IDC_PIX_HEIGHT"}) {
      wxChoice *pch = XRCCTRL(*this, strCombo, wxChoice);
      for (INDEX i = 0; i <= 8; i++) pch->Append(wxString::Format("%d", 1<<i));
      pch->Bind(wxEVT_CHOICE, [this](wxCommandEvent &) { InitializeSizeCombo(); CreateTexture(); });
    }
    wxChoice *pclass = XRCCTRL(*this, "IDC_EFFECT_CLASS", wxChoice);
    for (INDEX i = 0; i < _ctTextureEffectGlobalPresets; i++) pclass->Append(EdWx(_ategtTextureEffectGlobalPresets[i].tegt_strName));
    pclass->SetSelection(m_tdCreated.td_ptegEffect->teg_ulEffectType);
    pclass->Bind(wxEVT_CHOICE, [this](wxCommandEvent &) { InitializeEffectTypeCombo(); CreateTexture(); });
    XRCCTRL(*this, "IDC_MEX_SIZE", wxChoice)->Bind(wxEVT_CHOICE, [this](wxCommandEvent &) { CreateTexture(); });
    InitializeEffectTypeCombo();
    SelectPixSizeCombo();
    UpdateBaseName();
    Bind(wxEVT_BUTTON, &CDlgCreateEffectTexture::OnBrowseBase, this, XRCID("ID_BROWSE_BASE"));
    Bind(wxEVT_BUTTON, [this](wxCommandEvent &) { CreateTexture(); }, XRCID("ID_REMOVE_ALL_EFFECTS"));
    Bind(wxEVT_BUTTON, [this](wxCommandEvent &) { CreateAs(); }, XRCID("ID_CREATE_AS"));
    Bind(wxEVT_BUTTON, &CDlgCreateEffectTexture::OnCreate, this, XRCID("ID_CREATE"));
  }
  ~CDlgCreateEffectTexture(void)
  {
    m_tdCreated.MarkUsed();
    if (etd_pview != NULL) etd_pview->etv_toTexture.SetData(NULL);
    m_tdCreated.MarkUnused();
  }

private:
  CTextureData m_tdCreated;
  MEX m_mexWidth = 2048;
  PIX m_pixWidth = 256, m_pixHeight = 256;
  PIX m_pixStartU = 0, m_pixStartV = 0;

  void AddSource(PIX u0, PIX v0, PIX u1, PIX v1)
  {
    const int iType = XRCCTRL(*this, "IDC_EFFECT_TYPE", wxChoice)->GetSelection();
    if (iType >= 0) m_tdCreated.td_ptegEffect->AddEffectSource(iType, u0, v0, u1, v1);
  }
  void UpdateBaseName(void)
  {
    wxString str = "None";
    if (m_tdCreated.td_ptdBaseTexture != NULL) {
      str = wxString::Format("%s    (%d x %d)", EdWx(m_tdCreated.td_ptdBaseTexture->GetName()),
                             m_tdCreated.td_ptdBaseTexture->GetPixWidth(), m_tdCreated.td_ptdBaseTexture->GetPixHeight());
    }
    SetText("IDC_BASE_TEXTURE_NAME", str);
  }
  void InitializeSizeCombo(void)
  {
    m_pixWidth = 1<<XRCCTRL(*this, "IDC_PIX_WIDTH", wxChoice)->GetSelection();
    m_pixHeight = 1<<XRCCTRL(*this, "IDC_PIX_HEIGHT", wxChoice)->GetSelection();
    wxChoice *pmex = XRCCTRL(*this, "IDC_MEX_SIZE", wxChoice);
    pmex->Clear();
    int iSelect = 0;
    for (INDEX iPow = 0;; iPow++) {
      const MEX mexW = m_pixWidth*(1<<iPow), mexH = m_pixHeight*(1<<iPow);
      if (mexW > MAX_ALLOWED_MEX_SIZE_EFFECT || mexH > MAX_ALLOWED_MEX_SIZE_EFFECT) break;
      pmex->Append(wxString::Format("%.2f x %.2f", METERS_MEX(mexW), METERS_MEX(mexH)), (void *)(intptr_t)mexW);
      if (mexW == m_mexWidth) iSelect = iPow;
    }
    pmex->SetSelection(iSelect);
  }
  void InitializeEffectTypeCombo(void)
  {
    const int iClass = XRCCTRL(*this, "IDC_EFFECT_CLASS", wxChoice)->GetSelection();
    wxChoice *ptype = XRCCTRL(*this, "IDC_EFFECT_TYPE", wxChoice);
    ptype->Clear();
    if (iClass < 0) return;
    const TextureEffectGlobalType &tegt = _ategtTextureEffectGlobalPresets[iClass];
    for (INDEX i = 0; i < tegt.tet_ctEffectSourceTypes; i++) ptype->Append(EdWx(tegt.tet_atestEffectSourceTypes[i].test_strName));
    ptype->SetSelection(0);
  }
  void SelectPixSizeCombo(void)
  {
    wxChoice *pw = XRCCTRL(*this, "IDC_PIX_WIDTH", wxChoice), *ph = XRCCTRL(*this, "IDC_PIX_HEIGHT", wxChoice);
    pw->SetSelection(0);
    ph->SetSelection(0);
    for (unsigned i = 0; i < pw->GetCount(); i++) {
      if ((1<<i) == m_pixWidth) pw->SetSelection(i);
      if ((1<<i) == m_pixHeight) ph->SetSelection(i);
    }
    InitializeSizeCombo();
  }
  void CreateTexture(void)
  {
    m_pixWidth = 1<<XRCCTRL(*this, "IDC_PIX_WIDTH", wxChoice)->GetSelection();
    m_pixHeight = 1<<XRCCTRL(*this, "IDC_PIX_HEIGHT", wxChoice)->GetSelection();
    wxChoice *pmex = XRCCTRL(*this, "IDC_MEX_SIZE", wxChoice);
    m_mexWidth = (MEX)(intptr_t)pmex->GetClientData(pmex->GetSelection());
    const int iClass = XRCCTRL(*this, "IDC_EFFECT_CLASS", wxChoice)->GetSelection();
    m_tdCreated.CreateEffectTexture(m_pixWidth, m_pixHeight, m_mexWidth, m_tdCreated.td_ptdBaseTexture, iClass);
  }
  void OnBrowseBase(wxCommandEvent &)
  {
    CTFileName fnDefault = CTString("");
    if (m_tdCreated.td_ptdBaseTexture != NULL) fnDefault = m_tdCreated.td_ptdBaseTexture->GetName();
    const CTFileName fnNewBase = _EngineGUI.BrowseTexture(fnDefault, KEY_NAME_BASE_TEXTURE_DIR, "Browse base texture");
    if (fnNewBase != "") {
      try {
        CTextureData *ptd = _pTextureStock->Obtain_t(fnNewBase);
        ptd->Reload();
        if (ptd->td_ptegEffect != NULL) {
          _pTextureStock->Release(ptd);
          ThrowF_t("Texture '%s' is an effect texture.", (const char *)fnNewBase);
        }
        if (m_tdCreated.td_ptdBaseTexture != NULL) _pTextureStock->Release(m_tdCreated.td_ptdBaseTexture);
        m_tdCreated.td_ptdBaseTexture = ptd;
        m_pixWidth = ptd->GetPixWidth();
        m_pixHeight = ptd->GetPixHeight();
        UpdateBaseName();
        SelectPixSizeCombo();
      } catch (const char *strError) {
        EdMessageBox(ErrorText(strError), wxOK|wxICON_ERROR);
        return;
      }
    }
    CreateTexture();
  }
  bool CreateAs(void)
  {
    const CTFileName fnNew = _EngineGUI.BrowseTexture(m_fnCreatedTextureName, KEY_NAME_CREATE_TEXTURE_DIR, "Create texture as", FALSE);
    if (fnNew == "") return false;
    try {
      m_tdCreated.Save_t(fnNew);
    } catch (const char *strError) {
      EdMessageBox(ErrorText(strError), wxOK|wxICON_ERROR);
      return false;
    }
    m_fnCreatedTextureName = fnNew;
    SetText("IDC_CREATED_TEXTURE_NAME", EdWx(fnNew));
    return true;
  }
  void OnCreate(wxCommandEvent &)
  {
    if (m_fnCreatedTextureName == "Unnamed") {
      if (!CreateAs()) return;
    } else {
      try {
        m_tdCreated.Save_t(m_fnCreatedTextureName);
      } catch (const char *strError) {
        EdMessageBox(ErrorText(strError), wxOK|wxICON_ERROR);
        return;
      }
    }
    EndModal(wxID_OK);
  }
};

/////////////////////////////////////////////////////////////////////////////
// Self-test

extern INDEX EdFileRequesterSelfTest(void);

int EdEngineGuiSelfTest(void)
{
  int iFailed = 0;
  LoadEngineGuiResources();
  // each dialog's controls, as the code looks them up
  static const struct { const char *strDialog; std::vector<const char *> astrControls; } aDialogs[] = {
    {"IDD_SELECT_MODE_DIALOG", {"IDC_API", "IDC_RESOLUTIONS", "IDC_COLOR_DEFAULT", "IDC_COLOR_HIGH", "IDC_COLOR_TRUE",
                                "ID_TEST_BUTTON", "IDC_CURRENT_MODE", "IDC_CURRENT_DRIVER"}},
    {"IDD_CHOOSE_TEXTURE_TYPE", {"ID_NORMAL_TEXTURE", "ID_ANIMATED_TEXTURE", "ID_EFFECT_TEXTURE"}},
    {"IDD_CREATE_NORMAL_TEXTURE", {"IDC_CREATED_TEXTURE_NAME", "IDC_SIZE_IN_PIXELS", "IDC_MEX_SIZE", "IDC_FORCE32",
                                   "IDC_CREATE_MIPMAPS", "IDC_CHEQUERED_ALPHA", "ID_CREATE_TEXTURE"}},
    {"IDD_CREATE_ANIMATED_TEXTURE", {"IDC_EDIT_SCRIPT", "IDC_SIZE_IN_PIXELS", "IDC_TEXTURE_NAME", "IDC_TEXTURE_ANIMATIONS",
                                     "ID_REFRESH_TEXTURE", "ID_CREATE_TEXTURE", "IDC_CHEQUERED_ALPHA"}},
    {"IDD_CREATE_EFFECT_TEXTURE", {"IDC_MEX_SIZE", "IDC_PIX_WIDTH", "IDC_PIX_HEIGHT", "IDC_EFFECT_CLASS", "IDC_EFFECT_TYPE",
                                   "IDC_CREATED_TEXTURE_NAME", "IDC_BASE_TEXTURE_NAME", "IDC_REND_SPEED", "ID_BROWSE_BASE",
                                   "ID_REMOVE_ALL_EFFECTS", "ID_CREATE", "ID_CREATE_AS", "IDC_CHEQUERED_ALPHA"}},
  };
  for (const auto &d : aDialogs) {
    CEdTextureDialog dlg;
    if (!dlg.Load(d.strDialog)) {
      fprintf(stderr, "self-test: no dialog %s\n", d.strDialog);
      iFailed++;
      continue;
    }
    if (strstr(d.strDialog, "TEXTURE_TYPE") == NULL && strstr(d.strDialog, "CREATE_") != NULL && dlg.etd_pview == NULL) {
      fprintf(stderr, "self-test: %s has no texture view\n", d.strDialog);
      iFailed++;
    }
    for (const char *strControl : d.astrControls) {
      if (dlg.FindWindow(XRCID(strControl)) == NULL) {
        fprintf(stderr, "self-test: %s has no %s\n", d.strDialog, strControl);
        iFailed++;
      }
    }
  }
  // the select mode dialog fills itself from the display modes
  {
    CDisplayMode dm;
    GfxAPIType gat;
    _EngineGUI.GetFullScreenModeFromRegistry("Display modes", dm, gat);
    CDlgSelectMode dlg(dm, gat);
  }
  // with a game: the content as the requester lists it, and an effect texture
  if (SE_VfsCount() > 0) {
    const INDEX ctFiles = EdFileRequesterSelfTest();
    printf("EngineGui self-test: %d files in the content\n", ctFiles);
    if (ctFiles == 0) iFailed++;
    if (FileExists(CTFILENAME("Textures\\Editor\\Default.tex"))) {
      CDlgCreateEffectTexture dlg;
      if (dlg.etd_pview == NULL || dlg.etd_pview->etv_toTexture.GetData() == NULL) {
        fprintf(stderr, "self-test: the effect texture dialog has no texture\n");
        iFailed++;
      }
    }
  }
  return iFailed;
}

/////////////////////////////////////////////////////////////////////////////
// Create texture: choose the type, the sources, then the type's dialog

// 0 normal, 1 animated, 2 effect, -1 cancelled
static int ChooseTextureType(void)
{
  CEdTextureDialog dlg;
  dlg.Load("IDD_CHOOSE_TEXTURE_TYPE");
  const char *astrButtons[] = {"ID_NORMAL_TEXTURE", "ID_ANIMATED_TEXTURE", "ID_EFFECT_TEXTURE"};
  for (int i = 0; i < 3; i++) {
    dlg.Bind(wxEVT_BUTTON, [&dlg, i](wxCommandEvent &) { dlg.EndModal(100 + i); }, XRCID(astrButtons[i]));
  }
  const int iResult = dlg.ShowModal();
  return iResult >= 100 ? iResult - 100 : -1;
}

static void AddCreated(CDynamicArray<CTFileName> *pafn, const CTFileName &fnm)
{
  if (pafn != NULL) *pafn->New() = fnm;
}

CTFileName CEngineGUI::CreateTexture(CTFileName fnTexFileToRecreate, CDynamicArray<CTFileName> *pafnCreatedTextures)
{
  CTFileName fnResult;
  // recreating a texture: from its picture, its script, or as the effect it is
  if (fnTexFileToRecreate != "") {
    fnResult = fnTexFileToRecreate;
    const CTFileName fnNoExt = fnTexFileToRecreate.FileDir() + fnTexFileToRecreate.FileName();
    try {
      CTextureData *ptd = _pTextureStock->Obtain_t(fnTexFileToRecreate);
      ptd->Reload();
      if (ptd->td_ptegEffect != NULL) {
        CDlgCreateEffectTexture dlg(fnTexFileToRecreate);
        dlg.ShowModal();
      } else if (FileExists(fnNoExt + ".tga") || FileExists(fnNoExt + ".pcx")) {
        CDlgCreateNormalTexture dlg(fnNoExt + (FileExists(fnNoExt + ".tga") ? ".tga" : ".pcx"));
        if (dlg.m_bSourcePictureValid && dlg.ShowModal() == wxID_OK) fnResult = dlg.m_fnCreatedFileName;
      } else if (FileExists(fnNoExt + ".scr")) {
        CDynamicArray<CTFileName> afnScript;
        *afnScript.New() = fnNoExt + ".scr";
        CDlgCreateAnimatedTexture dlg(afnScript);
        dlg.ShowModal();
      } else {
        WarningMessage("Cannot find source for recreating texture: \"%s\"", (const char *)fnTexFileToRecreate);
      }
      ptd->Reload();
      _pTextureStock->Release(ptd);
    } catch (const char *strError) {
      WarningMessage("%s", strError);
    }
    return fnResult;
  }

  const int iType = ChooseTextureType();
  if (iType == 2) {
    CDlgCreateEffectTexture dlg;
    if (dlg.ShowModal() == wxID_OK) {
      fnResult = dlg.m_fnCreatedTextureName;
      AddCreated(pafnCreatedTextures, fnResult);
    }
    return fnResult;
  }
  if (iType < 0) return fnResult;

  const char *pchrFilters = iType == 0
    ? "Pictures (*.pcx;*.tga)\0*.pcx;*.tga\0" "PCX files (*.pcx)\0*.pcx\0" "TGA files (*.tga)\0*.tga\0\0"
    : "Picture or script files (*.pcx;*.tga;*.scr)\0*.pcx;*.tga;*.scr\0" "PCX files (*.pcx)\0*.pcx\0"
      "TGA files (*.tga)\0*.tga\0" "Script files (*.scr)\0*.scr\0\0";
  CDynamicArray<CTFileName> afnSources;
  FileRequester("Create texture", pchrFilters, KEY_NAME_CREATE_TEXTURE_DIR, "Textures\\", "", &afnSources);
  if (afnSources.Count() == 0) return CTString("");

  if (iType == 0) {
    FOREACHINDYNAMICARRAY(afnSources, CTFileName, itPicture) {
      const CTFileName fnSource = itPicture.Current();
      if (fnSource.FileExt() != ".pcx" && fnSource.FileExt() != ".tga") continue;
      CDlgCreateNormalTexture dlg(fnSource);
      if (dlg.m_bSourcePictureValid && dlg.ShowModal() == wxID_OK) {
        fnResult = dlg.m_fnCreatedFileName;
        AddCreated(pafnCreatedTextures, fnResult);
      }
    }
  } else {
    CDlgCreateAnimatedTexture dlg(afnSources);
    if (dlg.ShowModal() == wxID_OK) {
      fnResult = dlg.m_fnCreatedFileName;
      AddCreated(pafnCreatedTextures, fnResult);
    }
  }
  return fnResult;
}
