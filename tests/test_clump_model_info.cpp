// Host tests for CClumpModelInfo. No device, no game process.
// CAnimManager and the RenderWare externals are stubbed here with
// call counters / fake frame and atomic lists; CBaseModelInfo is
// the real reversed implementation.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <vector>

#include "../source/game/Animation/AnimManager.h"
#include "../source/game/ModelInfo/ClumpModelInfo.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- CTxdStore stubs (real CBaseModelInfo is linked) ----
static int g_addTex, g_removeTex;
class CTxdStore {
public:
    static void AddRef(int32);
    static void RemoveRef(int32);
    static int32 FindTxdSlot(const char*);
    static int32 AddTxdSlot(const char*, const char*, bool);
};
void CTxdStore::AddRef(int32) { ++g_addTex; }
void CTxdStore::RemoveRef(int32) { ++g_removeTex; }
int32 CTxdStore::FindTxdSlot(const char*) { return -1; }
int32 CTxdStore::AddTxdSlot(const char*, const char*, bool) { return 0; }
void* CMemoryMgr::Malloc(unsigned long size) { return std::malloc(size); }
void CMemoryMgr::Free(void* ptr) { std::free(ptr); }
CColModelPool* CPools::ms_pColModelPool = nullptr;
// Other BaseModelInfo/ClumpModelInfo externals not exercised here.
void StubSetCustomFX(RpAtomic*, void*)
    asm("_ZN14CCarFXRenderer37SetCustomFXAtomicRenderPipelinesVMICBEP8RpAtomicPv");
void StubSetCustomFX(RpAtomic*, void*) {}
class CTagManager {
public:
    static void SetupAtomic(RpAtomic*);
};
void CTagManager::SetupAtomic(RpAtomic*) {}
class CModelInfo {
public:
    static void* Get2dEffectStore();
};
void* CModelInfo::Get2dEffectStore() { return nullptr; }
RpAtomic* RpAtomicClone(RpAtomic* a) { return a; }
void RpAtomicDestroy(RpAtomic*) {}
void RpAtomicSetFrame(RpAtomic*, RwFrame*) {}
RwFrame* RwFrameCreate() { return nullptr; }
void RwFrameDestroy(RwFrame*) {}

// ---- CAnimManager stubs ----
CAnimBlock CAnimManager::ms_aAnimBlocks[180];
static int g_addBlockRef = -99, g_removeBlockRef = -99;
static int32 g_blockIndex = 7;
static CAnimBlendHierarchy* g_anim = nullptr;
static int g_blendCalls;
static uint32 g_getAnimHash;
static const CAnimBlock* g_getAnimBlock;
void CAnimManager::AddAnimBlockRef(int32 b) { g_addBlockRef = b; }
void CAnimManager::RemoveAnimBlockRef(int32 b) { g_removeBlockRef = b; }
int32 CAnimManager::GetAnimationBlockIndex(const char*) { return g_blockIndex; }
CAnimBlendHierarchy* CAnimManager::GetAnimation(uint32 hash,
                                                const CAnimBlock* block) {
    g_getAnimHash = hash; g_getAnimBlock = block; return g_anim;
}
CAnimBlendAssociation* CAnimManager::BlendAnimation(
    RpClump*, CAnimBlendHierarchy*, int32 flags, float delta) {
    ++g_blendCalls; CHECK(flags == 2 && delta == 1.0f); return nullptr;
}
static int g_clumpInit;
void RpAnimBlendClumpInit(RpClump*) { ++g_clumpInit; }
static RtAnimAnimation g_rtAnim;
RpHAnimAnimation* RpAnimBlendCreateAnimationForHierarchy(RpHAnimHierarchy*) {
    return &g_rtAnim;
}

// ---- RenderWare / plugin stubs ----
int32 g2dEffectPluginOffset = 0x40;
static std::map<RpClump*, std::vector<RpAtomic*>> g_atomics;
static std::map<RwFrame*, std::vector<RwFrame*>> g_children;
static std::map<RwFrame*, const char*> g_names;
static std::map<RwFrame*, unsigned long long> g_hierIds;
static RpAtomic* g_2dAtomic;
static RpClump* g_clone;
static int g_destroyed;
static void* g_skinGeometry;
static float* g_weights;
static int g_weightsCalls;
static RpHAnimHierarchy g_hierarchy;
static RtAnimInterpolator g_interp;
static std::vector<RpAtomic*> g_skinSet;
static int g_cbpc, g_ccpc, g_atomicSetup, g_carPipeSetup;
static RpClump* g_visClump;
static void* g_renderCb;

RpAtomic* Get2DEffectAtomic(RpClump*) { return g_2dAtomic; }
RpAtomic* GetFirstAtomic(RpClump* c) {
    auto& v = g_atomics[c];
    return v.empty() ? nullptr : v[0];
}
const char* GetFrameNodeName(RwFrame* f) { return g_names[f]; }
RpHAnimHierarchy* GetAnimHierarchyFromClump(RpClump*) { return &g_hierarchy; }
RpHAnimHierarchy* GetAnimHierarchyFromFrame(RwFrame*) { return &g_hierarchy; }
RpClump* RpClumpClone(RpClump*) { return g_clone; }
void RpClumpDestroy(RpClump*) { ++g_destroyed; }
RpClump* RpClumpForAllAtomics(RpClump* c,
                              RpAtomic* (*cb)(RpAtomic*, void*),
                              void* data) {
    for (RpAtomic* a : g_atomics[c])
        if (!cb(a, data)) break;
    return c;
}
RwFrame* RwFrameForAllChildren(RwFrame* f,
                               RwFrame* (*cb)(RwFrame*, void*),
                               void* data) {
    for (RwFrame* child : g_children[f])
        if (!cb(child, data)) return nullptr;
    return f;
}
extern "C" {
RpSkin* RpSkinGeometryGetSkin(void* g) {
    return g == g_skinGeometry ? reinterpret_cast<RpSkin*>(g) : nullptr;
}
float* RpSkinGetVertexBoneWeights(RpSkin*) { ++g_weightsCalls; return g_weights; }
void RpSkinAtomicSetHAnimHierarchy(RpAtomic* a, RpHAnimHierarchy*) {
    g_skinSet.push_back(a);
}
}
static RtAnimAnimation* g_currentAnim;
void RtAnimInterpolatorSetCurrentAnim(RtAnimInterpolator*, RtAnimAnimation* a) {
    g_currentAnim = a;
}
void CVisibilityPlugins::SetClumpModelInfo(RpClump* c, CClumpModelInfo*) {
    g_visClump = c;
}
void CVisibilityPlugins::SetAtomicRenderCallback(
    RpAtomic*, RpAtomic* (*cb)(RpAtomic*)) { g_renderCb = (void*)cb; }
unsigned long long CVisibilityPlugins::GetFrameHierarchyId(RwFrame* f) {
    return g_hierIds[f];
}
void CVisibilityPlugins::SetFrameHierarchyId(RwFrame* f,
                                             unsigned long long id) {
    g_hierIds[f] = id;
}
bool CCustomBuildingRenderer::IsCBPCPipelineAttached(RpAtomic*) { return g_cbpc; }
void CCustomBuildingRenderer::AtomicSetup(RpAtomic*) { ++g_atomicSetup; }
bool CCarFXRenderer::IsCCPCPipelineAttached(RpAtomic*) { return g_ccpc; }
void CCarFXRenderer::CustomCarPipeAtomicSetup(RpAtomic*) { ++g_carPipeSetup; }

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

int main() {
    CheckBones(nullptr); // bare ret, must not crash
    g_hierarchy.currentAnim = &g_interp;

    CClumpModelInfo info;
    info.Init();
    CHECK(info.m_flags == 0xC0 && info.m_lodDistance == 2000.0f);
    CHECK(static_cast<long long>(info.m_animFileIndex) == -1);
    info.Shutdown();
    CHECK(info.m_txdIndex == -1 && info.m_num2dEffects == 0);
    CHECK(info.GetModelType() == 5 && info.GetRwModelType() == 2);
    CHECK(info.GetAnimFileIndex() == info.m_animFileIndex);

    // Flag accessors: bits 8/9/10/11.
    info.m_flags = 0;
    info.SetIsAnimated(1); info.SetIsDoor(1);
    CHECK(info.m_flags == ((1 << 8) | (1 << 10)));
    CHECK(info.GetIsAnimated() == 1 && info.GetHasComplexHierarchy() == 0);
    info.SetIsAnimated(0);
    CHECK(info.GetIsAnimated() == 0 && info.GetIsDoor() == 1);
    info.m_flags = 0;

    // SetAnimFile: "null" is a no-op quirk; other names are copied.
    info.SetAnimFile("NuLl");
    CHECK(static_cast<long long>(info.m_animFileIndex) == -1);
    info.ConvertAnimFileIndex(); // -1: untouched
    CHECK(static_cast<long long>(info.m_animFileIndex) == -1);
    info.SetAnimFile("ped");
    CHECK(std::strcmp(reinterpret_cast<char*>(info.m_animFileIndex),
                      "ped") == 0);
    info.ConvertAnimFileIndex();
    CHECK(info.m_animFileIndex == 7);

    // GetBoundingBox returns m_pColModel itself.
    alignas(8) unsigned char colBuf[0x38] = {}; // sizeof(CColModel)
    info.m_pColModel = reinterpret_cast<CColModel*>(colBuf);
    CHECK(&info.GetBoundingBox() ==
          reinterpret_cast<CBoundingBox*>(colBuf));
    info.m_pColModel = nullptr;

    // Fake clump/atomic/geometry with a 2d-effect count of 3.
    RpClump clump{}; RwFrame root{}; clump.frame = &root;
    RpAtomic atomic{}; RpAtomic atomic2{};
    alignas(8) unsigned char geom[0xB0] = {};
    int32 pluginCount = 3;
    *reinterpret_cast<void**>(geom + 0x40) = &pluginCount;
    *reinterpret_cast<int32*>(geom + 0x1C) = 2; // numVertices
    alignas(8) unsigned char morph[0x20] = {};
    *reinterpret_cast<float*>(morph + 0x14) = 10.0f;
    *reinterpret_cast<void**>(geom + 0xA0) = morph;
    atomic.geometry = geom; atomic2.geometry = geom;
    g_atomics[&clump] = {&atomic, &atomic2};
    g_2dAtomic = &atomic;
    float weights[8] = {1, 1, 2, 0, 0.25f, 0.25f, 0.25f, 0.25f};
    g_weights = weights;
    g_skinGeometry = geom;

    // SetClump: counts, refs, pipe CB, skin weight normalise,
    // 1.2x scale, hierarchy flags, first-atomic-only hierarchy.
    info.m_num2dEffects = 1;
    g_cbpc = 1;
    info.SetClump(&clump);
    CHECK(info.GetClump() == &clump);
    CHECK(info.m_num2dEffects == 4);
    CHECK(g_visClump == &clump && g_addTex == 1 && g_addBlockRef == 7);
    CHECK(g_atomicSetup == 2 && g_carPipeSetup == 0);
    CHECK(Near(*reinterpret_cast<float*>(morph + 0x14), 12.0f));
    CHECK(Near(weights[0], 0.25f) && Near(weights[2], 0.5f));
    CHECK(Near(weights[4], 0.25f));
    CHECK(g_weightsCalls >= 3); // re-called per iteration (quirk)
    CHECK(g_hierarchy.flags == 0x3000);
    CHECK(g_skinSet.size() == 1 && g_skinSet[0] == &atomic);

    // Complex hierarchy: every atomic, no weight/scale pass.
    info.SetHasComplexHierarchy(1);
    g_skinSet.clear();
    *reinterpret_cast<float*>(morph + 0x14) = 10.0f;
    info.SetClump(&clump); // old clump count subtracted, new added
    CHECK(info.m_num2dEffects == 4);
    CHECK(g_skinSet.size() == 2);
    CHECK(Near(*reinterpret_cast<float*>(morph + 0x14), 10.0f));
    info.SetHasComplexHierarchy(0);

    // DeleteRwObject full path.
    info.SetCollisionWasStreamedWithModel(1);
    info.DeleteRwObject();
    CHECK(info.m_num2dEffects == 1 && g_destroyed == 1);
    CHECK(info.m_pRwObject == nullptr && g_removeTex == 1);
    CHECK(g_removeBlockRef == 7 && info.m_pColModel == nullptr);
    // Null clump: immediate return quirk, nothing else touched.
    info.DeleteRwObject();
    CHECK(g_destroyed == 1 && g_removeTex == 1);
    info.m_flags = 0;

    // CreateInstance: null clump, then clone + animated blend.
    CHECK(info.CreateInstance() == nullptr);
    RwMatrixTag matrix{};
    CHECK(info.CreateInstance(&matrix) == nullptr);
    RpClump clone{}; RwFrame cloneRoot{}; clone.frame = &cloneRoot;
    g_clone = &clone;
    g_atomics[&clone] = {&atomic};
    info.m_pRwObject = reinterpret_cast<RwObject*>(&clump);
    info.m_hashKey = 0x1234;
    info.SetIsAnimated(1);
    g_anim = reinterpret_cast<CAnimBlendHierarchy*>(0x10);
    g_skinSet.clear(); g_hierarchy.flags = 0;
    RwObject* made = info.CreateInstance();
    CHECK(made == reinterpret_cast<RwObject*>(&clone));
    CHECK(info.m_numRefs == 0 && g_addTex == 3 && g_removeTex == 2);
    CHECK(g_skinSet.size() == 1 && g_currentAnim == &g_rtAnim);
    CHECK(g_hierarchy.flags == 0x3000);
    CHECK(g_clumpInit == 1 && g_blendCalls == 1);
    CHECK(g_getAnimHash == 0x1234);
    CHECK(g_getAnimBlock == &CAnimManager::ms_aAnimBlocks[7]);
    // CreateInstance(matrix) copies into the clone root modelling.
    matrix.pos.x = 9.0f;
    CHECK(info.CreateInstance(&matrix) ==
          reinterpret_cast<RwObject*>(&clone));
    CHECK(Near(cloneRoot.modelling.pos.x, 9.0f));
    info.m_flags = 0;

    // Frame searches over root children (root itself not visited).
    RwFrame a{}, b{}, c{};
    g_children[&root] = {&a, &b};
    g_children[&a] = {&c};
    g_names[&root] = "root"; g_names[&a] = "Arm";
    g_names[&b] = "Leg"; g_names[&c] = "Hand";
    g_hierIds[&a] = 5; g_hierIds[&c] = 6;
    CHECK(CClumpModelInfo::GetFrameFromName(&clump, "hand") == &c);
    CHECK(CClumpModelInfo::GetFrameFromName(&clump, "root") == nullptr);
    CHECK(CClumpModelInfo::GetFrameFromId(&clump, 6) == &c);
    CHECK(CClumpModelInfo::GetFrameFromId(&clump, 99) == nullptr);
    RwFrame* frames[8] = {};
    CClumpModelInfo::FillFrameArray(&clump, frames);
    CHECK(frames[5] == &a && frames[6] == &c && frames[0] == nullptr);

    // SetFrameIds: skips flags&1 and frames that already have an id.
    char arm[] = "Arm", leg[] = "Leg", hand[] = "Hand";
    RwObjectNameIdAssocation assoc[] = {
        {arm, 50, 0},  // Arm already has id 5: not matched
        {leg, 51, 0},  // matched, id set
        {hand, 52, 1}, // skipped by flags
        {nullptr, 0, 0},
    };
    info.m_pRwObject = reinterpret_cast<RwObject*>(&clump);
    // SetFrameIds is protected; exercise it via a derived shim.
    struct Shim : CClumpModelInfo {
        using CClumpModelInfo::SetFrameIds;
    };
    Shim shim;
    shim.m_pRwObject = reinterpret_cast<RwObject*>(&clump);
    shim.SetFrameIds(assoc);
    CHECK(g_hierIds[&a] == 5 && g_hierIds[&b] == 51 &&
          g_hierIds[&c] == 6);

    // SetAtomicRendererCB passes the callback through.
    auto cb = [](RpAtomic* at) { return at; };
    CHECK(CClumpModelInfo::SetAtomicRendererCB(
              &atomic, reinterpret_cast<void*>(+cb)) == &atomic);
    CHECK(g_renderCb == reinterpret_cast<void*>(+cb));

    if (failures == 0)
        std::printf("test_clump_model_info: PASS\n");
    return failures ? 1 : 0;
}
