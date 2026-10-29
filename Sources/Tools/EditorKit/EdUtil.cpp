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

int EdMessageBoxA(const char *strMessage, const char *strTitle, unsigned long ulFlags)
{
  long lStyle = wxOK;
  switch (ulFlags & 0xF) {
  case MB_OKCANCEL: lStyle = wxOK|wxCANCEL; break;
  case MB_YESNO: lStyle = wxYES_NO; break;
  case MB_YESNOCANCEL: lStyle = wxYES_NO|wxCANCEL; break;
  }
  switch (ulFlags & 0xF0) {
  case MB_ICONHAND: lStyle |= wxICON_ERROR; break;
  case MB_ICONQUESTION: lStyle |= wxICON_QUESTION; break;
  case MB_ICONEXCLAMATION: lStyle |= wxICON_WARNING; break;
  case MB_ICONINFORMATION: lStyle |= wxICON_INFORMATION; break;
  }
  if (ulFlags & MB_DEFBUTTON2) lStyle |= wxNO_DEFAULT;
  CEdApp *papp = wxTheApp != NULL ? &EdApp() : NULL;
  if (papp == NULL || papp->ed_bSelfTest) {
    fprintf(stderr, "%s: %s\n", strTitle != NULL ? strTitle : "", strMessage);
    return (lStyle & wxYES_NO) ? wxID_NO : wxID_OK;
  }
  const int iAnswer = wxMessageBox(EdWx(strMessage), EdWx(strTitle != NULL ? strTitle : papp->EdName()),
                                   lStyle, wxGetActiveWindow());
  switch (iAnswer) {
  case wxYES: return wxID_YES;
  case wxNO: return wxID_NO;
  case wxCANCEL: return wxID_CANCEL;
  default: return wxID_OK;
  }
}

bool EdLoadDialog(wxDialog *dlg, wxWindow *pwndParent, const char *strName)
{
  return wxXmlResource::Get()->LoadDialog(dlg, pwndParent, strName);
}

BOOL SetCursorPos(int x, int y)
{
  wxWindow *pwnd = wxTheApp != NULL ? wxTheApp->GetTopWindow() : NULL;
  if (pwnd == NULL) return FALSE;
  pwnd->WarpPointer(pwnd->ScreenToClient(wxPoint(x, y)).x, pwnd->ScreenToClient(wxPoint(x, y)).y);
  return TRUE;
}
