// Test demos (tools/demos/): what a demo's behaviour record holds for each entity, an
// arena of enemies to fight, and aiming at them. The aim changes only the local
// player's input, which the demo records, so playback needs none of it.
#include "Entities/StdH/StdH.h"
#include <Engine/Math/Geometry.h>
#include <Entities/Player.h>
#include <Entities/PlayerWeapons.h>
#include <Entities/EnemyBase.h>
#include <Entities/Projectile.h>
#include "Entities/Common/Ammo.h"
#include "Entities/Common/DemoTest.h"
#include <mutex>

static INDEX ctl_bAimAtEnemies = FALSE;

// the line a demo's behaviour record holds for `pen`: players, enemies, projectiles, items
static BOOL DemoBehaviour(CEntity *pen, CTString &strLine)
{
  if (IsOfClass(pen, "Player")) {
    CPlayer *pl = (CPlayer *)pen;
    CPlayerWeapons *pw = pl->GetPlayerWeapons();
    strLine.PrintF("hp%.2f ar%.2f k%d s%d", pl->GetHealth(), pl->m_fArmor,
      pl->m_psLevelStats.ps_iKills, pl->m_psLevelStats.ps_iScore);
    if (pw!=NULL) {
      CTString str;
      str.PrintF(" w%d", pw->m_iCurrentWeapon);
      strLine += str;
      for (INDEX i=0; i<pw->m_aiAmmo.Count() && i<(INDEX)Ammo_Types().size(); i++) {
        str.PrintF(" %s=%d", Ammo_Types()[i].key.c_str(), pw->m_aiAmmo[i]);
        strLine += str;
      }
    }
  } else if (IsDerivedFromClass(pen, "Enemy Base")) {
    strLine.PrintF("hp%.2f%s", ((CLiveEntity *)pen)->GetHealth(), (pen->GetFlags()&ENF_ALIVE) ? "" : " dead");
  } else if (IsOfClass(pen, "Projectile")) {
    strLine.PrintF("t%d", (INDEX)((CProjectile *)pen)->m_prtType);
  } else if (IsOfClass(pen, "Cannon ball")) {
    strLine = "";
  } else if (IsDerivedFromClass(pen, "Item")) {
    strLine.PrintF("r%d", (INDEX)pen->GetRenderType());
  } else {
    return FALSE;
  }
  return TRUE;
}

// TestArena("Headman Walker ...", iMeters): those enemies in an arc in front of player
// 0, facing it, blind and deaf until hit; the player gets 1000000 health (its own cannonballs at point blank)
static void TestArena(const CTString &strClasses, INDEX iRadius)
{
  CPlayer *pl = (CPlayer *)CEntity::GetPlayerEntity(0);
  if (pl==NULL || !_pNetwork->IsServer()) {
    CPrintF("TestArena: needs a local game\n");
    return;
  }
  std::vector<CTString> astrClasses;
  for (const char *pch = strClasses; *pch!=0; ) {
    while (*pch==' ') pch++;
    const char *pchEnd = pch;
    while (*pchEnd!=0 && *pchEnd!=' ') pchEnd++;
    if (pchEnd>pch) astrClasses.push_back(CTString(std::string(pch, pchEnd).c_str()));
    pch = pchEnd;
  }
  const FLOAT fRadius = (FLOAT)iRadius;
  const FLOAT3D vCenter = pl->GetPlacement().pl_PositionVector;
  const ANGLE aFacing = pl->GetPlacement().pl_OrientationAngle(1);
  for (size_t i=0; i<astrClasses.size(); i++) {
    const ANGLE aH = aFacing-60.0f+120.0f*i/Max((size_t)1, astrClasses.size()-1);
    CPlacement3D plEnemy(vCenter + FLOAT3D(-Sin(aH)*fRadius, 0.5f, -Cos(aH)*fRadius), ANGLE3D(aH+180.0f, 0, 0));
    try {
      CEntity *pen = pl->GetWorld()->CreateEntity_t(plEnemy, CTFileName("Classes\\"+astrClasses[i]+".ecl"));
      if (IsDerivedFromClass(pen, "Enemy Base")) {
        ((CEnemyBase *)pen)->m_bBlind = TRUE;
        ((CEnemyBase *)pen)->m_bDeaf = TRUE;
      }
      pen->Initialize();
    } catch (const char *strError) {
      CPrintF("TestArena: %s: %s\n", (const char *)astrClasses[i], strError);
    }
  }
  pl->SetHealth(1000000.0f);
}

// a damage event's inflictor: a player's current weapon
static void DemoInflictor(CEntity *pen, CTString &strDetail)
{
  if (!IsOfClass(pen, "Player") || ((CPlayer *)pen)->GetPlayerWeapons()==NULL) return;
  strDetail.PrintF(" w%d", ((CPlayer *)pen)->GetPlayerWeapons()->m_iCurrentWeapon);
}

// a save's check: the player's load sets PLF_SYNCWEAPON on purpose (its view weapon is
// rebuilt before the next frame), so that bit doesn't count
static void SaveCheckValue(CEntity *pen, const char *strMember, CTString &strValue)
{
  if (!IsOfClass(pen, "Player") || strcmp(strMember, "m_ulFlags")!=0) return;
  strValue.PrintF("%d", ((CPlayer *)pen)->m_ulFlags&~(1UL<<3));   // PLF_SYNCWEAPON (Player.es)
}

void DemoTest_Init(void)
{
  _pDemoBehaviour = &DemoBehaviour;
  _pDemoInflictor = &DemoInflictor;
  _pSaveCheckValue = &SaveCheckValue;
  _pShell->DeclareSymbol("user INDEX ctl_bAimAtEnemies;", (void *)&ctl_bAimAtEnemies);
  _pShell->DeclareSymbol("user void TestArena(CTString, INDEX);", (void *)&TestArena);
}

// does segment v0-v1 pass through the box
static BOOL SegmentHitsBox(const FLOAT3D &v0, const FLOAT3D &v1, const FLOATaabbox3D &box)
{
  FLOAT fMin = 0.0f, fMax = 1.0f;
  for (INDEX i=1; i<=3; i++) {
    const FLOAT fD = v1(i)-v0(i);
    if (Abs(fD)<1e-6f) {
      if (v0(i)<box.Min()(i) || v0(i)>box.Max()(i)) return FALSE;
      continue;
    }
    FLOAT f0 = (box.Min()(i)-v0(i))/fD, f1 = (box.Max()(i)-v0(i))/fD;
    if (f0>f1) Swap(f0, f1);
    fMin = Max(fMin, f0);
    fMax = Min(fMax, f1);
    if (fMin>fMax) return FALSE;
  }
  return TRUE;
}

// nothing between the eye and the enemy: no brush (a ray) and no other model's
// collision box (as it stands; a ray against models would touch SKA animation state
// on this machine only, and the demo would replay differently)
static BOOL InSight(CPlayer *pen, CEntity *penEnemy, const FLOAT3D &vEye, const FLOAT3D &vTarget)
{
  CCastRay crRay(pen, vEye, vTarget);
  crRay.cr_ttHitModels = CCastRay::TT_NONE;
  crRay.cr_bHitTranslucentPortals = FALSE;
  pen->GetWorld()->CastRay(crRay);
  if (crRay.cr_penHit!=NULL) return FALSE;
  {FOREACHINDYNAMICCONTAINER(pen->GetWorld()->wo_cenEntities, CEntity, iten) {
    CEntity *penOther = &*iten;
    if (penOther==pen || penOther==penEnemy || penOther->IsPredictor() || penOther->en_pciCollisionInfo==NULL) continue;
    if (penOther->GetRenderType()!=CEntity::RT_MODEL && penOther->GetRenderType()!=CEntity::RT_SKAMODEL) continue;
    if (SegmentHitsBox(vEye, vTarget, penOther->en_pciCollisionInfo->ci_boxCurrent)) return FALSE;
  }}
  return TRUE;
}

// The aim is worked out in the game tick (DemoTest_TickAim, on the game thread, where
// casting rays is safe) and only read when the input is composed (DemoTest_Aim, on
// the timer thread, which must not touch the world while a tick moves it)
static std::mutex _mxAim;
static BOOL _bAimValid = FALSE;
static FLOAT _aAimRotation[2];   // the accumulated rotation that points the view at the target

void DemoTest_TickAim(CPlayer *pen)
{
  if (!ctl_bAimAtEnemies || pen->IsPredictor() || !_pNetwork->IsPlayerLocal(pen)) return;
  CPlacement3D plView = pen->en_plViewpoint;
  plView.RelativeToAbsolute(pen->GetPlacement());
  // the nearest living enemy in sight (nothing else between: brushes or models), else the nearest
  CEntity *penTarget = NULL;
  FLOAT fBest = 1e9f;
  BOOL bBestSeen = FALSE;
  FLOAT3D vTarget(0, 0, 0);
  {FOREACHINDYNAMICCONTAINER(pen->GetWorld()->wo_cenEntities, CEntity, iten) {
    CEntity *penEnemy = &*iten;
    if (penEnemy->IsPredictor() || !(penEnemy->GetFlags()&ENF_ALIVE) || !IsDerivedFromClass(penEnemy, "Enemy Base")) continue;
    FLOATaabbox3D box;
    penEnemy->GetBoundingBox(box);
    const BOOL bSeen = InSight(pen, penEnemy, plView.pl_PositionVector, box.Center());
    const FLOAT fDistance = (box.Center()-plView.pl_PositionVector).Length();
    if ((bSeen && !bBestSeen) || (bSeen==bBestSeen && fDistance<fBest)) {
      fBest = fDistance; bBestSeen = bSeen; penTarget = penEnemy; vTarget = box.Center();
    }
  }}
  std::lock_guard<std::mutex> lock(_mxAim);
  _bAimValid = penTarget!=NULL;
  if (!_bAimValid) return;
  FLOAT3D vDir = vTarget-plView.pl_PositionVector;
  vDir.Normalize();
  ANGLE3D aWanted;
  DirectionVectorToAngles(vDir, aWanted);
  // from where this tick's action left the view
  _aAimRotation[0] = pen->m_aLastRotation(1)+NormalizeAngle(aWanted(1)-plView.pl_OrientationAngle(1));
  _aAimRotation[1] = pen->m_aLastRotation(2)+(aWanted(2)-plView.pl_OrientationAngle(2));
}

void DemoTest_Aim(CPlayer *pen)
{
  if (!ctl_bAimAtEnemies) return;
  std::lock_guard<std::mutex> lock(_mxAim);
  if (!_bAimValid) return;
  pen->m_aLocalRotation(1) = _aAimRotation[0];
  pen->m_aLocalRotation(2) = _aAimRotation[1];
}
