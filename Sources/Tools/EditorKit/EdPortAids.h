#ifndef SE_INCL_EDPORTAIDS_H
#define SE_INCL_EDPORTAIDS_H

// What an editor ported from MFC includes in its StdH.h: EditorKit, and the MFC
// names its old code still uses, mapped onto EditorKit and the engine. New code
// uses the EditorKit names directly.
#include "EdApp.h"
#include "EdCanvas.h"
#include "EdCommands.h"
#include "EdDialog.h"
#include "EdDocument.h"
#include "EdToolBar.h"
#include "EdKeys.h"
#include "EdOwnerDraw.h"
#include "EdCtrl.h"
#include "EdPrefs.h"
#include "EngineGui.h"
#include <wx/aui/aui.h>
#include <wx/aui/auibook.h>
#include <wx/aui/auibar.h>
#include <wx/xrc/xmlres.h>
#include <cctype>

// the MFC strings the old code converts through are engine strings now
typedef CTString CString;
#define CStringA CTString
typedef wxPoint CPoint;
typedef wxWindow CWnd;
// a dialog's control members (DDX_Control binds them)
typedef CEdCtrl CButton;
typedef CEdCtrl CComboBox;
typedef CEdCtrl CEdit;
typedef CEdCtrl CListBox;
typedef CEdCtrl CStatic;
typedef CEdCtrl CSliderCtrl;
typedef CEdCtrl CSpinButtonCtrl;
typedef CEdCtrl CProgressCtrl;
typedef EdMsg MSG;
inline bool IsWindow(const void *hwnd) { return hwnd != NULL; }
#define _T(x) x
#define CB_ERR (-1)
#define LB_ERR (-1)
#define DDV_MaxChars(pDX, str, n) ((void)0)
#define GetKeyState EdGetKeyState
#define AfxMessageBox(str, flags) EdMessageBoxA((const char *)(str), NULL, (flags))
#ifndef _WIN32
inline char *_strlwr(char *str) { for (char *pch = str; *pch != 0; pch++) *pch = (char)tolower((unsigned char)*pch); return str; }
typedef size_t DWORD_PTR;
typedef size_t UINT_PTR;
#endif

#endif  /* include-once check. */
