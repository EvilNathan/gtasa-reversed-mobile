// Host tests for FxEmitter_c. Symbols already reversed
// elsewhere (List_c, FxManager_c, FxEmitterBP_c::
// UpdateParticle, CWeather, CMaths) are stubbed weak at the
// front, out of line; unreversed base/externals (FxPrim_c,
// FxPrimBP_c::GetRWMatrix, FxInfoManager_c, FxPrtMult_c,
// Rw* helpers, MobileSettings) are stubbed strong and inert
// or recording. No libc/std::/new/delete or FxEmitter_c
// vtable/typeinfo stubs, and no vptr assertions.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "../source/game/Fx/FxEmitter_c.h"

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
static int sequence = 0;
static int updateParticleSeq = 0, addItemSeq = 0;
static float lastUpdateParticleA = -1.0f;
static int matrixCreateCalls = 0, matrixDestroyCalls = 0;
static RwMatrixTag poolMatrices[16];
static int poolNext = 0;
static std::vector<FxEmitterPrt_c*> particleQueue;
static unsigned particleQueuePos = 0;
static int getParticleCalls = 0, freeUpCalls = 0;
static bool freeUpRefills = false;
static EmissionInfo_t emissionTemplate;
static int processEmissionCalls = 0;
static float lastProcessA = 0, lastProcessB = 0, lastProcessC = 0;
static int lastProcessD = -1;
static int getRWMatrixCalls = 0;
static RwV3d getRWMatrixPos = {0, 0, 0};
static int testMatrixCalls = 0, matrixUpdateCalls = 0;
static int rotateCalls = 0;

static RwMatrixTag IdentityMatrix() {
    RwMatrixTag m{};
    m.right.x = m.up.y = m.at.z = 1.0f;
    return m;
}

// --- weak stubs: already reversed -----------------------------
__attribute__((weak)) List_c::List_c()
    : m_head(nullptr), m_tail(nullptr), m_numItems(0) {}
__attribute__((weak)) List_c::~List_c() {}
__attribute__((weak)) int32 List_c::AddItem(ListItem_c* item) {
    addItemSeq = ++sequence;
    int32 old = m_numItems;
    item->m_prev = nullptr;
    item->m_next = m_head;
    if (m_head) {
        m_head->m_prev = item;
    } else {
        m_tail = item;
    }
    m_head = item;
    ++m_numItems;
    return old;
}

__attribute__((weak)) FxManager_c g_fxMan;
__attribute__((weak)) RwMatrixTag*
FxManager_c::FxRwMatrixCreate() {
    ++matrixCreateCalls;
    RwMatrixTag* m = &poolMatrices[poolNext++ & 15];
    *m = IdentityMatrix();
    return m;
}
__attribute__((weak)) void
FxManager_c::FxRwMatrixDestroy(RwMatrixTag*) {
    ++matrixDestroyCalls;
}
__attribute__((weak)) Particle_c*
FxManager_c::GetParticle(int8) {
    ++getParticleCalls;
    if (particleQueuePos >= particleQueue.size()) {
        return nullptr;
    }
    return particleQueue[particleQueuePos++];
}
__attribute__((weak)) void FxManager_c::FreeUpParticle() {
    ++freeUpCalls;
    if (freeUpRefills) {
        particleQueuePos = 0;
    }
}

__attribute__((weak)) uint8 FxEmitterBP_c::UpdateParticle(
    float deltaTime, FxEmitterPrt_c*) {
    updateParticleSeq = ++sequence;
    lastUpdateParticleA = deltaTime;
    return 0;
}

__attribute__((weak)) extern float StubWind asm("_ZN8CWeather4WindE");
__attribute__((weak)) float StubWind = 0.0f;
__attribute__((weak)) extern float StubRain asm("_ZN8CWeather4RainE");
__attribute__((weak)) float StubRain = 0.0f;
__attribute__((weak)) extern float StubSinTable[256]
    asm("_ZN6CMaths11ms_SinTableE");
__attribute__((weak)) float StubSinTable[256] = {};

// --- strong stubs: unreversed base / externals ----------------
ListItem_c::ListItem_c() : m_prev(nullptr), m_next(nullptr) {}
ListItem_c::~ListItem_c() {}
FxPrim_c::FxPrim_c() : m_bpPtr(nullptr), m_fxSysPtr(nullptr),
                       m_enabled(0) {}
FxPrim_c::~FxPrim_c() {}
uint8 FxPrim_c::Init(FxPrimBP_c*, FxSystem_c*) { return 0; }
void FxPrim_c::Update(float, float) {}
void FxPrim_c::Reset() {}
void FxPrim_c::AddParticle(RwV3d*, RwV3d*, float, FxPrtMult_c*,
                           float, float, uint8) {}
void FxPrim_c::AddParticle(RwMatrixTag*, RwV3d*, float,
                           FxPrtMult_c*, float, float, uint8) {}

RwMatrixTag* FxPrimBP_c::GetRWMatrix(RwMatrixTag* matrix) {
    ++getRWMatrixCalls;
    *matrix = IdentityMatrix();
    matrix->pos = getRWMatrixPos;
    return matrix;
}

void FxInfoManager_c::ProcessEmissionInfo(float a, float b,
                                          float c, uint8 d,
                                          EmissionInfo_t* info) {
    ++processEmissionCalls;
    lastProcessA = a;
    lastProcessB = b;
    lastProcessC = c;
    lastProcessD = d;
    *info = emissionTemplate;
}

FxPrtMult_c::FxPrtMult_c()
    : m_red(1), m_green(1), m_blue(1), m_alpha(1), m_size(1),
      m_rot(1), m_life(1) {}
FxPrtMult_c::FxPrtMult_c(float r, float g, float b, float a,
                         float s, float rot, float life)
    : m_red(r), m_green(g), m_blue(b), m_alpha(a), m_size(s),
      m_rot(rot), m_life(life) {}

struct MobileSettingsEntry {
    const char* name;
    const char* const* values;
    int32 value;
    uint8 pad[0x14];
};
extern MobileSettingsEntry StubSettings[4]
    asm("_ZN14MobileSettings8settingsE");
MobileSettingsEntry StubSettings[4] = {};

void RwMatrixMultiply(RwMatrixTag* dst, const RwMatrixTag* a,
                      const RwMatrixTag* b) {
    RwMatrixTag r = IdentityMatrix();
    auto mul = [](const RwV3d& v, const RwMatrixTag& m) {
        return RwV3d{v.x * m.right.x + v.y * m.up.x +
                         v.z * m.at.x,
                     v.x * m.right.y + v.y * m.up.y +
                         v.z * m.at.y,
                     v.x * m.right.z + v.y * m.up.z +
                         v.z * m.at.z};
    };
    r.right = mul(a->right, *b);
    r.up = mul(a->up, *b);
    r.at = mul(a->at, *b);
    RwV3d p = mul(a->pos, *b);
    r.pos = {p.x + b->pos.x, p.y + b->pos.y, p.z + b->pos.z};
    *dst = r;
}
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) {
    ++matrixUpdateCalls;
    return matrix;
}
void TestMatrix(RwMatrixTag*) { ++testMatrixCalls; }
RwV3d* RwV3dNormalize(RwV3d* dst, const RwV3d* src) {
    float len = std::sqrt(src->x * src->x + src->y * src->y +
                          src->z * src->z);
    *dst = {src->x / len, src->y / len, src->z / len};
    return dst;
}
RwV3d* RwV3dTransformVectors(RwV3d* dst, const RwV3d* src,
                             int32 count,
                             const RwMatrixTag* matrix) {
    for (int32 i = 0; i < count; ++i) {
        dst[i] = {src[i].x * matrix->right.x +
                      src[i].y * matrix->up.x +
                      src[i].z * matrix->at.x,
                  src[i].x * matrix->right.y +
                      src[i].y * matrix->up.y +
                      src[i].z * matrix->at.y,
                  src[i].x * matrix->right.z +
                      src[i].y * matrix->up.z +
                      src[i].z * matrix->at.z};
    }
    return dst;
}
void RotateVecIntoVec(RwV3d* dst, RwV3d* a, RwV3d*) {
    ++rotateCalls;
    *dst = *a;
}

// --- fixture ----------------------------------------------------
struct Fixture {
    alignas(8) uint8 bpBuf[0x78] = {};
    alignas(8) uint8 sysBuf[0x148] = {};
    alignas(8) uint8 sysBpBuf[0x38] = {};
    FxEmitter_c emitter;
    FxEmitterBP_c* bp;
    FxSystem_c* system;

    Fixture() {
        bp = reinterpret_cast<FxEmitterBP_c*>(bpBuf);
        system = reinterpret_cast<FxSystem_c*>(sysBuf);
        new (&bp->m_particleList) List_c();
        system->m_bpPtr =
            reinterpret_cast<FxSystemBP_c*>(sysBpBuf);
        system->m_bpPtr->m_length = 4.0f;
        system->m_offsetMat = IdentityMatrix();
        bp->m_lodStart_ui16 = 64;  // 1.0
        bp->m_lodEnd_ui16 = 128;   // 2.0
        emitter.Init(bp, system);
        emitter.m_enabled = 1;
    }
};

static void ResetState() {
    sequence = updateParticleSeq = addItemSeq = 0;
    matrixCreateCalls = matrixDestroyCalls = 0;
    poolNext = 0;
    particleQueue.clear();
    particleQueuePos = 0;
    getParticleCalls = freeUpCalls = 0;
    freeUpRefills = false;
    processEmissionCalls = 0;
    getRWMatrixCalls = 0;
    getRWMatrixPos = {0, 0, 0};
    testMatrixCalls = matrixUpdateCalls = rotateCalls = 0;
    StubWind = StubRain = 0.0f;
    StubSettings[0].value = 2; // quality: no scaling
    emissionTemplate = EmissionInfo_t{};
    emissionTemplate.count = 1.0f;
    emissionTemplate.life = {2.0f, 0.0f};
    emissionTemplate.speed = {3.0f, 0.0f};
    emissionTemplate.dir = {0, 0, 1};
    emissionTemplate.weather[0] = -1.0f;
    emissionTemplate.weather[1] = 1.0f;
    emissionTemplate.weather[2] = -1.0f;
    emissionTemplate.weather[3] = 1.0f;
}

static FxEmitterPrt_c* QueueParticle() {
    static FxEmitterPrt_c pool[64];
    static int next = 0;
    FxEmitterPrt_c* p = &pool[next++ & 63];
    *p = FxEmitterPrt_c();
    particleQueue.push_back(p);
    return p;
}

int main() {
    std::srand(12345);
    for (int i = 0; i < 256; ++i) {
        StubSinTable[i] =
            std::sin(static_cast<float>(i) * 6.2831855f / 256.0f);
    }
    CHECK(sizeof(FxEmitter_c) == 0x20);
    CHECK(sizeof(EmissionInfo_t) == 0x68);

    // Init / Reset / Update gating.
    {
        ResetState();
        Fixture f;
        CHECK(f.emitter.m_particleCount == 0.0f);
        CHECK(f.emitter.m_bpPtr == f.bp);
        CHECK(f.emitter.m_fxSysPtr == f.system);
        f.emitter.m_particleCount = 5.0f;
        f.emitter.Reset();
        CHECK(f.emitter.m_particleCount == 0.0f);
        f.system->m_rateMult_ui16 = 1000;
        f.system->m_distToCam = 0.0f;
        QueueParticle();
        f.emitter.m_enabled = 0;
        f.emitter.Update(0.0f, 1.0f);
        CHECK(processEmissionCalls == 0);
        f.emitter.m_enabled = 1;
        At<uint8>(f.system, 0x7A) = 0x08; // stopParticleCreation
        f.emitter.Update(0.0f, 1.0f);
        CHECK(processEmissionCalls == 0);
        At<uint8>(f.system, 0x7A) = 0x00;
        f.emitter.Update(0.0f, 1.0f);
        CHECK(processEmissionCalls == 1);
        CHECK(particleQueuePos == 1);
    }

    // CreateParticles: accumulation, weather early-out keeps
    // the count, remainder after success.
    {
        ResetState();
        Fixture f;
        f.system->m_rateMult_ui16 = 1000; // rate 1
        f.system->m_distToCam = 0.0f;     // inside lodStart
        emissionTemplate.count = 2.5f;
        StubWind = 5.0f; // outside weather[0..1]
        f.emitter.CreateParticles(0.0f, 1.0f);
        CHECK_NEAR(f.emitter.m_particleCount, 2.5f);
        CHECK(getParticleCalls == 0);
        StubWind = 0.0f;
        emissionTemplate.count = 0.0f;
        FxEmitterPrt_c* p1 = QueueParticle();
        FxEmitterPrt_c* p2 = QueueParticle();
        f.emitter.CreateParticles(0.0f, 0.5f);
        CHECK(particleQueuePos == 2);
        CHECK_NEAR(f.emitter.m_particleCount, 0.5f);
        // b = i*deltaTime/count -> brightness (uint8)(b*100):
        // i=0 -> 0, i=1 -> 1*0.5/2.5=0.2 -> 20.
        CHECK(p1->m_brightness == 0);
        CHECK(p2->m_brightness == 20);
        CHECK_NEAR(lastUpdateParticleA, 1.2f);
        CHECK(updateParticleSeq < addItemSeq);
        CHECK(f.bp->m_particleList.m_numItems == 2);
        CHECK(matrixCreateCalls == matrixDestroyCalls);
    }

    // CreateParticles: quality scaling + LOD falloff.
    {
        ResetState();
        Fixture f;
        f.system->m_rateMult_ui16 = 1000;
        f.system->m_distToCam = 1.5f; // halfway 1..2 -> 0.5
        emissionTemplate.count = 4.0f;
        StubSettings[0].value = 0; // x0.5
        f.emitter.CreateParticles(0.0f, 1.0f);
        // 1 * 0.5 * (0.5 * 4) = 1 -> one particle, no queue.
        CHECK_NEAR(f.emitter.m_particleCount, 0.0f);
        CHECK(getParticleCalls == 1);
        StubSettings[0].value = 1; // x0.75
        f.system->m_distToCam = 3.0f; // beyond lodEnd -> 0
        f.emitter.CreateParticles(0.0f, 1.0f);
        CHECK_NEAR(f.emitter.m_particleCount, 0.0f);
        CHECK(getParticleCalls == 1);
    }

    // AddParticle(RwV3d*): pos flows through, b overwrites
    // m_zRot only when b >= 0, no TestMatrix.
    {
        ResetState();
        Fixture f;
        FxEmitterPrt_c* p = QueueParticle();
        RwV3d pos = {10, 20, 30};
        RwV3d vel = {1, 2, 3};
        FxPrtMult_c mult(0.5f, 0.25f, 1.0f, 0.0f, 2.0f, 0.5f,
                         3.0f);
        f.emitter.AddParticle(&pos, &vel, 7.0f, &mult, 10.0f,
                              0.5f, 0);
        CHECK(processEmissionCalls == 1);
        CHECK(lastProcessA == 0.0f && lastProcessB == 0.0f);
        CHECK_NEAR(lastProcessC, 4.0f);
        CHECK(testMatrixCalls == 0);
        CHECK_NEAR(p->m_pos.x, 10.0f);
        CHECK_NEAR(p->m_pos.y, 20.0f);
        CHECK_NEAR(p->m_vel.x, 1.0f);
        CHECK(p->m_zRot == 5); // (uint8)(10 * 0.5)
        CHECK(p->m_brightness == 50); // c=0.5 -> 50
        CHECK(p->m_multR == 127);
        CHECK(p->m_multG == 63);
        CHECK(p->m_multB == 255);
        CHECK(p->m_multA == 0);
        CHECK(p->m_multSize == 254); // (uint8)(2*255)
        CHECK_NEAR(p->m_life, 6.0f); // mult 3 * life.x 2
        CHECK(p->m_currLife == 0.0f);
        CHECK(p->m_fxSysPtr == f.system);
        CHECK_NEAR(lastUpdateParticleA, 7.0f);
        FxEmitterPrt_c* p2 = QueueParticle();
        f.emitter.AddParticle(&pos, &vel, 7.0f, &mult, -1.0f,
                              0.5f, 0);
        CHECK(p2->m_zRot == 0xFF); // untouched
        CHECK(matrixCreateCalls == matrixDestroyCalls);
    }

    // AddParticle(RwMatrixTag*): two TestMatrix calls, matrix
    // pos flows through, parent matrix combined.
    {
        ResetState();
        Fixture f;
        FxEmitterPrt_c* p = QueueParticle();
        RwMatrixTag m = IdentityMatrix();
        m.pos = {5, 6, 7};
        RwV3d vel = {0, 0, 0};
        FxPrtMult_c mult;
        f.emitter.AddParticle(&m, &vel, 1.0f, &mult, -1.0f,
                              1.0f, 0);
        CHECK(testMatrixCalls == 2);
        CHECK_NEAR(p->m_pos.x, 5.0f);
        CHECK_NEAR(p->m_pos.y, 6.0f);
        CHECK_NEAR(p->m_pos.z, 7.0f);
    }

    // CreateParticle: pool exhaustion, mustCreatePrts retry,
    // localToSystem overwrites the caller matrix.
    {
        ResetState();
        Fixture f;
        RwMatrixTag m = IdentityMatrix();
        FxPrtMult_c mult;
        EmissionInfo_t info = emissionTemplate;
        CHECK(f.emitter.CreateParticle(&info, &m, nullptr, 1.0f,
                                       &mult, 1.0f, 0) ==
              nullptr);
        CHECK(freeUpCalls == 0);
        At<uint8>(f.system, 0x7A) = 0x20; // mustCreatePrts
        freeUpRefills = true;
        FxEmitterPrt_c* p = QueueParticle();
        particleQueuePos = 1; // empty, refill resets to 0
        getRWMatrixPos = {100, 0, 0};
        FxEmitterPrt_c* made = f.emitter.CreateParticle(
            &info, &m, nullptr, 1.0f, &mult, 1.0f, 1);
        CHECK(made == p);
        CHECK(freeUpCalls == 1);
        CHECK_NEAR(m.pos.x, 100.0f); // overwritten
        CHECK_NEAR(p->m_pos.x, 100.0f);
        CHECK(p->m_localToSystem == 1);
        CHECK(rotateCalls == 1); // vel == nullptr path
    }

    // CreateParticle: sphere shell (radius < 0) offset length
    // is |radius|; velAdd added; dir.x > 10 uses particle pos.
    {
        ResetState();
        Fixture f;
        f.system->m_velAdd = {10, 0, 0};
        RwMatrixTag m = IdentityMatrix();
        FxPrtMult_c mult;
        EmissionInfo_t info = emissionTemplate;
        info.radius = -2.0f;
        info.dir = {20, 0, 0}; // > 10: use particle pos
        FxEmitterPrt_c* p = QueueParticle();
        RwV3d vel = {1, 1, 1};
        f.emitter.CreateParticle(&info, &m, &vel, 1.0f, &mult,
                                 1.0f, 0);
        float len = std::sqrt(p->m_pos.x * p->m_pos.x +
                              p->m_pos.y * p->m_pos.y +
                              p->m_pos.z * p->m_pos.z);
        CHECK_NEAR(len, 2.0f);
        CHECK_NEAR(p->m_vel.x, 11.0f);
        CHECK(rotateCalls == 0); // explicit vel
    }

    if (failures == 0) {
        std::printf("test_fx_emitter_c: all checks passed\n");
        return 0;
    }
    std::printf("test_fx_emitter_c: %d failures\n", failures);
    return 1;
}
