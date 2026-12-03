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

806
%{
#include "Entities/StdH/StdH.h"
#include "Models/Items/ItemHolder/ItemHolder.h"
#include "Entities/Common/Ammo.h"
%}

uses "Entities/Item";

// ammo type 
enum AmmoPackType {
  1 APT_CUSTOM        "Custom pack",
  2 APT_SERIOUS       "Serious pack",
};

// event for sending through receive item
event EAmmoPackItem {
  CEntityPointer penPack,   // the pack: its amounts are per ammo type (CAmmoPack::Amount)
};

class CAmmoPack : CItem {
name      "Ammo Pack";
thumbnail "Thumbnails\\AmmoPack.tbn";

properties:
  1 enum AmmoPackType  m_aptPackType    "Type" 'Y' = APT_CUSTOM,     // pack type

// 10-17: the amounts per ammo type, now data (ammo.lua `old_pack` maps old levels);
// retired, never reuse these numbers

{
  // the amount of every ammo type, by Ammo_Types() index; empty until read or
  // first used (a new pack then gets each type's `pack` amount)
  CStaticStackArray<INDEX> m_aiAmount;
}

components:
  0 class   CLASS_BASE        "Classes\\Item.ecl",

// ********* BACK PACK *********
 60 model   MODEL_BACKPACK      "Models\\Items\\PowerUps\\BackPack\\BackPack.mdl",
 61 texture TEXTURE_BACKPACK    "Models\\Items\\PowerUps\\BackPack\\BackPack.tex",

// ********* SERIOUS PACK *********
 70 model   MODEL_SERIOUSPACK      "Models\\Items\\PowerUps\\SeriousPack\\SeriousPack.mdl",
 71 texture TEXTURE_SERIOUSPACK    "Models\\Items\\PowerUps\\SeriousPack\\SeriousPack.tex",

// ************** FLARE FOR EFFECT **************
100 texture TEXTURE_FLARE "Models\\Items\\Flares\\Flare.tex",
101 model   MODEL_FLARE "Models\\Items\\Flares\\Flare.mdl",

// ************** SOUNDS **************
213 sound SOUND_PICK             "Sounds\\Items\\Ammo.wav",

functions:
  // the amount of ammo type iType this pack gives
  INDEX Amount(INDEX iType)
  {
    AmountReady();
    return m_aiAmount[iType];
  }
  void AmountReady(void)
  {
    while (m_aiAmount.Count() < (INDEX)Ammo_Types().size()) {
      m_aiAmount.Push() = Ammo_Types()[m_aiAmount.Count()].pack;
    }
  }

  // the amounts are saved by type name, after the properties
  void Write_t(CTStream *ostr) // throw char *
  {
    CItem::Write_t(ostr);
    AmountReady();
    ostr->WriteID_t("APAK");
    (*ostr)<<m_aiAmount.Count();
    for (INDEX i=0; i<m_aiAmount.Count(); i++) {
      CTString strKey = Ammo_Types()[i].key.c_str();
      (*ostr)<<strKey<<m_aiAmount[i];
    }
  }
  void Read_t(CTStream *istr) // throw char *
  {
    CItem::Read_t(istr);
    // what was read decides every type; one it doesn't name gives none
    m_aiAmount.PopAll();
    for (INDEX i=0; i<(INDEX)Ammo_Types().size(); i++) { m_aiAmount.Push() = 0; }
    if (istr->PeekID_t()==CChunkID("APAK")) {
      istr->ExpectID_t("APAK");
      INDEX ct;
      (*istr)>>ct;
      for (INDEX i=0; i<ct; i++) {
        CTString strKey;
        INDEX iAmount;
        (*istr)>>strKey>>iAmount;
        const INDEX iType = Ammo_TypeIndex((const char *)strKey);
        if (iType>=0) { m_aiAmount[iType] = iAmount; }
      }
    } else {
      // a level or save from before: the amounts were properties, which ammo.lua names
      for (INDEX i=0; i<m_aiAmount.Count(); i++) {
        if (Ammo_Types()[i].old_pack>=0) { GetRetiredProperty(Ammo_Types()[i].old_pack, m_aiAmount[i]); }
      }
    }
  }
  export void Copy(CEntity &enOther, ULONG ulFlags)
  {
    CItem::Copy(enOther, ulFlags);
    m_aiAmount = ((CAmmoPack *)&enOther)->m_aiAmount;
  }

  // the amounts are the editor's data fields, one per ammo type
  INDEX GetDataFieldCount(void)
  {
    return (INDEX)Ammo_Types().size();
  }
  CTString GetDataFieldName(INDEX iField)
  {
    return Ammo_Types()[iField].label.c_str();
  }
  INDEX GetDataField(INDEX iField)
  {
    return Amount(iField);
  }
  void SetDataField(INDEX iField, INDEX iValue)
  {
    AmountReady();
    m_aiAmount[iField] = iValue;
  }

  void Precache(void) {
    PrecacheSound(SOUND_PICK);
  }

  // render particles
  void RenderParticles(void)
  {
    // no particles when not existing or in DM modes
    if (GetRenderType()!=CEntity::RT_MODEL || GetSP()->sp_gmGameMode>CSessionProperties::GM_COOPERATIVE
      || !ShowItemParticles())
    {
      return;
    }

    Particles_Spiral(this, 3.0f*0.5f, 2.5f*0.5f, PT_STAR04, 10);
  }

  /* Fill in entity statistics - for AI purposes only */
  BOOL FillEntityStatistics(EntityStats *pes)
  {
    pes->es_ctCount = 1;
    pes->es_ctAmmount = 1;
    // compile description and value
    pes->es_strName = "Back pack:";
    pes->es_fValue = 0;
    for (INDEX i=0; i<(INDEX)Ammo_Types().size(); i++) {
      pes->es_strName.PrintF("%s %d %s,", (const char *)pes->es_strName, Amount(i), Ammo_Types()[i].label.c_str());
      pes->es_fValue += Amount(i)*Ammo_Types()[i].value;
    }

    pes->es_iScore = 0;
    return TRUE;
  }

  // set ammo properties depending on ammo type
  void SetProperties(void)
  {
    switch (m_aptPackType)
    {
      case APT_SERIOUS:
        m_strDescription = "Serious:";
        // set appearance
        AddItem(MODEL_SERIOUSPACK, TEXTURE_SERIOUSPACK, 0,0,0);
        AddFlare(MODEL_FLARE, TEXTURE_FLARE, FLOAT3D(0,0.75f,0), FLOAT3D(2,2,1.3f) );
        StretchItem(FLOAT3D(0.5f, 0.5f, 0.5f));
        break;
      case APT_CUSTOM:
        m_strDescription = "Custom:";
        // set appearance
        AddItem(MODEL_BACKPACK, TEXTURE_BACKPACK, 0,0,0);
        AddFlare(MODEL_FLARE, TEXTURE_FLARE, FLOAT3D(0,0.75f,0), FLOAT3D(2,2,1.3f) );
        StretchItem(FLOAT3D(0.5f, 0.5f, 0.5f));
        break;
      default: ASSERTALWAYS("Uknown ammo");
    }

    m_fValue = 1.0f;
    m_fRespawnTime = (m_fCustomRespawnTime>0) ? m_fCustomRespawnTime : 30.0f; 
    for (INDEX i=0; i<(INDEX)Ammo_Types().size(); i++) {
      if (Amount(i) != 0) {
        m_strDescription.PrintF("%s: %s (%d)", (const char *) m_strDescription, Ammo_Types()[i].label.c_str(), Amount(i));
      }
    }
  }

  void AdjustDifficulty(void)
  {
    //m_fValue = ceil(m_fValue*GetSP()->sp_fAmmoQuantity);

    if (GetSP()->sp_bInfiniteAmmo && m_penTarget==NULL) {
      Destroy();
    }
  }

procedures:
  ItemCollected(EPass epass) : CItem::ItemCollected
  {
    ASSERT(epass.penOther!=NULL);

    // if ammo stays
    if (GetSP()->sp_bAmmoStays && !(m_bPickupOnce||m_bRespawn)) {
      // if already picked by this player
      BOOL bWasPicked = MarkPickedBy(epass.penOther);
      if (bWasPicked) {
        // don't pick again
        return;
      }
    }

    // send ammo to entity
    EAmmoPackItem eAmmo;
    eAmmo.penPack = this;
    // if health is received
    if (epass.penOther->ReceiveItem(eAmmo)) {
      // play the pickup sound
      m_soPick.Set3DParameters(50.0f, 1.0f, 1.0f, 1.0f);
      PlaySound(m_soPick, SOUND_PICK, SOF_3D);
      m_fPickSoundLen = GetSoundLength(SOUND_PICK);
      if (!GetSP()->sp_bAmmoStays || (m_bPickupOnce||m_bRespawn)) {
        jump CItem::ItemReceived();
      }
    }
    return;
  };

  Main() {
    for (INDEX i=0; i<(INDEX)Ammo_Types().size(); i++) {
      AmountReady();
      m_aiAmount[i] = Clamp(m_aiAmount[i], INDEX(0), INDEX(Ammo_Types()[i].max));
    }

    Initialize();     // initialize base class
    StartModelAnim(ITEMHOLDER_ANIM_MEDIUMOSCILATION, AOF_LOOPING|AOF_NORESTART);
    ForceCollisionBoxIndexChange(ITEMHOLDER_COLLISION_BOX_MEDIUM);
    SetProperties();  // set properties

    jump CItem::ItemLoop();
  };
};
