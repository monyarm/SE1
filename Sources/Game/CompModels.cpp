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

#include "StdAfx.h"
#include "LCDDrawing.h"
#include <Engine/Game/Se1Config.h>
#include <string>
#include <vector>

#ifdef DECL_DLL
#undef DECL_DLL
#endif
#define DECL_DLL
#include "Entities/Common/Particles.h"

#define PARTICLES_NONE            (0L)
#define PARTICLES_AIR_ELEMENTAL   (1L<<1)
#define PARTICLES_LAVA_ELEMENTAL  (1L<<2)

// model's data
static CModelObject _moModel;
static CModelObject _moFloor;
static CPlacement3D _plModel;
static ANGLE3D _aRotation;
static BOOL _bHasFloor = FALSE;
static FLOAT _fFloorY = 0.0f;
static FLOAT _fFOV = 90.0f;
static FLOAT3D _vLightDir = FLOAT3D( -0.2f, -0.2f, -0.2f);
static COLOR _colLight = C_GRAY;
static COLOR _colAmbient = C_vdGRAY;
static COLOR _iParticleType = PARTICLES_NONE;


// model setting values
static CTString _strLastModel = "";
static BOOL _bModelOK = FALSE;

extern FLOAT _fMsgAppearFade;

static CModelObject *AddAttachment_t(CModelObject *pmoParent, INDEX iPosition,
   const CTFileName &fnmModel, INDEX iAnim,
   const CTFileName &fnmTexture,
   const CTFileName &fnmReflection=CTFILENAME(""),
   const CTFileName &fnmSpecular=CTFILENAME(""))
{
  CAttachmentModelObject *pamo = pmoParent->AddAttachmentModel(iPosition);
  ASSERT(pamo!=NULL);
  pamo->amo_moModelObject.SetData_t(fnmModel);
  pamo->amo_moModelObject.PlayAnim(iAnim, AOF_LOOPING);
  pamo->amo_moModelObject.mo_toTexture.SetData_t(fnmTexture);
  pamo->amo_moModelObject.mo_toReflection.SetData_t(fnmReflection);
  pamo->amo_moModelObject.mo_toSpecular.SetData_t(fnmSpecular);
  return &pamo->amo_moModelObject;
}

// Builds an engine filename from a std::string (module paths use backslashes).
static CTFileName FN(const std::string &s) { return CTFileName(s.c_str(), 0); }

// Applies a data-driven attachment list, recursively (an attachment of an
// attachment is used for e.g. the rotating cannon's nested muzzle).
static void ApplyCompModelAttachments(CModelObject *pmo,
    const std::vector<Se1CompModelAttachment> &atts)
{
  for (const Se1CompModelAttachment &a : atts) {
    CModelObject *pmoAtt = AddAttachment_t(pmo, a.position,
      FN(a.model), a.anim,
      FN(a.texture),
      FN(a.reflection),
      FN(a.specular));
    if (a.hasAngle) {
      CAttachmentModelObject *pamo = pmo->GetAttachmentModel(a.position);
      pamo->amo_plRelative.pl_OrientationAngle =
        ANGLE3D(a.angle[0], a.angle[1], a.angle[2]);
    }
    if (a.hasStretch)
      pmoAtt->StretchModel(FLOAT3D(a.stretch[0], a.stretch[1], a.stretch[2]));
    ApplyCompModelAttachments(pmoAtt, a.attachments);
  }
}

// Applies one data-driven preview model over the reset defaults.
static void ApplyCompModel(CModelObject *pmo, const Se1CompModel &cm)
{
  if (!cm.model.empty()) pmo->SetData_t(FN(cm.model));
  if (cm.hasAnim) pmo->PlayAnim(cm.anim, AOF_LOOPING);
  if (!cm.texture.empty()) pmo->mo_toTexture.SetData_t(FN(cm.texture));
  if (!cm.bump.empty()) pmo->mo_toBump.SetData_t(FN(cm.bump));
  if (!cm.reflection.empty()) pmo->mo_toReflection.SetData_t(FN(cm.reflection));
  if (!cm.specular.empty()) pmo->mo_toSpecular.SetData_t(FN(cm.specular));
  ApplyCompModelAttachments(pmo, cm.attachments);
  if (cm.hasPlacement)
    _plModel = CPlacement3D(
      FLOAT3D(cm.pos[0], cm.pos[1], cm.pos[2]),
      ANGLE3D(cm.angle[0], cm.angle[1], cm.angle[2]));
  if (cm.hasRotation) _aRotation = ANGLE3D(cm.rotation[0], cm.rotation[1], cm.rotation[2]);
  if (cm.hasFov) _fFOV = cm.fov;
  if (cm.hasLightDir) _vLightDir = FLOAT3D(cm.lightDir[0], cm.lightDir[1], cm.lightDir[2]);
  if (cm.hasColLight) _colLight = cm.colLight;
  if (cm.hasColAmbient) _colAmbient = cm.colAmbient;
  if (cm.hasColBlend) pmo->mo_colBlendColor = cm.colBlend;
  if (cm.hasParticleType) _iParticleType = cm.particleType;
  if (cm.hasFloor) _bHasFloor = cm.floor;
  if (cm.hasFloorY) _fFloorY = cm.floorY;
  if (cm.hasStretch) {
    if (cm.stretchRelative)
      pmo->StretchModelRelative(FLOAT3D(cm.stretch[0], cm.stretch[1], cm.stretch[2]));
    else
      pmo->StretchModel(FLOAT3D(cm.stretch[0], cm.stretch[1], cm.stretch[2]));
  }
}

extern void SetupCompModel_t(const CTString &strName)
{
  CModelObject *pmo = &_moModel;
  _aRotation = ANGLE3D(0,0,0);
  _bHasFloor = FALSE;
  _fFloorY = 0.0f;
  _fFOV = 90.0f;
  _vLightDir = FLOAT3D( -0.2f, -0.2f, -0.2f);
  _colLight = C_GRAY;
  _colAmbient = C_vdGRAY;
  _iParticleType = PARTICLES_NONE;
  std::string strFloorModel, strFloorTexture;
  SE_ConfigGetCompModelFloor(strFloorModel, strFloorTexture);
  _moFloor.SetData_t(FN(strFloorModel));
  _moFloor.mo_toTexture.SetData_t(FN(strFloorTexture));
  pmo->mo_colBlendColor = 0xFFFFFFFF;

  // Preview models are data-driven (games/Sam1/<GAME>/models/<Name>.toml). An
  // unknown name is fatal, exactly as the old compiled-in chain was.
  Se1CompModel cm;
  if (SE_ConfigGetCompModel((const char *)strName, cm)) {
    ApplyCompModel(pmo, cm);
    return;
  }

  ThrowF_t(TRANS("Unknown model '%s'"), (const char *) strName);
}

void RenderMessageModel(CDrawPort *pdp, const CTString &strModel)
{
  // if new model, or the model clock switched (its animations started on the other one)
  extern INDEX cmp_bSmoothModels;
  static INDEX iSetupClock = -1;
  if (_strLastModel!=strModel || iSetupClock!=cmp_bSmoothModels) {
    _strLastModel=strModel;
    iSetupClock=cmp_bSmoothModels;
    _bModelOK = FALSE;
    // try to
    try {
      // load model
      SetupCompModel_t(strModel);
      _bModelOK = TRUE;
    // if failed
    } catch (const char *strError) {
      // report error
      CPrintF("Cannot setup model '%s':\n%s\n", (const char *) strModel, (const char *)strError);
      // do nothing
      return;
    }
  }

  // if model is not loaded ok
  if (!_bModelOK) {
    // do nothing
    return;
  }

  // for each eye
  for (INDEX iEye=STEREO_LEFT; iEye<=(Stereo_IsEnabled()?STEREO_RIGHT:STEREO_LEFT); iEye++) {
    // prepare projection
    CRenderModel rm;
    CPerspectiveProjection3D pr;
    pr.FOVL() = AngleDeg(_fFOV);
    pr.ScreenBBoxL() = FLOATaabbox2D(
      FLOAT2D(0.0f, 0.0f),
      FLOAT2D((float)pdp->GetWidth(), (float)pdp->GetHeight())
    );
    pr.AspectRatioL() = 1.0f;
    pr.FrontClipDistanceL() = 0.3f;
    pr.ViewerPlacementL() = CPlacement3D(FLOAT3D(0,0,0), ANGLE3D(0,0,0));
  
    // setup stereo rendering
    Stereo_SetBuffer(iEye);
    Stereo_AdjustProjection(pr, iEye, 0.16f);

    pdp->FillZBuffer(1.0f);

    // initialize rendering
    CAnyProjection3D apr;
    apr = pr;
    BeginModelRenderingView(apr, pdp);
    rm.rm_vLightDirection = _vLightDir;
    const FLOAT fDistance = 1.0f+ 10.f*(1.0f/(_fMsgAppearFade+0.01f) - 1.0f/(1.0f+0.01f));

    // if model needs floor
    if( _bHasFloor) {
      // set floor's position
      CPlacement3D pl = _plModel;
      pl.pl_OrientationAngle = ANGLE3D(0,0,0);
      pl.pl_PositionVector   = _plModel.pl_PositionVector;
      pl.pl_PositionVector(2) += _fFloorY;
      pl.pl_PositionVector(3) *= fDistance;
      // render the floor, tinted in the NETRICSA preset's floor colour; its own
      // render model, since SetupModelRendering multiplies the blend into it
      CRenderModel rmFloor;
      rmFloor.rm_vLightDirection = _vLightDir;
      rmFloor.SetObjectPlacement(pl);
      rmFloor.rm_colLight   = C_WHITE;
      rmFloor.rm_colAmbient = C_WHITE;
      _moFloor.mo_colBlendColor = (_LCDGetPreset().floorTint >= 0
        ? (COLOR)_LCDGetPreset().floorTint : C_WHITE) | CT_OPAQUE;
      rmFloor.rm_fDistanceFactor = -999;
      _moFloor.SetupModelRendering(rmFloor);
      _moFloor.RenderModel(rmFloor);
    }

    // set model's position
    CPlacement3D pl;
    pl.pl_OrientationAngle   = _plModel.pl_OrientationAngle + _aRotation*_pTimer->GetLerpedCurrentTick();
    pl.pl_PositionVector     = _plModel.pl_PositionVector;
    pl.pl_PositionVector(3) *= fDistance / pdp->dp_fWideAdjustment;
    rm.SetObjectPlacement(pl);

    // render the model
    rm.rm_colLight   = _colLight;
    rm.rm_colAmbient = _colAmbient;
    rm.rm_fDistanceFactor = -999; // force highest mip disregarding stretch factors
    _moModel.SetupModelRendering(rm);
    FLOATplane3D plFloorPlane = FLOATplane3D( FLOAT3D( 0.0f, 1.0f, 0.0f), _plModel.pl_PositionVector(2)+_fFloorY);
    CPlacement3D plLightPlacement = CPlacement3D( _plModel.pl_PositionVector
                                  + rm.rm_vLightDirection * _plModel.pl_PositionVector(3) *5, ANGLE3D(0,0,0));
    _moModel.RenderShadow( rm, plLightPlacement, 200.0f, 200.0f, 1.0f, plFloorPlane);
    _moModel.RenderModel(rm);

    // render particles
    if (_iParticleType!=PARTICLES_NONE) {
      Particle_PrepareSystem(pdp, apr);
      Particle_PrepareEntity( 1, 0, 0, NULL);
      switch(_iParticleType) {
      case PARTICLES_AIR_ELEMENTAL:
        Particles_AirElemental_Comp(&_moModel, 1.0f, 1.0f, pl);
        break;
      case PARTICLES_LAVA_ELEMENTAL:
        Particles_Burning_Comp(&_moModel, 0.25f, pl);
        break;
      }
      Particle_EndSystem();
    }
    EndModelRenderingView();
  }
  Stereo_SetBuffer(STEREO_BOTH);
}
