#include "EdHelp.h"
#include <wx/html/helpctrl.h>
#include <wx/filesys.h>
#include <memory>
#include <set>
#include <string>

static wxHtmlHelpController *_phhc = NULL;
static std::set<std::string> _setBooks;

static bool AddBook(const char *strBook)
{
  if (_phhc == NULL) _phhc = new wxHtmlHelpController(wxHF_DEFAULT_STYLE, wxTheApp->GetTopWindow());
  if (_setBooks.count(strBook) > 0) return true;
  const wxString strPath = wxString::Format("memory:%s", strBook);
  // (AddBook would complain in a dialog)
  wxFileSystem fs;
  std::unique_ptr<wxFSFile> pfile(fs.OpenFile(strPath));
  if (!pfile) return false;
  pfile.reset();
  if (!_phhc->AddBook(strPath, false)) return false;
  _setBooks.insert(strBook);
  return true;
}

bool EdLoadHelpBook(const char *strBook)
{
  return AddBook(strBook);
}

bool EdShowHelpBook(const char *strBook, const char *strPage)
{
  if (!AddBook(strBook)) return false;
  if (strPage != NULL && strPage[0] != 0) {
    // a page is its URL in the book: the book's folder and the page's path
    wxString strDir = wxString::Format("memory:%s", strBook).BeforeLast('/');
    return _phhc->Display(strDir + "/" + strPage);
  }
  return _phhc->DisplayContents();
}
