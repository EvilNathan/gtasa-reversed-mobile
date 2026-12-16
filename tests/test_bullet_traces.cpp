// Host tests for CBulletTraces (reversed, not
// device-verified). Externals already reversed in other TUs
// get weak stubs (strong definitions there win);
// not-yet-reversed RenderWare bases get strong stubs.
// rand/log10f are the real libc/libm ones.

#include "../source/game/Renderer/BulletTraces.h"
#include "../source/game/Core/Timer.h" // CTimer storage decl

#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- stub state -------------------------------------------------------
static int g_audioCalls;
static int32 g_audioEvent;
static float g_audioVolume, g_audioFactor;
static void* g_audioThis;
static int g_pedCalls, g_vehicleCalls;
static int32 g_pedArg, g_vehicleArg;
static bool g_vehicleBoolArg;
static void* g_pedReturn;
static void* g_vehicleReturn;
static int g_transforms, g_indexed, g_im3dEnds;
static uint32 g_transformVerts, g_transformFlags;
static void* g_transformMatrix;
static bool g_transformResult = true;
static int32 g_indexedType, g_indexedCount;
static uint16 g_indices[12];
static int g_renderStates[16][2];
static int g_renderStateCount;

struct StubVertex {
    CVector pos;
    CVector normal;
    uint32 colour;
    float u, v;
};
static StubVertex g_verts[6];

// TheCamera / AudioEngine storage as raw bytes (offsets from
// Core/Camera.h / Audio/AudioEngine.h) so no vtable/ctor is
// needed; weak so the real definitions win when linked.
alignas(8) __attribute__((weak)) uint8 stub_TheCamera[0xDB0]
    asm("TheCamera");
alignas(8) __attribute__((weak)) uint8 stub_AudioEngine[0x2F50]
    asm("AudioEngine");

// ---- weak stubs (reversed elsewhere) -----------------------------------
// CVector::Normalise with the original zero-length quirk
// (Core/Vector.h): squared magnitude <= 0 sets x = 1 only.
__attribute__((weak)) void CVector::Normalise() {
    float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f;
    }
}

CVector CrossProduct(const CVector& a, const CVector& b);
__attribute__((weak)) CVector CrossProduct(const CVector& a,
                                           const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y,
                   a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}

__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds;

void stub_ReportFrontendAudioEvent(void* self, int32 event,
                                   float volume, float factor)
    asm("_ZN12CAudioEngine24ReportFrontendAudioEventEiff");
__attribute__((weak)) void stub_ReportFrontendAudioEvent(
    void* self, int32 event, float volume, float factor) {
    g_audioCalls++;
    g_audioThis = self;
    g_audioEvent = event;
    g_audioVolume = volume;
    g_audioFactor = factor;
}

void* stub_FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
__attribute__((weak)) void* stub_FindPlayerPed(int32 player) {
    g_pedCalls++;
    g_pedArg = player;
    return g_pedReturn;
}

void* stub_FindPlayerVehicle(int32 player, bool arg)
    asm("_Z17FindPlayerVehicleib");
__attribute__((weak)) void* stub_FindPlayerVehicle(int32 player,
                                                    bool arg) {
    g_vehicleCalls++;
    g_vehicleArg = player;
    g_vehicleBoolArg = arg;
    return g_vehicleReturn;
}

// ---- strong stubs (RenderWare, not reversed) ---------------------------
void* stub_RwIm3DTransform(void* vertices, uint32 numVertices,
                           void* matrix, uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void* stub_RwIm3DTransform(void* vertices, uint32 numVertices,
                           void* matrix, uint32 flags) {
    g_transforms++;
    g_transformVerts = numVertices;
    g_transformMatrix = matrix;
    g_transformFlags = flags;
    std::memcpy(g_verts, vertices, sizeof(g_verts));
    return g_transformResult ? reinterpret_cast<void*>(1)
                             : nullptr;
}

int32 stub_RwIm3DRenderIndexedPrimitive(int32 type,
                                        uint16* indices,
                                        int32 numIndices)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 stub_RwIm3DRenderIndexedPrimitive(int32 type,
                                        uint16* indices,
                                        int32 numIndices) {
    g_indexed++;
    g_indexedType = type;
    g_indexedCount = numIndices;
    std::memcpy(g_indices, indices, sizeof(g_indices));
    return 1;
}

int32 stub_RwIm3DEnd() asm("_Z9RwIm3DEndv");
int32 stub_RwIm3DEnd() {
    g_im3dEnds++;
    return 1;
}

int32 stub_RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 stub_RwRenderStateSet(int32 state, void* value) {
    if (g_renderStateCount < 16) {
        g_renderStates[g_renderStateCount][0] = state;
        g_renderStates[g_renderStateCount][1] =
            static_cast<int>(reinterpret_cast<uintptr_t>(value));
        g_renderStateCount++;
    }
    return 1;
}

// ---- helpers ------------------------------------------------------------
// Camera field offsets (Core/Camera.h): m_transform +0x08,
// m_pMat +0x18, ActiveCam +0x5F, Cams +0x178 (stride 0x228,
// CCam::Mode +0x0E), m_cameraMatrix +0x970 (rows right/up/at
// at +0x00/+0x10/+0x20 within CMatrix).
static float& camFloat(int offset) {
    return *reinterpret_cast<float*>(stub_TheCamera + offset);
}
static void setCamPos(float x, float y, float z) {
    camFloat(0x08) = x;
    camFloat(0x0C) = y;
    camFloat(0x10) = z;
}
static void setCamMatrixIdentity() {
    std::memset(stub_TheCamera + 0x970, 0, 0x50);
    camFloat(0x970) = 1.0f; // right.x (xx)
    camFloat(0x984) = 1.0f; // up.y (yy)
    camFloat(0x998) = 1.0f; // at.z (zz)
}
static void setCamMode(int16 mode) {
    stub_TheCamera[0x5F] = 0; // ActiveCam
    *reinterpret_cast<int16*>(stub_TheCamera + 0x186) = mode;
}

alignas(8) static uint8 g_ped[0x100];
alignas(8) static uint8 g_vehicle[0x100];
alignas(8) static uint8 g_other[0x100];
static void setSpeed(uint8* entity, float x, float y, float z) {
    // CPhysical::m_vecMoveSpeed at +0x68.
    float* speed = reinterpret_cast<float*>(entity + 0x68);
    speed[0] = x;
    speed[1] = y;
    speed[2] = z;
}

static void resetAll() {
    std::memset(static_cast<void*>(CBulletTraces::aTraces), 0,
                sizeof(CBulletTraces::aTraces));
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));
    setCamPos(0.0f, 0.0f, 0.0f);
    setCamMatrixIdentity();
    setCamMode(4); // MODE_FOLLOWPED, not in the aiming mask
    CTimer::m_snTimeInMilliseconds = 1000;
    g_audioCalls = 0;
    g_audioEvent = -1;
    g_pedCalls = g_vehicleCalls = 0;
    g_pedReturn = g_ped;
    g_vehicleReturn = nullptr;
    g_transforms = g_indexed = g_im3dEnds = 0;
    g_transformResult = true;
    g_renderStateCount = 0;
    setSpeed(g_ped, 0.0f, 0.0f, 0.0f);
    setSpeed(g_vehicle, 0.0f, 0.0f, 0.0f);
}

static int usedCount() {
    int n = 0;
    for (auto& trace : CBulletTraces::aTraces)
        if (trace.bIsUsed)
            n++;
    return n;
}

int main() {
    // Layout (also static_asserted in the header).
    CHECK(sizeof(CBulletTrace) == 0x2C);
    CHECK(sizeof(CBulletTraces) == 0x1);

    // Init clears only bIsUsed.
    resetAll();
    for (auto& trace : CBulletTraces::aTraces) {
        trace.bIsUsed = true;
        trace.LifeTime = 777;
        trace.Size = 3.0f;
    }
    CBulletTraces::Init();
    CHECK(usedCount() == 0);
    CHECK(CBulletTraces::aTraces[15].LifeTime == 777);
    CHECK_F(CBulletTraces::aTraces[0].Size, 3.0f);

    // Update expiry: elapsed >= LifeTime, unsigned.
    resetAll();
    auto& traces = CBulletTraces::aTraces;
    traces[0].bIsUsed = true;
    traces[0].TimeCreated = 900;
    traces[0].LifeTime = 100; // exactly expired
    traces[1].bIsUsed = true;
    traces[1].TimeCreated = 901;
    traces[1].LifeTime = 100; // still alive
    traces[2].bIsUsed = false;
    traces[2].TimeCreated = 0;
    traces[2].LifeTime = 1;
    traces[3].bIsUsed = true;
    traces[3].TimeCreated = 2000; // future: unsigned elapsed
    traces[3].LifeTime = 100;
    traces[4].TimeCreated = 0;
    traces[4].LifeTime = 1;
    reinterpret_cast<uint8*>(&traces[4].bIsUsed)[0] = 2;
    CBulletTraces::Update();
    CHECK(!traces[0].bIsUsed);
    CHECK(traces[1].bIsUsed);
    CHECK(!traces[2].bIsUsed);
    CHECK(!traces[3].bIsUsed);
    CHECK(!traces[4].bIsUsed); // raw byte 2 still expires

    // AddTrace(Size, Life, Opaqueness) basic store, no audio
    // when both ends are on the same side of the up plane.
    resetAll();
    CVector start(10.0f, 10.0f, 10.0f);
    CVector end(20.0f, 10.0f, 10.0f);
    CBulletTraces::AddTrace(&start, &end, 0.5f, 301, 70);
    CHECK(traces[0].bIsUsed);
    CHECK_F(traces[0].Start.x, 10.0f);
    CHECK_F(traces[0].End.x, 20.0f);
    CHECK(traces[0].TimeCreated == 1000);
    CHECK(traces[0].LifeTime == 301);
    CHECK_F(traces[0].Size, 0.5f);
    CHECK(traces[0].Opaqueness == 70);
    CHECK(g_audioCalls == 0);
    CBulletTraces::AddTrace(&start, &end, 0.5f, 301, 70);
    CHECK(traces[1].bIsUsed); // first free slot

    // LifeTime scaling by used count, truncated.
    resetAll();
    for (int i = 0; i < 5; i++)
        traces[i].bIsUsed = true;
    CBulletTraces::AddTrace(&start, &end, 0.5f, 301, 70);
    CHECK(traces[5].LifeTime == 150); // 301 * 0.5 trunc
    resetAll();
    for (int i = 0; i < 10; i++)
        traces[i].bIsUsed = true;
    CBulletTraces::AddTrace(&start, &end, 0.5f, 301, 70);
    CHECK(traces[10].LifeTime == 75); // 301 * 0.25 trunc
    // Raw byte sum quirk: one byte of 6 + four used = 10.
    resetAll();
    for (int i = 0; i < 4; i++)
        traces[i].bIsUsed = true;
    reinterpret_cast<uint8*>(&traces[4].bIsUsed)[0] = 6;
    CBulletTraces::AddTrace(&start, &end, 0.5f, 400, 70);
    CHECK(traces[5].LifeTime == 100);

    // Audio events 27..30 and the distance gate. Identity
    // camera matrix at the origin: right = x, up = y, at = z.
    struct AudioCase {
        CVector s, e;
        int event; // -1: no event
    };
    const AudioCase audioCases[] = {
        {{0.5f, 1.0f, 0.0f}, {0.5f, -1.0f, 0.0f}, 28},
        {{-0.5f, 1.0f, 0.0f}, {-0.5f, -1.0f, 0.0f}, 30},
        {{0.5f, -1.0f, 0.0f}, {0.5f, 1.0f, 0.0f}, 27},
        {{-0.5f, -1.0f, 0.0f}, {-0.5f, 1.0f, 0.0f}, 29},
        {{3.0f, 1.0f, 0.0f}, {3.0f, -1.0f, 0.0f}, -1},
        {{2.0f, 1.0f, 0.0f}, {2.0f, -1.0f, 0.0f}, -1},
        {{0.5f, 1.0f, 0.0f}, {0.5f, 2.0f, 0.0f}, -1},
    };
    for (const auto& c : audioCases) {
        resetAll();
        CVector s = c.s, e = c.e;
        CBulletTraces::AddTrace(&s, &e, 0.01f, 300, 70);
        if (c.event < 0) {
            CHECK(g_audioCalls == 0);
        } else {
            CHECK(g_audioCalls == 1);
            CHECK(g_audioEvent == c.event);
            CHECK(g_audioThis == stub_AudioEngine);
            CHECK_F(g_audioVolume,
                    std::log10(0.75f) * 20.0f); // dist 0.5
            CHECK_F(g_audioFactor, 1.0f);
        }
    }

    // All slots used: nothing stored, audio still runs.
    resetAll();
    for (auto& trace : traces) {
        trace.bIsUsed = true;
        trace.LifeTime = 999;
    }
    {
        CVector s(0.5f, 1.0f, 0.0f), e(0.5f, -1.0f, 0.0f);
        CBulletTraces::AddTrace(&s, &e, 0.01f, 300, 70);
    }
    CHECK(g_audioCalls == 1 && g_audioEvent == 28);
    for (auto& trace : traces)
        CHECK(trace.LifeTime == 999);

    // Render geometry, colours, indices, state reset.
    resetAll();
    traces[0].bIsUsed = true;
    traces[0].Start = CVector(0.0f, 10.0f, 0.0f);
    traces[0].End = CVector(10.0f, 10.0f, 0.0f);
    traces[0].TimeCreated = 950;
    traces[0].LifeTime = 100; // frac 0.5
    traces[0].Size = 2.0f;
    traces[0].Opaqueness = 100; // alpha 50
    CBulletTraces::Render();
    CHECK(g_transforms == 1);
    CHECK(g_transformVerts == 6);
    CHECK(g_transformMatrix == nullptr);
    CHECK(g_transformFlags == 0x10);
    CHECK(g_indexed == 1 && g_indexedType == 3 &&
          g_indexedCount == 12);
    CHECK(g_im3dEnds == 1);
    const uint16 expectIdx[12] = {4, 1, 3, 1, 0, 3,
                                  0, 2, 3, 3, 2, 5};
    CHECK(std::memcmp(g_indices, expectIdx, sizeof(expectIdx)) ==
          0);
    // side = CrossProduct(toStart, dir) = (0,0,-1), widened
    // by frac*Size = 1; P = End - frac*(End-Start) = (5,10,0).
    const float expectPos[6][3] = {{5, 10, 0},  {5, 10, -1},
                                   {5, 10, 1},  {10, 10, 0},
                                   {10, 10, -1}, {10, 10, 1}};
    for (int i = 0; i < 6; i++) {
        CHECK_F(g_verts[i].pos.x, expectPos[i][0]);
        CHECK_F(g_verts[i].pos.y, expectPos[i][1]);
        CHECK_F(g_verts[i].pos.z, expectPos[i][2]);
        CHECK(g_verts[i].colour ==
              (i == 3 ? 0x3280FFFFu : 0x0080FFFFu));
    }
    CHECK(g_renderStateCount == 4);
    CHECK(g_renderStates[0][0] == 8 && g_renderStates[0][1] == 1);
    CHECK(g_renderStates[1][0] == 10 &&
          g_renderStates[1][1] == 5);
    CHECK(g_renderStates[2][0] == 11 &&
          g_renderStates[2][1] == 6);
    CHECK(g_renderStates[3][0] == 20 &&
          g_renderStates[3][1] == 2);

    // Transform failure: no indexed draw/end, states reset.
    resetAll();
    traces[0].bIsUsed = true;
    traces[0].Start = CVector(0.0f, 10.0f, 0.0f);
    traces[0].End = CVector(10.0f, 10.0f, 0.0f);
    traces[0].TimeCreated = 1000;
    traces[0].LifeTime = 100;
    g_transformResult = false;
    CBulletTraces::Render();
    CHECK(g_transforms == 1 && g_indexed == 0 && g_im3dEnds == 0);
    CHECK(g_renderStateCount == 4);

    // No used traces: states still reset.
    resetAll();
    CBulletTraces::Render();
    CHECK(g_transforms == 0);
    CHECK(g_renderStateCount == 4);

    // Camera position via m_pMat->t when allocated.
    resetAll();
    alignas(8) static uint8 camMat[0x50];
    std::memset(camMat, 0, sizeof(camMat));
    *reinterpret_cast<void**>(stub_TheCamera + 0x18) = camMat;
    setCamPos(100.0f, 100.0f, 100.0f); // must be ignored
    traces[0].bIsUsed = true;
    traces[0].Start = CVector(0.0f, 10.0f, 0.0f);
    traces[0].End = CVector(10.0f, 10.0f, 0.0f);
    traces[0].TimeCreated = 950;
    traces[0].LifeTime = 100;
    traces[0].Size = 2.0f;
    traces[0].Opaqueness = 100;
    CBulletTraces::Render();
    CHECK_F(g_verts[0].pos.x, 5.0f);
    CHECK_F(g_verts[3].pos.x, 10.0f);

    // AddTrace(WeaponType, entity): non-player shooter, no
    // speed gate. Segment predicted from the rand sequence.
    resetAll();
    setCamPos(0.0f, 1000.0f, 0.0f); // keep audio out
    setCamMode(7);                   // aiming, but not player
    std::srand(42);
    const float r1 = static_cast<float>(std::rand()) *
                     (1.0f / 2147483648.0f);
    const float r2 = static_cast<float>(std::rand()) *
                     (1.0f / 2147483648.0f);
    float expectStart = 100.0f * r1;
    float seg = 2.0f + 3.0f * r2;
    if (seg < 100.0f - expectStart) {
        const float r3 = static_cast<float>(std::rand()) *
                         (1.0f / 2147483648.0f);
        seg = 2.0f + 3.0f * r3;
    } else {
        seg = 100.0f - expectStart;
    }
    std::srand(42);
    {
        CVector s(0.0f, 0.0f, 0.0f), e(100.0f, 0.0f, 0.0f);
        CBulletTraces::AddTrace(
            &s, &e, 999,
            reinterpret_cast<CEntity*>(g_other));
    }
    CHECK(g_pedCalls == 1 && g_pedArg == -1);
    CHECK(g_vehicleCalls == 1 && g_vehicleArg == -1 &&
          !g_vehicleBoolArg);
    CHECK(traces[0].bIsUsed);
    CHECK_F(traces[0].Start.x, expectStart);
    CHECK_F(traces[0].End.x, expectStart + seg);
    CHECK_F(traces[0].Size, 0.01f);
    CHECK(traces[0].LifeTime == 300);
    CHECK(traces[0].Opaqueness == 70);
    CHECK(g_audioCalls == 0);

    // Short shot: rolled length >= remaining, segment ends
    // exactly at pEnd.
    resetAll();
    setCamPos(0.0f, 1000.0f, 0.0f);
    std::srand(7);
    {
        CVector s(0.0f, 0.0f, 0.0f), e(1.0f, 0.0f, 0.0f);
        CBulletTraces::AddTrace(
            &s, &e, 0, reinterpret_cast<CEntity*>(g_other));
    }
    CHECK(traces[0].bIsUsed);
    CHECK_F(traces[0].End.x, 1.0f);

    // Re-roll overshoot quirk: find a seed whose first roll
    // is short and whose re-roll overshoots pEnd.
    int overshootSeed = -1;
    for (int seed = 1; seed < 10000 && overshootSeed < 0;
         seed++) {
        std::srand(seed);
        float sd = 10.0f * (static_cast<float>(std::rand()) *
                            (1.0f / 2147483648.0f));
        float first = 2.0f + 3.0f * (static_cast<float>(
                                         std::rand()) *
                                     (1.0f / 2147483648.0f));
        if (first >= 10.0f - sd)
            continue;
        float second = 2.0f + 3.0f * (static_cast<float>(
                                          std::rand()) *
                                      (1.0f / 2147483648.0f));
        if (sd + second > 10.0f)
            overshootSeed = seed;
    }
    CHECK(overshootSeed > 0);
    resetAll();
    setCamPos(0.0f, 1000.0f, 0.0f);
    std::srand(overshootSeed);
    {
        CVector s(0.0f, 0.0f, 0.0f), e(10.0f, 0.0f, 0.0f);
        CBulletTraces::AddTrace(
            &s, &e, 0, reinterpret_cast<CEntity*>(g_other));
    }
    CHECK(traces[0].bIsUsed);
    CHECK(traces[0].End.x > 10.0f); // overshoots pEnd

    // Player ped shooter in aiming mode, slow: suppressed.
    resetAll();
    setCamPos(0.0f, 1000.0f, 0.0f);
    setCamMode(7); // MODE_SNIPER
    setSpeed(g_ped, 0.03f, 0.0f, 0.0f); // < 0.05
    {
        CVector s(0.0f, 0.0f, 0.0f), e(100.0f, 0.0f, 0.0f);
        CBulletTraces::AddTrace(
            &s, &e, 0, reinterpret_cast<CEntity*>(g_ped));
    }
    CHECK(usedCount() == 0);
    CHECK(g_pedCalls == 2); // shooter check + speed source
    CHECK(g_vehicleCalls == 1);

    // Speed exactly 0.05 proceeds (gate is strict <).
    resetAll();
    setCamPos(0.0f, 1000.0f, 0.0f);
    setCamMode(7);
    setSpeed(g_ped, 0.03f, 0.04f, 0.0f);
    std::srand(3);
    {
        CVector s(0.0f, 0.0f, 0.0f), e(100.0f, 0.0f, 0.0f);
        CBulletTraces::AddTrace(
            &s, &e, 0, reinterpret_cast<CEntity*>(g_ped));
    }
    CHECK(usedCount() == 1);

    // Non-aiming mode and out-of-range modes skip the gate.
    for (int16 mode : {int16(4), int16(53), int16(-1)}) {
        resetAll();
        setCamPos(0.0f, 1000.0f, 0.0f);
        setCamMode(mode);
        setSpeed(g_ped, 0.0f, 0.0f, 0.0f);
        std::srand(3);
        CVector s(0.0f, 0.0f, 0.0f), e(100.0f, 0.0f, 0.0f);
        CBulletTraces::AddTrace(
            &s, &e, 0, reinterpret_cast<CEntity*>(g_ped));
        CHECK(usedCount() == 1);
    }

    // Vehicle shooter: speed read from the vehicle, with
    // the original's repeated FindPlayerVehicle calls.
    resetAll();
    setCamPos(0.0f, 1000.0f, 0.0f);
    setCamMode(34); // MODE_M16_1STPERSON
    g_vehicleReturn = g_vehicle;
    setSpeed(g_vehicle, 0.0f, 0.0f, 0.0f);
    {
        CVector s(0.0f, 0.0f, 0.0f), e(100.0f, 0.0f, 0.0f);
        CBulletTraces::AddTrace(
            &s, &e, 0, reinterpret_cast<CEntity*>(g_vehicle));
    }
    CHECK(usedCount() == 0);
    CHECK(g_pedCalls == 1);
    CHECK(g_vehicleCalls == 4);

    // Ped shooter but in a vehicle: vehicle speed decides.
    resetAll();
    setCamPos(0.0f, 1000.0f, 0.0f);
    setCamMode(7);
    g_vehicleReturn = g_vehicle;
    setSpeed(g_ped, 0.0f, 0.0f, 0.0f);
    setSpeed(g_vehicle, 1.0f, 0.0f, 0.0f);
    std::srand(3);
    {
        CVector s(0.0f, 0.0f, 0.0f), e(100.0f, 0.0f, 0.0f);
        CBulletTraces::AddTrace(
            &s, &e, 0, reinterpret_cast<CEntity*>(g_ped));
    }
    CHECK(usedCount() == 1);
    CHECK(g_pedCalls == 1);
    CHECK(g_vehicleCalls == 2);

    if (failures == 0)
        std::printf("test_bullet_traces: all checks passed\n");
    return failures ? 1 : 0;
}
