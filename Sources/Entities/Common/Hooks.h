#ifndef SE_INCL_HOOKS_H
#define SE_INCL_HOOKS_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

// Gameplay hooks from the game's `hooks.lua`: { on_pickup, on_fire, on_damage }, each
// optional. They run in lockstep on every machine, so a hook only reads a snapshot of
// the player and returns a result; the few actions it may take (give_ammo, message,
// play_sound, give_weapon) work only during its own call. A layer replaces a hook by defining it,
// and can call the one below through base_script(). Shipped data defines none.

class CPlayer;

#define HOOK_DEFAULT 0   // no hook, or it returned nothing: do the usual
#define HOOK_REFUSE  1   // the hook returned false
#define HOOK_CHANGED 2   // the hook returned new amounts

// Loads hooks.lua (once) and installs the damage filter when on_damage exists.
void Hooks_Load(void);
void Hooks_Forget(void);   // the next Hooks_Load reads hooks.lua again
// on_pickup(ctx, { kind = "ammo"|"pack"|"weapon", key = ..., gives = { type = n } }):
// false refuses it, a table of type = amount replaces what it gives. aiAmounts (one
// per Ammo_Types() entry, or NULL for a weapon) holds the usual amounts and gets the
// hook's.
int Hooks_Pickup(CPlayer *penPlayer, const char *strKind, const char *strKey, int *aiAmounts);
// on_fire(ctx, { weapon = key }): false cancels this shot; { damage = x } scales its
// damage. FALSE when cancelled; fDamage gets the scale (1 by default).
bool Hooks_Fire(CPlayer *penPlayer, const char *strWeapon, float &fDamage);

#endif
