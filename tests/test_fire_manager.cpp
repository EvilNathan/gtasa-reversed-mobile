// Host tests for FireManager.cpp (CFireManager, 24 ledger
// symbols). External symbols of already-reversed classes and
// globals are weak recording/value stubs up front, so strong
// definitions win when linked together. CFire::ProcessFire is
// not reversed yet; its stub records the call. rand() is libc,
// seeded per test.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Core/FireManager.h"

#define WEAK __attribute__((weak))

// ---- weak external stubs (up front) ----
static int g_processFire, g_kill, g_play, g_playAndKill;
static int g_createFx, g_addParticle, g_register, g_cleanup;
static int g_reportCrime, g_lastCrime, g_storeShadow;
static int g_setEngine, g_findPlayerPed;
static std::string g_lastFxName;
static float g_shadowForwardX;
static bool g_waterResult;
static float g_waterLevel;
static bool g_riots;
static float g_groundZ = 10.0f;
static void* g_groundEntity;
static bool g_groundFound = true;
static bool g_pedInControl = true;
static bool g_pedIsPlayer;
static uint32 g_engineStatus;
static void* g_fakeFx = reinterpret_cast<void*>(0xF17E);

WEAK void stub_ProcessFire(CFire*) asm("_ZN5CFire11ProcessFireEv");
WEAK void stub_ProcessFire(CFire*) { ++g_processFire; }
WEAK void stub_Kill(void*) asm("_ZN10FxSystem_c4KillEv");
WEAK void stub_Kill(void*) { ++g_kill; }
WEAK void stub_Play(void*) asm("_ZN10FxSystem_c4PlayEv");
WEAK void stub_Play(void*) { ++g_play; }
WEAK void stub_PlayAndKill(void*)
    asm("_ZN10FxSystem_c11PlayAndKillEv");
WEAK void stub_PlayAndKill(void*) { ++g_playAndKill; }
WEAK void* stub_CreateFx(void*, char* name, CVector*, void*, uint8)
    asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
WEAK void* stub_CreateFx(void*, char* name, CVector*, void*, uint8) {
    ++g_createFx;
    g_lastFxName = name;
    return g_fakeFx;
}
WEAK void stub_PrtMult(void*, float, float, float, float, float,
                       float, float)
    asm("_ZN11FxPrtMult_cC2Efffffff");
WEAK void stub_PrtMult(void*, float, float, float, float, float,
                       float, float) {}
WEAK void stub_AddParticle(void*, CVector*, CVector*, float, void*,
                           float, float, float, uint8)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh");
WEAK void stub_AddParticle(void*, CVector*, CVector*, float, void*,
                           float, float, float, uint8) {
    ++g_addParticle;
}
WEAK void stub_Register(CEntity*, CEntity**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
WEAK void stub_Register(CEntity*, CEntity**) { ++g_register; }
WEAK void stub_Cleanup(CEntity*, CEntity**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK void stub_Cleanup(CEntity*, CEntity**) { ++g_cleanup; }
WEAK bool stub_Water(float, float, float, float* level, float*,
                     float*)
    asm("_ZN11CWaterLevel20GetWaterLevelNoWavesEfffPfS0_S0_");
WEAK bool stub_Water(float, float, float, float* level, float*,
                     float*) {
    *level = g_waterLevel;
    return g_waterResult;
}
WEAK bool stub_Riots() asm("_ZN10CGameLogic17LaRiotsActiveHereEv");
WEAK bool stub_Riots() { return g_riots; }
WEAK float stub_GroundZ(float, float, float, bool* found,
                        CEntity** entity)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
WEAK float stub_GroundZ(float, float, float, bool* found,
                        CEntity** entity) {
    *found = g_groundFound;
    *entity = static_cast<CEntity*>(g_groundEntity);
    return g_groundZ;
}
WEAK void stub_Normalise(CVector* v) asm("_ZN7CVector9NormaliseEv");
WEAK void stub_Normalise(CVector* v) {
    const float len =
        std::sqrt(v->x * v->x + v->y * v->y + v->z * v->z);
    if (len > 0) {
        v->x /= len;
        v->y /= len;
        v->z /= len;
    }
}
WEAK bool stub_StoreShadow(uint64, uint8, void*, CVector*, float fx,
                           float, float, float, int16, uint8, uint8,
                           uint8, float, float, float, bool, float)
    asm("_ZN8CShadows17StoreStaticShadowEyhP9RwTextureP7CVectorffffshhhfffbf");
WEAK bool stub_StoreShadow(uint64, uint8, void*, CVector*, float fx,
                           float, float, float, int16, uint8, uint8,
                           uint8, float, float, float, bool, float) {
    ++g_storeShadow;
    g_shadowForwardX = fx;
    return true;
}
WEAK bool stub_InControl(CEntity*)
    asm("_ZN4CPed14IsPedInControlEv");
WEAK bool stub_InControl(CEntity*) { return g_pedInControl; }
WEAK bool stub_IsPlayer(const CEntity*) asm("_ZNK4CPed8IsPlayerEv");
WEAK bool stub_IsPlayer(const CEntity*) { return g_pedIsPlayer; }
WEAK void* stub_FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
WEAK void* stub_FindPlayerPed(int32) {
    ++g_findPlayerPed;
    return nullptr;
}
WEAK void stub_ReportCrime(int32 crime, CEntity*, CEntity*)
    asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed");
WEAK void stub_ReportCrime(int32 crime, CEntity*, CEntity*) {
    ++g_reportCrime;
    g_lastCrime = crime;
}
WEAK uint32 stub_GetEngine(const void*)
    asm("_ZNK14CDamageManager15GetEngineStatusEv");
WEAK uint32 stub_GetEngine(const void*) { return g_engineStatus; }
WEAK void stub_SetEngine(void*, uint32 status)
    asm("_ZN14CDamageManager15SetEngineStatusEj");
WEAK void stub_SetEngine(void*, uint32 status) {
    ++g_setEngine;
    g_engineStatus = status;
}
WEAK int32 stub_ScriptIndex(int32 index, uint8)
    asm("_ZN11CTheScripts28GetNewUniqueScriptThingIndexEih");
WEAK int32 stub_ScriptIndex(int32 index, uint8) {
    return index + 1000;
}

// Weak globals the .cpp reads through asm labels.
WEAK CFireManager gFireManager;
WEAK alignas(16) char stub_g_fxMan[0x200] asm("g_fxMan");
WEAK alignas(16) char stub_g_fx[0x200] asm("g_fx");
WEAK void* stub_shadowTex asm("gpShadowExplosionTex");
WEAK alignas(16) char stub_TheCamera[0x200] asm("TheCamera");
WEAK uint32 stub_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK uint32 stub_prevTimeMs
    asm("_ZN6CTimer30m_snPreviousTimeInMillisecondsE");
WEAK float stub_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
WEAK uint32 stub_frameCounter asm("_ZN6CTimer14m_FrameCounterE");
WEAK void* stub_pActiveScripts
    asm("_ZN11CTheScripts14pActiveScriptsE");

static int g_failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                               \
        }                                                               \
    } while (0)

static void ResetStubs() {
    g_processFire = g_kill = g_play = g_playAndKill = 0;
    g_createFx = g_addParticle = g_register = g_cleanup = 0;
    g_reportCrime = g_lastCrime = g_storeShadow = 0;
    g_setEngine = g_findPlayerPed = 0;
    g_lastFxName.clear();
    g_waterResult = false;
    g_waterLevel = 0.0f;
    g_riots = false;
    g_groundEntity = nullptr;
    g_groundFound = true;
    g_groundZ = 10.0f;
    g_pedInControl = true;
    g_pedIsPlayer = false;
    g_engineStatus = 0;
    stub_timeMs = 100000;
    stub_prevTimeMs = 100000;
    stub_timeStep = 1.0f;
    stub_frameCounter = 1; // no steam by default
    stub_pActiveScripts = nullptr;
    gFireManager.m_nMaxGenerationsAllowed = 999999;
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));
    std::memset(stub_g_fx, 0, sizeof(stub_g_fx));
}

// Fake entity buffer with type byte + simple-transform position.
struct FakeEntity {
    std::vector<char> buf = std::vector<char>(0x1000, 0);
    FakeEntity(uint8 type, float x, float y, float z) {
        buf[0x5A] = static_cast<char>(type);
        float* pos = reinterpret_cast<float*>(&buf[0x08]);
        pos[0] = x;
        pos[1] = y;
        pos[2] = z;
    }
    CEntity* get() { return reinterpret_cast<CEntity*>(buf.data()); }
    CFire** slot(std::size_t off) {
        return reinterpret_cast<CFire**>(&buf[off]);
    }
    int32& field32(std::size_t off) {
        return *reinterpret_cast<int32*>(&buf[off]);
    }
};

int main() {
    // Ctor/Init values; top flag bits survive Init.
    {
        ResetStubs();
        // Zero-initialised storage, like the global in the
        // original: Init preserves the top 3 flag bits.
        alignas(CFireManager) static char storage[sizeof(CFireManager)];
        std::memset(storage, 0, sizeof(storage));
        CFireManager& mgr = *new (storage) CFireManager();
        CHECK(mgr.m_nMaxGenerationsAllowed == 999999);
        CHECK(mgr.m_Fires[0].m_nFlags == 0x14);
        CHECK(mgr.m_Fires[0].ScriptReferenceIndex == 1);
        CHECK(mgr.m_Fires[0].m_Strength == 1.0f);
        CHECK(mgr.m_Fires[0].m_nNumGenerationsAllowed == 100);
        CHECK(mgr.m_Fires[0].m_RemovalDist == 60);
        std::memset(static_cast<void*>(&mgr), 0xFF, sizeof(mgr));
        mgr.Init();
        CHECK(mgr.m_Fires[3].m_nFlags == 0xF4);
        CHECK(mgr.m_Fires[3].m_pEntityOnFire == nullptr);
        CHECK(mgr.m_Fires[3].m_fxSysPtr == nullptr);
    }
    // GetNextFreeFire + steal protection.
    {
        CFireManager mgr;
        for (CFire& f : mgr.m_Fires)
            f.m_nFlags = 0x13; // active+script+first-gen
        CHECK(mgr.GetNextFreeFire(1) == nullptr);
        mgr.m_Fires[5].m_nFlags = 0x02; // script, inactive
        CHECK(mgr.GetNextFreeFire(0) == nullptr);
        CFire* stolen = mgr.GetNextFreeFire(1);
        CHECK(stolen == &mgr.m_Fires[5]);
        CHECK((stolen->m_nFlags & 2) == 0); // script cleared
        mgr.m_Fires[2].m_nFlags = 0x10;     // free
        CHECK(mgr.GetNextFreeFire(0) == &mgr.m_Fires[2]);
    }
    // Counts.
    {
        CFireManager mgr;
        for (CFire& f : mgr.m_Fires)
            f.m_nFlags = 0x01;
        mgr.m_Fires[0].m_nFlags = 0x03; // script active
        mgr.m_Fires[1].m_nFlags = 0x00;
        CHECK(mgr.GetNumOfNonScriptFires() == 58);
        CHECK(!mgr.PlentyFiresAvailable());
        for (int i = 1; i <= 5; ++i)
            mgr.m_Fires[i].m_nFlags = 0x00;
        CHECK(!mgr.PlentyFiresAvailable()); // 5 inactive: not yet
        mgr.m_Fires[6].m_nFlags = 0x00;
        CHECK(mgr.PlentyFiresAvailable()); // 6th inactive
        for (CFire& f : mgr.m_Fires)
            f.m_vLocation = CVector(1000, 1000, 1000);
        mgr.m_Fires[10].m_vLocation = CVector(3, 4, 100);
        CVector origin(0, 0, 0);
        CHECK(mgr.GetNumFiresInRange(&origin, 5.0f) == 1); // XY, <=
        CHECK(mgr.GetNumFiresInRange(&origin, 4.9f) == 0);
        CHECK(mgr.GetNumFiresInArea(3, 4, 100, 3, 4, 100) == 1);
        CHECK(mgr.GetNumFiresInArea(0, 0, 0, 2, 9, 200) == 0);
    }
    // FindNearestFire filters, XY only.
    {
        CFireManager mgr;
        FakeEntity ped(3, 0, 0, 0);
        mgr.m_Fires[0].m_nFlags = 0x01;
        mgr.m_Fires[0].m_vLocation = CVector(10, 0, 0);
        mgr.m_Fires[1].m_nFlags = 0x03; // script, nearer
        mgr.m_Fires[1].m_vLocation = CVector(1, 0, 0);
        mgr.m_Fires[2].m_nFlags = 0x09; // being extinguished
        mgr.m_Fires[2].m_vLocation = CVector(2, 0, 0);
        mgr.m_Fires[3].m_nFlags = 0x01; // on ped, nearest
        mgr.m_Fires[3].m_vLocation = CVector(0, 0, 500);
        mgr.m_Fires[3].m_pEntityOnFire = ped.get();
        CVector origin(0, 0, 0);
        CHECK(mgr.FindNearestFire(origin, true, true) ==
              &mgr.m_Fires[0]);
        CHECK(mgr.FindNearestFire(origin, false, true) ==
              &mgr.m_Fires[2]);
        CHECK(mgr.FindNearestFire(origin, true, false) ==
              &mgr.m_Fires[1]);
    }
    // StartFire at a point: water gate, strength/noise quirks,
    // generation clamp reads the global.
    {
        ResetStubs();
        CFireManager mgr;
        g_waterResult = true;
        g_waterLevel = 5.0f;
        CHECK(mgr.StartFire(CVector(0, 0, 1), 9.0f, 0, nullptr,
                            1000, 5, 0) == nullptr);
        g_waterResult = false;
        gFireManager.m_nMaxGenerationsAllowed = 3;
        std::srand(42);
        CFire* fire = mgr.StartFire(CVector(1, 2, 3), 9.0f, 0,
                                    nullptr, 10000, 10, 0);
        CHECK(fire == &mgr.m_Fires[0]);
        CHECK(fire->m_Strength == 1.0f);
        CHECK(fire->m_bActive && fire->m_bMakesNoise &&
              fire->m_bFirstGeneration && !fire->m_bCreatedByScript);
        CHECK(fire->m_nNumGenerationsAllowed == 3);
        CHECK(fire->m_nTimeToBurn >= 110000 &&
              fire->m_nTimeToBurn <= 113000);
        CHECK(g_lastFxName == "fire");
        CHECK(g_play == 1);
    }
    // StartFire on entities: vehicle gates/crime/time, ped
    // player time, object packed slot.
    {
        ResetStubs();
        CFireManager mgr;
        FakeEntity vehicle(2, 10, 20, 30);
        FakeEntity creator(3, 0, 0, 0);
        *vehicle.slot(0x5F8) = &mgr.m_Fires[9];
        CHECK(mgr.StartFire(vehicle.get(), creator.get(), 1, 1,
                            5000, 5) == nullptr);
        *vehicle.slot(0x5F8) = nullptr;
        g_engineStatus = 0xE1;
        CHECK(mgr.StartFire(vehicle.get(), creator.get(), 1, 1,
                            5000, 5) == nullptr);
        g_engineStatus = 0xE0;
        std::srand(7);
        const int randTerm = static_cast<int>(
            static_cast<float>(std::rand() & 0xFFFF) *
            (1.0f / 65536.0f) * 1000.0f);
        std::srand(7);
        CFire* fire = mgr.StartFire(vehicle.get(), creator.get(),
                                    1, 1, 5000, 5);
        CHECK(fire == &mgr.m_Fires[0]);
        CHECK(*vehicle.slot(0x5F8) == fire);
        CHECK(fire->m_vLocation.x == 10.0f);
        CHECK(g_lastCrime == 15);
        CHECK(fire->m_nTimeToBurn ==
              100000u + static_cast<uint32>(randTerm) + 3000u);
        FakeEntity ped(3, 1, 1, 1);
        g_pedIsPlayer = true;
        CFire* pedFire =
            mgr.StartFire(ped.get(), nullptr, 1, 1, 5000, 5);
        CHECK(pedFire != nullptr);
        CHECK(pedFire->m_nTimeToBurn == 100000u + 2333u);
        CHECK(*ped.slot(0x900) == pedFire);
        FakeEntity object(4, 2, 2, 2);
        CFire* objFire =
            mgr.StartFire(object.get(), nullptr, 1, 1, 5000, 5);
        CHECK(objFire != nullptr);
        CFire* packed;
        std::memcpy(&packed, &object.buf[0x1CC], sizeof(packed));
        CHECK(packed == objFire);
    }
    // StartScriptFire: replaces vehicle fire, engine status,
    // strength from the int parameter.
    {
        ResetStubs();
        CFireManager mgr;
        FakeEntity vehicle(2, 5, 5, 5);
        mgr.m_Fires[0].m_nFlags = 0x07;
        *vehicle.slot(0x5F8) = &mgr.m_Fires[0];
        g_engineStatus = 0xE1;
        const int32 index = mgr.StartScriptFire(
            CVector(5, 5, 5), vehicle.get(), 9.0f, 0, 5, 3);
        CHECK(index == 1000); // reuses extinguished slot 0
        CHECK(g_setEngine == 1 && g_engineStatus == 0xD7);
        CFire& fire = mgr.m_Fires[0];
        CHECK(fire.m_bActive && fire.m_bCreatedByScript &&
              fire.m_bMakesNoise && fire.m_bFirstGeneration);
        CHECK(fire.m_Strength == 3.0f);
        CHECK(g_lastFxName == "fire_large");
        CHECK(*vehicle.slot(0x5F8) == &fire);
        CHECK(mgr.IsScriptFireExtinguished(0) == 0);
        mgr.SetScriptFireAudio(0, false);
        CHECK(!fire.m_bMakesNoise);
        mgr.SetScriptFireAudio(0, true);
        CHECK(fire.m_bMakesNoise);
        CHECK(&mgr.GetScriptFireCoords(0) == &fire.m_vLocation);
        mgr.RemoveScriptFire(0);
        CHECK(!fire.m_bActive && !fire.m_bCreatedByScript);
        CHECK(mgr.IsScriptFireExtinguished(0) == 1);
        CHECK(*vehicle.slot(0x5F8) == nullptr);
    }
    // ExtinguishPoint (strict radius) + Shutdown.
    {
        ResetStubs();
        CFireManager mgr;
        FakeEntity vehicle(2, 0, 0, 0);
        mgr.m_Fires[0].m_nFlags = 0x03;
        mgr.m_Fires[0].m_vLocation = CVector(3, 4, 0);
        mgr.m_Fires[0].m_pEntityOnFire = vehicle.get();
        *vehicle.slot(0x5F8) = &mgr.m_Fires[0];
        mgr.ExtinguishPoint(CVector(0, 0, 0), 5.0f); // dist == 5
        CHECK(mgr.m_Fires[0].m_bActive);
        mgr.ExtinguishPoint(CVector(0, 0, 0), 5.1f);
        CHECK(!mgr.m_Fires[0].m_bActive);
        CHECK(!mgr.m_Fires[0].m_bCreatedByScript);
        CHECK(*vehicle.slot(0x5F8) == nullptr);
        mgr.m_Fires[1].m_nFlags = 0x03;
        mgr.Shutdown();
        CHECK(mgr.m_Fires[1].m_nFlags == 0x10);
    }
    // ExtinguishPointWithWater: damage, fx recreate, steam,
    // firetru script multiplier, script flag kept on extinguish.
    {
        ResetStubs();
        CFireManager mgr;
        mgr.m_Fires[0].m_nFlags = 0x03;
        mgr.m_Fires[0].m_Strength = 2.5f;
        stub_timeStep = 10.0f;
        // damage = 50/50*10 = 10 -> below zero, extinguished.
        CHECK(mgr.ExtinguishPointWithWater(CVector(0, 0, 0), 5.0f,
                                           50.0f));
        CHECK(!mgr.m_Fires[0].m_bActive);
        CHECK(mgr.m_Fires[0].m_bCreatedByScript); // 0xE6 mask
        mgr.m_Fires[1].m_nFlags = 0x01;
        mgr.m_Fires[1].m_Strength = 2.5f;
        stub_timeStep = 1.0f;
        // damage 0.2: 2.5 -> 2.3, integer part unchanged.
        CHECK(!mgr.ExtinguishPointWithWater(CVector(0, 0, 0), 5.0f,
                                            10.0f));
        // damage 0.4: 2.3 -> 1.9, fx recreated as fire_med.
        CHECK(mgr.ExtinguishPointWithWater(CVector(0, 0, 0), 5.0f,
                                           20.0f));
        CHECK(g_lastFxName == "fire_med");
        // Steam on frame % 4 == 0.
        stub_frameCounter = 4;
        *reinterpret_cast<void**>(&stub_g_fx[0x48]) = g_fakeFx;
        mgr.ExtinguishPointWithWater(CVector(0, 0, 0), 5.0f, 1.0f);
        CHECK(g_addParticle == 2);
        CHECK(mgr.m_Fires[1].m_bBeingExtinguished);
        // "firetru" active script multiplies damage by 24.
        ResetStubs();
        CFireManager mgr2;
        mgr2.m_Fires[0].m_nFlags = 0x01;
        mgr2.m_Fires[0].m_Strength = 100.0f;
        alignas(16) char script[0x40] = {};
        std::memcpy(script + 0x10, "firetru", 8);
        stub_pActiveScripts = script;
        mgr2.ExtinguishPointWithWater(CVector(0, 0, 0), 5.0f,
                                      50.0f);
        CHECK(mgr2.m_Fires[0].m_Strength == 76.0f);
    }
    // Update: ProcessFire, shadow cluster, riot smoke.
    {
        ResetStubs();
        CFireManager mgr;
        mgr.m_Fires[0].m_nFlags = 0x01;
        mgr.m_Fires[0].m_Strength = 3.0f;
        mgr.m_Fires[1].m_nFlags = 0x01;
        mgr.m_Fires[1].m_vLocation = CVector(3, 0, 0);
        mgr.m_Fires[1].m_Strength = 3.0f;
        std::srand(1);
        mgr.Update();
        CHECK(g_processFire == 2);
        CHECK(g_storeShadow == 1);
        CHECK(std::fabs(g_shadowForwardX - 3.6f) < 0.001f);
        // Riot: second boundary crossed, ground entity flagged,
        // camera forward mostly +z so the dot test passes.
        ResetStubs();
        CFireManager mgr2;
        g_riots = true;
        stub_timeMs = 101000;
        stub_prevTimeMs = 100000;
        FakeEntity ground(4, 0, 0, 0);
        *reinterpret_cast<uint64*>(&ground.buf[0x28]) = 1ull << 16;
        g_groundEntity = ground.get();
        alignas(16) char mat[0x40] = {};
        float* matF = reinterpret_cast<float*>(mat);
        matF[6] = 10.0f; // forward z at +0x18
        *reinterpret_cast<char**>(&stub_TheCamera[0x18]) = mat;
        std::srand(3);
        mgr2.Update();
        CHECK(g_lastFxName == "riot_smoke");
        CHECK(g_playAndKill == 1);
    }
    // RemoveAllScriptFires / ClearAllScriptFireFlags.
    {
        ResetStubs();
        CFireManager mgr;
        mgr.m_Fires[0].m_nFlags = 0x03;
        mgr.m_Fires[1].m_nFlags = 0x01;
        mgr.ClearAllScriptFireFlags();
        CHECK(mgr.m_Fires[0].m_nFlags == 0x01);
        mgr.m_Fires[0].m_nFlags = 0x03;
        mgr.RemoveAllScriptFires();
        CHECK(!mgr.m_Fires[0].m_bActive);
        CHECK(mgr.m_Fires[1].m_bActive);
    }

    if (g_failures == 0)
        std::printf("test_fire_manager: all checks passed\n");
    return g_failures ? 1 : 0;
}
