#include "EdApp.h"
#include <wx/xrc/xmlres.h>

wxString EdWx(const char *str)
{
  if (str == NULL || str[0] == 0) return wxString();
  wxString s = wxString::FromUTF8(str);
  if (s.empty()) s = wxString(str, wxConvISO8859_1);
  return s;
}

CTString EdCT(const wxString &str)
{
  return CTString((const char *)str.utf8_str());
}

int EdMessageBox(const wxString &strMessage, long lStyle)
{
  CEdApp *papp = wxTheApp != NULL ? &EdApp() : NULL;
  if (papp == NULL || papp->ed_bSelfTest) {
    fprintf(stderr, "%s\n", (const char *)strMessage.utf8_str());
    return wxOK;
  }
  return wxMessageBox(strMessage, papp->EdName(), lStyle, wxGetActiveWindow());
}

bool EdLoadDialog(wxDialog *dlg, wxWindow *pwndParent, const char *strName)
{
  return wxXmlResource::Get()->LoadDialog(dlg, pwndParent, strName);
}
