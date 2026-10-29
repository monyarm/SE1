#ifndef SE_INCL_EDDOCUMENT_H
#define SE_INCL_EDDOCUMENT_H

#include "EditorKit.h"
#include "EdCommands.h"

// A document of an editor (what MFC's CDocument was to it): a game-relative path,
// a modified flag and the views showing it. Its commands come after its active
// view's in the frame's route.
class CEdDocument : public CEdCommandTarget {
public:
  virtual ~CEdDocument(void) {}
  // the game-relative path ("" until saved) and the title its pages show
  const CTFileName &GetPathName(void) const { return ed_fnmPath; }
  void SetPathName(const CTFileName &fnm) { ed_fnmPath = fnm; ed_strTitle = fnm.FileName() + fnm.FileExt(); }
  const CTString &GetTitle(void) const { return ed_strTitle; }
  void SetTitle(const CTString &str) { ed_strTitle = str; }
  BOOL IsModified(void) const { return ed_bModified; }
  virtual void SetModifiedFlag(BOOL bModified = TRUE) { ed_bModified = bModified; }

  virtual BOOL OnOpenDocument(const CTFileName &fnm) { SetPathName(fnm); return TRUE; }
  virtual BOOL OnSaveDocument(const CTFileName &fnm) { return FALSE; }
  // saves under its path; FALSE when it failed
  BOOL DoFileSave(void) { return OnSaveDocument(ed_fnmPath); }

  // the views showing it, repainted by UpdateAllViews
  std::vector<wxWindow *> ed_apwndViews;
  void UpdateAllViews(void *pSender = NULL)
  {
    for (wxWindow *pwnd : ed_apwndViews) pwnd->Refresh(false);
  }
  // MFC's walk over them: pos = GetFirstViewPosition(), then GetNextView(pos) until
  // it gives NULL
  void *GetFirstViewPosition(void) const { return ed_apwndViews.empty() ? NULL : (void *)1; }
  wxWindow *GetNextView(void *&pos) const
  {
    const size_t i = (size_t)pos;
    if (i == 0 || i > ed_apwndViews.size()) { pos = NULL; return NULL; }
    pos = i < ed_apwndViews.size() ? (void *)(i+1) : NULL;
    return ed_apwndViews[i-1];
  }

protected:
  CTFileName ed_fnmPath;
  CTString ed_strTitle;
  BOOL ed_bModified = FALSE;
};

#endif  /* include-once check. */
