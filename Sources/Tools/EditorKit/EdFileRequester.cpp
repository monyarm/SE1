// The file requester (CEngineGUI::FileRequester): the game's content as one tree,
// every folder and archive of the load order merged (MakeDirList), so the paths it
// returns are game-relative whatever source a file comes from. A thumbnail shows
// the selected texture, or a model's or world's .tbn.
#include "EngineGui.h"
#include "EdApp.h"
#include "EdPrefs.h"
#include "EdTextureView.h"
#include <wx/listctrl.h>
#include <wx/tokenzr.h>
#include <Engine/Templates/Stock_CTextureData.h>
#include <Engine/Templates/DynamicStackArray.cpp>
#include <Engine/Graphics/ImageInfo.h>
#include <Engine/Base/Shell.h>
#include <map>
#include <set>
#include <algorithm>

static INDEX gui_bEnableRequesterThumbnails = TRUE;

// game-relative paths with the engine's backslashes
static std::string Norm(const char *str)
{
  std::string s = str;
  std::replace(s.begin(), s.end(), '/', '\\');
  return s;
}

static std::string LowerStr(std::string s)
{
  for (char &c : s) c = (char)tolower((unsigned char)c);
  return s;
}

// the content's directories and their files (keys end in a backslash; "" is the root)
struct CContentTree {
  std::map<std::string, std::set<std::string>> ct_mapDirs;
  std::map<std::string, std::vector<std::string>> ct_mapFiles;
  void Build(void)
  {
    CDynamicStackArray<CTFileName> afnm;
    MakeDirList(afnm, CTString(""), CTString(""), DLI_RECURSIVE);
    ct_mapDirs[""];
    for (INDEX i = 0; i < afnm.Count(); i++) {
      const std::string strPath = Norm(afnm[i]);
      const size_t iSlash = strPath.rfind('\\');
      const std::string strDir = iSlash == std::string::npos ? "" : strPath.substr(0, iSlash + 1);
      ct_mapFiles[strDir].push_back(strPath.substr(strDir.size()));
      // every directory on the way down
      std::string strParent;
      size_t iStart = 0, iNext;
      while ((iNext = strDir.find('\\', iStart)) != std::string::npos) {
        const std::string strName = strDir.substr(iStart, iNext - iStart);
        ct_mapDirs[strParent].insert(strName);
        strParent += strName + "\\";
        ct_mapDirs[strParent];
        iStart = iNext + 1;
      }
    }
  }
};

struct CFilter {
  wxString f_strName;
  std::vector<std::string> f_astrPatterns;  // lower-case wildcards
};

static std::vector<CFilter> ParseFilters(const char *pchrFilters)
{
  std::vector<CFilter> af;
  const char *pch = pchrFilters;
  while (pch != NULL && *pch != 0) {
    CFilter f;
    f.f_strName = EdWx(pch);
    pch += strlen(pch) + 1;
    wxStringTokenizer tok(EdWx(pch), ";");
    while (tok.HasMoreTokens()) {
      wxString strPattern = tok.GetNextToken().Trim().Trim(false);
      if (!strPattern.empty()) f.f_astrPatterns.push_back(LowerStr(strPattern.utf8_string()));
    }
    pch += strlen(pch) + 1;
    af.push_back(f);
  }
  if (af.empty()) af.push_back(CFilter{"All files (*.*)", {"*.*"}});
  return af;
}

class CEdFileRequester : public wxDialog {
public:
  CEdFileRequester(const char *pchrTitle, const char *pchrFilters, bool bOpen, bool bMulti);
  ~CEdFileRequester(void);
  void SetFileName(const std::string &strName) { efr_pctrlName->ChangeValue(EdWx(strName.c_str())); }
  std::string efr_strDir;        // the directory shown
  std::vector<std::string> efr_astrResult;
  void ShowDir(const std::string &strDir, const std::string &strSelect = "");

private:
  bool efr_bOpen, efr_bMulti;
  CContentTree efr_ct;
  std::vector<CFilter> efr_af;
  wxTextCtrl *efr_pctrlDir;
  wxListCtrl *efr_plist;
  wxTextCtrl *efr_pctrlName;
  wxChoice *efr_pctrlFilter;
  CEdTextureView *efr_pview;
  wxStaticText *efr_pctrlDescription;
  std::vector<std::pair<bool, std::string>> efr_aEntries;  // (is a directory, name)

  bool Matches(const std::string &strName) const;
  void OnActivate(wxListEvent &ev);
  void OnSelect(wxListEvent &ev);
  void OnOK(wxCommandEvent &ev);
  void ShowThumbnail(const std::string &strPath);
};

CEdFileRequester::CEdFileRequester(const char *pchrTitle, const char *pchrFilters, bool bOpen, bool bMulti)
  : wxDialog(wxGetActiveWindow(), wxID_ANY, EdWx(pchrTitle), wxDefaultPosition, wxDefaultSize,
             wxDEFAULT_DIALOG_STYLE|wxRESIZE_BORDER),
    efr_bOpen(bOpen), efr_bMulti(bMulti)
{
  _pShell->DeclareSymbol("persistent user INDEX gui_bEnableRequesterThumbnails;", &gui_bEnableRequesterThumbnails);
  efr_ct.Build();
  efr_af = ParseFilters(pchrFilters);

  wxBoxSizer *pszMain = new wxBoxSizer(wxVERTICAL);
  wxBoxSizer *pszDir = new wxBoxSizer(wxHORIZONTAL);
  pszDir->Add(new wxStaticText(this, wxID_ANY, "Look in:"), 0, wxALIGN_CENTER_VERTICAL|wxRIGHT, 5);
  efr_pctrlDir = new wxTextCtrl(this, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_READONLY);
  pszDir->Add(efr_pctrlDir, 1, wxEXPAND);
  wxButton *pbtnUp = new wxButton(this, wxID_UP, "Up", wxDefaultPosition, wxDefaultSize, wxBU_EXACTFIT);
  pszDir->Add(pbtnUp, 0, wxLEFT, 5);
  pszMain->Add(pszDir, 0, wxEXPAND|wxALL, 7);

  wxBoxSizer *pszMid = new wxBoxSizer(wxHORIZONTAL);
  efr_plist = new wxListCtrl(this, wxID_ANY, wxDefaultPosition, FromDIP(wxSize(380, 300)),
                             wxLC_REPORT|wxLC_NO_HEADER|(bMulti ? 0 : wxLC_SINGLE_SEL));
  efr_plist->AppendColumn("Name", wxLIST_FORMAT_LEFT, FromDIP(360));
  pszMid->Add(efr_plist, 1, wxEXPAND);
  wxBoxSizer *pszThumb = new wxBoxSizer(wxVERTICAL);
  efr_pview = new CEdTextureView(this);
  efr_pview->SetMinSize(FromDIP(wxSize(128, 128)));
  efr_pview->etv_bChequeredAlpha = true;
  pszThumb->Add(efr_pview, 0, wxALIGN_CENTER);
  efr_pctrlDescription = new wxStaticText(this, wxID_ANY, "", wxDefaultPosition, FromDIP(wxSize(160, -1)),
                                          wxALIGN_CENTRE_HORIZONTAL|wxST_NO_AUTORESIZE);
  pszThumb->Add(efr_pctrlDescription, 0, wxEXPAND|wxTOP, 5);
  pszMid->Add(pszThumb, 0, wxLEFT, 7);
  pszMain->Add(pszMid, 1, wxEXPAND|wxLEFT|wxRIGHT, 7);

  wxFlexGridSizer *pszBottom = new wxFlexGridSizer(2, 5, 5);
  pszBottom->AddGrowableCol(1);
  pszBottom->Add(new wxStaticText(this, wxID_ANY, "File name:"), 0, wxALIGN_CENTER_VERTICAL);
  efr_pctrlName = new wxTextCtrl(this, wxID_ANY, "", wxDefaultPosition, wxDefaultSize, wxTE_PROCESS_ENTER);
  pszBottom->Add(efr_pctrlName, 1, wxEXPAND);
  pszBottom->Add(new wxStaticText(this, wxID_ANY, "Files of type:"), 0, wxALIGN_CENTER_VERTICAL);
  efr_pctrlFilter = new wxChoice(this, wxID_ANY);
  for (const CFilter &f : efr_af) efr_pctrlFilter->Append(f.f_strName);
  efr_pctrlFilter->SetSelection(0);
  pszBottom->Add(efr_pctrlFilter, 1, wxEXPAND);
  pszMain->Add(pszBottom, 0, wxEXPAND|wxALL, 7);
  pszMain->Add(CreateStdDialogButtonSizer(wxOK|wxCANCEL), 0, wxEXPAND|wxLEFT|wxRIGHT|wxBOTTOM, 7);
  SetSizerAndFit(pszMain);

  efr_plist->Bind(wxEVT_LIST_ITEM_ACTIVATED, &CEdFileRequester::OnActivate, this);
  efr_plist->Bind(wxEVT_LIST_ITEM_SELECTED, &CEdFileRequester::OnSelect, this);
  efr_pctrlFilter->Bind(wxEVT_CHOICE, [this](wxCommandEvent &) { ShowDir(efr_strDir); });
  efr_pctrlName->Bind(wxEVT_TEXT_ENTER, &CEdFileRequester::OnOK, this);
  pbtnUp->Bind(wxEVT_BUTTON, [this](wxCommandEvent &) {
    if (efr_strDir.empty()) return;
    const std::string strUp = efr_strDir.substr(0, efr_strDir.size() - 1);
    const size_t iSlash = strUp.rfind('\\');
    const std::string strName = strUp.substr(iSlash == std::string::npos ? 0 : iSlash + 1);
    ShowDir(iSlash == std::string::npos ? "" : strUp.substr(0, iSlash + 1), strName);
  });
  Bind(wxEVT_BUTTON, &CEdFileRequester::OnOK, this, wxID_OK);
}

CEdFileRequester::~CEdFileRequester(void)
{
  CTextureData *ptd = (CTextureData *)efr_pview->etv_toTexture.GetData();
  efr_pview->etv_toTexture.SetData(NULL);
  if (ptd != NULL) _pTextureStock->Release(ptd);
}

bool CEdFileRequester::Matches(const std::string &strName) const
{
  const int iFilter = efr_pctrlFilter->GetSelection();
  if (iFilter < 0) return true;
  const std::string strLower = LowerStr(strName);
  for (const std::string &strPattern : efr_af[iFilter].f_astrPatterns) {
    if (strPattern == "*.*" || wxMatchWild(EdWx(strPattern.c_str()), EdWx(strLower.c_str()), false)) return true;
  }
  return false;
}

void CEdFileRequester::ShowDir(const std::string &strDir, const std::string &strSelect)
{
  efr_strDir = efr_ct.ct_mapDirs.count(strDir) ? strDir : "";
  efr_pctrlDir->SetValue(EdWx(efr_strDir.empty() ? "(the game's content)" : efr_strDir.c_str()));
  efr_aEntries.clear();
  for (const std::string &strSub : efr_ct.ct_mapDirs[efr_strDir]) efr_aEntries.push_back({true, strSub});
  std::vector<std::string> astrFiles = efr_ct.ct_mapFiles[efr_strDir];
  std::sort(astrFiles.begin(), astrFiles.end(), [](const std::string &a, const std::string &b) { return LowerStr(a) < LowerStr(b); });
  for (const std::string &strFile : astrFiles) {
    if (Matches(strFile)) efr_aEntries.push_back({false, strFile});
  }
  efr_plist->DeleteAllItems();
  long iSelect = -1;
  for (size_t i = 0; i < efr_aEntries.size(); i++) {
    const wxString strLabel = EdWx(efr_aEntries[i].second.c_str()) + (efr_aEntries[i].first ? "/" : "");
    efr_plist->InsertItem((long)i, strLabel);
    if (LowerStr(efr_aEntries[i].second) == LowerStr(strSelect)) iSelect = (long)i;
  }
  if (iSelect >= 0) {
    efr_plist->SetItemState(iSelect, wxLIST_STATE_SELECTED|wxLIST_STATE_FOCUSED, wxLIST_STATE_SELECTED|wxLIST_STATE_FOCUSED);
    efr_plist->EnsureVisible(iSelect);
  }
}

void CEdFileRequester::OnActivate(wxListEvent &ev)
{
  const std::pair<bool, std::string> &e = efr_aEntries[ev.GetIndex()];
  if (e.first) {
    ShowDir(efr_strDir + e.second + "\\");
  } else {
    wxCommandEvent evOK;
    OnOK(evOK);
  }
}

void CEdFileRequester::OnSelect(wxListEvent &ev)
{
  const std::pair<bool, std::string> &e = efr_aEntries[ev.GetIndex()];
  if (e.first) return;
  efr_pctrlName->ChangeValue(EdWx(e.second.c_str()));
  ShowThumbnail(efr_strDir + e.second);
}

void CEdFileRequester::OnOK(wxCommandEvent &)
{
  efr_astrResult.clear();
  if (efr_bMulti) {
    long i = -1;
    while ((i = efr_plist->GetNextItem(i, wxLIST_NEXT_ALL, wxLIST_STATE_SELECTED)) != -1) {
      if (!efr_aEntries[i].first) efr_astrResult.push_back(efr_strDir + efr_aEntries[i].second);
    }
  }
  if (efr_astrResult.empty()) {
    std::string strName = Norm(efr_pctrlName->GetValue().Trim().Trim(false).utf8_string().c_str());
    if (strName.empty()) return;
    // a directory typed in: go there
    if (efr_ct.ct_mapDirs.count(efr_strDir + strName + "\\")) {
      ShowDir(efr_strDir + strName + "\\");
      efr_pctrlName->Clear();
      return;
    }
    // saving without an extension: the filter's, when it names one
    const int iFilter = efr_pctrlFilter->GetSelection();
    if (!efr_bOpen && strName.find('.') == std::string::npos && iFilter >= 0) {
      const std::vector<std::string> &astr = efr_af[iFilter].f_astrPatterns;
      if (!astr.empty() && astr[0].size() > 2 && astr[0].compare(0, 2, "*.") == 0 && astr[0] != "*.*") {
        strName += astr[0].substr(1);
      }
    }
    const std::string strPath = efr_strDir + strName;
    if (efr_bOpen) {
      const std::vector<std::string> &astrFiles = efr_ct.ct_mapFiles[efr_strDir];
      bool bFound = false;
      for (const std::string &s : astrFiles) bFound |= LowerStr(s) == LowerStr(strName);
      if (!bFound) {
        EdMessageBox(wxString::Format("%s is not in the game's content.", EdWx(strPath.c_str())), wxOK|wxICON_ERROR);
        return;
      }
    }
    efr_astrResult.push_back(strPath);
  }
  EndModal(wxID_OK);
}

// a texture, or a model's or world's thumbnail; pictures with power-of-2 sizes go
// through a temporary texture
void CEdFileRequester::ShowThumbnail(const std::string &strPath)
{
  if (!gui_bEnableRequesterThumbnails) return;
  CTextureData *ptd = NULL;
  try {
    const CTFileName fnm = CTString(strPath.c_str());
    const CTString strExt = LowerStr((const char *)fnm.FileExt()).c_str();
    CTFileName fnmThumbnail = CTString("");
    if (strExt == ".wld" || strExt == ".mdl") {
      fnmThumbnail = fnm.FileDir() + fnm.FileName() + ".tbn";
    } else if (strExt == ".tex" || strExt == ".tbn") {
      fnmThumbnail = fnm;
    } else if (strExt == ".pcx" || strExt == ".tga") {
      CImageInfo ii;
      ii.LoadAnyGfxFormat_t(fnm);
      if (ii.ii_Width == 1<<((int)Log2(ii.ii_Width)) && ii.ii_Height == 1<<((int)Log2(ii.ii_Height))) {
        fnmThumbnail = CTString("Temp\\Temp.tex");
        CTextureData td;
        td.Create_t(&ii, ii.ii_Width, 1, FALSE);
        td.Save_t(fnmThumbnail);
      }
    }
    if (fnmThumbnail != "") {
      ptd = _pTextureStock->Obtain_t(fnmThumbnail);
      ptd->Reload();
    }
  } catch (const char *) {
    ptd = NULL;
  }
  CTextureData *ptdOld = (CTextureData *)efr_pview->etv_toTexture.GetData();
  efr_pview->etv_toTexture.SetData(ptd);
  if (ptdOld != NULL) _pTextureStock->Release(ptdOld);
  efr_pctrlDescription->SetLabel(ptd != NULL ? EdWx(ptd->GetDescription()) : wxString("No thumbnail"));
  efr_pview->Refresh(false);
}

// the self-test: how many files the requester sees in the content
INDEX EdFileRequesterSelfTest(void)
{
  CContentTree ct;
  ct.Build();
  INDEX ctFiles = 0;
  for (const auto &pr : ct.ct_mapFiles) ctFiles += (INDEX)pr.second.size();
  return ctFiles;
}

CTFileName CEngineGUI::FileRequester(const char *pchrTitle, const char *pchrFilters, const char *pchrRegistry,
                                     CTString strDefaultDir, CTString strFileSelectedByDefault,
                                     CDynamicArray<CTFileName> *pafnSelectedFiles, BOOL bIfOpen)
{
  CEdFileRequester dlg(pchrTitle, pchrFilters, bIfOpen != FALSE, pafnSelectedFiles != NULL);
  std::string strDir = Norm(strDefaultDir);
  if (pchrRegistry != NULL) strDir = EdPrefsGetString(pchrRegistry, strDir);
  std::string strSelect = Norm(strFileSelectedByDefault);
  // a default file with a directory starts there
  const size_t iSlash = strSelect.rfind('\\');
  if (iSlash != std::string::npos) {
    strDir = strSelect.substr(0, iSlash + 1);
    strSelect = strSelect.substr(iSlash + 1);
  }
  dlg.ShowDir(strDir, strSelect);
  dlg.SetFileName(strSelect);
  if (dlg.ShowModal() != wxID_OK || dlg.efr_astrResult.empty()) return CTString("");
  if (pchrRegistry != NULL) {
    EdPrefsSetString(pchrRegistry, dlg.efr_strDir);
    EdPrefsSave();
  }
  if (pafnSelectedFiles != NULL) {
    for (const std::string &str : dlg.efr_astrResult) *pafnSelectedFiles->New() = CTString(str.c_str());
    return CTString("Multiple files selected");
  }
  return CTString(dlg.efr_astrResult[0].c_str());
}

CTFileName CEngineGUI::BrowseTexture(CTFileName fnDefaultSelected, const char *pchrIniKeyName,
                                     const char *pchrWindowTitle, BOOL bIfOpen)
{
  return FileRequester(pchrWindowTitle, FILTER_TEX FILTER_END, pchrIniKeyName,
                       "Textures\\", fnDefaultSelected, NULL, bIfOpen);
}
