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

#ifndef SE_INCL_LCDDRAWING_H
#define SE_INCL_LCDDRAWING_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

#include <Engine/Base/Base.h>

// Selects the appearance the next draws use, and loads its background assets.
// The caller resolves the preset (it owns the player's `persistent` pick), so the
// plain menu background is just the default-constructed one.
extern void _LCDSetPreset(const struct Se1UiPreset &preset);
extern const struct Se1UiPreset &_LCDGetPreset(void);
extern void _LCDRenderPanelClouds(void);   // what the last LCDUsePreset selected

// One cloud implementation for every screen and both games: the preset's
// [clouds] table carries type (none|parallax2|single|light|comp), tile scale,
// scroll offset and tint.
// `szTypeOverride` draws that shape instead of the current preset's, which the
// main menu needs: it composes two passes (parallax then flat) and, in TSE, none.
extern void _LCDRenderClouds(void);               // the selected preset's [[clouds.layers]]
extern void _LCDRenderMenuClouds(BOOL bDrifting);  // the menus' two compiled-in backgrounds
extern void _LCDRenderGrid(void);

extern void _LCDInit(void);
extern void _LCDEnd(void);
extern void _LCDPrepare(FLOAT fFade);
extern void _LCDSetDrawport(CDrawPort *pdp);
extern void _LCDDrawBox(PIX pixUL, PIX pixDR, const PIXaabbox2D &box, COLOR col);
extern void _LCDScreenBox(COLOR col);
extern void _LCDScreenBoxOpenLeft(COLOR col);
extern void _LCDScreenBoxOpenRight(COLOR col);
extern void _LCDDrawPointer(PIX pixI, PIX pixJ);
extern COLOR _LCDGetColor(COLOR colDefault, const char *strName);
extern COLOR _LCDFadedColor(COLOR col);
extern COLOR _LCDBlinkingColor(COLOR col0, COLOR col1);

#endif  /* include-once check. */


