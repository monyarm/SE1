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

// Feedback for the named effects the game plays (Rumble_Play("PU_Ammo")), which
// Croteam wrote for Immersion's iFeel force-feedback mice: a rumble on every SDL
// joystick and gamepad that has one. rumble.lua (games/**, a mod can override it) gives each
// effect's motors and length; an effect it doesn't list does nothing.

#include "Engine/StdH.h"
#include <Engine/Base/Rumble.h>
#include <Engine/Math/Functions.h>
#include <Engine/Base/Shell.h>
#include <Engine/Base/Console.h>
#include <Engine/Script/Se1Lua.h>
#include <sol/sol.hpp>
#include "SDL.h"

#include <map>
#include <string>
#include <vector>

FLOAT rumble_fGain = 1.0f;     // inp_fRumbleGain: rumble strength, 0 turns it off
INDEX rumble_bEnabled = FALSE; // sys_bRumbleEnabled: a device that rumbles is open

namespace {

struct Rumble { FLOAT fLow, fHigh; Uint32 ulMs; };
std::map<std::string, Rumble> _mapEffects;
bool _bEffectsLoaded = false;
std::vector<SDL_Joystick *> _apJoysticks;

void LoadEffects(void)
{
  _bEffectsLoaded = true;
  sol::object result;
  if (!SE_LuaRunFile("rumble.lua", result) || result.get_type() != sol::type::table) return;
  for (auto &&kv : result.as<sol::table>()) {
    if (!kv.first.is<std::string>() || kv.second.get_type() != sol::type::table) continue;
    sol::table t = kv.second;
    Rumble r;
    r.fLow  = Clamp(t.get_or("low", 0.0f), 0.0f, 1.0f);
    r.fHigh = Clamp(t.get_or("high", 0.0f), 0.0f, 1.0f);
    r.ulMs  = (Uint32)ClampDn(t.get_or("ms", 0.0f), 0.0f);
    _mapEffects[kv.first.as<std::string>()] = r;
  }
}

// the joysticks that can rumble, opened once (a device plugged in later is picked up
// by Rumble_Init on the next start)
void OpenDevices(void)
{
  if (!SDL_WasInit(SDL_INIT_JOYSTICK)) return;
  for (int i = 0; i < SDL_NumJoysticks(); i++) {
    SDL_Joystick *pj = SDL_JoystickOpen(i);
    if (pj == NULL) continue;
    if (SDL_JoystickHasRumble(pj)) _apJoysticks.push_back(pj);
    else SDL_JoystickClose(pj);
  }
  rumble_bEnabled = !_apJoysticks.empty();
  if (rumble_bEnabled) CPrintF("Rumble: %d device(s)\n", (int)_apJoysticks.size());
}

void PlayRumble(FLOAT fLow, FLOAT fHigh, Uint32 ulMs)
{
  for (size_t i = 0; i < _apJoysticks.size(); i++) {
    SDL_JoystickRumble(_apJoysticks[i], (Uint16)(fLow*0xFFFF), (Uint16)(fHigh*0xFFFF), ulMs);
  }
}

void GainChange(void *) { Rumble_SetGain(rumble_fGain); }

}  // namespace

void Rumble_Init(void)
{
  _pShell->DeclareSymbol("void inp_RumbleGainChange(INDEX);", (void *) &GainChange);
  _pShell->DeclareSymbol("persistent user FLOAT inp_fRumbleGain post:inp_RumbleGainChange;", (void *) &rumble_fGain);
  _pShell->DeclareSymbol("const user INDEX sys_bRumbleEnabled;", (void *) &rumble_bEnabled);
  OpenDevices();
}

void Rumble_End(void)
{
  PlayRumble(0, 0, 0);
  for (size_t i = 0; i < _apJoysticks.size(); i++) SDL_JoystickClose(_apJoysticks[i]);
  _apJoysticks.clear();
  rumble_bEnabled = FALSE;
}

void Rumble_Play(const char *pstrEffectName)
{
  if (!rumble_bEnabled || rumble_fGain <= 0 || pstrEffectName == NULL) return;
  if (!_bEffectsLoaded) LoadEffects();
  std::map<std::string, Rumble>::const_iterator it = _mapEffects.find(pstrEffectName);
  if (it == _mapEffects.end()) return;
  PlayRumble(it->second.fLow*rumble_fGain, it->second.fHigh*rumble_fGain, it->second.ulMs);
}

// stops whatever rumbles (one effect can't be told from another on a motor)
void Rumble_Stop(const char *pstrEffectName)
{
  if (rumble_bEnabled) PlayRumble(0, 0, 0);
}

void Rumble_SetGain(FLOAT fGain)
{
  rumble_fGain = Clamp(fGain, 0.0f, 1.0f);
}
