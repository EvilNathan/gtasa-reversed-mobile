// Host tests for CClothesBuilder. No device, no game process.
// RenderWare / CClothes / streaming externals are stubbed with
// fake rasters, geometries and call counters. Stubs for symbols
// already reversed elsewhere are weak (attribute in front).
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../source/game/Peds/ClothesBuilder.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// ---- fake RenderWare state ----
struct FakeSkin {
    std::vector<uint8> indices;
    std::vector<RwMatrixWeights> weights;
    int32 numBones = 4;
};
static std::map<RpGeometry*, FakeSkin*> g_skinOf;
static std::map<RpAtomic*, RpHAnimHierarchy*> g_hierOf;
static std::map<RwFrame*, std::string> g_frameName;
static std::map<RpClump*, std::vector<RpAtomic*>> g_atomics;
static std::vector<void*> g_allocs;
template <typename T> static T* FakeAlloc() {
    T* p = (T*)std::calloc(1, sizeof(T));
    g_allocs.push_back(p);
    return p;
}
static RwTexture* MakeTexture(int32 w, int32 h,
                              const std::vector<uint8>& pixels) {
    RwRaster* raster = FakeAlloc<RwRaster>();
    raster->width = w;
    raster->height = h;
    raster->depth = 32;
    raster->stride = w * 4;
    raster->cFormat = 0x05;
    raster->cpPixels = (uint8*)std::malloc(pixels.size());
    std::memcpy(raster->cpPixels, pixels.data(), pixels.size());
    g_allocs.push_back(raster->cpPixels);
    RwTexture* texture = FakeAlloc<RwTexture>();
    texture->raster = raster;
    return texture;
}
static RpGeometry* MakeGeometry(int32 numVerts, int32 numTris) {
    RpGeometry* geometry = FakeAlloc<RpGeometry>();
    geometry->numVertices = numVerts;
    geometry->numTriangles = numTris;
    geometry->morphTarget = FakeAlloc<RpMorphTarget>();
    geometry->morphTarget->verts =
        (RwV3d*)std::calloc(numVerts, sizeof(RwV3d));
    geometry->morphTarget->normals =
        (RwV3d*)std::calloc(numVerts, sizeof(RwV3d));
    geometry->texCoords[0] =
        (RwTexCoords*)std::calloc(numVerts, sizeof(RwTexCoords));
    geometry->triangles =
        (RpTriangle*)std::calloc(numTris, sizeof(RpTriangle));
    FakeSkin* skin = new FakeSkin();
    skin->indices.assign(numVerts * 4, 0);
    skin->weights.assign(numVerts, {1, 0, 0, 0});
    g_skinOf[geometry] = skin;
    return geometry;
}
static RpAtomic* MakeAtomic(RpClump* clump, const char* name,
                            RpGeometry* geometry) {
    RpAtomic* atomic = FakeAlloc<RpAtomic>();
    atomic->geometry = geometry;
    atomic->frame = FakeAlloc<RwFrame>();
    g_frameName[atomic->frame] = name;
    g_atomics[clump].push_back(atomic);
    return atomic;
}

extern "C" {
// Pin the original C++-mangled symbols (asm labels, as in
// ClothesBuilder.cpp batch46): plain extern "C" names never
// intercept the TU's calls, so the real RenderWare in
// libgtarev ran on fake rasters and segfaulted in
// RwRasterCreate. RpSkin below stays plain (unmangled).
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags)
    asm("_Z14RwRasterCreateiiii");
void RwRasterSetKeepCPU(bool keep)
    asm("_Z18RwRasterSetKeepCPUb");
uint8* RwRasterLock(RwRaster* raster, uint8 level, int32 mode)
    asm("_Z12RwRasterLockP8RwRasterhi");
void RwRasterUnlock(RwRaster* raster)
    asm("_Z14RwRasterUnlockP8RwRaster");
uint8* RwRasterLockPalette(RwRaster* raster, int32 mode)
    asm("_Z19RwRasterLockPaletteP8RwRasteri");
void RwRasterUnlockPalette(RwRaster* raster)
    asm("_Z21RwRasterUnlockPaletteP8RwRaster");
RwTexture* RwTextureCreate(RwRaster* raster)
    asm("_Z15RwTextureCreateP8RwRaster");
void RwTextureSetName(RwTexture* texture, const char* name)
    asm("_Z16RwTextureSetNameP9RwTexturePKc");
RwTexture* RwTexDictionaryAddTexture(RwTexDictionary* dict,
                                     RwTexture* texture)
    asm("_Z25RwTexDictionaryAddTextureP15RwTexDictionaryP9RwTexture");
RwTexture* RwTexDictionaryRemoveTexture(RwTexture* texture)
    asm("_Z28RwTexDictionaryRemoveTextureP9RwTexture");
const RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*callback)(RwTexture*, void*), void* data)
    asm("_Z29RwTexDictionaryForAllTexturesPK15RwTexDictionaryPFP9RwTextureS3_PvES4_");
RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary* dict,
                                           const char* name)
    asm("_Z31RwTexDictionaryFindNamedTextureP15RwTexDictionaryPKc");
RwTexDictionary* RwTexDictionarySetCurrent(RwTexDictionary* dict)
    asm("_Z25RwTexDictionarySetCurrentP15RwTexDictionary");
RpClump* RpClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*callback)(RpAtomic*, void*),
    void* data)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
RpClump* RpClumpCreate()
    asm("_Z13RpClumpCreatev");
RpClump* RpClumpAddAtomic(RpClump* clump, RpAtomic* atomic)
    asm("_Z16RpClumpAddAtomicP7RpClumpP8RpAtomic");
RpAtomic* RpAtomicCreate()
    asm("_Z14RpAtomicCreatev");
RpAtomic* RpAtomicSetGeometry(RpAtomic* atomic,
                              RpGeometry* geometry, uint32 flags)
    asm("_Z19RpAtomicSetGeometryP8RpAtomicP10RpGeometryj");
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame)
    asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
RpGeometry* RpGeometryCreate(int32 numVertices, int32 numTriangles,
                             uint32 flags)
    asm("_Z16RpGeometryCreateiij");
void RpGeometryDestroy(RpGeometry* geometry)
    asm("_Z17RpGeometryDestroyP10RpGeometry");
RpGeometry* RpGeometryLock(RpGeometry* geometry, int32 flags)
    asm("_Z14RpGeometryLockP10RpGeometryi");
RpGeometry* RpGeometryUnlock(RpGeometry* geometry)
    asm("_Z16RpGeometryUnlockP10RpGeometry");
void RpGeometryTriangleSetVertexIndices(const RpGeometry* geometry,
                                        RpTriangle* triangle,
                                        uint16 a, uint16 b, uint16 c)
    asm("_Z34RpGeometryTriangleSetVertexIndicesPK10RpGeometryP10RpTrianglettt");
void RpGeometryTriangleSetMaterial(const RpGeometry* geometry,
                                   RpTriangle* triangle,
                                   RpMaterial* material)
    asm("_Z29RpGeometryTriangleSetMaterialP10RpGeometryP10RpTriangleP10RpMaterial");
RwSphere* RpMorphTargetCalcBoundingSphere(
    const RpMorphTarget* target, RwSphere* sphere)
    asm("_Z31RpMorphTargetCalcBoundingSpherePK13RpMorphTargetP8RwSphere");
RpGeometry* _rpGeometryAddRef(RpGeometry* geometry)
    asm("_Z17_rpGeometryAddRefP10RpGeometry");
RwFrame* RwFrameCreate()
    asm("_Z13RwFrameCreatev");
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child)
    asm("_Z15RwFrameAddChildP7RwFrameS0_");
RpHAnimHierarchy* RpHAnimFrameSetHierarchy(
    RwFrame* frame, RpHAnimHierarchy* hierarchy)
    asm("_Z24RpHAnimFrameSetHierarchyP7RwFrameP16RpHAnimHierarchy");
RpHAnimHierarchy* RpHAnimHierarchyCreateFromHierarchy(
    RpHAnimHierarchy* hierarchy, int32 flags, int32 keyFrameSize)
    asm("_Z35RpHAnimHierarchyCreateFromHierarchyP16RpHAnimHierarchy20RpHAnimHierarchyFlagi");
int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
float RwV3dNormalize(RwV3d* out, const RwV3d* in)
    asm("_Z14RwV3dNormalizeP5RwV3dPKS_");
RpMaterial* RpMaterialCreate()
    asm("_Z16RpMaterialCreatev");
void RpMaterialDestroy(RpMaterial* material)
    asm("_Z17RpMaterialDestroyP10RpMaterial");
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture)
    asm("_Z20RpMaterialSetTextureP10RpMaterialP9RwTexture");
RwRaster* RwRasterCreate(int32 w, int32 h, int32 depth, int32) {
    RwRaster* raster = FakeAlloc<RwRaster>();
    raster->width = w;
    raster->height = h;
    raster->depth = depth;
    raster->stride = w * 4;
    raster->cpPixels = (uint8*)std::calloc(h, w * 4);
    g_allocs.push_back(raster->cpPixels);
    return raster;
}
void RwRasterSetKeepCPU(bool) {}
uint8* RwRasterLock(RwRaster* raster, uint8, int32) {
    return raster->cpPixels;
}
void RwRasterUnlock(RwRaster*) {}
uint8* RwRasterLockPalette(RwRaster* raster, int32) {
    return raster->palette;
}
void RwRasterUnlockPalette(RwRaster*) {}
RwTexture* RwTextureCreate(RwRaster* raster) {
    RwTexture* texture = FakeAlloc<RwTexture>();
    texture->raster = raster;
    return texture;
}
static int g_texDestroy;
static std::map<RwTexture*, std::string> g_texName;
void RwTextureSetName(RwTexture* texture, const char* name) {
    if (texture)
        g_texName[texture] = name;
}
static std::vector<RwTexture*> g_addedTextures;
RwTexture* RwTexDictionaryAddTexture(RwTexDictionary*,
                                     RwTexture* texture) {
    g_addedTextures.push_back(texture);
    return texture;
}
RwTexture* RwTexDictionaryRemoveTexture(RwTexture* t) { return t; }
const RwTexDictionary* RwTexDictionaryForAllTextures(
    const RwTexDictionary* dict,
    RwTexture* (*callback)(RwTexture*, void*), void* data) {
    for (RwTexture* t : g_addedTextures)
        callback(t, data);
    return dict;
}
static std::map<std::string, RwTexture*> g_namedTextures;
RwTexture* RwTexDictionaryFindNamedTexture(RwTexDictionary*,
                                           const char* name) {
    auto it = g_namedTextures.find(name);
    return it == g_namedTextures.end() ? nullptr : it->second;
}
RwTexDictionary* RwTexDictionarySetCurrent(RwTexDictionary* d) {
    return d;
}
RpClump* RpClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*callback)(RpAtomic*, void*),
    void* data) {
    for (RpAtomic* atomic : g_atomics[clump]) {
        if (!callback(atomic, data))
            break;
    }
    return clump;
}
RpClump* RpClumpCreate() { return FakeAlloc<RpClump>(); }
RpClump* RpClumpAddAtomic(RpClump* clump, RpAtomic* atomic) {
    g_atomics[clump].push_back(atomic);
    return clump;
}
RpAtomic* RpAtomicCreate() { return FakeAlloc<RpAtomic>(); }
RpAtomic* RpAtomicSetGeometry(RpAtomic* atomic,
                              RpGeometry* geometry, uint32) {
    atomic->geometry = geometry;
    return atomic;
}
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame) {
    atomic->frame = frame;
    return atomic;
}
RpGeometry* RpGeometryCreate(int32 numVerts, int32 numTris, uint32) {
    return MakeGeometry(numVerts, numTris);
}
static int g_geomDestroy;
void RpGeometryDestroy(RpGeometry*) { ++g_geomDestroy; }
RpGeometry* RpGeometryLock(RpGeometry* g, int32) { return g; }
RpGeometry* RpGeometryUnlock(RpGeometry* g) { return g; }
void RpGeometryTriangleSetVertexIndices(const RpGeometry*,
                                        RpTriangle* triangle,
                                        uint16 a, uint16 b, uint16 c) {
    triangle->vertIndex[0] = a;
    triangle->vertIndex[1] = b;
    triangle->vertIndex[2] = c;
}
void RpGeometryTriangleSetMaterial(const RpGeometry*,
                                   RpTriangle* triangle,
                                   RpMaterial*) {
    triangle->matIndex = 7;
}
RwSphere* RpMorphTargetCalcBoundingSphere(const RpMorphTarget*,
                                          RwSphere* sphere) {
    sphere->radius = 3.0f;
    return sphere;
}
static int g_addRef;
RpGeometry* _rpGeometryAddRef(RpGeometry* g) {
    ++g_addRef;
    return g;
}
RwFrame* RwFrameCreate() { return FakeAlloc<RwFrame>(); }
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame*) { return parent; }
RpHAnimHierarchy* RpHAnimFrameSetHierarchy(RwFrame*,
                                           RpHAnimHierarchy* h) {
    return h;
}
RpHAnimHierarchy* RpHAnimHierarchyCreateFromHierarchy(
    RpHAnimHierarchy* h, int32, int32) {
    return h;
}
int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int32 id) {
    for (int32 i = 0; i < hierarchy->numNodes; ++i)
        if (hierarchy->pNodeInfo[i].nodeID == id)
            return i;
    return -1;
}
float RwV3dNormalize(RwV3d* out, const RwV3d* in) {
    float len = std::sqrt(in->x * in->x + in->y * in->y +
                          in->z * in->z);
    if (len > 0) {
        out->x = in->x / len;
        out->y = in->y / len;
        out->z = in->z / len;
    }
    return len;
}
RpMaterial* RpMaterialCreate() { return FakeAlloc<RpMaterial>(); }
void RpMaterialDestroy(RpMaterial*) {}
RpMaterial* RpMaterialSetTexture(RpMaterial* m, RwTexture* t) {
    m->texture = t;
    return m;
}
RpSkin* RpSkinGeometryGetSkin(RpGeometry* g) {
    return (RpSkin*)g_skinOf[g];
}
RpHAnimHierarchy* RpSkinAtomicGetHAnimHierarchy(RpAtomic* a) {
    return g_hierOf[a];
}
int32 RpSkinGetNumBones(RpSkin* s) {
    return ((FakeSkin*)s)->numBones;
}
void* RpSkinGetSkinToBoneMatrices(RpSkin*) { return nullptr; }
static int g_skinCreate;
RpSkin* RpSkinCreate(int32, int32, RwMatrixWeights*, uint32*,
                     void*) {
    ++g_skinCreate;
    return (RpSkin*)FakeAlloc<FakeSkin>();
}
RpGeometry* RpSkinGeometrySetSkin(RpGeometry* g, RpSkin*) {
    return g;
}
RpAtomic* RpSkinAtomicSetHAnimHierarchy(RpAtomic* a,
                                        RpHAnimHierarchy* h) {
    g_hierOf[a] = h;
    return a;
}
RpAtomic* RpSkinAtomicSetType(RpAtomic* a, int32) { return a; }
uint8* RpSkinGetVertexBoneIndices(RpSkin* s) {
    return ((FakeSkin*)s)->indices.data();
}
RwMatrixWeights* RpSkinGetVertexBoneWeights(RpSkin* s) {
    return ((FakeSkin*)s)->weights.data();
}
} // extern "C"
void RwTextureDestroy(RwTexture*) asm("_Z16RwTextureDestroyP9RwTexture");
void RwTextureDestroy(RwTexture*) { ++g_texDestroy; }

RpAtomic* GetFirstAtomic(RpClump* clump) {
    return g_atomics[clump].front();
}
char* GetFrameNodeName(RwFrame* frame) {
    return (char*)g_frameName[frame].c_str();
}
bool UseHiDetailPlayer() { return false; }

// ---- game-side stubs ----
class CDirectory {
public:
    void Init(int32 size, void* buffer);
    void ReadDirFile(const char* name);
    bool FindItem(uint32 hash, uint32& posn, uint32& size);
private:
    uint8 m_pad[0x18];
};
static int32 g_dirInitSize;
static std::string g_dirFile;
void CDirectory::Init(int32 size, void*) { g_dirInitSize = size; }
void CDirectory::ReadDirFile(const char* name) { g_dirFile = name; }
bool CDirectory::FindItem(uint32, uint32& posn, uint32& size) {
    posn = 11;
    size = 22;
    return true;
}
struct ModelInfoFields {
    uint8 pad00[0x2C];
    uint16 m_flags;
    uint8 pad2E[0x40 - 0x2E];
    RpClump* m_pRwObject;
};
static ModelInfoFields g_modelInfos[0x200];
static ModelInfoFields* g_modelInfoPtrs[0x200];
extern ModelInfoFields* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
ModelInfoFields* ext_modelInfoPtrs[0x200];

class CKeyGen {
public:
    static uint32 AppendStringToKey(uint32, const char*);
    static uint32 GetUppercaseKey(const char*);
};
__attribute__((weak)) uint32 CKeyGen::AppendStringToKey(
    uint32 key, const char*) {
    return key + 5;
}
__attribute__((weak)) uint32 CKeyGen::GetUppercaseKey(
    const char* str) {
    uint32 hash = 0;
    for (const char* p = str; *p; ++p)
        hash = hash * 31 + (uint8)std::toupper(*p);
    return hash ? hash : 1;
}
class CStreaming {
public:
    static void RequestFile(int32, int32, int32, int32, int32);
    static void LoadAllRequestedModels(bool);
    static void LoadRequestedModels();
    static void RemoveModel(int32);
    static void SetModelIsDeletable(int32);
};
static std::vector<std::vector<int32>> g_requests;
static std::vector<int32> g_deletable;
__attribute__((weak)) void CStreaming::RequestFile(
    int32 a, int32 b, int32 c, int32 d, int32 e) {
    g_requests.push_back({a, b, c, d, e});
}
__attribute__((weak)) void CStreaming::LoadAllRequestedModels(bool) {}
__attribute__((weak)) void CStreaming::LoadRequestedModels() {}
__attribute__((weak)) void CStreaming::RemoveModel(int32) {}
__attribute__((weak)) void CStreaming::SetModelIsDeletable(int32 id) {
    g_deletable.push_back(id);
}
class CClothes {
public:
    static uint32 ms_clothesRules[600];
    static uint32 ms_numRuleTags;
    static int32 ms_clothesImageId;
    static int32 GetDependentTexture(int32 part);
};
uint32 CClothes::ms_clothesRules[600];
uint32 CClothes::ms_numRuleTags = 0;
int32 CClothes::ms_clothesImageId = 9;
int32 CClothes::GetDependentTexture(int32 part) { return part + 10; }
class CStats {
public:
    static float GetStatValue(uint16);
};
__attribute__((weak)) float CStats::GetStatValue(uint16) {
    return 500.0f;
}
class CTimer {
public:
    static void Suspend();
    static void Resume();
};
static int g_suspend, g_resume;
__attribute__((weak)) void CTimer::Suspend() { ++g_suspend; }
__attribute__((weak)) void CTimer::Resume() { ++g_resume; }
class CMemoryMgr {
public:
    static void LockScratchPad();
    static void ReleaseScratchPad();
};
void CMemoryMgr::LockScratchPad() {}
void CMemoryMgr::ReleaseScratchPad() {}
class CRGBA {
public:
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
};
CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
class TextureDatabaseRuntime {
public:
    static TextureDatabaseRuntime* GetDatabase(const char*);
    static void Register(TextureDatabaseRuntime*);
    static void Unregister(TextureDatabaseRuntime*);
    static RwTexture* GetTexture(const char*);
    uint8 m_pad[0x24];
    uint32 m_numEntries;
    uint8* m_entries;
};
static TextureDatabaseRuntime g_db;
static std::string g_dbName, g_texQuery;
static RwTexture* g_dbTexture;
__attribute__((weak)) TextureDatabaseRuntime*
TextureDatabaseRuntime::GetDatabase(const char* name) {
    g_dbName = name;
    return &g_db;
}
__attribute__((weak)) void TextureDatabaseRuntime::Register(
    TextureDatabaseRuntime*) {}
__attribute__((weak)) void TextureDatabaseRuntime::Unregister(
    TextureDatabaseRuntime*) {}
__attribute__((weak)) RwTexture* TextureDatabaseRuntime::GetTexture(
    const char* name) {
    g_texQuery = name;
    return g_dbTexture;
}
class COctTree {
public:
    static void InitPool(void*, int32);
    static void ShutdownPool();
    uint8 FindNearestColour(uint8, uint8, uint8);
private:
    uint8 m_pad[0x30];
};
class COctTreeBase : public COctTree {
public:
    void Init(int32);
    bool Insert(uint8, uint8, uint8);
    void ReduceBranches(int32);
    void FillPalette(uint8*);
    int32 m_includeAlpha;
    uint8 m_pad34[4];
};
static int g_octInit, g_octInsert, g_octReduce, g_octPool;
void COctTree::InitPool(void*, int32) { ++g_octPool; }
void COctTree::ShutdownPool() {}
uint8 COctTree::FindNearestColour(uint8 r, uint8, uint8) {
    return (uint8)(r / 16);
}
void COctTreeBase::Init(int32 colors) { g_octInit = colors; }
bool COctTreeBase::Insert(uint8, uint8, uint8) {
    ++g_octInsert;
    return true;
}
void COctTreeBase::ReduceBranches(int32 colors) {
    g_octReduce = colors;
}
void COctTreeBase::FillPalette(uint8* palette) {
    std::memset(palette, 0xAB, 0x400);
}

// CPedClothesDesc external methods.
CPedClothesDesc::CPedClothesDesc() {
    std::memset(modelsKeyArray, 0, sizeof(modelsKeyArray));
    std::memset(texturesKeyArray, 0, sizeof(texturesKeyArray));
    m_fatStat = m_strengthStat = 0;
}
void CPedClothesDesc::SetModel(uint32 model, int32 part) {
    modelsKeyArray[part] = model;
}
void CPedClothesDesc::SetModel(const char*, int32 part) {
    modelsKeyArray[part] = 1000 + part;
}
void CPedClothesDesc::SetTextureAndModel(uint32 texture, uint32 model,
                                         int32 part) {
    texturesKeyArray[part] = texture;
    modelsKeyArray[part] = model;
}

// Globals the TU externs.
const char* torsoDffName = "torso";
const char* headDffName = "head";
const char* handsDffName = "hands";
const char* legsDffName = "legs";
const char* feetDffName = "feet";
const char* torsoTxdName = "player_torso";
const char* legsTxdName = "player_legs";
const char* faceTxdName = "player_face";
const char* feetTxdName = "player_feet";
const char* torsoTex = "torso";
const char* fatTorsoTex = "torso_fat";
const char* rippedTorsoTex = "torso_ripped";
const char* legsTex = "legs";
const char* fatLegsTex = "legs_fat";
const char* rippedLegsTex = "legs_ripped";
const char* faceTex = "face";
const char* fatFaceTex = "face_fat";
const char* clothesTextureNames[10] = {"torso", "head", "torso",
                                       "legs",  "feet", "necklace",
                                       "watch", "glasses", "hat",
                                       "extra1"};
uint8 PC_Scratch[0x8000];
struct ClothesId {
    const char* name;
    uint32 hash;
    uint32 pad0C;
};
ClothesId clothesIDs[] = {{"vest", 0, 0}, {"jeans", 0, 0},
                          {"player_torso", 0, 0},
                          {"player_legs", 0, 0},
                          {"player_face", 0, 0},
                          {"player_feet", 0, 0},
                          {nullptr, 0, 0}};

int main() {
    for (int32 i = 0; i < 0x200; ++i) {
        g_modelInfoPtrs[i] = &g_modelInfos[i];
        ext_modelInfoPtrs[i] = &g_modelInfos[i];
    }

    // LoadCdDirectory / RequestGeometry / ReleaseGeometry.
    CClothesBuilder::LoadCdDirectory();
    CHECK(g_dirInitSize == 0x226);
    CHECK(g_dirFile == "TEXDB\\PLAYER.IMG");
    CClothesBuilder::RequestGeometry(0x180, 42);
    CHECK(g_modelInfos[0x180].m_flags & 0x200);
    CHECK(g_requests.size() == 1 && g_requests[0][0] == 0x180 &&
          g_requests[0][1] == 11 && g_requests[0][2] == 22 &&
          g_requests[0][3] == 9 && g_requests[0][4] == 0x12);
    CClothesBuilder::ReleaseGeometry(3);
    CHECK(g_deletable.size() == 3 && g_deletable[0] == 0x182 &&
          g_deletable[2] == 0x180);
    CClothesBuilder::ReleaseGeometry(0);
    CHECK(g_deletable.size() == 3);

    // PreprocessClothesDesc: tag 5 sets condition, tag 0 with
    // force replaces matching model; tag 3 clears via part.
    {
        CPedClothesDesc desc;
        desc.modelsKeyArray[0] = 111;
        desc.modelsKeyArray[1] = 222;
        uint32 rules[] = {5, 111, 0, 111, 999, 3, 222, 1};
        std::memcpy(CClothes::ms_clothesRules, rules, sizeof(rules));
        CClothes::ms_numRuleTags = 8;
        CClothesBuilder::PreprocessClothesDesc(desc, true);
        // condition 111 (not=true): part 0 fails, others pass;
        // tag 0 only fires where model==111 -> nowhere. Tag 3
        // fires at part 1 (model 222, check part 1 != 111).
        CHECK(desc.modelsKeyArray[0] == 111);
        CHECK(desc.modelsKeyArray[1] == 0);
        CClothes::ms_numRuleTags = 0;
    }
    {
        CPedClothesDesc desc;
        desc.modelsKeyArray[0] = 111;
        uint32 rules[] = {0, 111, 999};
        std::memcpy(CClothes::ms_clothesRules, rules, sizeof(rules));
        CClothes::ms_numRuleTags = 3;
        CClothesBuilder::PreprocessClothesDesc(desc, false);
        CHECK(desc.modelsKeyArray[0] == 111); // force off
        CClothesBuilder::PreprocessClothesDesc(desc, true);
        CHECK(desc.modelsKeyArray[0] == 999);
        CClothes::ms_numRuleTags = 0;
    }

    // CopyTexture / PutOnClothes / PlaceTextureOnTopOfTexture.
    RwTexture* src = MakeTexture(2, 1, {10, 20, 30, 40,
                                        50, 60, 70, 80});
    RwTexture* copy = CClothesBuilder::CopyTexture(src);
    CHECK(copy->raster->cpPixels[0] == 10 &&
          copy->raster->cpPixels[7] == 80);
    CHECK((copy->filterAddressing & 0xFF) == 2);
    CHECK(CClothesBuilder::PutOnClothes(nullptr, nullptr, false) ==
          nullptr);
    RwTexture* put = CClothesBuilder::PutOnClothes(nullptr, src, false);
    CHECK(put && put != src && put->raster->cpPixels[0] == 10);
    RwTexture* dst = MakeTexture(1, 1, {0, 0, 0, 255});
    RwTexture* top = MakeTexture(1, 1, {100, 100, 100, 128});
    CClothesBuilder::PlaceTextureOnTopOfTexture(dst, top, false);
    CHECK(dst->raster->cpPixels[0] == 50); // 128/255 blend
    CHECK(dst->raster->cpPixels[3] == 255);
    CClothesBuilder::PlaceTextureOnTopOfTexture(dst, top, true);
    CHECK(dst->raster->cpPixels[0] == 100); // alpha copy
    CHECK(dst->raster->cpPixels[3] == 128);

    // BlendTextures 3-tex and 2-tex (alpha quirk).
    RwTexture* base = MakeTexture(1, 1, {100, 0, 0, 77});
    RwTexture* fat = MakeTexture(1, 1, {200, 0, 0, 255});
    RwTexture* ripped = MakeTexture(1, 1, {0, 0, 0, 255});
    CClothesBuilder::BlendTextures(base, fat, ripped, 0.5f, 0.5f,
                                   0.0f, 0);
    CHECK(base->raster->cpPixels[0] == 150);
    CHECK(base->raster->cpPixels[3] == 77);
    RwTexture* tattoo = MakeTexture(1, 1, {255, 255, 255, 255});
    CClothesBuilder::BlendTextures(base, fat, ripped, 1.0f, 0.0f,
                                   0.0f, 0, tattoo);
    CHECK(base->raster->cpPixels[0] == 255);
    RwTexture* two = MakeTexture(2, 1, {100, 0, 0, 33,
                                        100, 0, 0, 99});
    RwTexture* fat2 = MakeTexture(2, 1, {200, 0, 0, 255,
                                         200, 0, 0, 255});
    CClothesBuilder::BlendTextures(two, fat2, 0.5f, 0.5f, 0);
    CHECK(two->raster->cpPixels[0] == 150);
    CHECK(two->raster->cpPixels[3] == 33);
    CHECK(two->raster->cpPixels[7] == 33); // first alpha quirk

    // GetClothesTexture: resolve, named and prefix search.
    g_dbTexture = src;
    uint32 vestKey = CKeyGen::GetUppercaseKey("vest");
    CHECK(CClothesBuilder::GetClothesTexture(0, nullptr) == nullptr);
    CHECK(CClothesBuilder::GetClothesTexture(vestKey, "red") == src);
    CHECK(g_texQuery == "vest_red");
    CHECK(g_dbName == "player");
    static uint8 entries[0x1F * 2];
    const char* entryNames[2] = {"jeans_blue", "vest_red"};
    for (int i = 0; i < 2; ++i)
        std::memcpy(entries + i * 0x1F, &entryNames[i],
                    sizeof(const char*));
    g_db.m_numEntries = 2;
    g_db.m_entries = entries;
    CHECK(CClothesBuilder::GetClothesTexture(vestKey, nullptr) ==
          src);
    CHECK(g_texQuery == "vest_red");

    // StoreBoneArray / BuildBoneIndexConversionTable.
    RpClump* clump = FakeAlloc<RpClump>();
    RpGeometry* normal = MakeGeometry(2, 1);
    RpAtomic* normalAtomic = MakeAtomic(clump, "normal", normal);
    RpHAnimHierarchy hierarchy{};
    RpHAnimNodeInfo nodes[3] = {};
    nodes[0].nodeID = 5;
    nodes[1].nodeID = 9;
    nodes[2].nodeID = 12;
    hierarchy.numNodes = 3;
    hierarchy.pNodeInfo = nodes;
    g_hierOf[normalAtomic] = &hierarchy;
    CClothesBuilder::StoreBoneArray(clump, 2);
    extern int16 gBoneIndices[10][64];
    CHECK(gBoneIndices[2][0] == 5 && gBoneIndices[2][2] == 12 &&
          gBoneIndices[2][3] == -1);
    uint8 table[64] = {};
    CClothesBuilder::BuildBoneIndexConversionTable(table, &hierarchy,
                                                   2);
    CHECK(table[0] == 0 && table[1] == 1 && table[2] == 2);

    // BlendGeometry 2-name + CopyGeometry.
    RpGeometry* fatGeom = MakeGeometry(2, 1);
    MakeAtomic(clump, "fat", fatGeom);
    normal->morphTarget->verts[0] = {0, 0, 0};
    normal->morphTarget->normals[0] = {0, 0, 2};
    fatGeom->morphTarget->verts[0] = {10, 0, 0};
    fatGeom->morphTarget->normals[0] = {0, 0, 0};
    g_skinOf[normal]->indices = {1, 2, 0, 0, 0, 0, 0, 0};
    g_skinOf[normal]->weights = {{0.5f, 0.5f, 0, 0}, {1, 0, 0, 0}};
    g_skinOf[fatGeom]->indices = {2, 3, 0, 0, 0, 0, 0, 0};
    g_skinOf[fatGeom]->weights = {{0.5f, 0.5f, 0, 0}, {1, 0, 0, 0}};
    RpGeometry* blended = CClothesBuilder::BlendGeometry(
        clump, "normal", "fat", 0.5f, 0.5f);
    CHECK(blended == normal);
    CHECK(Near(normal->morphTarget->verts[0].x, 5.0f));
    CHECK(Near(normal->morphTarget->normals[0].z, 1.0f));
    CHECK(g_skinOf[normal]->indices[0] == 1 &&
          g_skinOf[normal]->indices[1] == 2 &&
          g_skinOf[normal]->indices[2] == 3);
    CHECK(Near(g_skinOf[normal]->weights[0].w0, 0.25f));
    CHECK(Near(g_skinOf[normal]->weights[0].w1, 0.5f));
    RpGeometry* copied =
        CClothesBuilder::CopyGeometry(clump, "fat", "normal");
    CHECK(copied == fatGeom);
    CHECK(Near(fatGeom->morphTarget->verts[0].x, 5.0f));

    // BlendGeometry 3-name.
    RpGeometry* rippedGeom = MakeGeometry(1, 0);
    RpClump* clump3 = FakeAlloc<RpClump>();
    RpGeometry* n3 = MakeGeometry(1, 0);
    RpGeometry* f3 = MakeGeometry(1, 0);
    MakeAtomic(clump3, "normal", n3);
    MakeAtomic(clump3, "fat", f3);
    MakeAtomic(clump3, "ripped", rippedGeom);
    n3->morphTarget->verts[0] = {0, 0, 0};
    f3->morphTarget->verts[0] = {10, 0, 0};
    rippedGeom->morphTarget->verts[0] = {20, 0, 0};
    CClothesBuilder::BlendGeometry(clump3, "normal", "fat", "ripped",
                                   0.5f, 0.25f, 0.25f);
    CHECK(Near(n3->morphTarget->verts[0].x, 7.5f));

    // ConstructGeometryAndSkinArrays + DestroySkinArrays.
    {
        RpGeometry* parts[2] = {normal, nullptr};
        RpMaterial* mats[2] = {RpMaterialCreate(), nullptr};
        RpGeometry* out = nullptr;
        RwMatrixWeights* weights = nullptr;
        uint32* indices = nullptr;
        // gBoneIndices[0] for part 0: identity-ish via hierarchy.
        gBoneIndices[0][0] = 5;
        gBoneIndices[0][1] = 9;
        gBoneIndices[0][2] = 12;
        gBoneIndices[0][3] = -1;
        CClothesBuilder::ConstructGeometryAndSkinArrays(
            &hierarchy, &out, &weights, &indices, 2, parts, mats);
        CHECK(out && out->numVertices == 2 &&
              out->numTriangles == 1);
        CHECK(out->triangles[0].matIndex == 7);
        CHECK(weights && indices);
        // bones {1,2,3} -> table {1,2,0}: table[3] is never
        // written by BuildBoneIndexConversionTable (returns at
        // the -1 terminator), so only the first two are checked.
        uint8* idx = (uint8*)&indices[0];
        CHECK(idx[0] == 1 && idx[1] == 2);
        CClothesBuilder::DestroySkinArrays(weights, indices);
        CClothesBuilder::DestroySkinArrays(nullptr, nullptr);
    }

    // Palette wrappers + ReducePaletteSize.
    CClothesBuilder::InitPaletteOctTree(64);
    CHECK(g_octInit == 64 && g_octPool >= 1);
    RwRGBA color{16, 32, 48, 0};
    CHECK(CClothesBuilder::AddColour(&color));
    CHECK(CClothesBuilder::FindNearestColour(&color) == 0);
    color.a = 255;
    CHECK(CClothesBuilder::FindNearestColour(&color) == 1);
    CClothesBuilder::ReducePaletteOctTree(10);
    CHECK(g_octReduce == 10);
    RwRGBA palette[256];
    CClothesBuilder::FillPalette(palette);
    CHECK(palette[0].r == 0xAB);
    CClothesBuilder::ShutdownPaletteOctTree();
    {
        RwTexture* pal = MakeTexture(2, 1, {0, 0, 0, 0, 0, 0, 0, 0});
        pal->raster->stride = 2;
        pal->raster->palette = (uint8*)std::calloc(256, 4);
        pal->raster->palette[0] = 16;
        pal->raster->palette[3] = 255;
        pal->raster->cpPixels[0] = 0;
        pal->raster->cpPixels[1] = 0;
        CClothesBuilder::ReducePaletteSize(pal, 16);
        CHECK(g_octReduce == 0x100 - 16);
        CHECK(pal->raster->palette[0] == 0xAB);
    }

    // ConstructTextures smoke: db texture for every lookup.
    {
        g_addedTextures.clear();
        RwTexDictionary dict{};
        uint32 textures[18] = {};
        CClothesBuilder::ConstructTextures(&dict, textures, 0.5f,
                                           0.25f, 0.25f);
        // torso, legs, face, feet added (feet key lookup hits
        // the stub texture, so non-null).
        CHECK(g_addedTextures.size() == 4);
    }

    // CreateSkinnedClump: unchanged desc returns nullptr.
    {
        CPedClothesDesc desc, old;
        for (int32 i = 0; i < 5; ++i)
            desc.modelsKeyArray[i] = 1 + i;
        old = desc;
        RpClump* result = CClothesBuilder::CreateSkinnedClump(
            clump, nullptr, desc, &old, false);
        CHECK(result == nullptr);
        CHECK(CClothesBuilder::ms_pOldClothesState == &old);
    }
    // Changed desc builds a clump (geometry array from model
    // infos pointing at clump3 for every part).
    {
        for (int32 i = 0; i < 10; ++i)
            g_modelInfos[0x180 + i].m_pRwObject = clump3;
        static uint8 animBuffer[0x80];
        hierarchy.currentAnim = animBuffer;
        g_hierOf[g_atomics[clump3][0]] = &hierarchy;
        g_namedTextures["torso"] = src;
        CPedClothesDesc desc;
        desc.modelsKeyArray[0] = 42;
        desc.m_fatStat = 1000.0f;
        RwTexDictionary dict{};
        RpClump* result = CClothesBuilder::CreateSkinnedClump(
            clump3, &dict, desc, nullptr, false);
        CHECK(result != nullptr);
        CHECK(g_skinCreate >= 1);
        CHECK(CClothesBuilder::ms_geometryHasChanged);
    }

    if (failures == 0)
        std::printf("test_clothes_builder: all checks passed\n");
    return failures ? 1 : 0;
}
