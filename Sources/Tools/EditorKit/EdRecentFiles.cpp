#include "EdRecentFiles.h"
#include "EdPrefs.h"
#include "EdCommands.h"

CEdRecentFiles::CEdRecentFiles(size_t ctMax) : wxFileHistory(ctMax)
{
  // the list, oldest first, one path a line
  const wxString strList = wxString::FromUTF8(EdPrefsGetString("recent_files").c_str());
  wxArrayString astr = wxSplit(strList, '\n', 0);
  for (size_t i = astr.size(); i-- > 0;) {
    if (!astr[i].empty()) wxFileHistory::AddFileToHistory(astr[i]);
  }
}

void CEdRecentFiles::AttachMenuBar(wxMenuBar *pmb)
{
  if (pmb == NULL) return;
  const int iPlaceholder = EdCommandId("ID_FILE_MRU_FILE1");
  wxMenu *pmenu = NULL;
  wxMenuItem *pitem = pmb->FindItem(iPlaceholder, &pmenu);
  if (pitem == NULL || pmenu == NULL) return;
  pmenu->Destroy(pitem);
  UseMenu(pmenu);
  AddFilesToMenu(pmenu);
}

void CEdRecentFiles::AddRecentFile(const CTFileName &fnm)
{
  if (fnm == "") return;
  AddFileToHistory(EdWx(fnm));
  Save();
}

void CEdRecentFiles::RemoveRecentFile(const CTFileName &fnm)
{
  for (size_t i = 0; i < GetCount(); i++) {
    if (GetHistoryFile(i) == EdWx(fnm)) {
      RemoveFileFromHistory(i);
      break;
    }
  }
  Save();
}

CTFileName CEdRecentFiles::GetRecentFile(int iId) const
{
  const size_t i = (size_t)(iId - wxID_FILE1);
  return i < GetCount() ? CTFileName(EdCT(GetHistoryFile(i))) : CTFileName(CTString(""));
}

void CEdRecentFiles::Save(void)
{
  wxString strList;
  for (size_t i = 0; i < GetCount(); i++) strList += GetHistoryFile(i) + "\n";
  EdPrefsSetString("recent_files", std::string(strList.utf8_str()));
  EdPrefsSave();
}
