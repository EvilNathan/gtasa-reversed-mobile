#include "FxManager.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../Core/KeyGen.h" // CKeyGen::GetUppercaseKey (reversed)

// FxManager_c — see FxManager.h. Reimplemented from the arm64
// disassembly at 0x43DBA4..0x43E928 and 0x559658..0x559940 of
// the locked target. Status: reversed, NOT yet verified.

// ---- Externals (not reversed yet unless noted; asm labels are
// the original mangled names) ----
RwMatrixTag* RwMatrixCreate() asm("_Z14RwMatrixCreatev");
int32 RwMatrixDestroy(RwMatrixTag* matrix)
    asm("_Z15RwMatrixDestroyP11RwMatrixTag");
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix)
    asm("_Z14RwMatrixUpdateP11RwMatrixTag");
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* out,
                              const RwMatrixTag* a,
                              const RwMatrixTag* b)
    asm("_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_");
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in,
                            int32 count, const RwMatrixTag* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
int32 RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void TestMatrix(RwMatrixTag* matrix) asm("_Z10TestMatrixP11RwMatrixTag");
unsigned long long OpenFile(const char* name, const char* mode)
    asm("_Z8OpenFilePKcS0_");
uint8 ReadLine(unsigned long long file, char* buf, int32 size)
    asm("_Z8ReadLineyPci");
int32 CloseFile(unsigned long long file) asm("_Z9CloseFiley");

// Fx_c::GetFxQuality (reversed, Fx/Fx.cpp) on the global g_fx;
// Fx.h cannot be included here (List_c duplicate, see header).
int32 Fx_GetFxQuality(void* fx) asm("_ZN4Fx_c12GetFxQualityEv");
extern uint8 g_fx[] asm("g_fx"); // 0xA062A8

extern float ext_m_fDNBalanceParam
    asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");

// FxSystemBP_c methods not declared in FxSystem.h (unreversed).
void* FxSystemBP_OperatorNew(unsigned long size)
    asm("_ZN12FxSystemBP_cnwEm");
uint8 FxSystemBP_Load(void* bp, char* name,
                      unsigned long long file, int32 version)
    asm("_ZN12FxSystemBP_c4LoadEPcyi");
void FxSystemBP_Update(void* bp, float deltaTime)
    asm("_ZN12FxSystemBP_c6UpdateEf");
void FxSystemBP_Render(void* bp, RwCamera* camera, float alpha,
                       uint8 renderStage)
    asm("_ZN12FxSystemBP_c6RenderEP8RwCamerafh");
uint8 FxSystemBP_FreePrtFromSystem(void* bp, FxSystem_c* system)
    asm("_ZN12FxSystemBP_c17FreePrtFromSystemEP10FxSystem_c");
ListItem_c* List_GetItemOffset(List_c* list, uint8 fromHead,
                               int32 offset)
    asm("_ZN6List_c13GetItemOffsetEhi");

// CTxdStore (wrapper-known/unmapped; local declaration only).
class CTxdStore {
public:
    static int32 AddTxdSlot(const char* name, const char* dbName,
                            bool unknown);
    static void LoadTxd(int32 slot, const char* name);
    static void AddRef(int32 slot);
    static void PushCurrentTxd();
    static void SetCurrentTxd(int32 slot, const char* name);
    static void PopCurrentTxd();
    static void RemoveTxdSlot(int32 slot);
};

FxManager_c g_fxMan; // 0xA06380

void* FxEmitterPrt_OperatorNewArray(unsigned long size)
    asm("_ZN14FxEmitterPrt_cnaEm");


namespace {

template <typename T>
T& Field(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// 1000 emitter particles, only the ListItem_c base constructed
// per element, all linked into the pool list (Init/Unload).
void FillEmitterPool(FxManager_c* man) {
    // new FxEmitterPrt_c[1000] as compiled in the original:
    // class operator new[] + count cookie + ListItem_c base
    // ctor per element (TERAMATI).
    void* mem = FxEmitterPrt_OperatorNewArray(
        1000 * sizeof(FxEmitterPrt_c) + 8);
    *static_cast<unsigned long*>(mem) = 1000;
    man->m_emitterParticles = reinterpret_cast<FxEmitterPrt_c*>(
        static_cast<char*>(mem) + 8);
    for (int32 i = 0; i < 1000; i++) {
        new (&man->m_emitterParticles[i]) ListItem_c();
        man->m_emitterParticleList.AddItem(
            &man->m_emitterParticles[i]);
    }
}

// Hash lookup in the BP list; on miss the original sprintf's a
// debug message into a dead stack buffer and returns nullptr.
FxSystemBP_c* FindBP(FxManager_c* man, char* name) {
    uint32 hash = CKeyGen::GetUppercaseKey(name);
    for (ListItem_c* item = man->m_fxSystemBPList.m_head; item;
         item = item->m_next) {
        FxSystemBP_c* bp = static_cast<FxSystemBP_c*>(item);
        if (bp->m_hashName == hash) {
            return bp;
        }
    }
    char buf[256];
    std::sprintf(buf, "Cannot Find Fx System Blueprint - %s", name);
    return nullptr;
}

// Rate by FxQuality; GetFxQuality is re-called per branch, as
// in the original (TERAMATI). Out-of-range quality (< 0) leaves
// the rate untouched.
void SetRateMultByQuality(FxSystem_c* system) {
    if (Fx_GetFxQuality(g_fx) == 0) {
        system->SetRateMult(0.5f);
    } else if (Fx_GetFxQuality(g_fx) == 1) {
        system->SetRateMult(0.75f);
    } else if (Fx_GetFxQuality(g_fx) >= 2) {
        system->SetRateMult(1.0f);
    }
}

FxSystemBP_c* NewFxSystemBP() {
    void* mem = FxSystemBP_OperatorNew(sizeof(FxSystemBP_c));
    return new (mem) FxSystemBP_c();
}

} // namespace

FxManager_c::FxManager_c() : m_emitterParticles(nullptr) {
    // Frustum ctor (called at +0x68 in the original, 0x43DBCC)
    // only zeroes the sphere's m_lastPlaneRejected (FxSphere_c
    // ctor 0x43EC18); centre/radius/planes stay uninitialised.
    // The anonymous union suppresses that, so do it explicitly
    // (device A/B r8 fx_w5_ctor_fxmanager @120 orig=00).
    m_frustumInfo.m_boundingSphere.m_lastPlaneRejected = 0;
}

FxManager_c::~FxManager_c() {}

uint8 FxManager_c::Init() {
    m_fxMemPool.Init();
    m_currTempMatrix = 0;
    for (int32 i = 0; i < 8; i++) {
        m_pFxMatrices[i] = RwMatrixCreate();
    }
    FillEmitterPool(this);
    return 1;
}

void FxManager_c::Exit() {
    DestroyAllFxSystems();
    m_fxSystemBPList.RemoveAll();
    m_emitterParticles = nullptr; // array leaked (quirk)
    m_emitterParticleList.RemoveAll();
    CTxdStore::RemoveTxdSlot(m_txdIndex);
    for (int32 i = 0; i < 8; i++) {
        RwMatrixDestroy(m_pFxMatrices[i]);
    }
    m_fxMemPool.Exit();
}

void FxManager_c::DestroyAllFxSystems() {
    ListItem_c* item = m_fxSystemList.m_head;
    while (item) {
        ListItem_c* next = item->m_next;
        DestroyFxSystem(static_cast<FxSystem_c*>(item));
        item = next;
    }
}

FxFrustumInfo_c* FxManager_c::GetFrustumInfo() {
    return &m_frustumInfo;
}

void FxManager_c::CalcFrustumInfo(RwCamera* camera) {
    // RwCamera raw layout (TERAMATI offsets): frame +0x08 (its
    // matrix at frame+0x20, at-vector +0x40, pos +0x50),
    // viewWindow +0x90, farClip +0xAC, frustum planes +0xE8.
    void* frame = Field<void*>(camera, 0x08);
    float vwX = Field<float>(camera, 0x90);
    float vwY = Field<float>(camera, 0x94);
    float farClip = Field<float>(camera, 0xAC);
    RwV3d at = Field<RwV3d>(frame, 0x40);
    RwV3d pos = Field<RwV3d>(frame, 0x50);

    float len = std::sqrt(vwY * vwY + vwX * vwX);
    float diag = farClip * std::sqrt(len * len + 1.0f);
    float angleDeg = std::atan2(len, 1.0f) * 57.295826f;
    float sinA = std::sin((180.0f - 2.0f * angleDeg) *
                          0.017453279f);
    float sinB = std::sin(angleDeg * 0.017453279f);
    float dist = sinB * (diag / sinA);

    m_frustumInfo.m_boundingSphere.m_center.x = at.x * dist + pos.x;
    m_frustumInfo.m_boundingSphere.m_center.y = at.y * dist + pos.y;
    m_frustumInfo.m_boundingSphere.m_center.z = at.z * dist + pos.z;
    m_frustumInfo.m_boundingSphere.m_radius = dist;
    std::memcpy(m_frustumInfo.m_planes,
                static_cast<char*>(static_cast<void*>(camera)) +
                    0xE8,
                0x40);
}

void FxManager_c::Update(RwCamera* camera, float deltaTime) {
    CalcFrustumInfo(camera); // inlined in the original
    for (ListItem_c* item = m_fxSystemBPList.m_head; item;
         item = item->m_next) {
        FxSystemBP_Update(item, deltaTime);
    }
    ListItem_c* item = m_fxSystemList.m_head;
    while (item) {
        ListItem_c* next = item->m_next;
        FxSystem_c* system = static_cast<FxSystem_c*>(item);
        if (system->Update(camera, deltaTime)) {
            DestroyFxSystem(system);
        }
        item = next;
    }
}

void FxManager_c::DestroyFxSystem(FxSystem_c* system) {
    FxSystemBP_c* bp = system->m_bpPtr;
    for (int32 i = 0; i < bp->m_numFxPrimBPs; i++) {
        List_c& particles = bp->m_fxPrimBPPtrs[i]->m_particleList;
        ListItem_c* item = particles.m_head;
        while (item) {
            ListItem_c* next = item->m_next;
            FxEmitterPrt_c* particle =
                static_cast<FxEmitterPrt_c*>(item);
            if (particle->m_fxSysPtr == system) {
                particles.RemoveItem(item);
                // Global pool list, not `this` (quirk).
                g_fxMan.m_emitterParticleList.AddItem(item);
            }
            item = next;
        }
    }
    m_fxSystemList.RemoveItem(system);
    system->Exit();
    delete system;
}

void FxManager_c::Render(RwCamera* camera, uint8 renderStage) {
    float alpha = 0.4f + (1.0f - ext_m_fDNBalanceParam) * 0.6f;
    m_foundHeatHazeInfo = 0;
    RwRenderStateSet(6, reinterpret_cast<void*>(1));
    RwRenderStateSet(8, nullptr);
    RwRenderStateSet(0x1E, nullptr);
    for (ListItem_c* item = m_fxSystemBPList.m_head; item;
         item = item->m_next) {
        FxSystemBP_Render(item, camera, alpha, renderStage);
    }
    RwRenderStateSet(8, reinterpret_cast<void*>(1));
    RwRenderStateSet(6, reinterpret_cast<void*>(1));
}

void FxManager_c::UnloadFxProject() {
    DestroyAllFxSystems();
    m_fxSystemBPList.RemoveAll(); // BP objects leaked (quirk)
    m_fxMemPool.Reset();
    m_emitterParticleList.RemoveAll();
    FillEmitterPool(this); // old array leaked (quirk)
}

FxSystem_c* FxManager_c::CreateFxSystem(char* name,
                                        RwMatrixTag* offsetMat,
                                        RwMatrixTag* parentMat,
                                        uint8 forceCreate) {
    return CreateFxSystem(FindBP(this, name), offsetMat, parentMat,
                          forceCreate);
}

FxSystem_c* FxManager_c::CreateFxSystem(FxSystemBP_c* bp,
                                        RwMatrixTag* offsetMat,
                                        RwMatrixTag* parentMat,
                                        uint8 forceCreate) {
    if (!bp || !ShouldCreate(bp, offsetMat, parentMat,
                             forceCreate)) {
        return nullptr;
    }
    FxSystem_c* system = new FxSystem_c();
    system->Init(bp, offsetMat, parentMat);
    m_fxSystemList.AddItem(system);
    SetRateMultByQuality(system);
    return system;
}

FxSystemBP_c* FxManager_c::FindFxSystemBP(char* name) {
    return FindBP(this, name);
}

FxSystem_c* FxManager_c::CreateFxSystem(char* name, RwV3d* pos,
                                        RwMatrixTag* parentMat,
                                        uint8 forceCreate) {
    return CreateFxSystem(FindBP(this, name), pos, parentMat,
                          forceCreate);
}

FxSystem_c* FxManager_c::CreateFxSystem(FxSystemBP_c* bp,
                                        RwV3d* pos,
                                        RwMatrixTag* parentMat,
                                        uint8 forceCreate) {
    if (!bp) {
        return nullptr;
    }
    // Temp matrix from the GLOBAL pool (quirk), identity + pos.
    RwMatrixTag* matrix = g_fxMan.FxRwMatrixCreate();
    matrix->right = {1.0f, 0.0f, 0.0f};
    matrix->flags |= 0x20003;
    matrix->up = {0.0f, 1.0f, 0.0f};
    matrix->at = {0.0f, 0.0f, 1.0f};
    matrix->pos = {0.0f, 0.0f, 0.0f};
    matrix->pos = *pos;
    RwMatrixUpdate(matrix);
    TestMatrix(matrix);

    FxSystem_c* system = nullptr;
    if (ShouldCreate(bp, matrix, parentMat, forceCreate)) {
        system = new FxSystem_c();
        system->Init(bp, matrix, parentMat);
        m_fxSystemList.AddItem(system);
        SetRateMultByQuality(system);
    } else {
        TestMatrix(matrix); // extra call on reject (TERAMATI)
    }
    // TestMatrix + pool push, inlined in the original; the
    // reject path above already called TestMatrix once extra.
    TestMatrix(matrix);
    g_fxMan.m_currTempMatrix--;
    return system;
}

uint8 FxManager_c::ShouldCreate(FxSystemBP_c* bp,
                                RwMatrixTag* offsetMat,
                                RwMatrixTag* parentMat,
                                uint8 forceCreate) {
    if (forceCreate || !bp->m_boundingSphere) {
        return 1;
    }
    // Temp matrix from the GLOBAL pool (quirk); frustum is ours.
    RwMatrixTag* matrix = g_fxMan.FxRwMatrixCreate();
    if (parentMat) {
        RwMatrixMultiply(matrix, offsetMat, parentMat);
    } else {
        *matrix = *offsetMat;
    }
    FxSphere_c sphere;
    RwV3dTransformPoints(&sphere.m_center,
                         &bp->m_boundingSphere->m_center, 1,
                         matrix);
    sphere.m_radius = bp->m_boundingSphere->m_radius;
    g_fxMan.FxRwMatrixDestroy(matrix);
    return m_frustumInfo.IsCollision(&sphere) ? 1 : 0;
}

RwMatrixTag* FxManager_c::FxRwMatrixCreate() {
    return m_pFxMatrices[m_currTempMatrix++];
}

void FxManager_c::FxRwMatrixDestroy(RwMatrixTag* matrix) {
    TestMatrix(matrix);
    m_currTempMatrix--;
}

void FxManager_c::ReturnParticle(FxEmitterPrt_c* particle) {
    m_emitterParticleList.AddItem(particle);
}

Particle_c* FxManager_c::GetParticle(int8 unknown) {
    if (unknown) {
        return nullptr;
    }
    return static_cast<Particle_c*>(
        m_emitterParticleList.RemoveHead());
}

void FxManager_c::SetWindData(RwV3d* windDir,
                              float* windStrength) {
    m_windDir = windDir;
    m_windStrength = windStrength;
}

void FxManager_c::FreeUpParticle() {
    for (;;) {
        int32 num = m_fxSystemList.GetNumItems();
        int32 offset = std::rand() % num; // no zero check (quirk)
        FxSystem_c* system = static_cast<FxSystem_c*>(
            List_GetItemOffset(&m_fxSystemList, 1, offset));
        if (system->m_mustCreatePrts) {
            continue;
        }
        if (FxSystemBP_FreePrtFromSystem(system->m_bpPtr,
                                         system)) {
            return;
        }
    }
}

uint8 FxManager_c::LoadFxProject(char* name) {
    char txdPath[128];
    std::strcpy(txdPath, name);
    // "models\effects.fxp" -> "models\effectsPC.txd" (TERAMATI
    // byte writes at len-4..len+2).
    unsigned long len = std::strlen(txdPath);
    txdPath[len - 4] = 'P';
    txdPath[len - 3] = 'C';
    txdPath[len - 2] = '.';
    txdPath[len - 1] = 't';
    txdPath[len] = 'x';
    txdPath[len + 1] = 'd';
    txdPath[len + 2] = '\0';

    m_txdIndex = CTxdStore::AddTxdSlot("fx", "txd", false);
    CTxdStore::LoadTxd(m_txdIndex, txdPath);
    CTxdStore::AddRef(m_txdIndex);
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(m_txdIndex, nullptr);

    unsigned long long file = OpenFile(name, "r");
    if (!file) {
        return 0; // TXD left current (quirk)
    }
    char line[256];
    char word[128];
    ReadLine(file, line, 256);
    std::sscanf(line, "%s", word); // first token discarded
    for (;;) {
        ReadLine(file, line, 256);
        ReadLine(file, line, 256);
        std::sscanf(line, "%s", word);
        if (std::strcmp(word, "FX_SYSTEM_DATA:") != 0) {
            break;
        }
        char versionLine[256];
        ReadLine(file, versionLine, 256);
        int32 version = 0;
        std::sscanf(versionLine, "%d", &version);
        FxSystemBP_c* bp = NewFxSystemBP();
        FxSystemBP_Load(bp, nullptr, file, version);
        m_fxSystemBPList.AddItem(bp);
    }
    CloseFile(file);
    CTxdStore::PopCurrentTxd();
    m_fxMemPool.Optimise();
    return 1;
}

FxSystemBP_c* FxManager_c::LoadFxSystemBP(
    char* name, unsigned long long file) {
    char line[256];
    ReadLine(file, line, 256);
    int32 version = 0;
    std::sscanf(line, "%d", &version);
    FxSystemBP_c* bp = NewFxSystemBP();
    FxSystemBP_Load(bp, name, file, version);
    m_fxSystemBPList.AddItem(bp);
    return bp;
}
