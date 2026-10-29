// The editors' reader of 3D files for the engine (CObject3D::LoadAny3DFormat_t, through
// _pfnRead3DMesh_t). LightWave objects are read here: model scripts take one per
// animation frame, and the frames (and the saved models' mapping and attachments)
// number vertices as the file's point list does, and DEFINE_MAPPING pairs an opened
// object with its unwrapped copy point by point, seams split into points on top of
// each other (Croteam's HeadMan tutorial). assimp doesn't keep that list: it splits
// points per surface and per corner and drops their order, and joining its corners
// back by position merges the seams. This is the editors' one LightWave reader;
// Wavefront OBJ and 3D Studio go through assimp.
//
// The LightWave reader follows NewTek's format documents: "Object Files (LWO2)",
// November 9, 2001 (LightWave 6 and later), and "Lightwave 3D Object File Format"
// by Allen Hastings and Stuart Ferguson, 1994 (LWOB, LightWave 5 and earlier).
#include "EditorKit.h"
#include <Engine/Math/Object3D.h>
#include <Engine/Templates/StaticStackArray.cpp>
#include <assimp/Importer.hpp>
#include <assimp/scene.h>
#include <assimp/postprocess.h>
#include <map>
#include <string>
#include <vector>

namespace {

// big-endian IFF reading, bounded by the data
struct CReader {
  const UBYTE *r_pub;
  SLONG r_slSize;
  SLONG r_slAt = 0;
  bool Has(SLONG sl) const { return r_slAt + sl <= r_slSize; }
  ULONG U4(void) {
    if (!Has(4)) ThrowF_t("LightWave object is cut short.");
    const UBYTE *p = r_pub + r_slAt; r_slAt += 4;
    return (ULONG(p[0])<<24) | (ULONG(p[1])<<16) | (ULONG(p[2])<<8) | p[3];
  }
  UWORD U2(void) {
    if (!Has(2)) ThrowF_t("LightWave object is cut short.");
    const UBYTE *p = r_pub + r_slAt; r_slAt += 2;
    return UWORD((p[0]<<8) | p[1]);
  }
  UBYTE U1(void) {
    if (!Has(1)) ThrowF_t("LightWave object is cut short.");
    return r_pub[r_slAt++];
  }
  FLOAT F4(void) { ULONG ul = U4(); FLOAT f; memcpy(&f, &ul, 4); return f; }
  // a variable-length index (LWO2)
  ULONG VX(void) {
    if (Has(1) && r_pub[r_slAt] == 0xFF) return U4() & 0x00FFFFFF;
    return U2();
  }
  // a zero-terminated string padded to an even length
  std::string S0(void) {
    std::string str;
    while (Has(1) && r_pub[r_slAt] != 0) str += char(r_pub[r_slAt++]);
    r_slAt++;
    if (str.size() % 2 == 0) r_slAt++;
    return str;
  }
};

ULONG ID4(const char *str) { return (ULONG(str[0])<<24) | (ULONG(str[1])<<16) | (ULONG(str[2])<<8) | str[3]; }

void AddTriangles(CObject3DMesh &mesh, const std::vector<INDEX> &aiVtx, const std::vector<INDEX> &aiTVtx, INDEX iMaterial)
{
  // a polygon as a fan of triangles
  for (size_t i = 2; i < aiVtx.size(); i++) {
    CObject3DMesh::Triangle &t = mesh.m_atTriangles.Push();
    const size_t ai[3] = {0, i-1, i};
    for (INDEX j = 0; j < 3; j++) {
      t.t_iVtx[j] = aiVtx[ai[j]];
      t.t_iTVtx[j] = aiTVtx[ai[j]];
    }
    t.t_iMaterial = iMaterial;
  }
}

void ReadLWO_t(const UBYTE *pubData, SLONG slSize, CObject3DMesh &mesh)
{
  CReader r = {pubData, slSize};
  if (r.U4() != ID4("FORM")) ThrowF_t("Not a LightWave object.");
  const SLONG slEnd = Min(SLONG(r.U4()) + 8, slSize);
  const ULONG ulType = r.U4();
  const bool bLWO2 = ulType == ID4("LWO2");
  if (!bLWO2 && ulType != ID4("LWOB") && ulType != ID4("LWLO")) ThrowF_t("Not a LightWave object.");

  std::vector<std::string> astrSurfaces;           // SRFS (LWOB) or TAGS (LWO2)
  std::map<std::string, COLOR> mapSurfaceColors;   // SURF COLR
  std::vector<std::vector<INDEX>> aaiPolygons;     // their points, offset per layer
  std::vector<INDEX> aiPolygonSurfaces;
  std::map<INDEX, FLOAT2D> mapPointUV;                     // VMAP TXUV
  std::map<std::pair<INDEX, INDEX>, FLOAT2D> mapPolyPointUV;  // VMAD TXUV (poly, point)
  INDEX iLayerPoints = 0, iLayerPolygons = 0;

  while (r.r_slAt + 8 <= slEnd) {
    const ULONG ulChunk = r.U4();
    const SLONG slChunk = r.U4();
    const SLONG slNext = r.r_slAt + slChunk + (slChunk & 1);
    if (slNext > slSize) ThrowF_t("LightWave object is cut short.");
    const SLONG slChunkEnd = r.r_slAt + slChunk;
    if (ulChunk == ID4("LAYR")) {
      iLayerPoints = mesh.m_avVertices.Count();
      iLayerPolygons = (INDEX)aaiPolygons.size();
    } else if (ulChunk == ID4("PNTS")) {
      iLayerPoints = mesh.m_avVertices.Count();
      while (r.r_slAt + 12 <= slChunkEnd) {
        FLOAT3D &v = mesh.m_avVertices.Push();
        v(1) = r.F4(); v(2) = r.F4(); v(3) = r.F4();
      }
    } else if (ulChunk == ID4("SRFS") || ulChunk == ID4("TAGS")) {
      while (r.r_slAt < slChunkEnd) astrSurfaces.push_back(r.S0());
    } else if (ulChunk == ID4("POLS") && !bLWO2) {
      // LWOB: count, points, surface (1-based; negative: detail polygons follow)
      while (r.r_slAt + 2 <= slChunkEnd) {
        const UWORD ctVtx = r.U2();
        std::vector<INDEX> ai;
        for (UWORD i = 0; i < ctVtx; i++) ai.push_back(iLayerPoints + r.U2());
        SWORD swSurface = (SWORD)r.U2();
        if (swSurface < 0) { swSurface = -swSurface; r.U2(); }
        aaiPolygons.push_back(ai);
        // LWOB: an index into SRFS, all of which are surfaces
        aiPolygonSurfaces.push_back(swSurface - 1);
      }
    } else if (ulChunk == ID4("POLS")) {
      // LWO2: faces only (patches, curves and bones are not geometry)
      const ULONG ulPolType = r.U4();
      iLayerPolygons = (INDEX)aaiPolygons.size();
      while (r.r_slAt + 2 <= slChunkEnd) {
        const UWORD ctVtx = r.U2() & 0x03FF;
        std::vector<INDEX> ai;
        for (UWORD i = 0; i < ctVtx; i++) ai.push_back(iLayerPoints + r.VX());
        if (ulPolType == ID4("FACE")) {
          aaiPolygons.push_back(ai);
          // set by PTAG SURF; -1 for a polygon it doesn't tag
          aiPolygonSurfaces.push_back(-1);
        }
      }
    } else if (ulChunk == ID4("PTAG")) {
      if (r.U4() == ID4("SURF")) {
        while (r.r_slAt + 4 <= slChunkEnd) {
          const INDEX iPoly = iLayerPolygons + r.VX();
          const UWORD uwTag = r.U2();
          if (iPoly < (INDEX)aiPolygonSurfaces.size()) aiPolygonSurfaces[iPoly] = uwTag;
        }
      }
    } else if (ulChunk == ID4("VMAP") || ulChunk == ID4("VMAD")) {
      const ULONG ulMapType = r.U4();
      const UWORD uwDim = r.U2();
      r.S0();
      const bool bUV = ulMapType == ID4("TXUV") && uwDim == 2;
      while (bUV && r.r_slAt < slChunkEnd) {
        const INDEX iPoint = iLayerPoints + r.VX();
        if (ulChunk == ID4("VMAD")) {
          const INDEX iPoly = iLayerPolygons + r.VX();
          FLOAT2D &uv = mapPolyPointUV[{iPoly, iPoint}];
          uv(1) = r.F4(); uv(2) = r.F4();
        } else {
          FLOAT2D &uv = mapPointUV[iPoint];
          uv(1) = r.F4(); uv(2) = r.F4();
        }
      }
    } else if (ulChunk == ID4("SURF")) {
      const std::string strName = r.S0();
      if (bLWO2) r.S0();  // the source surface
      // its colour: COLR (LWOB: 4 bytes; LWO2: 3 floats)
      while (r.r_slAt + 6 <= slChunkEnd) {
        const ULONG ulSub = r.U4();
        const SLONG slSub = bLWO2 ? r.U2() : r.U2();
        const SLONG slSubNext = r.r_slAt + slSub + (slSub & 1);
        if (ulSub == ID4("COLR")) {
          if (bLWO2) {
            const FLOAT fR = r.F4(), fG = r.F4(), fB = r.F4();
            mapSurfaceColors[strName] = RGBToColor(UBYTE(Clamp(fR, 0.0f, 1.0f)*255), UBYTE(Clamp(fG, 0.0f, 1.0f)*255),
                                                   UBYTE(Clamp(fB, 0.0f, 1.0f)*255));
          } else {
            const UBYTE ubR = r.U1(), ubG = r.U1(), ubB = r.U1();
            mapSurfaceColors[strName] = RGBToColor(ubR, ubG, ubB);
          }
        }
        r.r_slAt = slSubNext;
      }
    }
    r.r_slAt = slNext;
  }

  // the materials: the surfaces the polygons use, in tag order (TAGS also holds part
  // and smoothing group names), and "Default" for polygons without one
  std::map<INDEX, INDEX> mapTagMaterial;
  bool bDefault = false;
  for (INDEX iTag : aiPolygonSurfaces) {
    if (iTag >= 0 && iTag < (INDEX)astrSurfaces.size()) mapTagMaterial[iTag] = 0; else bDefault = true;
  }
  for (auto &pr : mapTagMaterial) {
    pr.second = mesh.m_amMaterials.Count();
    CObject3DMesh::Material &m = mesh.m_amMaterials.Push();
    const std::string &str = astrSurfaces[pr.first];
    m.m_strName = str.c_str();
    m.m_colColor = mapSurfaceColors.count(str) ? mapSurfaceColors[str] : C_GRAY;
  }
  const INDEX iDefaultMaterial = mesh.m_amMaterials.Count();
  if (bDefault) {
    CObject3DMesh::Material &m = mesh.m_amMaterials.Push();
    m.m_strName = "Default";
    m.m_colColor = C_GRAY;
  }
  // texture vertices: one per point that has a UV (as its index), then the polygon ones
  const bool bMapping = !mapPointUV.empty() || !mapPolyPointUV.empty();
  if (bMapping) {
    for (INDEX i = 0; i < mesh.m_avVertices.Count(); i++) {
      mesh.m_avTextureVertices.Push() = mapPointUV.count(i) ? mapPointUV[i] : FLOAT2D(0, 0);
    }
  }
  for (size_t iPoly = 0; iPoly < aaiPolygons.size(); iPoly++) {
    const std::vector<INDEX> &aiVtx = aaiPolygons[iPoly];
    if (aiVtx.size() < 3) continue;
    std::vector<INDEX> aiTVtx(aiVtx.size(), -1);
    for (size_t i = 0; i < aiVtx.size() && bMapping; i++) {
      auto it = mapPolyPointUV.find({(INDEX)iPoly, aiVtx[i]});
      if (it != mapPolyPointUV.end()) {
        aiTVtx[i] = mesh.m_avTextureVertices.Count();
        mesh.m_avTextureVertices.Push() = it->second;
      } else {
        aiTVtx[i] = aiVtx[i];
      }
    }
    const INDEX iTag = aiPolygonSurfaces[iPoly];
    AddTriangles(mesh, aiVtx, aiTVtx, mapTagMaterial.count(iTag) ? mapTagMaterial[iTag] : iDefaultMaterial);
  }
}

// OBJ and 3DS: every mesh of the scene, joined
void ReadAssimp_t(const UBYTE *pubData, SLONG slSize, const CTString &strExt, CObject3DMesh &mesh)
{
  Assimp::Importer imp;
  const char *strHint = ((const char *)strExt)[0] == '.' ? (const char *)strExt + 1 : (const char *)strExt;
  const aiScene *pScene = imp.ReadFileFromMemory(pubData, slSize,
    aiProcess_Triangulate|aiProcess_JoinIdenticalVertices|aiProcess_SortByPType, strHint);
  if (pScene == NULL) ThrowF_t("Unable to load 3D object: %s", imp.GetErrorString());
  for (unsigned iMat = 0; iMat < pScene->mNumMaterials; iMat++) {
    CObject3DMesh::Material &m = mesh.m_amMaterials.Push();
    aiString strName;
    pScene->mMaterials[iMat]->Get(AI_MATKEY_NAME, strName);
    m.m_strName = strName.length > 0 ? strName.C_Str() : "Default";
    aiColor3D col(0.5f, 0.5f, 0.5f);
    pScene->mMaterials[iMat]->Get(AI_MATKEY_COLOR_DIFFUSE, col);
    m.m_colColor = RGBToColor(UBYTE(Clamp(col.r, 0.0f, 1.0f)*255), UBYTE(Clamp(col.g, 0.0f, 1.0f)*255),
                              UBYTE(Clamp(col.b, 0.0f, 1.0f)*255));
  }
  bool bMapping = false;
  for (unsigned iMesh = 0; iMesh < pScene->mNumMeshes; iMesh++) bMapping |= pScene->mMeshes[iMesh]->HasTextureCoords(0);
  for (unsigned iMesh = 0; iMesh < pScene->mNumMeshes; iMesh++) {
    const aiMesh *pm = pScene->mMeshes[iMesh];
    const INDEX iFirst = mesh.m_avVertices.Count();
    for (unsigned i = 0; i < pm->mNumVertices; i++) {
      mesh.m_avVertices.Push() = FLOAT3D(pm->mVertices[i].x, pm->mVertices[i].y, pm->mVertices[i].z);
      if (bMapping) {
        mesh.m_avTextureVertices.Push() = pm->HasTextureCoords(0)
          ? FLOAT2D(pm->mTextureCoords[0][i].x, 1.0f - pm->mTextureCoords[0][i].y) : FLOAT2D(0, 0);
      }
    }
    for (unsigned iFace = 0; iFace < pm->mNumFaces; iFace++) {
      const aiFace &f = pm->mFaces[iFace];
      if (f.mNumIndices != 3) continue;
      std::vector<INDEX> ai = {iFirst + (INDEX)f.mIndices[0], iFirst + (INDEX)f.mIndices[1], iFirst + (INDEX)f.mIndices[2]};
      AddTriangles(mesh, ai, bMapping ? ai : std::vector<INDEX>(3, -1), pm->mMaterialIndex);
    }
  }
}

}  // namespace

void EdRead3DMesh_t(const UBYTE *pubData, SLONG slSize, const CTString &strExt, CObject3DMesh &mesh)
{
  if (strExt == ".lwo" || strExt == ".lw" || strExt == ".lwob") {
    ReadLWO_t(pubData, slSize, mesh);
  } else {
    ReadAssimp_t(pubData, slSize, strExt, mesh);
  }
  if (mesh.m_atTriangles.Count() == 0) ThrowF_t("The 3D object has no polygons.");
}
