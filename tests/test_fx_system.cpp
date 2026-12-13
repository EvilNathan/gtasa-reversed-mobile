// Host tests for FxSystem_c. Externals not yet reversed are
// stubbed strong here only; symbols already reversed elsewhere
// (CKeyGen::GetUppercaseKey) or being reversed in parallel
// (Fx_c::GetFxQuality) are stubbed weak. No libc/std::/new/
// delete or vtable/typeinfo stubs: the CAEFireAudioEntity
// vtable comes from defining its (unreversed) virtual below.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "../source/game/Core/KeyGen.h"
#include "../source/game/Core/MemoryMgr.h"
#include "../source/game/Fx/FxSystem.h"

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

// --- global storage: g_fx / g_fxMan as raw storage -----------
asm(".globl g_fx\n.data\ng_fx:\n.zero 256\n"
    ".globl g_fxMan\ng_fxMan:\n.zero 256\n.text");

// --- recording state ------------------------------------------
static int fxQuality = 2;
static int getFxQualityCalls = 0;
static int testMatrixCalls = 0;
static int rwMatrixDestroyCalls = 0;
static int fireInitialiseCalls = 0;
static int fireTerminateCalls = 0;
static int lastAudioEvent = -1;
static int audioEventCalls = 0;
static CVector lastAudioPos;
static int frustumCollision = 1;
static RwMatrixTag poolMatrix;
static RwMatrixTag createdMatrix;
static RwMatrixTag boneMatrices[4];

// --- weak stubs: reversed / parallel work ---------------------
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

__attribute__((weak)) int32 Fx_c_GetFxQuality(void*)
    asm("_ZN4Fx_c12GetFxQualityEv");
__attribute__((weak)) int32 Fx_c_GetFxQuality(void*) {
    ++getFxQualityCalls;
    return fxQuality;
}

// --- strong stubs: not yet reversed ---------------------------
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}
List_c::List_c() : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
List_c::~List_c() {}

FxSystemBP_c::FxSystemBP_c() {}
FxSystemBP_c::~FxSystemBP_c() {}
FxPrimBP_c::FxPrimBP_c() {}
FxPrimBP_c::~FxPrimBP_c() {}
CAESound::~CAESound() {}
FxFrustumInfo_c::FxFrustumInfo_c() {}
FxPrim_c::FxPrim_c()
    : m_bpPtr(nullptr), m_fxSysPtr(nullptr), m_enabled(1) {}
FxPrim_c::~FxPrim_c() {}
void FxPrim_c::Enable(uint8 enable) { m_enabled = enable; }

void CAEAudioEntity::UpdateParameters(CAESound*, int16) {}
CAEAudioEntity::~CAEAudioEntity() {}
void CAEFireAudioEntity::UpdateParameters(CAESound*, int16) {}
void CAEFireAudioEntity::Initialise(FxSystem_c* parent) {
    ++fireInitialiseCalls;
    m_pParentEffectSystem = parent;
}
void CAEFireAudioEntity::Terminate() { ++fireTerminateCalls; }
void CAEFireAudioEntity::AddAudioEvent(int32 event,
                                       CVector& position) {
    lastAudioEvent = event;
    lastAudioPos = position;
    ++audioEventCalls;
}

void* CMemoryMgr::Malloc(unsigned long size) {
    return std::malloc(size);
}
void CMemoryMgr::Free(void* ptr) { std::free(ptr); }

void TestMatrixStub(RwMatrixTag*) asm("_Z10TestMatrixP11RwMatrixTag");
void TestMatrixStub(RwMatrixTag*) { ++testMatrixCalls; }

RwMatrixTag* RwMatrixCreateStub() asm("_Z14RwMatrixCreatev");
RwMatrixTag* RwMatrixCreateStub() { return &createdMatrix; }

int32 RwMatrixDestroyStub(RwMatrixTag*)
    asm("_Z15RwMatrixDestroyP11RwMatrixTag");
int32 RwMatrixDestroyStub(RwMatrixTag*) {
    ++rwMatrixDestroyCalls;
    return 1;
}

RwMatrixTag* RwMatrixUpdateStub(RwMatrixTag* m)
    asm("_Z14RwMatrixUpdateP11RwMatrixTag");
RwMatrixTag* RwMatrixUpdateStub(RwMatrixTag* m) { return m; }

RwMatrixTag* RwMatrixMultiplyStub(RwMatrixTag* out,
                                  const RwMatrixTag* a,
                                  const RwMatrixTag* b)
    asm("_Z16RwMatrixMultiplyP11RwMatrixTagPKS_S2_");
RwMatrixTag* RwMatrixMultiplyStub(RwMatrixTag* out,
                                  const RwMatrixTag* a,
                                  const RwMatrixTag* b) {
    RwV3d pos{a->pos.x + b->pos.x, a->pos.y + b->pos.y,
              a->pos.z + b->pos.z};
    *out = *a;
    out->pos = pos;
    return out;
}

float RwV3dLengthStub(const RwV3d* v) asm("_Z11RwV3dLengthPK5RwV3d");
float RwV3dLengthStub(const RwV3d* v) {
    return std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
}

RwV3d* RwV3dTransformPointsStub(RwV3d* out, const RwV3d* in,
                                int32, const RwMatrixTag* m)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
RwV3d* RwV3dTransformPointsStub(RwV3d* out, const RwV3d* in,
                                int32, const RwMatrixTag* m) {
    out->x = in->x + m->pos.x;
    out->y = in->y + m->pos.y;
    out->z = in->z + m->pos.z;
    return out;
}

void* GetAnimHierarchyStub(void*)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
void* GetAnimHierarchyStub(void* clump) { return clump; }
int32 RpHAnimIDGetIndexStub(void*, int32)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int32 RpHAnimIDGetIndexStub(void*, int32) { return 2; }
RwMatrixTag* RpHAnimGetMatrixArrayStub(void*)
    asm("_Z30RpHAnimHierarchyGetMatrixArrayP16RpHAnimHierarchy");
RwMatrixTag* RpHAnimGetMatrixArrayStub(void*) {
    return boneMatrices;
}

static FxFrustumInfo_c frustumInfo;
FxFrustumInfo_c* FxManagerGetFrustumInfo(void*)
    asm("_ZN11FxManager_c14GetFrustumInfoEv");
FxFrustumInfo_c* FxManagerGetFrustumInfo(void*) {
    return &frustumInfo;
}
RwMatrixTag* FxManagerMatrixCreate(void*)
    asm("_ZN11FxManager_c16FxRwMatrixCreateEv");
RwMatrixTag* FxManagerMatrixCreate(void*) { return &poolMatrix; }
void FxManagerMatrixDestroy(void*, RwMatrixTag*)
    asm("_ZN11FxManager_c17FxRwMatrixDestroyEP11RwMatrixTag");
void FxManagerMatrixDestroy(void*, RwMatrixTag*) {}
int32 FxFrustumInfo_c::IsCollision(FxSphere_c*) {
    return frustumCollision;
}

// --- fakes ------------------------------------------------------
struct FakePrim : FxPrim_c {
    int resetCalls = 0;
    int updateCalls = 0;
    int addCalls = 0;
    float lastCurrTime = 0.0f;
    float lastDt = 0.0f;
    float lastAdj = 0.0f;
    static int destroyed;

    ~FakePrim() override { ++destroyed; }
    uint8 Init(FxPrimBP_c* bp, FxSystem_c* system) override {
        m_bpPtr = bp;
        m_fxSysPtr = system;
        return 1;
    }
    void Update(float currTime, float dt) override {
        ++updateCalls;
        lastCurrTime = currTime;
        lastDt = dt;
    }
    void Reset() override { ++resetCalls; }
    void AddParticle(RwV3d*, RwV3d*, float, FxPrtMult_c*, float,
                     float adj, uint8) override {
        ++addCalls;
        lastAdj = adj;
    }
    void AddParticle(RwMatrixTag*, RwV3d*, float, FxPrtMult_c*,
                     float, float adj, uint8) override {
        ++addCalls;
        lastAdj = adj;
    }
};
int FakePrim::destroyed = 0;

struct FakePrimBP : FxPrimBP_c {
    ~FakePrimBP() override {}
    uint8 Load(unsigned long long, int32, FxName32_t*) override {
        return 1;
    }
    uint8 LoadTextures(FxName32_t*, int32) override { return 1; }
    FxPrim_c* CreateInstance() override { return new FakePrim; }
    int32 Update(float) override { return 0; }
    void Render(RwCamera*, uint32, float, uint8) override {}
    uint8 FreePrtFromPrim(FxSystem_c*) override { return 0; }
};

static RwMatrixTag MakeMatrix(float x, float y, float z) {
    RwMatrixTag m{};
    m.right = RwV3d{1.0f, 0.0f, 0.0f};
    m.up = RwV3d{0.0f, 1.0f, 0.0f};
    m.at = RwV3d{0.0f, 0.0f, 1.0f};
    m.pos = RwV3d{x, y, z};
    return m;
}

int main() {
    std::srand(12345);

    // --- ctor: only mustCreatePrts cleared in the flag byte ---
    alignas(FxSystem_c) static uint8 storage[sizeof(FxSystem_c)];
    std::memset(storage, 0xFF, sizeof(storage));
    FxSystem_c* sys = new (storage) FxSystem_c;
    CHECK(sys->m_bpPtr == nullptr);
    CHECK(sys->m_boundingSphere == nullptr);
    CHECK(sys->m_mustCreatePrts == 0);
    CHECK(sys->m_allocatedParentMat == 1); // other bits preserved
    CHECK(sys->m_FireAudioEntity.m_pParentEffectSystem == nullptr);
    CHECK(sys->m_FireAudioEntity.ScratchSound.m_pPhysicalEntity ==
          nullptr);
    sys->~FxSystem_c();
    // Allocated flag was set by the 0xFF fill: parent destroyed.
    CHECK(rwMatrixDestroyCalls == 1);

    // --- Init --------------------------------------------------
    FxSystemBP_c bp;
    bp.m_hashName = CKeyGen::GetUppercaseKey("fire");
    bp.m_length = 1.0f;
    bp.m_loopIntervalMin = 0.5f;
    bp.m_loopIntervalMax = 1.5f;
    bp.m_cullDist_ui16 = 256 * 100; // 100 units
    bp.m_playMode = 0;
    bp.m_numFxPrimBPs = 2;
    FakePrimBP primBP0;
    FakePrimBP primBP1;
    primBP0.m_type = 0;
    primBP1.m_type = 0;
    FxPrimBP_c* primBPs[2] = {&primBP0, &primBP1};
    bp.m_fxPrimBPPtrs = primBPs;
    FxSphere_c bpSphere;
    bpSphere.m_center = RwV3d{1.0f, 2.0f, 3.0f};
    bpSphere.m_radius = 4.0f;
    bpSphere.m_lastPlaneRejected = 7;
    bp.m_boundingSphere = &bpSphere;

    FxSystem_c system;
    RwMatrixTag offset = MakeMatrix(10.0f, 0.0f, 0.0f);
    RwMatrixTag parent = MakeMatrix(0.0f, 20.0f, 0.0f);
    CHECK(system.Init(&bp, &offset, &parent) == 1);
    CHECK(system.m_bpPtr == &bp);
    CHECK(system.m_parentMat == &parent);
    CHECK(system.m_pEntity == nullptr);
    CHECK(system.m_playStatus == 1 && system.m_killStatus == 0);
    CHECK(system.m_rateMult_ui16 == 1000);
    CHECK(system.m_timeMult_ui16 == 1000);
    CHECK(system.m_useZTest == 1);
    CHECK(system.m_allocatedParentMat == 0);
    CHECK(system.m_createLocal == 0);
    CHECK(system.m_boundingSphere != nullptr);
    CHECK(system.m_boundingSphere != &bpSphere);
    CHECK_NEAR(system.m_boundingSphere->m_radius, 4.0f);
    CHECK(fireInitialiseCalls == 1);
    FakePrim* prim0 = static_cast<FakePrim*>(system.m_fxPrimPtrs[0]);
    FakePrim* prim1 = static_cast<FakePrim*>(system.m_fxPrimPtrs[1]);
    CHECK(prim0->m_bpPtr == &primBP0);
    CHECK(prim0->m_fxSysPtr == &system);
    CHECK(testMatrixCalls >= 2);

    // --- Play / Pause / Stop / Kill ----------------------------
    system.m_currTime = 9.0f;
    system.Play();
    CHECK(system.m_playStatus == 0 && system.m_killStatus == 0);
    CHECK_NEAR(system.m_currTime, 0.0f);
    CHECK(prim0->resetCalls == 1 && prim1->resetCalls == 1);
    CHECK(system.m_loopInterval >= 0.5f);
    CHECK(system.m_loopInterval < 1.5f);
    system.Pause();
    CHECK(system.GetPlayStatus() == 2);
    system.m_currTime = 9.0f;
    system.Play(); // from paused: no reset, no currTime clear
    CHECK(system.m_playStatus == 0);
    CHECK_NEAR(system.m_currTime, 9.0f);
    CHECK(prim0->resetCalls == 1);
    system.Pause();
    CHECK(system.m_playStatus == 2);
    system.Pause();
    CHECK(system.m_playStatus == 0);
    system.Stop();
    CHECK(system.m_playStatus == 1);
    CHECK_NEAR(system.m_currTime, 0.0f);
    system.Pause(); // stopped: unchanged
    CHECK(system.m_playStatus == 1);
    system.PlayAndKill(); // playMode 0 -> killStatus 1
    CHECK(system.m_playStatus == 0 && system.m_killStatus == 1);
    system.Kill();
    CHECK(system.m_playStatus == 1 && system.m_killStatus == 2);
    system.m_killStatus = 0;
    system.Play();

    // --- AddParticle quality gate + enabled quirk --------------
    RwV3d pos{0.0f, 0.0f, 0.0f};
    RwV3d vel{0.0f, 0.0f, 0.0f};
    fxQuality = 2;
    getFxQualityCalls = 0;
    system.AddParticle(&pos, &vel, 1.0f, nullptr, 2.0f, 0.25f,
                       0.75f, 0);
    CHECK(prim0->addCalls == 1 && prim1->addCalls == 1);
    CHECK_NEAR(prim0->lastAdj, 0.5f); // 1 - 0.75 + 0.25
    CHECK(getFxQualityCalls == 2);    // called twice (quirk)
    system.AddParticle(&pos, &vel, 1.0f, nullptr, 2.0f, 0.75f,
                       0.25f, 0);
    CHECK_NEAR(prim0->lastAdj, 1.0f); // c >= d
    system.EnablePrim(1, 0);
    CHECK(prim1->m_enabled == 0);
    system.AddParticle(&pos, &vel, 1.0f, nullptr, 2.0f, 0.0f,
                       0.0f, 0);
    CHECK(prim0->addCalls == 3 && prim1->addCalls == 2);
    RwMatrixTag mat = MakeMatrix(0.0f, 0.0f, 0.0f);
    system.AddParticle(&mat, &vel, 1.0f, nullptr, 2.0f, 0.0f,
                       0.0f, 0);
    // Matrix overload ignores m_enabled (quirk).
    CHECK(prim0->addCalls == 4 && prim1->addCalls == 3);
    system.EnablePrim(1, 1);

    // LOW quality gate, replicated rand sequence.
    std::srand(777);
    int32 r = static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 100.0f);
    std::srand(777);
    fxQuality = 0;
    int before = prim0->addCalls;
    system.AddParticle(&pos, &vel, 1.0f, nullptr, 2.0f, 0.0f,
                       0.0f, 0);
    CHECK(prim0->addCalls == before + (r >= 50 ? 1 : 0));
    fxQuality = 2;

    // --- setters ------------------------------------------------
    system.SetConstTime(1, 2.5f);
    CHECK(system.m_useConstTime == 1);
    CHECK(system.m_constTime_ui16 == 640);
    system.SetConstTime(0, 0.0f);
    system.SetRateMult(1.5f);
    CHECK(system.m_rateMult_ui16 == 1500);
    system.SetTimeMult(0.5f);
    CHECK(system.m_timeMult_ui16 == 500);
    system.SetTimeMult(1.0f);
    RwV3d velAdd{1.0f, 2.0f, 3.0f};
    system.SetVelAdd(&velAdd);
    CHECK_NEAR(system.m_velAdd.y, 2.0f);
    system.SetLocalParticles(1);
    CHECK(system.m_createLocal == 1);
    system.SetZTestEnable(0);
    CHECK(system.m_useZTest == 0);
    system.SetMustCreatePrts(1);
    CHECK(system.m_mustCreatePrts == 1);
    RwV3d off{5.0f, 6.0f, 7.0f};
    system.SetOffsetPos(&off);
    CHECK_NEAR(system.m_offsetMat.pos.x, 5.0f);
    system.AddOffsetPos(&off);
    CHECK_NEAR(system.m_offsetMat.pos.x, 10.0f);
    CHECK_NEAR(system.m_offsetMat.pos.z, 14.0f);
    system.SetOffsetPos(&offset.pos);

    // --- SetMatrix / CopyParentMatrix ---------------------------
    RwMatrixTag other = MakeMatrix(1.0f, 1.0f, 1.0f);
    system.SetMatrix(&other); // not allocated: repoint
    CHECK(system.m_parentMat == &other);
    system.SetMatrix(&parent);
    createdMatrix = MakeMatrix(0.0f, 0.0f, 0.0f);
    system.CopyParentMatrix();
    CHECK(system.m_parentMat == &createdMatrix);
    CHECK(system.m_allocatedParentMat == 1);
    CHECK_NEAR(createdMatrix.pos.y, 20.0f);
    RwMatrixTag replacement = MakeMatrix(3.0f, 3.0f, 3.0f);
    system.SetMatrix(&replacement); // allocated: copy in
    CHECK(system.m_parentMat == &createdMatrix);
    CHECK_NEAR(createdMatrix.pos.x, 3.0f);
    system.m_allocatedParentMat = 0;
    system.m_parentMat = &parent;

    // --- AttachToBone -------------------------------------------
    alignas(16) static uint8 entityStorage[0x60];
    std::memset(entityStorage, 0, sizeof(entityStorage));
    At<void*>(entityStorage, 0x20) = entityStorage; // clump
    system.AttachToBone(
        reinterpret_cast<CEntity*>(entityStorage), 1234);
    CHECK(system.m_parentMat == &boneMatrices[2]);
    CHECK(system.m_pEntity ==
          reinterpret_cast<CEntity*>(entityStorage));
    system.m_parentMat = &parent;
    system.m_pEntity = nullptr;

    // --- composite / bounding sphere ----------------------------
    RwMatrixTag composite;
    system.GetCompositeMatrix(&composite);
    CHECK_NEAR(composite.pos.x, 10.0f);
    CHECK_NEAR(composite.pos.y, 20.0f);
    FxSphere_c sphere;
    CHECK(system.GetBoundingSphereLcl(&sphere) == 1);
    CHECK_NEAR(sphere.m_center.x, 1.0f);
    CHECK(system.GetBoundingSphereWld(&sphere) == 1);
    CHECK_NEAR(sphere.m_center.x, 11.0f);
    CHECK_NEAR(sphere.m_center.y, 22.0f);
    CHECK_NEAR(sphere.m_radius, 4.0f);
    frustumCollision = 1;
    CHECK(system.IsVisible() == 1);
    frustumCollision = 0;
    CHECK(system.IsVisible() == 0);
    frustumCollision = 1;
    system.SetBoundingSphere(nullptr);
    CHECK(system.m_boundingSphere == nullptr);
    CHECK(system.GetBoundingSphereLcl(&sphere) == 0);
    CHECK(system.IsVisible() == 1); // no sphere: visible
    system.ResetBoundingSphere();
    CHECK(system.m_boundingSphere != nullptr);
    CHECK_NEAR(system.m_boundingSphere->m_radius, 4.0f);

    // --- particles: ForAllParticles / GetBoundingBox ------------
    alignas(16) static uint8 particleStorage[2][0x38];
    std::memset(particleStorage, 0, sizeof(particleStorage));
    Particle_c* p0 =
        reinterpret_cast<Particle_c*>(particleStorage[0]);
    Particle_c* p1 =
        reinterpret_cast<Particle_c*>(particleStorage[1]);
    p0->m_next = p1;
    At<RwV3d>(p0, 0x18) = RwV3d{-1.0f, 2.0f, 3.0f};
    At<RwV3d>(p1, 0x18) = RwV3d{4.0f, -5.0f, 6.0f};
    At<FxSystem_c*>(p0, 0x30) = &system;
    At<FxSystem_c*>(p1, 0x30) = &system;
    primBP0.m_particleList.m_head = p0;
    FxBox_c box;
    system.GetBoundingBox(&box);
    CHECK_NEAR(box.minX, -1.0f);
    CHECK_NEAR(box.maxX, 4.0f);
    CHECK_NEAR(box.minY, -5.0f);
    CHECK_NEAR(box.maxZ, 6.0f);
    primBP0.m_type = 1; // callbacks suppressed (quirk)
    system.GetBoundingBox(&box);
    CHECK_NEAR(box.minX, 10.0f); // falls back to composite pos
    CHECK_NEAR(box.maxY, 20.0f);
    primBP0.m_type = 0;
    primBP0.m_particleList.m_head = nullptr;

    // --- DoFxAudio ----------------------------------------------
    audioEventCalls = 0;
    system.DoFxAudio(CVector(1.0f, 2.0f, 3.0f));
    CHECK(audioEventCalls == 1 && lastAudioEvent == 0x82);
    bp.m_hashName = CKeyGen::GetUppercaseKey("water_hydrant");
    system.DoFxAudio(CVector(0.0f, 0.0f, 0.0f));
    CHECK(lastAudioEvent == 0x89);
    bp.m_hashName = CKeyGen::GetUppercaseKey("heli_dust");
    system.DoFxAudio(CVector(0.0f, 0.0f, 0.0f));
    CHECK(lastAudioEvent == 0x8C);
    bp.m_hashName = CKeyGen::GetUppercaseKey("unknown_fx");
    int callsBefore = audioEventCalls;
    system.DoFxAudio(CVector(0.0f, 0.0f, 0.0f));
    CHECK(audioEventCalls == callsBefore);
    bp.m_hashName = CKeyGen::GetUppercaseKey("fire");

    // --- Update: playing, audio, end-of-length kill -------------
    alignas(16) static uint8 cameraStorage[0x20];
    alignas(16) static uint8 frameStorage[0x60];
    std::memset(cameraStorage, 0, sizeof(cameraStorage));
    std::memset(frameStorage, 0, sizeof(frameStorage));
    At<void*>(cameraStorage, 0x8) = frameStorage;
    At<float>(frameStorage, 0x50) = 10.0f; // at composite pos
    At<float>(frameStorage, 0x54) = 20.0f;
    At<float>(frameStorage, 0x58) = 0.0f;
    RwCamera* camera = reinterpret_cast<RwCamera*>(cameraStorage);

    system.Play();
    system.m_killStatus = 1;
    audioEventCalls = 0;
    CHECK(system.Update(camera, 0.5f) == 0);
    CHECK_NEAR(system.m_currTime, 0.5f);
    CHECK_NEAR(system.m_distToCam, 0.0f);
    CHECK(prim0->updateCalls >= 1);
    CHECK_NEAR(prim0->lastDt, 0.5f);
    CHECK(audioEventCalls == 1 && lastAudioEvent == 0x82);
    CHECK_NEAR(lastAudioPos.x, 10.0f);
    // Cross length (1.0) in playMode 0: stop + kill 1 -> 2.
    CHECK(system.Update(camera, 0.75f) == 0);
    CHECK(system.m_playStatus == 1);
    CHECK(system.m_killStatus == 2);
    CHECK(system.Update(camera, 0.1f) == 0);
    CHECK(system.m_killStatus == 3);
    CHECK(system.Update(camera, 0.1f) == 1);

    // --- Update: culled crossing restarts playMode 3 ------------
    bp.m_playMode = 3;
    system.m_killStatus = 0;
    system.Stop();
    system.m_distToCam = 200.0f; // prev beyond cull (100)
    CHECK(system.Update(camera, 0.1f) == 0);
    CHECK(system.m_playStatus == 0); // restarted by crossing
    CHECK(system.m_prevCulled == 0);
    // Far away while playing: culled, no prim update.
    At<float>(frameStorage, 0x50) = 1000.0f;
    int primUpdates = prim0->updateCalls;
    CHECK(system.Update(camera, 0.1f) == 0);
    CHECK(system.m_prevCulled == 1);
    CHECK(prim0->updateCalls == primUpdates);
    At<float>(frameStorage, 0x50) = 10.0f;
    bp.m_playMode = 0;

    // --- Exit -----------------------------------------------------
    int destroyedBefore = FakePrim::destroyed;
    system.Exit();
    CHECK(FakePrim::destroyed == destroyedBefore + 2);
    CHECK(fireTerminateCalls == 1);
    system.m_fxPrimPtrs = nullptr; // avoid dangling in dtor paths

    if (failures == 0) {
        std::printf("all tests passed\n");
    }
    return failures ? 1 : 0;
}
