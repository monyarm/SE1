// The editors' reader of 3D files for the engine (CObject3D::LoadAny3DFormat_t, through
// _pfnRead3DMesh_t): LightWave, Wavefront OBJ and 3D Studio, all through assimp.
//
// assimp gives every polygon corner its own vertex; the engine wants the points the
// corners share. A point is a position: corners at the same position are one point
// (two distinct points exactly on top of each other become one too), each with the
// texture vertices its corners use. The order is assimp's (its meshes, then their
// faces), the same for every frame of a model, since the frames share their polygons:
// model scripts take one file per animation frame and need that. If two frames still
// come out different, the engine says so ("wrong number of points").
#include "EditorKit.h"
#include <Engine/Math/Object3D.h>
#include <Engine/Templates/StaticStackArray.cpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <cstring>
#include <map>
#include <tuple>

void EdRead3DMesh_t(const UBYTE *pubData, SLONG slSize, const CTString &strExt, CObject3DMesh &mesh)
{
  Assimp::Importer imp;
  const char *strHint = ((const char *)strExt)[0] == '.' ? (const char *)strExt + 1 : (const char *)strExt;
  const aiScene *pScene = imp.ReadFileFromMemory(pubData, slSize, aiProcess_Triangulate, strHint);
  if (pScene == NULL) ThrowF_t("Unable to load 3D object: %s", imp.GetErrorString());
  // assimp turns LightWave's left-handed coordinates around (Z negated, winding
  // reversed); the engine converts LightWave's own, as it always did. LightWave's
  // texture V runs the engine's way already, the other formats' the other way up.
  const bool bLightWave = strExt == ".lwo" || strExt == ".lwob" || strExt == ".lw";

  for (unsigned iMat = 0; iMat < pScene->mNumMaterials; iMat++) {
    CObject3DMesh::Material &m = mesh.m_amMaterials.Push();
    aiString strName;
    pScene->mMaterials[iMat]->Get(AI_MATKEY_NAME, strName);
    m.m_strName = strName.length > 0 ? strName.C_Str() : "Default";
    aiColor3D col(0.6f, 0.6f, 0.6f);
    pScene->mMaterials[iMat]->Get(AI_MATKEY_COLOR_DIFFUSE, col);
    m.m_colColor = RGBToColor(UBYTE(Clamp(col.r, 0.0f, 1.0f)*255), UBYTE(Clamp(col.g, 0.0f, 1.0f)*255),
                              UBYTE(Clamp(col.b, 0.0f, 1.0f)*255));
  }

  bool bMapping = false;
  for (unsigned iMesh = 0; iMesh < pScene->mNumMeshes; iMesh++) bMapping |= pScene->mMeshes[iMesh]->HasTextureCoords(0);
  // the points by their exact position, the texture vertices by point and UV
  std::map<std::tuple<float, float, float>, INDEX> mapPoints;
  std::map<std::tuple<INDEX, float, float>, INDEX> mapTexVertices;
  for (unsigned iMesh = 0; iMesh < pScene->mNumMeshes; iMesh++) {
    const aiMesh *pm = pScene->mMeshes[iMesh];
    std::vector<INDEX> aiPoint(pm->mNumVertices), aiTexVertex(pm->mNumVertices, -1);
    for (unsigned i = 0; i < pm->mNumVertices; i++) {
      aiVector3D v = pm->mVertices[i];
      if (bLightWave) v.z = -v.z;
      auto itPoint = mapPoints.find(std::make_tuple(v.x, v.y, v.z));
      if (itPoint == mapPoints.end()) {
        itPoint = mapPoints.emplace(std::make_tuple(v.x, v.y, v.z), mesh.m_avVertices.Count()).first;
        mesh.m_avVertices.Push() = FLOAT3D(v.x, v.y, v.z);
      }
      aiPoint[i] = itPoint->second;
      if (!bMapping) continue;
      const float fU = pm->HasTextureCoords(0) ? pm->mTextureCoords[0][i].x : 0.0f;
      float fV = pm->HasTextureCoords(0) ? pm->mTextureCoords[0][i].y : 0.0f;
      if (!bLightWave && pm->HasTextureCoords(0)) fV = 1.0f - fV;
      auto itTex = mapTexVertices.find(std::make_tuple(aiPoint[i], fU, fV));
      if (itTex == mapTexVertices.end()) {
        itTex = mapTexVertices.emplace(std::make_tuple(aiPoint[i], fU, fV), mesh.m_avTextureVertices.Count()).first;
        mesh.m_avTextureVertices.Push() = FLOAT2D(fU, fV);
      }
      aiTexVertex[i] = itTex->second;
    }
    // triangles (lines and points, such as LightWave bones, are not geometry)
    for (unsigned iFace = 0; iFace < pm->mNumFaces; iFace++) {
      const aiFace &f = pm->mFaces[iFace];
      if (f.mNumIndices != 3) continue;
      CObject3DMesh::Triangle &t = mesh.m_atTriangles.Push();
      for (INDEX j = 0; j < 3; j++) {
        const unsigned iCorner = f.mIndices[bLightWave ? 2-j : j];
        t.t_iVtx[j] = aiPoint[iCorner];
        t.t_iTVtx[j] = aiTexVertex[iCorner];
      }
      t.t_iMaterial = pm->mMaterialIndex;
    }
  }
  if (mesh.m_atTriangles.Count() == 0) ThrowF_t("The 3D object has no polygons.");
}
