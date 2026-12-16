// Host tests for CWaterCannon (reversed, not device-verified).
// Weak stubs for symbols already reversed elsewhere come first;
// strong inert/recording stubs for the not-yet-reversed rest
// follow. No libc/libm/std::/new/delete or vtable/typeinfo
// stubs; the vptr is never asserted.

#undef NDEBUG
#include "../source/game/Renderer/WaterCannon.h"
#include "../source/game/Collision/ColPrimitives.h" // CColPoint
#include "../source/game/Renderer/Mirrors.h" // RxObjSpace3DVertex

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// ---- recording / control state ------------------------------------
static int g_audioInitCalls;
static void* g_audioInitEntity;
static void* g_audioInitCannon;
static int g_clearSplashCalls;
static int g_setSplashCalls;
static CVector g_setSplashPos;
static float g_setSplashStrength;
static int g_extinguishCalls;
static CVector g_extinguishPos;
static float g_extinguishRadius, g_extinguishStrength;
static int g_losCalls;
static bool g_losHit;
static CVector g_losStart, g_losEnd, g_losHitPos, g_losHitNormal;
static bool g_losBools[8];
static int g_eventCtorCalls, g_eventDtorCalls;
static CVector g_eventPos, g_eventVel;
static int g_eventAddCalls;
static void* g_eventGroup;
static bool g_eventPersistent;
static int g_moveForceCalls;
static void* g_moveForcePed;
static CVector g_moveForce;
struct ParticleCall {
    void* system;
    CVector pos, vel;
    float rate, a, b, c;
    uint8 d;
    float prt[7];
};
static ParticleCall g_particles[16];
static int g_particleCalls;
static int g_stateCalls;
static int32 g_states[16];
static uintptr_t g_stateValues[16];
static int g_transformCalls, g_indexedCalls, g_im3dEndCalls;
static uint32 g_transformCount, g_transformFlags;
static RxObjSpace3DVertex g_vertices[12];
static int32 g_indexedType, g_indexedCount;
static uint16 g_indices[18];
static bool g_transformOk = true;
static int g_smokeSentinel, g_waterSentinel;

// ---- data globals (strong, inert) ----------------------------------
alignas(16) char stub_theCamera[0xDB0] asm("TheCamera");
alignas(16) char stub_fireManager[0xD28] asm("gFireManager");
alignas(16) char stub_gfx[0xA8] asm("g_fx");
extern uint32 stub_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
uint32 stub_timeMs;
extern float stub_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
float stub_timeStep;
extern uint32 stub_frameCounter asm("_ZN6CTimer14m_FrameCounterE");
uint32 stub_frameCounter;
extern void* stub_pedPool asm("_ZN6CPools11ms_pPedPoolE");
void* stub_pedPool;

// ---- weak stubs: already reversed elsewhere -------------------------
__attribute__((weak)) void stub_audioInit(void* entity, void* cannon)
    asm("_ZN25CAEWaterCannonAudioEntity10InitialiseEP12CWaterCannon");
__attribute__((weak)) void stub_audioInit(void* entity, void* cannon) {
    g_audioInitCalls++;
    g_audioInitEntity = entity;
    g_audioInitCannon = cannon;
}
__attribute__((weak)) void stub_clearSplash(void*)
    asm("_ZN25CAEWaterCannonAudioEntity15ClearSplashInfoEv");
__attribute__((weak)) void stub_clearSplash(void*) {
    g_clearSplashCalls++;
}
__attribute__((weak)) void stub_setSplash(void*, CVector pos,
                                          float strength)
    asm("_ZN25CAEWaterCannonAudioEntity13SetSplashInfoE7CVectorf");
__attribute__((weak)) void stub_setSplash(void*, CVector pos,
                                          float strength) {
    g_setSplashCalls++;
    g_setSplashPos = pos;
    g_setSplashStrength = strength;
}
__attribute__((weak)) bool stub_extinguish(void*, CVector pos,
                                           float radius, float strength)
    asm("_ZN12CFireManager24ExtinguishPointWithWaterE7CVectorff");
__attribute__((weak)) bool stub_extinguish(void*, CVector pos,
                                           float radius,
                                           float strength) {
    g_extinguishCalls++;
    g_extinguishPos = pos;
    g_extinguishRadius = radius;
    g_extinguishStrength = strength;
    return false;
}
__attribute__((weak)) CVector stub_cross(const CVector& a,
                                         const CVector& b)
    asm("_Z12CrossProductRK7CVectorS1_");
__attribute__((weak)) CVector stub_cross(const CVector& a,
                                         const CVector& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}
__attribute__((weak)) void stub_normalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void stub_normalise(void* self) {
    CVector& v = *static_cast<CVector*>(self);
    const float mag2 = v.x * v.x + v.y * v.y + v.z * v.z;
    if (mag2 <= 0.0f) {
        v.x = 1.0f; // original zero quirk
        return;
    }
    const float inv = 1.0f / std::sqrt(mag2);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}
__attribute__((weak)) bool stub_los(const CVector& start,
                                    const CVector& end,
                                    CColPoint& colPoint, void*& entity,
                                    bool b0, bool b1, bool b2, bool b3,
                                    bool b4, bool b5, bool b6, bool b7)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7"
        "CEntitybbbbbbbb");
__attribute__((weak)) bool stub_los(const CVector& start,
                                    const CVector& end,
                                    CColPoint& colPoint, void*& entity,
                                    bool b0, bool b1, bool b2, bool b3,
                                    bool b4, bool b5, bool b6, bool b7) {
    g_losCalls++;
    g_losStart = start;
    g_losEnd = end;
    g_losBools[0] = b0;
    g_losBools[1] = b1;
    g_losBools[2] = b2;
    g_losBools[3] = b3;
    g_losBools[4] = b4;
    g_losBools[5] = b5;
    g_losBools[6] = b6;
    g_losBools[7] = b7;
    entity = nullptr;
    colPoint.m_vecPosition = g_losHitPos;
    colPoint.m_vecNormal = g_losHitNormal;
    return g_losHit;
}
__attribute__((weak)) void stub_eventCtor(void*, const CVector& pos,
                                          const CVector& vel)
    asm("_ZN22CEventHitByWaterCannonC1ERK7CVectorS2_");
__attribute__((weak)) void stub_eventCtor(void*, const CVector& pos,
                                          const CVector& vel) {
    g_eventCtorCalls++;
    g_eventPos = pos;
    g_eventVel = vel;
}
__attribute__((weak)) void stub_eventDtor(void*)
    asm("_ZN22CEventHitByWaterCannonD1Ev");
__attribute__((weak)) void stub_eventDtor(void*) { g_eventDtorCalls++; }
__attribute__((weak)) void* stub_eventAdd(void* group, void*,
                                          bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void* stub_eventAdd(void* group, void*,
                                          bool persistent) {
    g_eventAddCalls++;
    g_eventGroup = group;
    g_eventPersistent = persistent;
    return nullptr;
}
__attribute__((weak)) void stub_moveForce(void* ped, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
__attribute__((weak)) void stub_moveForce(void* ped, CVector force) {
    g_moveForceCalls++;
    g_moveForcePed = ped;
    g_moveForce = force;
}
__attribute__((weak)) void stub_addParticle(void* system,
                                            const CVector* pos,
                                            const CVector* vel,
                                            float rate, void* prt,
                                            float a, float b, float c,
                                            uint8 d)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh");
__attribute__((weak)) void stub_addParticle(void* system,
                                            const CVector* pos,
                                            const CVector* vel,
                                            float rate, void* prt,
                                            float a, float b, float c,
                                            uint8 d) {
    if (g_particleCalls < 16) {
        ParticleCall& call = g_particles[g_particleCalls];
        call.system = system;
        call.pos = *pos;
        call.vel = *vel;
        call.rate = rate;
        call.a = a;
        call.b = b;
        call.c = c;
        call.d = d;
        std::memcpy(call.prt, prt, sizeof(call.prt));
    }
    g_particleCalls++;
}

// ---- strong stubs: not reversed yet ---------------------------------
void stub_prtMultCtor(void* self, float r, float g, float b, float a,
                      float size, float rot, float life)
    asm("_ZN11FxPrtMult_cC1Efffffff");
void stub_prtMultCtor(void* self, float r, float g, float b, float a,
                      float size, float rot, float life) {
    float values[7] = {r, g, b, a, size, rot, life};
    std::memcpy(self, values, sizeof(values));
}
void stub_renderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void stub_renderStateSet(int32 state, void* value) {
    if (g_stateCalls < 16) {
        g_states[g_stateCalls] = state;
        g_stateValues[g_stateCalls] =
            reinterpret_cast<uintptr_t>(value);
    }
    g_stateCalls++;
}
void* stub_im3dTransform(RxObjSpace3DVertex* vertices, uint32 count,
                         void*, uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void* stub_im3dTransform(RxObjSpace3DVertex* vertices, uint32 count,
                         void*, uint32 flags) {
    g_transformCalls++;
    g_transformCount = count;
    g_transformFlags = flags;
    std::memcpy(g_vertices, vertices, sizeof(g_vertices));
    return g_transformOk ? static_cast<void*>(vertices) : nullptr;
}
void stub_im3dIndexed(int32 type, uint16* indices, int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void stub_im3dIndexed(int32 type, uint16* indices, int32 count) {
    g_indexedCalls++;
    g_indexedType = type;
    g_indexedCount = count;
    std::memcpy(g_indices, indices, sizeof(g_indices));
}
void stub_im3dEnd() asm("_Z9RwIm3DEndv");
void stub_im3dEnd() { g_im3dEndCalls++; }

// ---- helpers ----------------------------------------------------------
static void resetState() {
    g_audioInitCalls = g_clearSplashCalls = g_setSplashCalls = 0;
    g_extinguishCalls = g_losCalls = 0;
    g_eventCtorCalls = g_eventDtorCalls = g_eventAddCalls = 0;
    g_moveForceCalls = g_particleCalls = 0;
    g_stateCalls = g_transformCalls = g_indexedCalls = 0;
    g_im3dEndCalls = 0;
    g_losHit = false;
    g_transformOk = true;
    stub_timeMs = 0;
    stub_timeStep = 1.0f;
    stub_frameCounter = 0;
    std::memset(stub_theCamera, 0, sizeof(stub_theCamera));
    std::memset(stub_gfx, 0, sizeof(stub_gfx));
    fieldAt<void*>(stub_gfx, 0x48) = &g_smokeSentinel;
    fieldAt<void*>(stub_gfx, 0x70) = &g_waterSentinel;
    std::srand(12345);
}
static void resetCannon(CWaterCannon& cannon) {
    cannon = CWaterCannon(); // value-init zeroes every member
}

// Ped pool storage: stride 0x9C8, pool struct 0x20.
alignas(16) static char g_pedStorage[3 * 0x9C8];
static uint8 g_pedFlags[3];
alignas(16) static char g_pool[0x20];
alignas(16) static char g_intelligence[0x200];
static void setupPool(int32 size) {
    std::memset(g_pedStorage, 0, sizeof(g_pedStorage));
    std::memset(g_pedFlags, 0, sizeof(g_pedFlags));
    std::memset(g_pool, 0, sizeof(g_pool));
    std::memset(g_intelligence, 0, sizeof(g_intelligence));
    fieldAt<void*>(g_pool, 0x00) = g_pedStorage;
    fieldAt<void*>(g_pool, 0x08) = g_pedFlags;
    fieldAt<int32>(g_pool, 0x10) = size;
    stub_pedPool = g_pool;
}
static char* pedAt(int32 slot) { return g_pedStorage + slot * 0x9C8; }

int main() {
    CHECK(sizeof(CWaterCannon) == 0x3F8);

    // Init + Update_NewInput.
    resetState();
    setupPool(0);
    CWaterCannon cannon;
    resetCannon(cannon);
    cannon.ID = 7;
    cannon.PointClosestToOrigin = 9;
    cannon.aPointsUsed[3] = true;
    stub_timeMs = 5000;
    cannon.Init();
    CHECK(cannon.ID == 0);
    CHECK(cannon.PointClosestToOrigin == 0);
    CHECK(cannon.LastTimeElementStored == 5000);
    CHECK(!cannon.aPointsUsed[3]);
    CHECK(g_audioInitCalls == 1);
    CHECK(g_audioInitCannon == &cannon);
    CHECK(g_audioInitEntity ==
          static_cast<void*>(cannon.m_AEWaterCannonAudioEntity));
    CVector pos{1, 2, 3}, speed{4, 5, 6};
    cannon.Update_NewInput(&pos, &speed);
    CHECK(cannon.aPointsUsed[0]);
    CHECK_F(cannon.aPoints[0].y, 2.0f);
    CHECK_F(cannon.aSpeed[0].z, 6.0f);

    // Update_OncePerFrame: advance, gravity, extinguish, ID.
    resetState();
    setupPool(0);
    resetCannon(cannon);
    cannon.ID = 3;
    cannon.LastTimeElementStored = 1000;
    cannon.aPoints[0] = {0, 0, 10};
    cannon.aSpeed[0] = {1, 2, 3};
    cannon.aPointsUsed[0] = true;
    cannon.aPointsUsed[1] = true;
    stub_timeMs = 1150; // exactly +150: no advance
    stub_timeStep = 2.0f;
    stub_frameCounter = 1; // (1+0)&3 != 0: no PushPeds
    cannon.Update_OncePerFrame(0);
    CHECK(cannon.PointClosestToOrigin == 0);
    CHECK(cannon.aPointsUsed[1]);
    stub_timeMs = 1151; // strictly past: advance, clear slot 1
    cannon.Update_OncePerFrame(0);
    CHECK(cannon.PointClosestToOrigin == 1);
    CHECK(!cannon.aPointsUsed[1]);
    CHECK(cannon.LastTimeElementStored == 1000); // never refreshed
    CHECK_F(cannon.aSpeed[0].z, 3.0f - 2 * 0.008f);
    CHECK_F(cannon.aPoints[0].x, 4.0f);
    CHECK_F(cannon.aPoints[0].y, 8.0f);
    CHECK_F(cannon.aPoints[0].z, 10.0f + 2 * (3.0f - 0.008f) +
                                     2 * (3.0f - 0.016f));
    CHECK(g_extinguishCalls == 3); // slots 0+1, then slot 0
    CHECK_F(g_extinguishRadius, 2.0f);
    CHECK_F(g_extinguishStrength, 0.5f);
    CHECK(cannon.ID == 3);
    cannon.aPointsUsed[0] = false;
    cannon.Update_OncePerFrame(0);
    CHECK(cannon.ID == 0);
    // Advance wraps 31 -> 0 and clears slot 0.
    resetCannon(cannon);
    cannon.PointClosestToOrigin = 31;
    cannon.aPointsUsed[0] = true;
    stub_timeMs = 10000;
    cannon.Update_OncePerFrame(1);
    CHECK(cannon.PointClosestToOrigin == 0);
    CHECK(!cannon.aPointsUsed[0]);

    // PushPeds: one hit ped, free slot skipped.
    resetState();
    setupPool(3);
    resetCannon(cannon);
    cannon.aPoints[0] = {1, 0, 0};
    cannon.aSpeed[0] = {10, 0, 0};
    cannon.aPointsUsed[0] = true;
    cannon.aPoints[1] = {-1, 1, 1};
    cannon.aPointsUsed[1] = true;
    stub_timeStep = 0.5f;
    // Slot 2: free (flag bit 7), would otherwise be hit first.
    g_pedFlags[2] = 0x80;
    fieldAt<uint8>(pedAt(2), 0x28) = 1;
    fieldAt<CVector>(pedAt(2), 0x08) = {0, 0.5f, 0.5f};
    // Slot 1: the hit ped (simple transform, no matrix).
    char* ped = pedAt(1);
    fieldAt<uint8>(ped, 0x28) = 1; // bUsesCollision
    fieldAt<CVector>(ped, 0x08) = {0, 0.5f, 0.5f};
    fieldAt<CVector>(ped, 0x68) = {0, 2, 0.3f}; // m_vecMoveSpeed
    fieldAt<void*>(ped, 0x538) = g_intelligence;
    fieldAt<uint64>(ped, 0x584) = 0xFF; // m_nPedFlags
    // Slot 0: no bUsesCollision.
    fieldAt<CVector>(pedAt(0), 0x08) = {0, 0.5f, 0.5f};
    cannon.PushPeds();
    CHECK(g_eventCtorCalls == 1);
    CHECK_F(g_eventPos.x, 1.0f);
    CHECK_F(g_eventVel.x, 10.0f);
    CHECK(g_eventAddCalls == 1);
    CHECK(g_eventGroup == g_intelligence + 0xC8);
    CHECK(!g_eventPersistent);
    CHECK(g_eventDtorCalls == 1);
    CHECK(fieldAt<uint64>(ped, 0x584) == 0xFC);
    CHECK(g_moveForceCalls == 1);
    CHECK(g_moveForcePed == ped);
    CHECK_F(g_moveForce.x, 0.0f);
    CHECK_F(g_moveForce.z, 0.5f);
    CHECK_F(fieldAt<float>(ped, 0x68), 0.1f); // nudged toward 1.0
    CHECK_F(fieldAt<float>(ped, 0x6C), 2.0f); // sign disagrees
    CHECK(g_particleCalls == 2);
    CHECK(g_particles[0].system ==
          static_cast<void*>(&g_smokeSentinel));
    CHECK_F(g_particles[0].pos.y, 0.5f);
    CHECK_F(g_particles[0].vel.x, 0.03f);
    CHECK_F(g_particles[0].vel.y, 0.6f);
    CHECK_F(g_particles[1].vel.x, -0.03f);
    CHECK_F(g_particles[1].vel.z, 0.2f - 0.09f);
    CHECK_F(g_particles[0].rate, 0.0f);
    CHECK_F(g_particles[0].a, -1.0f);
    CHECK_F(g_particles[0].b, 1.2f);
    CHECK_F(g_particles[0].c, 0.6f);
    CHECK_F(g_particles[0].prt[3], 0.0f);
    CHECK_F(g_particles[0].prt[4], 0.75f);
    CHECK_F(g_particles[0].prt[6], 0.2f);

    // Render: one segment, no LOS hit.
    resetState();
    setupPool(0);
    resetCannon(cannon);
    cannon.Init(); // also fills the index list
    cannon.PointClosestToOrigin = 5;
    cannon.aPoints[5] = {0, 0, 0};
    cannon.aPoints[4] = {1, 0, 0};
    cannon.aPointsUsed[5] = cannon.aPointsUsed[4] = true;
    fieldAt<float>(stub_theCamera, 0x988) = 1.0f; // up = +z
    cannon.Render();
    CHECK(g_clearSplashCalls == 1);
    CHECK(g_losCalls == 1);
    CHECK_F(g_losStart.x, 1.0f); // pointB first
    CHECK_F(g_losEnd.x, 0.0f);
    CHECK(g_losBools[0] && g_losBools[1] && !g_losBools[2] &&
          !g_losBools[7]);
    CHECK(g_transformCalls == 1);
    CHECK(g_transformCount == 12);
    CHECK(g_transformFlags == 16);
    CHECK(g_vertices[0].colour == 0x40FFC8C8u);
    CHECK_F(g_vertices[0].pos.y, 0.15f);
    CHECK_F(g_vertices[1].pos.y, -0.15f);
    CHECK_F(g_vertices[2].pos.x, 1.0f);
    CHECK_F(g_vertices[2].pos.y, 0.15f);
    CHECK(g_indexedCalls == 1);
    CHECK(g_indexedType == 3);
    CHECK(g_indexedCount == 18);
    const uint16 wantIndices[18] = {0, 1, 2, 1, 3, 2, 4, 5, 6,
                                    5, 7, 6, 8, 9, 10, 9, 11, 10};
    CHECK(std::memcmp(g_indices, wantIndices, sizeof(wantIndices)) ==
          0);
    CHECK(g_im3dEndCalls == 1);
    CHECK(g_particleCalls == 0);
    CHECK(g_setSplashCalls == 0);
    const int32 wantStates[12] = {8, 6, 12, 10, 11, 14,
                                  1, 29, 30, 8, 12, 14};
    const uintptr_t wantValues[12] = {0, 1, 1, 5, 6, 1,
                                      0, 5, 0, 1, 0, 0};
    CHECK(g_stateCalls == 12);
    CHECK(std::memcmp(g_states, wantStates, sizeof(wantStates)) == 0);
    CHECK(std::memcmp(g_stateValues, wantValues,
                      sizeof(wantValues)) == 0);

    // Render: LOS hit splashes and breaks the segment loop.
    resetState();
    resetCannon(cannon);
    cannon.PointClosestToOrigin = 5;
    cannon.aPoints[5] = {0, 0, 0};
    cannon.aPoints[4] = {1, 0, 0};
    cannon.aPoints[3] = {2, 0, 0}; // next segment would draw too
    cannon.aPointsUsed[5] = cannon.aPointsUsed[4] = true;
    cannon.aPointsUsed[3] = true;
    fieldAt<float>(stub_theCamera, 0x988) = 1.0f;
    g_losHit = true;
    g_losHitPos = {0.5f, 0, 0};
    g_losHitNormal = {0, 0, 1};
    stub_timeStep = 1.0f; // count = 20
    cannon.Render();
    CHECK(g_losCalls == 1);
    CHECK(g_transformCalls == 1);
    CHECK(g_particleCalls == 4);
    CHECK(g_particles[0].system ==
          static_cast<void*>(&g_waterSentinel));
    CHECK(g_particles[1].system ==
          static_cast<void*>(&g_smokeSentinel));
    CHECK_F(g_particles[0].rate, 0.0f);
    CHECK_F(g_particles[2].rate, 0.05f);
    CHECK_F(g_particles[0].pos.x, 0.5f);
    CHECK(g_particles[0].vel.z > 0.6f);
    CHECK_F(g_particles[1].vel.z, g_particles[0].vel.z * 0.6f);
    CHECK_F(g_particles[0].prt[3], 0.15f);
    CHECK_F(g_particles[0].prt[5], 1.0f);
    CHECK(g_setSplashCalls == 1);
    CHECK_F(g_setSplashPos.x, 0.5f);
    CHECK_F(g_setSplashStrength, g_particles[0].vel.z);

    // Render: far segment (>= 5 units) is skipped entirely.
    resetState();
    resetCannon(cannon);
    cannon.PointClosestToOrigin = 1;
    cannon.aPoints[1] = {0, 0, 0};
    cannon.aPoints[0] = {5, 0, 0};
    cannon.aPointsUsed[1] = cannon.aPointsUsed[0] = true;
    fieldAt<float>(stub_theCamera, 0x988) = 1.0f;
    cannon.Render();
    CHECK(g_losCalls == 0);
    CHECK(g_transformCalls == 0);
    CHECK(g_stateCalls == 12);

    if (failures == 0)
        std::printf("test_water_cannon: all checks passed\n");
    return failures ? 1 : 0;
}
