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

// What every WorldEditor source includes: EditorKit (wx, then the engine) with the
// port aids for the old MFC code, the engine's terrain, and the WorldEditor's classes.
#ifndef SE_INCL_WORLDEDITOR_STDH_H
#define SE_INCL_WORLDEDITOR_STDH_H

#define ENGINE_INTERNAL 1
#include <EditorKit/EdPortAids.h>
#include <EditorKit/EdTextureView.h>
#include <EditorKit/EdColoredButton.h>
#include <EditorKit/EdTreeCtrl.h>
#include <EditorKit/EdMfcWindow.h>
#include <EditorKit/EdListCtrl.h>
#include <EditorKit/EdPropertySheet.h>
#include <EditorKit/EdDragDrop.h>
#include <EditorKit/EdEngineInput.h>
#include <EditorKit/EdHelp.h>
#include <EditorKit/EdRecentFiles.h>
#include <Engine/GameShell.h>
#include <Engine/Base/ChangeableRT.h>
#include <Engine/Base/UpdateableRT.h>
#include <Engine/Terrain/Terrain.h>
#include <Engine/Terrain/TerrainMisc.h>
#include <wx/treectrl.h>
#include <wx/listctrl.h>
#include <wx/splitter.h>
#include <wx/notebook.h>
#include <wx/choice.h>
#include <wx/combobox.h>
#include <wx/checkbox.h>
#include <wx/stattext.h>
#include <wx/textctrl.h>
#include <wx/sizer.h>
#include <algorithm>
#include "WorldEditor.h"

#endif  /* include-once check. */
