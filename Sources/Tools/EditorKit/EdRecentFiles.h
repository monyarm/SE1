#ifndef SE_INCL_EDRECENTFILES_H
#define SE_INCL_EDRECENTFILES_H

#include "EditorKit.h"
#include <wx/filehistory.h>

// An editor's recent files (MFC's MRU list): game-relative paths, kept in the
// editor's preferences, shown in the File menus where the XRC has the old
// ID_FILE_MRU_FILE1 placeholder. Its items are wxID_FILE1.. commands (IsRecentFile
// and GetRecentFile turn one into its path).
class CEdRecentFiles : public wxFileHistory {
public:
  CEdRecentFiles(size_t ctMax = 8);
  // puts the list in place of the placeholder of each menu bar's File menu
  void AttachMenuBar(wxMenuBar *pmb);
  void AddRecentFile(const CTFileName &fnm);
  void RemoveRecentFile(const CTFileName &fnm);
  static bool IsRecentFile(int iId) { return iId >= wxID_FILE1 && iId <= wxID_FILE9; }
  CTFileName GetRecentFile(int iId) const;
private:
  void Save(void);
};

#endif  /* include-once check. */
