#include "EdSkyFloat.h"
#include <wx/textentry.h>

void EdDDX_SkyFloat(CEdDataExchange *pDX, const char *strId, FLOAT &fNumber,
                    const char *strFormat, BOOL *pbValid)
{
  wxWindow *pwnd = pDX->Control(strId);
  if (pwnd == NULL) return;
  if (pDX->m_bSaveAndValidate) EdFloatFromString(pwnd, fNumber, pbValid);
  else EdStringFromFloat(pwnd, fNumber, strFormat, pbValid != NULL ? *pbValid : TRUE);
}

BOOL EdFloatFromString(wxWindow *pwnd, FLOAT &fNumber, BOOL *pbValid)
{
  wxTextEntry *pte = dynamic_cast<wxTextEntry *>(pwnd);
  if (pte == NULL) return FALSE;
  const CTString strText = EdCT(pte->GetValue());
  if (pbValid != NULL) {
    *pbValid = strText != "";
    if (!*pbValid) return TRUE;
  }
  float fTmpNumber = fNumber;
  const INDEX iNumLen = strlen(strText);
  const INDEX iRetLen = sscanf(strText, "%f", &fTmpNumber);
  if (iRetLen == 1 || (iNumLen == 1 && ((const char *)strText)[0] == '-') || iNumLen == 0) {
    fNumber = fTmpNumber;
    return TRUE;
  }
  return FALSE;
}

void EdStringFromFloat(wxWindow *pwnd, FLOAT fNumber, const char *strFormat, BOOL bValid)
{
  wxTextEntry *pte = dynamic_cast<wxTextEntry *>(pwnd);
  if (pte == NULL) return;
  const wxString str = bValid ? wxString::Format(strFormat, fNumber) : wxString();
  if (pte->GetValue() != str) pte->ChangeValue(str);
}
