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

// What every Modeler source includes: EditorKit (wx, then the engine), the engine
// GUI, and the Modeler's own classes.
#ifndef SE_INCL_MODELER_STDH_H
#define SE_INCL_MODELER_STDH_H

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
#include <wx/aui/aui.h>
#include <wx/aui/auibook.h>
#include <wx/aui/auibar.h>
#include <wx/xrc/xmlres.h>
#include <wx/stc/stc.h>
// port aid: the MFC strings the old code converts through are engine strings now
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
inline bool IsWindow(const void *hwnd) { return hwnd != NULL; }
#define _T(x) x
#define CB_ERR (-1)
#define LB_ERR (-1)
#define DDV_MaxChars(pDX, str, n) ((void)0)
typedef EdMsg MSG;
#ifndef _WIN32
typedef size_t DWORD_PTR;
typedef size_t UINT_PTR;
#endif
#include "Modeler.h"

#endif  /* include-once check. */
