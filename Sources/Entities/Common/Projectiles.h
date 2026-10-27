#ifndef SE_INCL_PROJECTILES_H
#define SE_INCL_PROJECTILES_H
#ifdef PRAGMA_ONCE
  #pragma once
#endif

// The numbers of the player weapons' projectiles (rocket, grenade, flame, laser bolt,
// cannonball), from the game's `projectiles.lua`. Enemy projectiles keep their C++
// numbers until enemies are dehardcoded. Loaded once, with the same result on every
// machine; a checksum of it joins the network file check.

// Loads projectiles.lua (once; FatalError when it is missing or wrong).
void Projectiles_Load(void);
void Projectiles_Forget(void);   // the next Projectiles_Load reads projectiles.lua again
// A number of projectile `strProjectile` for this game mode (FatalError when the
// projectile or the number is missing).
float Projectile_Number(const char *strProjectile, const char *strKey, bool bCooperative);

#endif
