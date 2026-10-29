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

// What every GameGUI source includes: the WorldEditor's (GameGUI's dialogs are built
// into it), the game module's interface, and GameGUI's classes.
#ifndef SE_INCL_GAMEGUI_STDH_H
#define SE_INCL_GAMEGUI_STDH_H

#include "../WorldEditor/StdH.h"
#define SE1_GAME_NO_SDLEVENTS 1
#include <Game/Game.h>
#include "GameGUI.h"
extern class CGame *_pGame;

#include "resource.h"
#include "ConsoleSymbolsCombo.h"
#include "ActionsListControl.h"
#include "AxisListCtrl.h"
#include "EditConsole.h"
#include "LocalPlayersList.h"
#include "PressKeyEditControl.h"
#include "DlgSelectPlayer.h"
#include "DlgRenameControls.h"
#include "DlgAudioQuality.h"
#include "DlgPlayerAppearance.h"
#include "DlgPlayerControls.h"
#include "DlgPlayerSettings.h"
#include "DlgVideoQuality.h"
#include "DlgConsole.h"
#include "DlgEditButtonAction.h"

#endif  /* include-once check. */
