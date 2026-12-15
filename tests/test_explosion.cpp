// Host tests for CExplosion (reversed, NOT verified on
// device). Externals stubbed here; stubs for symbols already
// reversed in other repo files are weak (attribute in front,
// out-of-line definitions), stubs for not-yet-reversed symbols
// that also have weak inert stubs in tests/collision_stubs.cpp
// are strong so the meaningful stub wins when linked together.
// Compile with -fno-rtti (the original has no RTTI/typeinfo).
#include "../source/game/Weapons/Explosion.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- fake state ------------------------------------------------------
alignas(16) static char g_exploding[0x800];
alignas(16) static char g_owner[0x800];
alignas(16) static char g_rw[0x40];
alignas(16) static char g_matrixBase[0x60];
alignas(16) static char g_modelInfo[0xA0];
alignas(16) static char g_modelSub[0x80];
alignas(16) static char g_fx[0x40];
alignas(16) static char g_pad[2][0x40];

static std::vector<std::string> g_calls;
static void* g_playerPed = nullptr;
static bool g_foundGround = true;
static float g_groundZ = 10.0f;
static bool g_waterOk = false;
static float g_waterLevel = 0.0f;
static bool g_coop = false;
static bool g_fxOk = true;
static bool g_vertHit = true;

static std::string g_lastFxName;
static CVector g_lastFxPos;
static void* g_lastFxMatrix = nullptr;
static int g_audioEvent = 0;
static CVector g_audioPos;
static float g_audioVolume = 0.0f;
static CVector g_triggerPos;
static float g_triggerRadius = 0, g_triggerForce = 0;
static float g_triggerDamage = 0;
static void* g_triggerA = nullptr;
static void* g_triggerB = nullptr;
static bool g_triggerFlag = false;
static float g_shake = 0;
static int g_crime = 0;
static int g_stat = 0;
static float g_lightRadius = 0, g_lightStack0 = 0;
static CVector g_firePos;
static float g_fireStrength = 0;
static int g_fireNoise = -1;
static unsigned g_fireTime = 0;
static float g_setFireRadius[3] = {0, 0, 0};
static float g_vertStartZ = 0, g_vertDist = 0;

static int Count(const char* name) {
    int n = 0;
    for (auto& c : g_calls)
        if (c == name)
            ++n;
    return n;
}

// ---- strong stubs: not yet reversed (weak inert copies exist
// in tests/collision_stubs.cpp) --------------------------------------
extern "C" char stub_gInteresting[] asm("g_InterestingEvents");
alignas(16) char stub_gInteresting[0x200] = {};
extern "C" char stub_gFireManager[] asm("gFireManager");
alignas(16) char stub_gFireManager[0x100] = {};
extern "C" void* stub_shadowTex asm("gpShadowExplosionTex");
void* stub_shadowTex = g_fx;

void stub_CRGBACtor(void*, uint8, uint8, uint8, uint8)
    asm("_ZN5CRGBAC1Ehhhh");
void stub_CRGBACtor(void*, uint8, uint8, uint8, uint8) {
    g_calls.push_back("rgba");
}
void* stub_FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* stub_FindPlayerPed(int32) { return g_playerPed; }
void stub_ReportCrime(int32 crime, void*, void*)
    asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
void stub_ReportCrime(int32 crime, void*, void*) {
    g_calls.push_back("crime");
    g_crime = crime;
}
void stub_AddLight(uint8, CVector, CVector, float radius, float,
                   float stack0, float, uint8, bool, void*)
    asm("_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity");
void stub_AddLight(uint8, CVector, CVector, float radius, float,
                   float stack0, float, uint8, bool, void*) {
    g_calls.push_back("light");
    g_lightRadius = radius;
    g_lightStack0 = stack0;
}
void stub_TryFire(CVector, int8, bool, bool, float)
    asm("_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf");
void stub_TryFire(CVector, int8, bool, bool, float) {
    g_calls.push_back("tryfire");
}
void stub_InterestingAdd(void*, int32, void*)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void stub_InterestingAdd(void*, int32, void*) {
    g_calls.push_back("interesting");
}
void stub_ExplosionAudio(void*, int32 event, CVector& pos, float vol)
    asm("_ZN23CAEExplosionAudioEntity13AddAudioEventEiR7CVectorf");
void stub_ExplosionAudio(void*, int32 event, CVector& pos, float vol) {
    g_calls.push_back("audio");
    g_audioEvent = event;
    g_audioPos = pos;
    g_audioVolume = vol;
}
void stub_AEUpdate(void*, void*, int16)
    asm("_ZN14CAEAudioEntity16UpdateParametersEP8CAESounds");
void stub_AEUpdate(void*, void*, int16) {}
void stub_AEDtor(void*) asm("_ZN14CAEAudioEntityD2Ev");
void stub_AEDtor(void*) {}

// ---- weak stubs: already reversed elsewhere ---------------------------
__attribute__((weak)) alignas(16) char stub_Players[0x370]
    asm("_ZN6CWorld7PlayersE") = {};
__attribute__((weak)) uint8 stub_PlayerInFocus
    asm("_ZN6CWorld13PlayerInFocusE") = 0;
__attribute__((weak)) uint32 stub_timer
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
__attribute__((weak)) float stub_timeStep
    asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
__attribute__((weak)) uint32 stub_frameCounter
    asm("_ZN6CTimer14m_FrameCounterE") = 0;
__attribute__((weak)) void* stub_modelInfoPtrs[64]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE") = {};
__attribute__((weak)) alignas(16) char stub_gFxMan[0x100]
    asm("g_fxMan") = {};
__attribute__((weak)) alignas(16) char stub_TheCamera[0x100]
    asm("TheCamera") = {};

#define WEAKSTUB(ret, name, mangled, args)                              \
    __attribute__((weak)) ret name args asm(mangled);                   \
    __attribute__((weak)) ret name args

WEAKSTUB(void, stub_Register, "_ZN7CEntity17RegisterReferenceEPPS_",
         (void*, void**)) {
    g_calls.push_back("register");
}
WEAKSTUB(void, stub_CleanUp, "_ZN7CEntity19CleanUpOldReferenceEPPS_",
         (void*, void**)) {
    g_calls.push_back("cleanup");
}
WEAKSTUB(void, stub_Trigger,
         "_ZN6CWorld16TriggerExplosionERK7CVectorffP7CEntityS4_bf",
         (const CVector& pos, float radius, float force, void* a,
          void* b, bool flag, float damage)) {
    g_calls.push_back("trigger");
    g_triggerPos = pos;
    g_triggerRadius = radius;
    g_triggerForce = force;
    g_triggerA = a;
    g_triggerB = b;
    g_triggerFlag = flag;
    g_triggerDamage = damage;
}
WEAKSTUB(float, stub_GroundZ,
         "_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity",
         (float, float, float, bool* found, void**)) {
    g_calls.push_back("groundz");
    if (found)
        *found = g_foundGround;
    return g_groundZ;
}
WEAKSTUB(bool, stub_Water,
         "_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_",
         (float, float, float, float* level, float*, float*)) {
    g_calls.push_back("water");
    *level = g_waterLevel;
    return g_waterOk;
}
WEAKSTUB(void*, stub_CreateFx,
         "_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh",
         (void*, char* name, CVector* pos, void* matrix, uint8)) {
    g_calls.push_back("createfx");
    g_lastFxName = name;
    g_lastFxPos = *pos;
    g_lastFxMatrix = matrix;
    return g_fxOk ? static_cast<void*>(g_fx) : nullptr;
}
WEAKSTUB(void, stub_PlayAndKill, "_ZN10FxSystem_c11PlayAndKillEv",
         (void*)) {
    g_calls.push_back("playandkill");
}
WEAKSTUB(void*, stub_StartFire,
         "_ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah",
         (void*, CVector pos, float strength, uint8 noise, void*,
          uint32 time, int8, uint8)) {
    g_calls.push_back("startfire");
    g_firePos = pos;
    g_fireStrength = strength;
    g_fireNoise = noise;
    g_fireTime = time;
    return nullptr;
}
WEAKSTUB(void, stub_CamShake, "_ZN7CCamera8CamShakeEffff",
         (void*, float shake, float, float, float)) {
    g_calls.push_back("camshake");
    g_shake = shake;
}
WEAKSTUB(void*, stub_GetPad, "_ZN4CPad6GetPadEi", (int32 i)) {
    return g_pad[i];
}
WEAKSTUB(void, stub_PadShake, "_ZN4CPad19StartShake_DistanceEshfff",
         (void*, int16, uint8, float, float, float)) {
    g_calls.push_back("padshake");
}
WEAKSTUB(bool, stub_IsCoop, "_ZN10CGameLogic17IsCoopGameGoingOnEv",
         ()) {
    return g_coop;
}
WEAKSTUB(void, stub_IncrementStat, "_ZN6CStats13IncrementStatEtf",
         (uint16 stat, float)) {
    g_calls.push_back("stat");
    g_stat = stat;
}
WEAKSTUB(void, stub_Shadow,
         "_ZN8CShadows18AddPermanentShadowEhP9RwTextureP7CVectorffffshhhfjf",
         (uint8, void*, CVector*, float, float, float, float, int16,
          uint8, uint8, uint8, float, uint32, float)) {
    g_calls.push_back("shadow");
}
WEAKSTUB(void, stub_Normalise, "_ZN7CVector9NormaliseEv",
         (CVector* v)) {
    const float mag = std::sqrt(v->x * v->x + v->y * v->y +
                                v->z * v->z);
    if (mag <= 0.0f) {
        v->x = 1.0f;
        return;
    }
    v->x /= mag;
    v->y /= mag;
    v->z /= mag;
}
WEAKSTUB(void, stub_SetPeds, "_ZN6CWorld13SetPedsOnFireEffffP7CEntity",
         (float, float, float, float radius, void*)) {
    g_calls.push_back("setpeds");
    g_setFireRadius[0] = radius;
}
WEAKSTUB(void, stub_SetCars, "_ZN6CWorld13SetCarsOnFireEffffP7CEntity",
         (float, float, float, float radius, void*)) {
    g_calls.push_back("setcars");
    g_setFireRadius[1] = radius;
}
WEAKSTUB(void, stub_SetWorld,
         "_ZN6CWorld14SetWorldOnFireEffffP7CEntity",
         (float, float, float, float radius, void*)) {
    g_calls.push_back("setworld");
    g_setFireRadius[2] = radius;
}
WEAKSTUB(bool, stub_VertLine,
         "_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbbbP15CStoredCollPoly",
         (const CVector& start, float dist, void* colPoint, void**,
          bool, bool, bool, bool, bool, bool, void*)) {
    g_calls.push_back("vertline");
    g_vertStartZ = start.z;
    g_vertDist = dist;
    At<float>(colPoint, 0x08) = 42.0f;
    return g_vertHit;
}

// ---- helpers ---------------------------------------------------------
static CEntity* Exploding() {
    return reinterpret_cast<CEntity*>(g_exploding);
}
static CEntity* Owner() { return reinterpret_cast<CEntity*>(g_owner); }

static void Reset() {
    g_calls.clear();
    g_playerPed = nullptr;
    g_foundGround = true;
    g_groundZ = 10.0f;
    g_waterOk = false;
    g_waterLevel = 0.0f;
    g_coop = false;
    g_fxOk = true;
    g_vertHit = true;
    stub_timer = 0;
    stub_timeStep = 1.0f;
    stub_frameCounter = 0;
    stub_PlayerInFocus = 0;
    std::memset(stub_Players, 0, sizeof(stub_Players));
    std::memset(g_exploding, 0, sizeof(g_exploding));
    std::memset(g_owner, 0, sizeof(g_owner));
    // exploding entity at (1,2,3), RwObject -> matrix base
    At<float>(g_exploding, 0x08) = 1.0f;
    At<float>(g_exploding, 0x0C) = 2.0f;
    At<float>(g_exploding, 0x10) = 3.0f;
    At<void*>(g_exploding, 0x20) = g_rw;
    At<void*>(g_rw, 0x08) = g_matrixBase;
    At<int16>(g_owner, 0x32) = 7;
    stub_modelInfoPtrs[7] = g_modelInfo;
    At<void*>(g_modelInfo, 0x90) = g_modelSub;
    At<float>(g_modelSub, 0x54) = 0.25f;
    At<float>(g_modelSub, 0x58) = 0.5f;
    At<float>(g_modelSub, 0x5C) = 0.75f;
    CExplosion::Initialise();
    // Initialise preserves trigger/activation by design; clear
    // the trigger counters for a clean slate.
    for (int i = 0; i < 16; ++i)
        CExplosion::ResetExplosionActiveCounter(
            static_cast<uint8>(i));
    g_calls.clear();
    std::srand(12345);
}

int main() {
    // --- grenade: full Add path ---
    Reset();
    g_playerPed = g_owner;
    stub_PlayerInFocus = 1;
    CHECK(CExplosion::AddExplosion(Exploding(), Owner(),
                                   EXP_TYPE_GRENADE,
                                   CVector(11, 22, 33), 0, 1, -1.0f,
                                   1));
    CHECK(CExplosion::GetExplosionType(0) == EXP_TYPE_GRENADE);
    CHECK_F(CExplosion::GetExplosionPosition(0).x, 11.0f);
    CHECK(CExplosion::GetExplosionActiveCounter(0) == 1);
    CHECK(CExplosion::DoesExplosionMakeSound(0) == 1);
    CHECK(Count("rgba") == 2);
    CHECK(Count("register") == 2);
    CHECK(g_lastFxName == "explosion_small");
    // creator-relative offset: pos - exploding pos
    CHECK_F(g_lastFxPos.x, 10.0f);
    CHECK_F(g_lastFxPos.y, 20.0f);
    CHECK_F(g_lastFxPos.z, 30.0f);
    CHECK(g_lastFxMatrix == g_matrixBase + 0x20);
    CHECK(g_audioEvent == 0x81);
    CHECK_F(g_audioVolume, 0.0f);
    // audio position is m_fuelSpeed (values in [20,30) or stale)
    CHECK(g_audioPos.x >= 20.0f && g_audioPos.x < 30.0f);
    CHECK(Count("interesting") == 1);
    CHECK(Count("shadow") == 1);
    CHECK(Count("trigger") == 1);
    CHECK_F(g_triggerRadius, 9.0f);
    CHECK_F(g_triggerForce, 90.0f);
    CHECK_F(g_triggerDamage, 1.0f);
    CHECK(!g_triggerFlag);
    CHECK(g_triggerA == g_exploding && g_triggerB == g_owner);
    CHECK_F(g_shake, 0.6f);
    CHECK(Count("padshake") == 1);
    // player-owner stat fields
    CHECK(At<int32>(stub_Players + 0x1D8, 0x17C) == 5);
    CHECK_F(At<float>(stub_Players + 0x1D8, 0x184), 7.0f);
    // area tests: inclusive bounds, type filter
    CHECK(CExplosion::TestForExplosionInArea(-1, 11, 11, 22, 22,
                                             33, 33));
    CHECK(CExplosion::TestForExplosionInArea(0, 0, 20, 0, 30, 0, 40));
    CHECK(!CExplosion::TestForExplosionInArea(2, 0, 20, 0, 30, 0,
                                              40));
    CHECK(!CExplosion::TestForExplosionInArea(-1, 12, 20, 0, 30, 0,
                                              40));
    // remove: strict radius
    CExplosion::RemoveAllExplosionsInArea(CVector(11, 22, 38), 5.0f);
    CHECK(CExplosion::TestForExplosionInArea(-1, 0, 20, 0, 30, 0,
                                             40));
    CExplosion::RemoveAllExplosionsInArea(CVector(11, 22, 38), 5.1f);
    CHECK(!CExplosion::TestForExplosionInArea(-1, 0, 20, 0, 30, 0,
                                              40));

    // --- ClearAll preserves trigger counter (quirk) ---
    Reset();
    CHECK(CExplosion::AddExplosion(nullptr, nullptr, EXP_TYPE_OBJECT,
                                   CVector(1, 1, 1), 0, 0, -1.0f, 1));
    CHECK(CExplosion::GetExplosionActiveCounter(0) == 1);
    CHECK(CExplosion::DoesExplosionMakeSound(0) == 0);
    CHECK(Count("audio") == 0); // makeSound 0, audio-only type
    CHECK(g_triggerFlag);       // object is in the flag set
    CExplosion::ClearAllExplosions();
    CHECK(CExplosion::GetExplosionActiveCounter(0) == 1);
    CHECK(CExplosion::GetExplosionType(0) == EXP_TYPE_GRENADE);
    CHECK_F(CExplosion::GetExplosionPosition(0).x, 0.0f);
    CHECK(CExplosion::DoesExplosionMakeSound(0) == 1);
    CHECK(!CExplosion::TestForExplosionInArea(-1, -1, 1, -1, 1, -1,
                                              1));
    CExplosion::Shutdown();

    // --- rocket weak with damageActive 0: force still 200 ---
    Reset();
    CHECK(CExplosion::AddExplosion(nullptr, nullptr,
                                   EXP_TYPE_ROCKET_WEAK,
                                   CVector(0, 0, 0), 0, 1, 2.5f, 0));
    CHECK(g_lastFxName == "explosion_small");
    CHECK(g_lastFxMatrix == nullptr);
    CHECK_F(g_triggerRadius, 0.0f);
    CHECK_F(g_triggerForce, 200.0f);
    CHECK_F(g_triggerDamage, 0.2f);
    CHECK_F(g_shake, 2.5f);

    // --- molotov in water: rejected, slot deactivated ---
    Reset();
    g_waterOk = true;
    g_waterLevel = 100.0f;
    CHECK(!CExplosion::AddExplosion(Exploding(), Owner(),
                                    EXP_TYPE_MOLOTOV,
                                    CVector(0, 0, 10), 0, 1, -1.0f,
                                    1));
    CHECK(!CExplosion::TestForExplosionInArea(-1, -1, 1, -1, 1, 0,
                                              20));
    CHECK(Count("interesting") == 1);
    CHECK(Count("createfx") == 0);
    CHECK(Count("shadow") == 0);

    // --- molotov dry: shake 5, no pad, audio -36, no trigger ---
    Reset();
    g_groundZ = 10.0f;
    CHECK(CExplosion::AddExplosion(nullptr, nullptr, EXP_TYPE_MOLOTOV,
                                   CVector(0, 0, 10), 0, 1, -1.0f,
                                   1));
    CHECK(g_lastFxName == "explosion_molotov");
    CHECK_F(g_audioVolume, -36.0f);
    CHECK_F(g_shake, 5.0f);
    CHECK(Count("padshake") == 0);
    CHECK(Count("trigger") == 0); // force 0

    // --- car: crime + medium fx with model offset ---
    Reset();
    At<uint8>(g_owner, 0x5A) = 3; // ped type for the stat
    CHECK(CExplosion::AddExplosion(Exploding(), Owner(), EXP_TYPE_CAR,
                                   CVector(5, 5, 5), 0, 1, -1.0f, 1));
    CHECK(g_crime == 0x11);
    CHECK(g_lastFxName == "explosion_medium");
    CHECK_F(g_lastFxPos.x, 0.25f);
    CHECK_F(g_lastFxPos.z, 0.75f);
    CHECK(g_stat == 0xD8);
    CHECK_F(g_triggerRadius, 9.0f);
    CHECK(!g_triggerFlag);

    // --- invalid type: radius 1 / force 0, still returns true ---
    Reset();
    CHECK(CExplosion::AddExplosion(nullptr, nullptr,
                                   static_cast<eExplosionType>(13),
                                   CVector(0, 0, 0), 0, 1, -1.0f, 1));
    CHECK(CExplosion::GetExplosionType(0) == 13);
    CHECK(Count("createfx") == 0);
    CHECK(Count("trigger") == 0);
    CHECK(Count("shadow") == 1);

    // --- all slots full ---
    Reset();
    for (int i = 0; i < 16; ++i)
        CHECK(CExplosion::AddExplosion(nullptr, nullptr,
                                       EXP_TYPE_OBJECT,
                                       CVector(0, 0, 0), 0, 0, -1.0f,
                                       1));
    CHECK(!CExplosion::AddExplosion(nullptr, nullptr,
                                    EXP_TYPE_OBJECT, CVector(0, 0, 0),
                                    0, 0, -1.0f, 1));

    // --- delayed activation via Update ---
    Reset();
    stub_timer = 1000;
    CHECK(CExplosion::AddExplosion(Exploding(), Owner(),
                                   EXP_TYPE_MINE, CVector(3, 3, 3),
                                   500, 1, -1.0f, 1));
    CHECK(Count("trigger") == 0); // delayed: no immediate trigger
    CHECK(Count("groundz") == 1); // mine ground probe
    g_calls.clear();
    stub_timer = 1500; // == activation: still waiting (<=)
    CExplosion::Update();
    CHECK(Count("trigger") == 0);
    stub_timer = 1501;
    CExplosion::Update();
    CHECK(Count("trigger") == 1);
    CHECK(g_triggerFlag); // mine
    // Update passes owner first, exploding second (quirk)
    CHECK(g_triggerA == g_owner && g_triggerB == g_exploding);
    CHECK_F(g_triggerRadius, 10.0f);
    CHECK_F(g_triggerForce, 150.0f);

    // --- Update: radius growth, light, expiry ---
    Reset();
    stub_frameCounter = 1;
    CHECK(CExplosion::AddExplosion(nullptr, nullptr, EXP_TYPE_GRENADE,
                                   CVector(0, 0, 0), 0, 1, -1.0f, 1));
    g_calls.clear();
    stub_timer = 100;
    stub_timeStep = 2.0f;
    CExplosion::Update();
    CHECK(Count("light") == 1);
    CHECK_F(g_lightRadius, 20.0f);
    CHECK_F(g_lightStack0, 1.0f);
    CHECK(CExplosion::TestForExplosionInArea(-1, -1, 1, -1, 1, -1,
                                             1));
    stub_timer = 800; // past 750 expiry
    CExplosion::Update();
    CHECK(!CExplosion::TestForExplosionInArea(-1, -1, 1, -1, 1, -1,
                                              1));

    // --- Update molotov: set-on-fire + vertical line once ---
    Reset();
    CHECK(CExplosion::AddExplosion(nullptr, Owner(), EXP_TYPE_MOLOTOV,
                                   CVector(0, 0, 10), 0, 1, -1.0f,
                                   1));
    g_calls.clear();
    stub_timer = 100;
    CExplosion::Update();
    CHECK(Count("setpeds") == 1 && Count("setcars") == 1 &&
          Count("setworld") == 1);
    CHECK_F(g_setFireRadius[0], 6.0f);
    CHECK_F(g_setFireRadius[2], 0.1f);
    CHECK(Count("vertline") == 1);
    CHECK_F(g_vertStartZ, 15.0f);
    CHECK_F(g_vertDist, -1000.0f);
    CExplosion::Update(); // active counter now 2: no vert line
    CHECK(Count("vertline") == 1);
    CHECK(Count("setpeds") == 2);

    // --- Update car: fuel fx ---
    Reset();
    CHECK(CExplosion::AddExplosion(Exploding(), Owner(), EXP_TYPE_CAR,
                                   CVector(5, 5, 5), 0, 1, -1.0f, 1));
    g_calls.clear();
    stub_timer = 100;
    stub_timeStep = 1.0f;
    CExplosion::Update();
    CHECK(g_lastFxName == "explosion_fuel_car");
    CHECK(Count("createfx") >= 1);

    // --- Update heli: recursive rocket explosion (seed search) ---
    bool heliSpawned = false;
    for (int seed = 1; seed < 200 && !heliSpawned; ++seed) {
        Reset();
        std::srand(seed);
        if (!CExplosion::AddExplosion(Exploding(), Owner(),
                                      EXP_TYPE_HELI, CVector(5, 5, 5),
                                      0, 1, -1.0f, 1))
            continue;
        stub_timer = 100;
        CExplosion::Update();
        if (CExplosion::GetExplosionType(1) == EXP_TYPE_ROCKET &&
            CExplosion::TestForExplosionInArea(2, 0, 10, 0, 10, 0,
                                               10))
            heliSpawned = true;
    }
    CHECK(heliSpawned);

    if (failures == 0)
        std::printf("test_explosion: all checks passed\n");
    return failures ? 1 : 0;
}
