// Host tests for FxManager_c. Symbols already reversed
// elsewhere (FxSystem_c, Fx_c::GetFxQuality, CKeyGen,
// CCustomBuildingDNPipeline::m_fDNBalanceParam) are stubbed
// weak at the front; unreversed externals are stubbed strong.
// No libc/std::/new/delete or vtable/typeinfo stubs.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <string>
#include <vector>

#include "../source/game/Core/KeyGen.h"
#include "../source/game/Fx/FxManager.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// --- recording state ------------------------------------------
static int fxQuality = 0;
static int getFxQualityCalls = 0;
static float lastRateMult = -1.0f;
static int systemInitCalls = 0;
static RwV3d lastInitOffsetPos;
static int systemExitCalls = 0;
static int systemUpdateResult = 0;
static int bpUpdateCalls = 0;
static int bpRenderCalls = 0;
static float lastBpRenderAlpha = -1.0f;
static int bpLoadCalls = 0;
static int32 lastBpLoadVersion = -1;
static int freePrtCalls = 0;
static int frustumCollision = 1;
static int memPoolInitCalls = 0;
static int memPoolExitCalls = 0;
static int memPoolResetCalls = 0;
static int memPoolOptimiseCalls = 0;
static int testMatrixCalls = 0;
static std::vector<int> renderStates;
static std::string lastTxdPath;
static std::vector<std::string> fileLines;
static unsigned long fileLinePos = 0;
static int closeFileCalls = 0;
static int popTxdCalls = 0;

asm(".globl g_fx\n.data\ng_fx:\n.zero 256\n.text");

// --- weak stubs: already reversed -----------------------------
__attribute__((weak)) uint32
CKeyGen::GetUppercaseKey(const char* str) {
    uint32 hash = 2166136261u;
    for (; *str; ++str) {
        char c = *str;
        if (c >= 'a' && c <= 'z') {
            c = static_cast<char>(c - 'a' + 'A');
        }
        hash = (hash ^ static_cast<uint8>(c)) * 16777619u;
    }
    return hash;
}

__attribute__((weak)) int32 Fx_GetFxQualityStub(void*)
    asm("_ZN4Fx_c12GetFxQualityEv");
__attribute__((weak)) int32 Fx_GetFxQualityStub(void*) {
    ++getFxQualityCalls;
    return fxQuality;
}

__attribute__((weak)) float dnBalance
    asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE") =
        0.5f;

__attribute__((weak)) FxSystem_c::FxSystem_c()
    : m_bpPtr(nullptr), m_parentMat(nullptr), m_pEntity(nullptr),
      m_playStatus(0), m_killStatus(0), m_useConstTime(0),
      m_currTime(0.0f), m_distToCam(0.0f), m_constTime_ui16(0),
      m_rateMult_ui16(0), m_timeMult_ui16(0),
      m_allocatedParentMat(0), m_createLocal(0), m_useZTest(0),
      m_stopParticleCreation(0), m_prevCulled(0),
      m_mustCreatePrts(0), m_loopInterval(0.0f),
      m_boundingSphere(nullptr), m_fxPrimPtrs(nullptr) {}
__attribute__((weak)) FxSystem_c::~FxSystem_c() {}
__attribute__((weak)) uint8 FxSystem_c::Init(FxSystemBP_c* bp,
                                              RwMatrixTag* offsetMat,
                                              RwMatrixTag* parentMat) {
    ++systemInitCalls;
    m_bpPtr = bp;
    m_parentMat = parentMat;
    if (offsetMat) {
        lastInitOffsetPos = offsetMat->pos;
        m_offsetMat = *offsetMat;
    }
    return 1;
}
__attribute__((weak)) void FxSystem_c::Exit() { ++systemExitCalls; }
__attribute__((weak)) uint8 FxSystem_c::Update(RwCamera*, float) {
    return static_cast<uint8>(systemUpdateResult);
}
__attribute__((weak)) void FxSystem_c::SetRateMult(float rateMult) {
    lastRateMult = rateMult;
}

// --- strong stubs: not yet reversed ---------------------------
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}
List_c::List_c() : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
List_c::~List_c() {}
int32 List_c::AddItem(ListItem_c* item) {
    item->m_prev = m_tail;
    item->m_next = nullptr;
    if (m_tail) {
        m_tail->m_next = item;
    } else {
        m_head = item;
    }
    m_tail = item;
    return ++m_numItems;
}
int32 List_c::RemoveItem(ListItem_c* item) {
    if (item->m_prev) {
        item->m_prev->m_next = item->m_next;
    } else {
        m_head = item->m_next;
    }
    if (item->m_next) {
        item->m_next->m_prev = item->m_prev;
    } else {
        m_tail = item->m_prev;
    }
    item->m_prev = item->m_next = nullptr;
    return --m_numItems;
}
ListItem_c* List_c::RemoveHead() {
    if (!m_head) {
        return nullptr;
    }
    ListItem_c* item = m_head;
    RemoveItem(item);
    return item;
}
int32 List_c::RemoveAll() {
    m_head = m_tail = nullptr;
    m_numItems = 0;
    return 0;
}
int32 List_c::GetNumItems() { return m_numItems; }

ListItem_c* List_GetItemOffsetStub(List_c*, uint8, int32)
    asm("_ZN6List_c13GetItemOffsetEhi");
ListItem_c* List_GetItemOffsetStub(List_c* list, uint8,
                                   int32 offset) {
    ListItem_c* item = list->m_head;
    while (item && offset-- > 0) {
        item = item->m_next;
    }
    return item;
}

FxFrustumInfo_c::FxFrustumInfo_c() {}
int32 FxFrustumInfo_c::IsCollision(FxSphere_c*) {
    return frustumCollision;
}
FxSystemBP_c::FxSystemBP_c()
    : m_hashName(0), m_length(0.0f), m_loopIntervalMin(0.0f),
      m_loopIntervalMax(0.0f), m_cullDist_ui16(0), m_playMode(0),
      m_numFxPrimBPs(0), m_fxPrimBPPtrs(nullptr),
      m_boundingSphere(nullptr) {}
FxSystemBP_c::~FxSystemBP_c() {}
FxPrimBP_c::FxPrimBP_c() {}
FxPrimBP_c::~FxPrimBP_c() {}
CAESound::~CAESound() {}
void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() {}
void CAEFireAudioEntity::UpdateParameters(CAESound*, int16) {}

FxMemoryPool_c::FxMemoryPool_c()
    : m_pMem(nullptr), m_size(0), m_currByte(0) {}
FxMemoryPool_c::~FxMemoryPool_c() {}
uint8 FxMemoryPool_c::Init() {
    ++memPoolInitCalls;
    return 1;
}
void FxMemoryPool_c::Exit() { ++memPoolExitCalls; }
void FxMemoryPool_c::Reset() { ++memPoolResetCalls; }
void FxMemoryPool_c::Optimise() { ++memPoolOptimiseCalls; }

void* EmitterNewArrayStub(unsigned long size)
    asm("_ZN14FxEmitterPrt_cnaEm");
void* EmitterNewArrayStub(unsigned long size) {
    return std::malloc(size);
}
void* BpNewStub(unsigned long size) asm("_ZN12FxSystemBP_cnwEm");
void* BpNewStub(unsigned long size) { return std::malloc(size); }
uint8 BpLoadStub(void*, char*, unsigned long long, int32 version)
    asm("_ZN12FxSystemBP_c4LoadEPcyi");
uint8 BpLoadStub(void*, char*, unsigned long long, int32 version) {
    ++bpLoadCalls;
    lastBpLoadVersion = version;
    return 1;
}
void BpUpdateStub(void*, float) asm("_ZN12FxSystemBP_c6UpdateEf");
void BpUpdateStub(void*, float) { ++bpUpdateCalls; }
void BpRenderStub(void*, RwCamera*, float alpha, uint8)
    asm("_ZN12FxSystemBP_c6RenderEP8RwCamerafh");
void BpRenderStub(void*, RwCamera*, float alpha, uint8) {
    ++bpRenderCalls;
    lastBpRenderAlpha = alpha;
}
uint8 BpFreePrtStub(void*, FxSystem_c*)
    asm("_ZN12FxSystemBP_c17FreePrtFromSystemEP10FxSystem_c");
uint8 BpFreePrtStub(void*, FxSystem_c*) {
    ++freePrtCalls;
    return 1;
}

RwMatrixTag* RwMatrixCreateStub() asm("_Z14RwMatrixCreatev");
RwMatrixTag* RwMatrixCreateStub() {
    return new RwMatrixTag();
}
int32 RwMatrixDestroyStub(RwMatrixTag* m)
    asm("_Z15RwMatrixDestroyP11RwMatrixTag");
int32 RwMatrixDestroyStub(RwMatrixTag* m) {
    delete m;
    return 1;
}
RwMatrixTag* RwMatrixUpdateStub(RwMatrixTag* m)
    asm("_Z14RwMatrixUpdateP11RwMatrixTag");
RwMatrixTag* RwMatrixUpdateStub(RwMatrixTag* m) { return m; }
RwMatrixTag* RwMatrixMultiplyStub(RwMatrixTag* out,
                                  const RwMatrixTag* a,
                                  const RwMatrixTag*)
    asm("_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_");
RwMatrixTag* RwMatrixMultiplyStub(RwMatrixTag* out,
                                  const RwMatrixTag* a,
                                  const RwMatrixTag*) {
    *out = *a;
    return out;
}
RwV3d* RwV3dTransformPointsStub(RwV3d* out, const RwV3d* in, int32,
                                const RwMatrixTag* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
RwV3d* RwV3dTransformPointsStub(RwV3d* out, const RwV3d* in, int32,
                                const RwMatrixTag* matrix) {
    out->x = in->x + matrix->pos.x;
    out->y = in->y + matrix->pos.y;
    out->z = in->z + matrix->pos.z;
    return out;
}
int32 RwRenderStateSetStub(int32 state, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 RwRenderStateSetStub(int32 state, void*) {
    renderStates.push_back(state);
    return 1;
}
void TestMatrixStub(RwMatrixTag*) asm("_Z10TestMatrixP11RwMatrixTag");
void TestMatrixStub(RwMatrixTag*) { ++testMatrixCalls; }

unsigned long long OpenFileStub(const char*, const char*)
    asm("_Z8OpenFilePKcS0_");
unsigned long long OpenFileStub(const char*, const char*) {
    fileLinePos = 0;
    return fileLines.empty() ? 0 : 42;
}
uint8 ReadLineStub(unsigned long long, char* buf, int32)
    asm("_Z8ReadLineyPci");
uint8 ReadLineStub(unsigned long long, char* buf, int32) {
    if (fileLinePos >= fileLines.size()) {
        buf[0] = '\0';
        return 0;
    }
    std::strcpy(buf, fileLines[fileLinePos++].c_str());
    return 1;
}
int32 CloseFileStub(unsigned long long) asm("_Z9CloseFiley");
int32 CloseFileStub(unsigned long long) {
    ++closeFileCalls;
    return 0;
}

class CTxdStore {
public:
    static int32 AddTxdSlot(const char*, const char*, bool);
    static void LoadTxd(int32, const char*);
    static void AddRef(int32);
    static void PushCurrentTxd();
    static void SetCurrentTxd(int32, const char*);
    static void PopCurrentTxd();
    static void RemoveTxdSlot(int32);
};
int32 CTxdStore::AddTxdSlot(const char*, const char*, bool) {
    return 7;
}
void CTxdStore::LoadTxd(int32, const char* name) {
    lastTxdPath = name;
}
void CTxdStore::AddRef(int32) {}
void CTxdStore::PushCurrentTxd() {}
void CTxdStore::SetCurrentTxd(int32, const char*) {}
void CTxdStore::PopCurrentTxd() { ++popTxdCalls; }
void CTxdStore::RemoveTxdSlot(int32) {}

// Concrete prim BP for DestroyFxSystem's particle walk.
class TestPrimBP : public FxPrimBP_c {
public:
    ~TestPrimBP() override {}
    uint8 Load(unsigned long long, int32, FxName32_t*) override {
        return 1;
    }
    uint8 LoadTextures(FxName32_t*, int32) override { return 1; }
    FxPrim_c* CreateInstance() override { return nullptr; }
    int32 Update(float) override { return 0; }
    void Render(RwCamera*, uint32, float, uint8) override {}
    uint8 FreePrtFromPrim(FxSystem_c*) override { return 1; }
};

int main() {
    // Global manager first: temp-matrix pool + particle pool.
    CHECK(g_fxMan.Init() == 1);
    CHECK(g_fxMan.m_emitterParticleList.GetNumItems() == 1000);
    CHECK(g_fxMan.m_currTempMatrix == 0);

    FxManager_c man;
    CHECK(man.Init() == 1);
    CHECK(man.m_emitterParticleList.GetNumItems() == 1000);
    CHECK(man.GetFrustumInfo() == &man.m_frustumInfo);

    // Particle pool pop/return; nonzero arg returns nullptr.
    CHECK(man.GetParticle(1) == nullptr);
    Particle_c* particle = man.GetParticle(0);
    CHECK(particle != nullptr);
    CHECK(man.m_emitterParticleList.GetNumItems() == 999);
    man.ReturnParticle(static_cast<FxEmitterPrt_c*>(particle));
    CHECK(man.m_emitterParticleList.GetNumItems() == 1000);

    RwV3d windDir = {1.0f, 0.0f, 0.0f};
    float windStrength = 2.0f;
    man.SetWindData(&windDir, &windStrength);
    CHECK(man.m_windDir == &windDir);
    CHECK(man.m_windStrength == &windStrength);

    // CalcFrustumInfo against the same formula by hand.
    alignas(8) char cameraBuf[0x140] = {};
    alignas(8) char frameBuf[0x60] = {};
    At<void*>(cameraBuf, 0x08) = frameBuf;
    At<float>(cameraBuf, 0x90) = 0.5f;
    At<float>(cameraBuf, 0x94) = 0.5f;
    At<float>(cameraBuf, 0xAC) = 100.0f;
    At<RwV3d>(frameBuf, 0x40) = {0.0f, 1.0f, 0.0f};   // at
    At<RwV3d>(frameBuf, 0x50) = {10.0f, 20.0f, 30.0f}; // pos
    for (int i = 0; i < 16; i++) {
        At<float>(cameraBuf, 0xE8 + i * 4) = static_cast<float>(i);
    }
    RwCamera* camera = reinterpret_cast<RwCamera*>(cameraBuf);
    man.CalcFrustumInfo(camera);
    float len = std::sqrt(0.5f);
    float diag = 100.0f * std::sqrt(len * len + 1.0f);
    float deg = std::atan2(len, 1.0f) * 57.295826f;
    float dist = std::sin(deg * 0.017453279f) *
                 (diag / std::sin((180.0f - 2.0f * deg) *
                                  0.017453279f));
    CHECK_NEAR(man.m_frustumInfo.m_boundingSphere.m_radius, dist);
    CHECK_NEAR(man.m_frustumInfo.m_boundingSphere.m_center.x, 10.0f);
    CHECK_NEAR(man.m_frustumInfo.m_boundingSphere.m_center.y,
               20.0f + dist);
    CHECK_NEAR(man.m_frustumInfo.m_boundingSphere.m_center.z, 30.0f);
    CHECK(At<float>(man.m_frustumInfo.m_planes, 0) == 0.0f);
    CHECK(At<float>(man.m_frustumInfo.m_planes, 0x3C) == 15.0f);

    // BP + prim BP with one particle owned by the system.
    FxSystemBP_c bp;
    bp.m_hashName = CKeyGen::GetUppercaseKey("test_fx");
    TestPrimBP primBP;
    FxPrimBP_c* primBPs[1] = {&primBP};
    bp.m_numFxPrimBPs = 1;
    bp.m_fxPrimBPPtrs = primBPs;
    man.m_fxSystemBPList.AddItem(&bp);
    char name[] = "test_fx";
    CHECK(man.FindFxSystemBP(name) == &bp);
    char missing[] = "nope";
    CHECK(man.FindFxSystemBP(missing) == nullptr);

    // Create by name (matrix overload), quality 0 -> rate 0.5.
    RwMatrixTag offset{};
    offset.pos = {1.0f, 2.0f, 3.0f};
    fxQuality = 0;
    FxSystem_c* system =
        man.CreateFxSystem(name, &offset, nullptr, 1);
    CHECK(system != nullptr);
    CHECK(system->m_bpPtr == &bp);
    CHECK_NEAR(lastRateMult, 0.5f);
    CHECK(man.m_fxSystemList.GetNumItems() == 1);

    // ShouldCreate: force / no sphere / frustum verdict.
    CHECK(man.ShouldCreate(&bp, &offset, nullptr, 1) == 1);
    CHECK(man.ShouldCreate(&bp, &offset, nullptr, 0) == 1);
    FxSphere_c sphere{};
    sphere.m_radius = 5.0f;
    bp.m_boundingSphere = &sphere;
    frustumCollision = 0;
    CHECK(man.ShouldCreate(&bp, &offset, nullptr, 0) == 0);
    CHECK(g_fxMan.m_currTempMatrix == 0);
    frustumCollision = 1;
    CHECK(man.ShouldCreate(&bp, &offset, nullptr, 0) == 1);
    bp.m_boundingSphere = nullptr;

    // Create by RwV3d: identity temp matrix at pos, quality 2.
    fxQuality = 2;
    RwV3d pos = {4.0f, 5.0f, 6.0f};
    FxSystem_c* system2 = man.CreateFxSystem(&bp, &pos, nullptr, 1);
    CHECK(system2 != nullptr);
    CHECK_NEAR(lastInitOffsetPos.x, 4.0f);
    CHECK_NEAR(lastInitOffsetPos.z, 6.0f);
    CHECK_NEAR(lastRateMult, 1.0f);
    CHECK(g_fxMan.m_currTempMatrix == 0);
    CHECK(man.CreateFxSystem(static_cast<FxSystemBP_c*>(nullptr),
                             &pos, nullptr, 1) == nullptr);

    // DestroyFxSystem returns owned particles to the GLOBAL pool.
    FxEmitterPrt_c owned;
    owned.m_fxSysPtr = system;
    FxEmitterPrt_c other;
    other.m_fxSysPtr = system2;
    primBP.m_particleList.AddItem(&owned);
    primBP.m_particleList.AddItem(&other);
    int globalPoolBefore =
        g_fxMan.m_emitterParticleList.GetNumItems();
    man.DestroyFxSystem(system);
    CHECK(primBP.m_particleList.GetNumItems() == 1);
    CHECK(g_fxMan.m_emitterParticleList.GetNumItems() ==
          globalPoolBefore + 1);
    CHECK(man.m_fxSystemList.GetNumItems() == 1);
    CHECK(systemExitCalls == 1);
    g_fxMan.m_emitterParticleList.RemoveItem(&owned);

    // Update: BP tick + system destroyed when Update returns 1.
    systemUpdateResult = 1;
    man.Update(camera, 0.5f);
    CHECK(bpUpdateCalls == 1);
    CHECK(man.m_fxSystemList.GetNumItems() == 0);
    systemUpdateResult = 0;

    // Render: state sequence + DN-balance alpha.
    man.m_foundHeatHazeInfo = 1;
    man.Render(camera, 0);
    CHECK(man.m_foundHeatHazeInfo == 0);
    CHECK(bpRenderCalls == 1);
    CHECK_NEAR(lastBpRenderAlpha, 0.7f);
    CHECK((renderStates ==
           std::vector<int>{6, 8, 0x1E, 8, 6}));
    man.m_fxSystemBPList.RemoveItem(&bp);

    // FreeUpParticle with a single system.
    FxSystem_c* system3 =
        man.CreateFxSystem(&bp, &offset, nullptr, 1);
    CHECK(system3 != nullptr);
    man.FreeUpParticle();
    CHECK(freePrtCalls == 1);
    man.DestroyAllFxSystems();
    CHECK(man.m_fxSystemList.GetNumItems() == 0);

    // LoadFxProject: one FX_SYSTEM_DATA block, txd path rewrite.
    fileLines = {"header", "junk", "FX_SYSTEM_DATA:", "101",
                 "junk", "END"};
    char project[] = "models\\effects.fxp";
    CHECK(man.LoadFxProject(project) == 1);
    CHECK(lastTxdPath == "models\\effectsPC.txd");
    CHECK(man.m_txdIndex == 7);
    CHECK(bpLoadCalls == 1);
    CHECK(lastBpLoadVersion == 101);
    CHECK(man.m_fxSystemBPList.GetNumItems() == 1);
    CHECK(closeFileCalls == 1);
    CHECK(popTxdCalls == 1);
    CHECK(memPoolOptimiseCalls == 1);

    // LoadFxSystemBP appends and returns the new BP.
    fileLines = {"202"};
    fileLinePos = 0;
    char bpName[] = "whatever";
    FxSystemBP_c* loaded = man.LoadFxSystemBP(bpName, 42);
    CHECK(loaded != nullptr);
    CHECK(lastBpLoadVersion == 202);
    CHECK(man.m_fxSystemBPList.GetNumItems() == 2);

    // Unload + Exit bookkeeping.
    man.UnloadFxProject();
    CHECK(man.m_fxSystemBPList.GetNumItems() == 0);
    CHECK(memPoolResetCalls == 1);
    CHECK(man.m_emitterParticleList.GetNumItems() == 1000);
    man.Exit();
    CHECK(man.m_emitterParticles == nullptr);
    CHECK(memPoolExitCalls == 1);
    CHECK(memPoolInitCalls >= 2);

    if (failures == 0) {
        std::printf("test_fx_manager: all checks passed\n");
    }
    return failures ? 1 : 0;
}
