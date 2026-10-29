/* Copyright (c) 2002-2012 Croteam Ltd. 
This program is free software; you can redistribute it and/or modify
it under the terms of version 2 of the GNU General Public License as published by
the Free Software Foundation


This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.

You should have received a copy of the GNU General Public License along
with this program; if not, write to the Free Software Foundation, Inc.,
51 Franklin Street, Fifth Floor, Boston, MA 02110-1301 USA. */

// What every SeriousSkaStudio source includes: EditorKit (wx, then the engine), the
// engine GUI, and the port aids for the old MFC code.
#ifndef SE_INCL_SKASTUDIO_STDH_H
#define SE_INCL_SKASTUDIO_STDH_H

#define ENGINE_INTERNAL 1
#include <EditorKit/EdApp.h>
#include <EditorKit/EdCanvas.h>
#include <EditorKit/EdCommands.h>
#include <EditorKit/EdDialog.h>
#include <EditorKit/EdDocument.h>
#include <EditorKit/EdToolBar.h>
#include <EditorKit/EdKeys.h>
#include <EditorKit/EdOwnerDraw.h>
#include <EditorKit/EdCtrl.h>
#include <EditorKit/EdPrefs.h>
#include <EditorKit/EngineGui.h>
#include <Engine/Ska/ModelInstance.h>
#include <Engine/Ska/Mesh.h>
#include <Engine/Ska/Skeleton.h>
#include <Engine/Ska/AnimSet.h>
#include <Engine/Ska/StringTable.h>
#include <Engine/Ska/Render.h>
#include <Engine/Graphics/Shader.h>
#include <wx/aui/aui.h>
#include <wx/aui/auibook.h>
#include <wx/aui/auibar.h>
#include <wx/xrc/xmlres.h>
#include <wx/treectrl.h>
#include <wx/listctrl.h>
#include <wx/simplebook.h>
#include <wx/scrolwin.h>
#include <wx/choice.h>
#include <wx/checkbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/statbox.h>
#include <wx/sizer.h>
#include <wx/datetime.h>
#include <EditorKit/EdTextureView.h>
#include <algorithm>

// port aids: the MFC names the old code still uses
typedef CTString CString;
#define CStringA CTString
typedef wxPoint CPoint;
typedef wxWindow CWnd;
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
