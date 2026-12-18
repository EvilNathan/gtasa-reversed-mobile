// Host tests for CVehicleModelInfo. No device, no game process.
// RenderWare and not-yet-reversed game externals are stubbed here
// with fake frames/atomics/materials; CBaseModelInfo and
// CClumpModelInfo are the real reversed implementations.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../source/game/Animation/AnimManager.h"
#include "../source/game/Core/MemoryMgr.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/ModelInfo/VehicleModelInfo.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// ---- fake RenderWare objects ----
struct FakeTexture {
    char pad[0x20];
    const char* name;
    char pad2[0x40];
};
struct FakeMaterial {
    RwTexture* texture;
    uint32 color;
    uint32 pad;
    uint64 pad2;
    uint64 surfProps;   // 0x18
    uint32 surfPropsHi;
    uint32 surfProps2;
    int32 effects;
};
struct FakeGeometry {
    char pad[0x11];
    uint8 flags;
    char pad2[0x90 - 0x12];
    void* mesh;
    std::vector<RpMaterial*> materials;
};
static std::map<RwFrame*, std::string> g_frameNames;
static std::map<RwFrame*, std::vector<RwFrame*>> g_frameChildren;
static std::map<RwFrame*, std::vector<RpAtomic*>> g_frameObjects;
static std::map<RpClump*, std::vector<RpAtomic*>> g_clumpAtomics;
static std::map<RpAtomic*, uint32> g_atomicIds;
static std::map<RpAtomic*, uint16> g_atomicFlags;
static RpAtomic* (*g_renderCallback)(RpAtomic*);
static int g_atomicDestroyed, g_frameDestroyed, g_textureDestroyed;

static RwFrame* MakeFrame(const char* name) {
    auto* frame = new RwFrame();
    std::memset(static_cast<void*>(frame), 0, sizeof(*frame));
    frame->modelling.right.x = 1;
    frame->modelling.up.y = 1;
    frame->modelling.at.z = 1;
    g_frameNames[frame] = name;
    return frame;
}
static RpAtomic* MakeAtomic(RwFrame* frame, RpGeometry* geometry) {
    auto* atomic = new RpAtomic();
    std::memset(static_cast<void*>(atomic), 0, sizeof(*atomic));
    Field<RwFrame*>(atomic, 0x8) = frame;
    atomic->geometry = geometry;
    Field<uint8>(atomic, 0x2) = 4;
    if (frame)
        g_frameObjects[frame].push_back(atomic);
    return atomic;
}
static RpGeometry* MakeGeometry(
    std::vector<RpMaterial*> materials = {}) {
    auto* geometry = new FakeGeometry();
    std::memset(static_cast<void*>(geometry), 0,
                offsetof(FakeGeometry, materials));
    geometry->materials = materials;
    return reinterpret_cast<RpGeometry*>(geometry);
}
static RpMaterial* MakeMaterial(RwTexture* texture, uint32 color) {
    auto* material = new FakeMaterial();
    std::memset(static_cast<void*>(material), 0, sizeof(*material));
    material->texture = texture;
    material->color = color;
    return reinterpret_cast<RpMaterial*>(material);
}
static RwTexture* MakeTexture(const char* name) {
    auto* texture = new FakeTexture();
    std::memset(static_cast<void*>(texture), 0, sizeof(*texture));
    texture->name = name;
    return reinterpret_cast<RwTexture*>(texture);
}

// ---- RenderWare stubs ----
RpAtomic* RpAtomicClone(RpAtomic* atomic) {
    auto* clone = new RpAtomic(*atomic);
    g_atomicIds[clone] = g_atomicIds[atomic];
    return clone;
}
void RpAtomicDestroy(RpAtomic*) { ++g_atomicDestroyed; }
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame) {
    Field<RwFrame*>(atomic, 0x8) = frame;
    return atomic;
}
RpClump* RpClumpAddAtomic(RpClump* clump, RpAtomic* atomic) {
    g_clumpAtomics[clump].push_back(atomic);
    return clump;
}
RpClump* RpClumpRemoveAtomic(RpClump* clump, RpAtomic* atomic) {
    auto& list = g_clumpAtomics[clump];
    for (auto it = list.begin(); it != list.end(); ++it)
        if (*it == atomic) {
            list.erase(it);
            break;
        }
    return clump;
}
RpClump* RpClumpForAllAtomics(
    RpClump* clump, RpAtomic* (*callback)(RpAtomic*, void*),
    void* data) {
    auto list = g_clumpAtomics[clump];
    for (RpAtomic* atomic : list)
        if (!callback(atomic, data))
            break;
    return clump;
}
RwFrame* RwFrameCreate() { return MakeFrame(""); }
void RwFrameDestroy(RwFrame*) { ++g_frameDestroyed; }
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child) {
    Field<RwFrame*>(child, 0x8) = parent;
    g_frameChildren[parent].push_back(child);
    return parent;
}
RwFrame* RwFrameRemoveChild(RwFrame* child) {
    Field<RwFrame*>(child, 0x8) = nullptr;
    return child;
}
RwFrame* RwFrameForAllChildren(
    RwFrame* frame, RwFrame* (*callback)(RwFrame*, void*),
    void* data) {
    auto list = g_frameChildren[frame];
    for (RwFrame* child : list)
        if (!callback(child, data))
            break;
    return frame;
}
RwFrame* RwFrameForAllObjects(
    RwFrame* frame, RwObject* (*callback)(RwObject*, void*),
    void* data) {
    auto list = g_frameObjects[frame];
    for (RpAtomic* atomic : list)
        if (!callback(reinterpret_cast<RwObject*>(atomic), data))
            break;
    return frame;
}
RwFrame* RwFrameUpdateObjects(RwFrame* frame) { return frame; }
RwMatrixTag* RwFrameGetLTM(RwFrame* frame) {
    return &frame->modelling;
}
RwFrame* RwFrameTransform(RwFrame* frame, const RwMatrixTag* matrix,
                          RwOpCombineType) {
    frame->modelling = *matrix;
    return frame;
}
RwMatrixTag* RwMatrixCreate() { return new RwMatrixTag(); }
int32 RwMatrixDestroy(RwMatrixTag* matrix) { delete matrix; return 1; }
RwMatrixTag* RwMatrixTransform(RwMatrixTag* matrix,
                               const RwMatrixTag* transform, RwOpCombineType) {
    matrix->pos.x += transform->pos.x;
    matrix->pos.y += transform->pos.y;
    matrix->pos.z += transform->pos.z;
    return matrix;
}
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix, const RwV3d*, float,
                            RwOpCombineType) {
    return matrix;
}
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in, int32,
                            const RwMatrixTag* matrix) {
    out->x = in->x + matrix->pos.x;
    out->y = in->y + matrix->pos.y;
    out->z = in->z + matrix->pos.z;
    return out;
}
static RwTexture* g_readTexture;
RwTexture* RwTextureRead(const char* name, const char*) {
    g_readTexture = MakeTexture(name);
    return g_readTexture;
}
void RwTextureDestroy(RwTexture*) { ++g_textureDestroyed; }
static RwTextureFindCallBack g_findCB;
RwTextureFindCallBack RwTextureGetFindCallBack() { return g_findCB; }
void RwTextureSetFindCallBack(RwTextureFindCallBack callback) {
    g_findCB = callback;
}
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture) {
    reinterpret_cast<FakeMaterial*>(material)->texture = texture;
    return material;
}
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry,
    RpMaterial* (*callback)(RpMaterial*, void*), void* data) {
    auto* fake = reinterpret_cast<FakeGeometry*>(geometry);
    for (RpMaterial* material : fake->materials)
        if (!callback(material, data))
            break;
    return geometry;
}
extern "C" {
int32 RpMatFXMaterialGetEffects(RpMaterial* material) {
    return reinterpret_cast<FakeMaterial*>(material)->effects;
}
RpMaterial* RpMatFXMaterialSetEffects(RpMaterial* material,
                                      int32 effects) {
    reinterpret_cast<FakeMaterial*>(material)->effects = effects;
    return material;
}
static RwFrame* g_envMapFrame;
static float g_envMapCoeff;
RpMaterial* RpMatFXMaterialSetEnvMapFrame(RpMaterial* material,
                                          RwFrame* frame) {
    g_envMapFrame = frame;
    return material;
}
RpMaterial* RpMatFXMaterialSetEnvMapCoefficient(RpMaterial* material,
                                                float coeff) {
    g_envMapCoeff = coeff;
    return material;
}
}
RpAtomic* GetFirstObject(RwFrame* frame) {
    auto& list = g_frameObjects[frame];
    return list.empty() ? nullptr : list[0];
}
RpAtomic* GetSecondObject(RwFrame* frame) {
    auto& list = g_frameObjects[frame];
    return list.size() < 2 ? nullptr : list[1];
}
RwFrame* GetFirstChild(RwFrame* frame) {
    auto& list = g_frameChildren[frame];
    return list.empty() ? nullptr : list[0];
}
const char* GetFrameNodeName(RwFrame* frame) {
    return g_frameNames[frame].c_str();
}
RwTexture* gpWhiteTexture;
static uint8 g_engineTable[0x220];
void* RwEngineInstance = g_engineTable;

// ---- asm-named game externals ----
void StubSetAtomicFlag(RpAtomic* atomic, uint16 flag)
    asm("_ZN18CVisibilityPlugins13SetAtomicFlagEP8RpAtomict");
void StubSetAtomicFlag(RpAtomic* atomic, uint16 flag) {
    g_atomicFlags[atomic] |= flag;
}
void StubClearAtomicFlag(RpAtomic* atomic, uint16 flag)
    asm("_ZN18CVisibilityPlugins15ClearAtomicFlagEP8RpAtomict");
void StubClearAtomicFlag(RpAtomic* atomic, uint16 flag) {
    g_atomicFlags[atomic] &= ~flag;
}
uint32 StubGetAtomicId(RpAtomic* atomic)
    asm("_ZN18CVisibilityPlugins11GetAtomicIdEP8RpAtomic");
uint32 StubGetAtomicId(RpAtomic* atomic) {
    return g_atomicIds[atomic];
}
void StubClearClumpFlag(RpClump*, uint32)
    asm("_ZN18CVisibilityPlugins27ClearClumpForAllAtomicsFlagEP7RpClumpj");
void StubClearClumpFlag(RpClump*, uint32) {}
// Corrected callback labels are declaration-only: they bind
// the real VisibilityPlugins definitions in gtarev, so the
// recorded callback compares equal to the definition address.
#define RENDER_STUB(name, mangled)                                     \
    RpAtomic* name(RpAtomic* atomic) asm(mangled);                     \
    RpAtomic* name(RpAtomic* atomic) { return atomic; }
RpAtomic* RenderHi(RpAtomic*) asm("_ZN18CVisibilityPlugins23RenderVehicleHiDetailCBEP8RpAtomic");
RpAtomic* RenderHiAlpha(RpAtomic*) asm("_ZN18CVisibilityPlugins28RenderVehicleHiDetailAlphaCBEP8RpAtomic");
RpAtomic* RenderVlo(RpAtomic*) asm("_ZN18CVisibilityPlugins30RenderVehicleReallyLowDetailCBEP8RpAtomic");
RpAtomic* RenderHiBig(RpAtomic*) asm("_ZN18CVisibilityPlugins34RenderVehicleHiDetailCB_BigVehicleEP8RpAtomic");
RpAtomic* RenderHiAlphaBig(RpAtomic*) asm("_ZN18CVisibilityPlugins39RenderVehicleHiDetailAlphaCB_BigVehicleEP8RpAtomic");
RpAtomic* RenderVloBig(RpAtomic*) asm("_ZN18CVisibilityPlugins41RenderVehicleReallyLowDetailCB_BigVehicleEP8RpAtomic");
RpAtomic* RenderHiBoat(RpAtomic*) asm("_ZN18CVisibilityPlugins28RenderVehicleHiDetailCB_BoatEP8RpAtomic");
RpAtomic* RenderHiAlphaBoat(RpAtomic*) asm("_ZN18CVisibilityPlugins33RenderVehicleHiDetailAlphaCB_BoatEP8RpAtomic");
RpAtomic* RenderLoBoat(RpAtomic*) asm("_ZN18CVisibilityPlugins28RenderVehicleLoDetailCB_BoatEP8RpAtomic");
RENDER_STUB(RenderRotor, "_ZN18CVisibilityPlugins22RenderHeliRotorAlphaCBEP8RpAtomic")
RENDER_STUB(RenderTailRotor, "_ZN18CVisibilityPlugins26RenderHeliTailRotorAlphaCBEP8RpAtomic")
RpAtomic* RenderTrain(RpAtomic*) asm("_ZN18CVisibilityPlugins21RenderTrainHiDetailCBEP8RpAtomic");
RpAtomic* RenderTrainAlpha(RpAtomic*) asm("_ZN18CVisibilityPlugins26RenderTrainHiDetailAlphaCBEP8RpAtomic");
RENDER_STUB(RenderWheel, "_ZN18CVisibilityPlugins19RenderWheelAtomicCBEP8RpAtomic")
RENDER_STUB(RenderDefault, "_Z27AtomicDefaultRenderCallBackP8RpAtomic")
void StubSetRenderCallback(RpAtomic*,
                           RpAtomic* (*callback)(RpAtomic*))
    asm("_ZN18CVisibilityPlugins23SetAtomicRenderCallbackEP8RpAtomicPFS1_S1_E");
void StubSetRenderCallback(RpAtomic*,
                           RpAtomic* (*callback)(RpAtomic*)) {
    g_renderCallback = callback;
}
unsigned long long StubGetFrameHierarchyId(RwFrame*)
    asm("_ZN18CVisibilityPlugins19GetFrameHierarchyIdEP7RwFrame");
unsigned long long StubGetFrameHierarchyId(RwFrame*) { return 7; }
static int g_carFxSetup, g_dirtInit;
void StubCarFxClumpSetup(RpClump*)
    asm("_ZN14CCarFXRenderer23CustomCarPipeClumpSetupEP7RpClump");
void StubCarFxClumpSetup(RpClump*) { ++g_carFxSetup; }
void StubDirtInit() asm("_ZN14CCarFXRenderer21InitialiseDirtTextureEv");
void StubDirtInit() { ++g_dirtInit; }
static RpMaterial* g_plateMaterial;
void StubGeneratePlateText(char* text, int32)
    asm("_ZN18CCustomCarPlateMgr17GeneratePlateTextEPci");
void StubGeneratePlateText(char* text, int32) {
    std::strcpy(text, "TEST123");
}
RpMaterial* StubPlateSetupClump(RpClump*, char*, uint8)
    asm("_ZN18CCustomCarPlateMgr10SetupClumpEP7RpClumpPch");
RpMaterial* StubPlateSetupClump(RpClump*, char*, uint8) {
    return g_plateMaterial;
}
void* StubGetDatabase(const char*)
    asm("_ZN22TextureDatabaseRuntime11GetDatabaseEPKc");
void* StubGetDatabase(const char*) { return nullptr; }
void StubRegister(void*) asm("_ZN22TextureDatabaseRuntime8RegisterEPS_");
void StubRegister(void*) {}
RwTexture* StubGetTexture(const char* name)
    asm("_ZN22TextureDatabaseRuntime10GetTextureEPKc");
RwTexture* StubGetTexture(const char* name) {
    return MakeTexture(name);
}
class CTxdStore {
public:
    static void AddRef(int32);
    static void RemoveRef(int32);
    static int32 FindTxdSlot(const char*);
    static int32 AddTxdSlot(const char*, const char*, bool);
    static void LoadTxd(int32, const char*);
    static void PushCurrentTxd();
    static void PopCurrentTxd();
    static void SetCurrentTxd(int32, void*);
};
void CTxdStore::AddRef(int32) {}
void CTxdStore::RemoveRef(int32) {}
int32 CTxdStore::FindTxdSlot(const char*) { return 3; }
int32 CTxdStore::AddTxdSlot(const char*, const char*, bool) {
    return 4;
}
void CTxdStore::LoadTxd(int32, const char*) {}
void CTxdStore::PushCurrentTxd() {}
void CTxdStore::PopCurrentTxd() {}
void CTxdStore::SetCurrentTxd(int32, void*) {}
static std::vector<std::string> g_fileLines;
static std::size_t g_filePos;
uint64 StubOpenFile(const char*, const char*)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
uint64 StubOpenFile(const char*, const char*) {
    g_filePos = 0;
    return 1;
}
bool StubReadLine(uint64, char* buffer, int32)
    asm("_ZN8CFileMgr8ReadLineEyPci");
bool StubReadLine(uint64, char* buffer, int32) {
    if (g_filePos >= g_fileLines.size())
        return false;
    std::strcpy(buffer, g_fileLines[g_filePos++].c_str());
    return true;
}
void StubCloseFile(uint64) asm("_ZN8CFileMgr9CloseFileEy");
void StubCloseFile(uint64) {}
static char g_loadLineBuffer[256];
char* StubLoadLine(uint64) asm("_ZN11CFileLoader8LoadLineEy");
char* StubLoadLine(uint64) {
    if (g_filePos >= g_fileLines.size())
        return nullptr;
    std::strcpy(g_loadLineBuffer, g_fileLines[g_filePos++].c_str());
    return g_loadLineBuffer;
}
void StubNewChunk() asm("_ZN14CLoadingScreen14NewChunkLoadedEv");
void StubNewChunk() {}
void StubInitScratchPad() asm("_ZN10CMemoryMgr14InitScratchPadEv");
void StubInitScratchPad() {}
uint16 StubOldWeather asm("_ZN8CWeather14OldWeatherTypeE") = 0;
uint16 StubNewWeather asm("_ZN8CWeather14NewWeatherTypeE") = 0;
uint8 StubCheats[111] asm("_ZN6CCheat14m_aCheatsActiveE") = {};
CBaseModelInfo* StubModelPtrs[700]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE") = {};
static std::map<std::string, CBaseModelInfo*> g_modelsByName;
static std::map<std::string, int32> g_modelIdsByName;
CBaseModelInfo* StubGetModelInfo(const char* name, int32* id)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");
CBaseModelInfo* StubGetModelInfo(const char* name, int32* id) {
    if (id && g_modelIdsByName.count(name))
        *id = g_modelIdsByName[name];
    return g_modelsByName[name];
}
CBaseModelInfo* StubGetModelInfoRange(const char* name, int32, int32)
    asm("_ZN10CModelInfo12GetModelInfoEPKcii");
CBaseModelInfo* StubGetModelInfoRange(const char* name, int32, int32) {
    return g_modelsByName[name];
}
static CVehicle* g_playerVehicle;
CVehicle* StubFindPlayerVehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
CVehicle* StubFindPlayerVehicle(int32, bool) {
    return g_playerVehicle;
}
char StubHandling[0x10000] asm("mod_HandlingManager") = {};
uint8 StubLightSurf[16] asm("gLightSurfProps") = {
    1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12};
void StubAppendMaterial(void*, RpMaterial*)
    asm("_Z29_rpMaterialListAppendMaterialP14RpMaterialListP10RpMaterial");
static int g_appended;
void StubAppendMaterial(void*, RpMaterial*) { ++g_appended; }
void StubDeinitMaterialList(void*)
    asm("_Z27_rpMaterialListDeinitializeP14RpMaterialList");
void StubDeinitMaterialList(void*) {}

// ---- repo-class externals (Base/Clump/AnimManager/Timer) ----
void* CMemoryMgr::Malloc(unsigned long size) {
    return std::malloc(size);
}
void CMemoryMgr::Free(void* ptr) { std::free(ptr); }
void CMemoryMgr::LockScratchPad() {}
void CMemoryMgr::ReleaseScratchPad() {}
uint32 CTimer::GetCurrentTimeInCycles() { return 0; }
uint32 CTimer::GetCyclesPerMillisecond() { return 1; }
CAnimBlock CAnimManager::ms_aAnimBlocks[180];
int32 CAnimManager::GetAnimationBlockIndex(const char*) { return 7; }
void CAnimManager::AddAnimBlockRef(int32) {}
void CAnimManager::RemoveAnimBlockRef(int32) {}
CAnimBlendHierarchy* CAnimManager::GetAnimation(
    uint32, const CAnimBlock*) {
    return nullptr;
}
CAnimBlendAssociation* CAnimManager::BlendAnimation(
    RpClump*, CAnimBlendHierarchy*, int32, float) {
    return nullptr;
}
void RpAnimBlendClumpInit(RpClump*) {}
static RtAnimAnimation g_rtAnim;
RpHAnimAnimation* RpAnimBlendCreateAnimationForHierarchy(
    RpHAnimHierarchy*) {
    return &g_rtAnim;
}
RpAtomic* Get2DEffectAtomic(RpClump*) { return nullptr; }
RpAtomic* GetFirstAtomic(RpClump* clump) {
    auto& list = g_clumpAtomics[clump];
    return list.empty() ? nullptr : list[0];
}
RpHAnimHierarchy* GetAnimHierarchyFromClump(RpClump*) {
    return nullptr;
}
RpHAnimHierarchy* GetAnimHierarchyFromFrame(RwFrame*) {
    return nullptr;
}
RpClump* RpClumpClone(RpClump* clump) {
    auto* clone = new RpClump(*clump);
    clone->frame = MakeFrame("root");
    g_clumpAtomics[clone] = {};
    return clone;
}
void RpClumpDestroy(RpClump*) {}
extern "C" {
RpSkin* RpSkinGeometryGetSkin(void*) { return nullptr; }
float* RpSkinGetVertexBoneWeights(RpSkin*) { return nullptr; }
void RpSkinAtomicSetHAnimHierarchy(RpAtomic*, RpHAnimHierarchy*) {}
}
void RtAnimInterpolatorSetCurrentAnim(RtAnimInterpolator*, RtAnimAnimation*) {}
int32 g2dEffectPluginOffset;
void StubSetClumpModelInfo(RpClump*, CClumpModelInfo*)
    asm("_ZN18CVisibilityPlugins17SetClumpModelInfoEP7RpClumpP15CClumpModelInfo");
void StubSetClumpModelInfo(RpClump*, CClumpModelInfo*) {}
void StubSetFrameHierarchyId(RwFrame*, unsigned long long)
    asm("_ZN18CVisibilityPlugins19SetFrameHierarchyIdEP7RwFramey");
void StubSetFrameHierarchyId(RwFrame*, unsigned long long) {}
class CCarFXRendererStub {
public:
    static bool IsCCPCPipelineAttached(RpAtomic*);
    static void CustomCarPipeAtomicSetup(RpAtomic*);
};
bool CCarFXRenderer::IsCCPCPipelineAttached(RpAtomic*) {
    return false;
}
void CCarFXRenderer::CustomCarPipeAtomicSetup(RpAtomic*) {}
bool CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic*) {
    return false;
}
void CCustomBuildingRenderer::AtomicSetup(RpAtomic*) {}
class CTagManager {
public:
    static void SetupAtomic(RpAtomic*);
};
void CTagManager::SetupAtomic(RpAtomic*) {}
CColModelPool* CPools::ms_pColModelPool = nullptr;

void StubSetCustomFX(RpAtomic*, void*)
    asm("_ZN14CCarFXRenderer37SetCustomFXAtomicRenderPipelinesVMICBEP8RpAtomicPv");
void StubSetCustomFX(RpAtomic*, void*) {}
alignas(16) char StubTheCamera[0x200] asm("TheCamera") = {};
void* StubGet2dEffectStore() asm("_ZN10CModelInfo16Get2dEffectStoreEv");
void* StubGet2dEffectStore() { return nullptr; }
#include "../source/game/Collision/ColModel.h"
CColModel::~CColModel() {}
void CColModel::operator delete(void*) {}

int main() {
    // Engine compare fn used by GetEditableMaterialListCB.
    Field<int (*)(const char*, const char*)>(g_engineTable, 0x210) =
        &std::strcmp;

    // Ctor + Init.
    CVehicleModelInfo info;
    CHECK(info.m_pStructure == nullptr);
    CHECK(info.m_numPossibleColours == 0);
    CHECK(info.m_flags == 0);
    CHECK(info.GetAnimFileIndex() ==
          static_cast<unsigned long long>(-1));
    CHECK(info.m_upgradeModels[0] == -1 &&
          info.m_upgradeModels[17] == -1);
    CHECK(info.m_remaps[0] == nullptr && info.m_remaps[3] == nullptr);
    CHECK(info.GetModelType() == 6);
    info.Init();
    CHECK(info.m_vehicleType == VEHICLE_TYPE_NONE);
    CHECK(info.m_wheelId == -1);
    uint32 steerBits;
    std::memcpy(&steerBits, &info.m_steerAngle, 4);
    CHECK(steerBits == 0x4479FF5C);

    // SetAnimFile / ConvertAnimFileIndex.
    info.SetAnimFile("null");
    CHECK(info.GetAnimFileIndex() ==
          static_cast<unsigned long long>(-1));
    info.SetAnimFile("animfile");
    CHECK(std::strcmp(reinterpret_cast<const char*>(
                          info.GetAnimFileIndex()),
                      "animfile") == 0);
    info.ConvertAnimFileIndex();
    CHECK(info.GetAnimFileIndex() == 7);

    // Linked upgrades.
    CVehicleModelInfo::CLinkedUpgradeList linked;
    linked.AddUpgradeLink(10, 20);
    linked.AddUpgradeLink(30, 40);
    CHECK(linked.FindOtherUpgrade(10) == 20);
    CHECK(linked.FindOtherUpgrade(40) == 30);
    CHECK(linked.FindOtherUpgrade(99) == -1);

    // Comp rules.
    StubOldWeather = StubNewWeather = 0;
    CHECK(IsValidCompRule(1));
    CHECK(!IsValidCompRule(2));
    StubNewWeather = 16;
    CHECK(IsValidCompRule(2));
    StubNewWeather = 0;
    CHECK(CountCompsInRule(0xF21) == 2);
    CHECK(CountCompsInRule(0) == 0);
    int32 list[6];
    CHECK(GetListOfComponentsNotUsedByRules(0x4000, 6, list) == 0);
    int32 count = GetListOfComponentsNotUsedByRules(
        (1u << 12) | 0xF21, 6, list);
    CHECK(count == 4 && list[0] == 0 && list[1] == 3);
    std::srand(42);
    for (int i = 0; i < 50; ++i) {
        int32 comp = ChooseComponent(1, 0x21);
        CHECK(comp == 1 || comp == 2);
        int32 comp3 = ChooseComponent(3, 0x21);
        CHECK(comp3 == -1 || comp3 == 1 || comp3 == 2);
        int32 comp4 = ChooseComponent(4, 0);
        CHECK(comp4 >= 0 && comp4 < 5);
    }
    CHECK(ChooseComponent(9, 0x21) == -1);

    // ChooseComponent member: compsToUse shortcut + rule path.
    auto* structure = new (std::calloc(1, sizeof(CVehicleModelInfo::CVehicleStructure)))
        CVehicleModelInfo::CVehicleStructure();
    info.m_pStructure = structure;
    structure->m_numXtraAtomics = 3;
    CVehicleModelInfo::SetComponentsToUse(2, 1);
    CHECK(info.ChooseComponent() == 2);
    CHECK(info.ChooseSecondComponent() == 1);
    info.m_compRules = (1u << 12) | 0x21;
    std::srand(1);
    int32 chosen = info.ChooseComponent();
    CHECK(chosen == 1 || chosen == 2);
    info.m_compRules = 0;
    std::srand(1);
    chosen = info.ChooseComponent();
    CHECK(chosen == -1 || (chosen >= 0 && chosen < 3));

    // Colours.
    info.m_numPossibleColours = 2;
    info.m_possibleColours[0][0] = 10;
    info.m_possibleColours[0][1] = 20;
    info.m_possibleColours[1][0] = 11;
    info.m_possibleColours[1][1] = 21;
    info.m_lastColUsed = 0;
    uint8 c1, c2, c3, c4;
    info.ChooseVehicleColour(c1, c2, c3, c4, 1);
    CHECK(c1 == 20 && c2 == 21);
    info.ChooseVehicleColour(c1, c2, c3, c4, 1);
    CHECK(c1 == 10 && c2 == 11);
    StubCheats[0x27] = 1;
    info.ChooseVehicleColour(c1, c2, c3, c4, 1);
    CHECK(c1 == 0x7E && c4 == 0x7E);
    StubCheats[0x27] = 0;
    StubCheats[0x28] = 1;
    info.ChooseVehicleColour(c1, c2, c3, c4, 1);
    CHECK(c1 == 0 && c4 == 0);
    StubCheats[0x28] = 0;
    info.SetVehicleColour(1, 2, 3, 4);
    CHECK(CVehicleModelInfo::ms_currentCol[2] == 3);
    CHECK(info.m_lastCol[3] == 4);

    // Remaps + wheel upgrades.
    CHECK(info.GetNumRemaps() == 0);
    info.AddRemap("a");
    info.AddRemap("b");
    CHECK(info.GetNumRemaps() == 2);
    CHECK(std::strcmp(info.GetRemapTxdIndex(1), "b") == 0);
    std::memset(CVehicleModelInfo::ms_numWheelUpgrades, 0,
                sizeof(CVehicleModelInfo::ms_numWheelUpgrades));
    CVehicleModelInfo::AddWheelUpgrade(1, 100);
    CVehicleModelInfo::AddWheelUpgrade(1, 101);
    CHECK(CVehicleModelInfo::GetNumWheelUpgrades(1) == 2);
    CHECK(CVehicleModelInfo::GetWheelUpgrade(1, 1) == 101);

    // Plate text.
    char plate[] = "ABC123";
    info.SetCustomCarPlateText(plate);
    CHECK(std::strcmp(info.GetCustomCarPlateText(), "ABC123") == 0);
    info.SetCustomCarPlateText(nullptr);
    CHECK(info.GetCustomCarPlateText() == nullptr);

    // Light flags: bits 0..3 -> FR, FL, RR, RL.
    auto* vehicle = static_cast<CVehicle*>(
        std::calloc(1, 0x800));
    Field<uint8>(vehicle, 0x720) = 0x5;
    CVehicleModelInfo::SetupLightFlags(vehicle);
    CHECK(CVehicleModelInfo::ms_lightsOn[1]);
    CHECK(!CVehicleModelInfo::ms_lightsOn[0]);
    CHECK(CVehicleModelInfo::ms_lightsOn[3]);
    CHECK(!CVehicleModelInfo::ms_lightsOn[2]);

    // Max passengers.
    CVehicleModelInfo car;
    car.m_vehicleType = VEHICLE_TYPE_CAR;
    car.m_numDoors = 4;
    car.m_handlingId = 0;
    StubModelPtrs[400] = &car;
    CHECK(CVehicleModelInfo::
              GetMaximumNumberOfPassengersFromNumberOfDoors(400) ==
          3);
    StubModelPtrs[431] = &car;
    CHECK(CVehicleModelInfo::
              GetMaximumNumberOfPassengersFromNumberOfDoors(431) ==
          8);
    car.m_vehicleType = VEHICLE_TYPE_BOAT;
    CHECK(CVehicleModelInfo::
              GetMaximumNumberOfPassengersFromNumberOfDoors(400) ==
          0);
    car.m_vehicleType = VEHICLE_TYPE_BIKE;
    car.m_numDoors = 0;
    auto* carStructure = new (std::calloc(
            1, sizeof(CVehicleModelInfo::CVehicleStructure)))
        CVehicleModelInfo::CVehicleStructure();
    car.m_pStructure = carStructure;
    carStructure->m_positions[4].y = 1.0f;
    CHECK(CVehicleModelInfo::
              GetMaximumNumberOfPassengersFromNumberOfDoors(400) ==
          1);
    using Structure = CVehicleModelInfo::CVehicleStructure;
    carStructure->~Structure();
    std::free(carStructure);

    // SetVehicleComponentFlags -> atomic flags.
    RwFrame* flagFrame = MakeFrame("door");
    RpAtomic* flagAtomic = MakeAtomic(flagFrame, MakeGeometry());
    info.m_handlingId = 0;
    info.SetVehicleComponentFlags(flagFrame, 0x1000 | 0x80 | 0x400);
    CHECK(g_atomicFlags[flagAtomic] == (0x80 | 0x10 | 0x40));
    g_atomicFlags[flagAtomic] = 0;
    info.SetVehicleComponentFlags(flagFrame, 0x20);
    CHECK(g_atomicFlags[flagAtomic] == 0x4);

    // Editable materials: colour + lights + remap, then reset.
    RwTexture* remapTex = MakeTexture("remapbody");
    RwTexture* lightsTex = MakeTexture("vehiclelights128");
    RwTexture* lightsOnTex = MakeTexture("vehiclelightson128");
    RwTexture* otherTex = MakeTexture("other");
    CVehicleModelInfo::ms_pRemapTexture = remapTex;
    CVehicleModelInfo::ms_pLightsTexture = lightsTex;
    CVehicleModelInfo::ms_pLightsOnTexture = lightsOnTex;
    CVehicleModelInfo::ms_vehicleColourTable[5] = {9, 8, 7, 255};
    CVehicleModelInfo::ms_currentCol[0] = 5;
    CVehicleModelInfo::ms_lightsOn[0] = true;
    RpMaterial* colourMat =
        MakeMaterial(otherTex, 0xFF00FF3C);
    RpMaterial* lightMat = MakeMaterial(lightsTex, 0xFF00AFFF);
    RpMaterial* remapMat = MakeMaterial(remapTex, 0xFF112233);
    auto* clump = new RpClump();
    std::memset(static_cast<void*>(clump), 0, sizeof(*clump));
    clump->frame = MakeFrame("root");
    RpAtomic* editable = MakeAtomic(
        clump->frame,
        MakeGeometry({colourMat, lightMat, remapMat}));
    g_clumpAtomics[clump] = {editable};
    CVehicleModelInfo::SetEditableMaterials(clump);
    CHECK(Field<uint32>(colourMat, 0x8) == 0xFF070809);
    CHECK(Field<uint32>(lightMat, 0x8) == 0xFFFFFFFF);
    CHECK(Field<RwTexture*>(lightMat, 0) == lightsOnTex);
    CHECK(Field<RwTexture*>(remapMat, 0) == remapTex);
    CVehicleModelInfo::ResetEditableMaterials(clump);
    CHECK(Field<uint32>(colourMat, 0x8) == 0xFF00FF3C);
    CHECK(Field<uint32>(lightMat, 0x8) == 0xFF00AFFF);
    CHECK(Field<RwTexture*>(lightMat, 0) == lightsTex);

    // Env map callbacks.
    RpMaterial* envMat = MakeMaterial(nullptr, 0xFFFFFFFF);
    reinterpret_cast<FakeMaterial*>(envMat)->effects = 2;
    gpWhiteTexture = MakeTexture("white");
    CVehicleModelInfo::SetEnvironmentMapCB(envMat, nullptr);
    CHECK(Field<RwTexture*>(envMat, 0) == gpWhiteTexture);
    CHECK(g_envMapCoeff == 0.25f);
    CVehicleModelInfo::SetEnvironmentMapCB(
        envMat,
        reinterpret_cast<void*>(static_cast<uintptr_t>(0xFFFF)));
    CHECK(reinterpret_cast<FakeMaterial*>(envMat)->effects == 0);
    reinterpret_cast<FakeMaterial*>(envMat)->effects = 2;
    CVehicleModelInfo::SetEnvMapCoeffCB(
        envMat,
        reinterpret_cast<void*>(static_cast<uintptr_t>(500)));
    CHECK(g_envMapCoeff == 0.5f);

    // Renderer callback selection + _dam handling.
    RwFrame* vloFrame = MakeFrame("chassis_vlo");
    RpAtomic* vloAtomic = MakeAtomic(vloFrame, MakeGeometry());
    CVehicleModelInfo::SetAtomicRendererCB(vloAtomic, nullptr);
    CHECK(g_renderCallback == &RenderVlo);
    RwFrame* damFrame = MakeFrame("door_dam");
    RpAtomic* damAtomic = MakeAtomic(damFrame, MakeGeometry());
    CVehicleModelInfo::HideDamagedAtomicCB(damAtomic, nullptr);
    CHECK(Field<uint8>(damAtomic, 0x2) == 0);
    CHECK(g_atomicFlags[damAtomic] & 2);
    RwFrame* rotorFrame = MakeFrame("moving_rotor");
    RpAtomic* rotorAtomic = MakeAtomic(rotorFrame, MakeGeometry());
    CVehicleModelInfo::SetAtomicRendererCB_RealHeli(rotorAtomic,
                                                    nullptr);
    CHECK(g_renderCallback == &RenderRotor);

    // Pool + SetClump/DeleteRwObject round trip (car assoc table
    // has no matching frames in the fake clump).
    CVehicleModelInfo pooled;
    pooled.m_vehicleType = VEHICLE_TYPE_CAR;
    pooled.m_handlingId = 0;
    auto* pool = new CVehicleStructurePool();
    pool->m_aStorage = new uint8[50 * 0x360];
    pool->m_aFlags = new uint8[50];
    std::memset(pool->m_aFlags, 0x80, 50);
    pool->m_nSize = 50;
    pool->m_nFreeIndex = -1;
    pool->m_bOwnsArrays = true;
    CVehicleModelInfo::CVehicleStructure::m_pInfoPool = pool;
    g_plateMaterial = MakeMaterial(otherTex, 0xFFFFFFFF);
    auto* pooledClump = new RpClump();
    std::memset(static_cast<void*>(pooledClump), 0,
                sizeof(*pooledClump));
    pooledClump->frame = MakeFrame("root");
    g_clumpAtomics[pooledClump] = {};
    pooled.m_pRwObject =
        reinterpret_cast<RwObject*>(pooledClump);
    pooled.SetClump(pooledClump);
    CHECK(pooled.m_pStructure != nullptr);
    CHECK(pooled.m_pStructure->m_numXtraAtomics == 0);
    CHECK(pooled.pCustomPlateMaterial == g_plateMaterial);
    CHECK(pooled.nCarplateDesign == 0xFF);
    CHECK(g_carFxSetup >= 1);
    pooled.DeleteRwObject();
    CHECK(pooled.m_pStructure == nullptr);
    CHECK(pool->m_aFlags[0] & 0x80);

    // LoadVehicleColours parsing.
    CVehicleModelInfo colourCar;
    g_modelsByName["testcar"] = &colourCar;
    g_fileLines = {
        "# comment", "col", "255, 0, 128 # red", "0 255 0 # green",
        "end", "car", "testcar 1, 2, 3, 4", "end",
        "car4", "testcar 5 6 7 8 9 10 11 12", "end",
    };
    CVehicleModelInfo::LoadVehicleColours();
    CHECK(CVehicleModelInfo::ms_vehicleColourTable[0].red == 255);
    CHECK(CVehicleModelInfo::ms_vehicleColourTable[0].blue == 128);
    CHECK(CVehicleModelInfo::ms_vehicleColourTable[1].green == 255);
    CHECK(colourCar.m_numPossibleColours == 2);
    CHECK(colourCar.m_possibleColours[0][0] == 5);
    CHECK(colourCar.m_possibleColours[3][1] == 12);

    // LoadVehicleUpgrades parsing.
    CVehicleModelInfo upgradeCar;
    CAtomicModelInfo upgradeModel;
    g_modelsByName["testcar"] = &upgradeCar;
    g_modelsByName["ug1"] = &upgradeModel;
    g_modelsByName["hydralics"] = &upgradeModel;
    g_modelsByName["stereo"] = &upgradeModel;
    g_modelsByName["wheel1"] = &upgradeModel;
    g_modelIdsByName["ug1"] = 1001;
    g_modelIdsByName["hydralics"] = 1087;
    g_modelIdsByName["stereo"] = 1086;
    g_modelIdsByName["wheel1"] = 1073;
    g_modelIdsByName["testcar"] = 400;
    g_fileLines = {
        "mods", "testcar, ug1", "end",
        "wheel", "0, wheel1", "end",
        "link", "ug1, wheel1", "end",
    };
    CVehicleModelInfo::LoadVehicleUpgrades();
    CHECK(upgradeCar.m_upgradeModels[0] == 1001);
    CHECK(upgradeCar.m_upgradeModels[1] == 1087);
    CHECK(upgradeCar.m_upgradeModels[2] == 1086);
    CHECK(CVehicleModelInfo::GetNumWheelUpgrades(0) == 1);
    CHECK(CVehicleModelInfo::GetWheelUpgrade(0, 0) == 1073);
    CHECK(CVehicleModelInfo::ms_linkedUpgrades.FindOtherUpgrade(
              1001) == 1073);

    structure->m_numXtraAtomics = 0;
    structure->~Structure();
    std::free(structure);
    std::free(vehicle);
    if (failures == 0)
        std::printf("test_vehicle_model_info: all checks passed\n");
    return failures ? 1 : 0;
}
