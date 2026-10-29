#ifndef SE_INCL_EDSKYFLOAT_H
#define SE_INCL_EDSKYFLOAT_H

#include "EdDialog.h"

// A float in a dialog's edit box (MFC's DDX_SkyFloat): written with strFormat; a lone
// "-" or an empty box keep the value. With pbValid, an empty box means "no value"
// (a selection whose values differ): reading gives *pbValid FALSE, and with
// *pbValid FALSE the box is written empty.
void EdDDX_SkyFloat(CEdDataExchange *pDX, const char *strId, FLOAT &fNumber,
                    const char *strFormat, BOOL *pbValid = NULL);
// the same on a control: FALSE when the text isn't a number
BOOL EdFloatFromString(wxWindow *pwnd, FLOAT &fNumber, BOOL *pbValid = NULL);
void EdStringFromFloat(wxWindow *pwnd, FLOAT fNumber, const char *strFormat, BOOL bValid = TRUE);

#endif  /* include-once check. */
