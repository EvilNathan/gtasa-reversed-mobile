// Host tests for Fire.cpp (CFire, 8 ledger symbols).
// External symbols of already-reversed classes and globals
// are weak recording/value stubs up front, out-of-line, so
// strong definitions win when linked together; unreversed
// externals get the same weak inert recording stubs here.
// rand() is libc, seeded per test.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../source/game/Core/Fire.h"

#define WEAK __attribute__((weak))

// ---- weak external stubs (up front) ----
static int g_kill, g_play, g_createFx, g_cleanup, g_inflict;
static int g_allocMatrix, g_updateMatrix, g_matrixTimes;
static int g_findPlayerVehicle, g_findPlayerPed, g_doStuff;
static int g_startFire, g_tyre, g_objectDamage, g_creeping;
static int g_setOffset, g_setConstTime, g_addLight;
static std::string g_lastFxName;
static float g_inflictDamage, g_objectDamageAmt;
static int32 g_inflictWeapon, g_startFireGen;
static uint32 g_startFireTime;
static CEntity* g_startFireEntity;
static CVector g_offsetPos, g_creepingPos, g_lightPos;
static int8 g_creepingGen;
static bool g_creepingBool1, g_creepingBool2;
static float g_creepingFloat, g_constTime, g_lightIntensity;
static void* g_fakeFx = reinterpret_cast<void*>(0xF17E);
static void* g_playerVehicle;
static void* g_playerPed;
static bool g_pedIsPlayer, g_pedIsAlive = true;

WEAK void stub_Kill(void*) asm("_ZN10FxSystem_c4KillEv");
WEAK void stub_Kill(void*) { ++g_kill; }
WEAK void stub_Play(void*) asm("_ZN10FxSystem_c4PlayEv");
WEAK void stub_Play(void*) { ++g_play; }
WEAK void* stub_CreateFx(void*, char* name, void*, void*, uint8)
    asm("_ZN11FxManager_c14CreateFxSystemEPcP5RwV3dP11RwMatrixTagh");
WEAK void* stub_CreateFx(void*, char* name, void*, void*, uint8) {
    ++g_createFx;
    g_lastFxName = name;
    return g_fakeFx;
}
WEAK void stub_SetOffset(void*, CVector* pos)
    asm("_ZN10FxSystem_c12SetOffsetPosEP5RwV3d");
WEAK void stub_SetOffset(void*, CVector* pos) {
    ++g_setOffset;
    g_offsetPos = *pos;
}
WEAK void stub_SetConstTime(void*, uint8, float t)
    asm("_ZN10FxSystem_c12SetConstTimeEhf");
WEAK void stub_SetConstTime(void*, uint8, float t) {
    ++g_setConstTime;
    g_constTime = t;
}
WEAK void stub_Cleanup(CEntity*, CEntity**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
WEAK void stub_Cleanup(CEntity*, CEntity**) { ++g_cleanup; }
WEAK void stub_Inflict(CEntity*, CEntity*, int32 weapon, float dmg,
                       CVector)
    asm("_ZN8CVehicle13InflictDamageEP7CEntity11eWeaponTypef7CVector");
WEAK void stub_Inflict(CEntity*, CEntity*, int32 weapon, float dmg,
                       CVector) {
    ++g_inflict;
    g_inflictWeapon = weapon;
    g_inflictDamage = dmg;
}
WEAK void stub_AllocateMatrix(CEntity*)
    asm("_ZN10CPlaceable14AllocateMatrixEv");
WEAK void stub_AllocateMatrix(CEntity*) { ++g_allocMatrix; }
WEAK void stub_UpdateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
WEAK void stub_UpdateMatrix(const void*, void*) { ++g_updateMatrix; }
WEAK CVector stub_MatrixTimes(const void*, const CVector& v)
    asm("_ZmlRK7CMatrixRK7CVector");
WEAK CVector stub_MatrixTimes(const void*, const CVector& v) {
    ++g_matrixTimes;
    return CVector(v.x + 100.0f, v.y, v.z); // recognisable shift
}
WEAK bool stub_IsPlayer(const CEntity*) asm("_ZNK4CPed8IsPlayerEv");
WEAK bool stub_IsPlayer(const CEntity*) { return g_pedIsPlayer; }
WEAK bool stub_IsAlive(const CEntity*) asm("_ZNK4CPed7IsAliveEv");
WEAK bool stub_IsAlive(const CEntity*) { return g_pedIsAlive; }
WEAK void* stub_FindPlayerVehicle(int32, bool)
    asm("_Z17FindPlayerVehicleib");
WEAK void* stub_FindPlayerVehicle(int32, bool) {
    ++g_findPlayerVehicle;
    return g_playerVehicle;
}
WEAK void* stub_FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
WEAK void* stub_FindPlayerPed(int32) {
    ++g_findPlayerPed;
    return g_playerPed;
}
WEAK void stub_DoStuff(void*) asm("_ZN10CPlayerPed17DoStuffToGoOnFireEv");
WEAK void stub_DoStuff(void*) { ++g_doStuff; }
WEAK void* stub_StartFire(CFireManager*, CEntity* entity, CEntity*,
                          float, uint8, uint32 time, int8 gen)
    asm("_ZN12CFireManager9StartFireEP7CEntityS1_fhja");
WEAK void* stub_StartFire(CFireManager*, CEntity* entity, CEntity*,
                          float, uint8, uint32 time, int8 gen) {
    ++g_startFire;
    g_startFireEntity = entity;
    g_startFireTime = time;
    g_startFireGen = gen;
    return nullptr;
}
WEAK int32 stub_Tyre(CEntity*, float, float)
    asm("_ZN8CVehicle20FindTyreNearestPointEff");
WEAK int32 stub_Tyre(CEntity*, float, float) {
    ++g_tyre;
    return 2;
}
WEAK void stub_ObjectDamage(CEntity*, float dmg, CEntity*)
    asm("_ZN7CObject16ObjectFireDamageEfP7CEntity");
WEAK void stub_ObjectDamage(CEntity*, float dmg, CEntity*) {
    ++g_objectDamage;
    g_objectDamageAmt = dmg;
}
WEAK void stub_Creeping(CVector pos, int8 gen, bool b1, bool b2,
                        float f)
    asm("_ZN13CCreepingFire21TryToStartFireAtCoorsE7CVectorabbf");
WEAK void stub_Creeping(CVector pos, int8 gen, bool b1, bool b2,
                        float f) {
    ++g_creeping;
    g_creepingPos = pos;
    g_creepingGen = gen;
    g_creepingBool1 = b1;
    g_creepingBool2 = b2;
    g_creepingFloat = f;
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
WEAK void stub_AddLight(uint8, CVector pos, CVector, float, float i1,
                        float, float, uint8, bool, CEntity*)
    asm("_ZN12CPointLights8AddLightEh7CVectorS0_ffffhbP7CEntity");
WEAK void stub_AddLight(uint8, CVector pos, CVector, float, float i1,
                        float, float, uint8, bool, CEntity*) {
    ++g_addLight;
    g_lightPos = pos;
    g_lightIntensity = i1;
}

// Weak globals the .cpp reads through asm labels. gFireManager
// is raw storage: CFireManager's ctor lives in FireManager.cpp,
// not linked here.
WEAK alignas(16) char stub_gFireManager[sizeof(CFireManager)]
    asm("gFireManager");
WEAK alignas(16) char stub_g_fxMan[0x200] asm("g_fxMan");
WEAK alignas(16) char stub_TheCamera[0x200] asm("TheCamera");
WEAK float stub_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
WEAK uint32 stub_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
WEAK void** stub_modelInfoPtrs
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
WEAK void* stub_vehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
WEAK void* stub_objectPool asm("_ZN6CPools14ms_pObjectPoolE");

static CFireManager& Manager() {
    return *reinterpret_cast<CFireManager*>(stub_gFireManager);
}

static int g_failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                               \
        }                                                               \
    } while (0)

// Fake pools: header {objects, flags, count} + object storage.
struct FakePool {
    std::vector<char> objects;
    std::vector<int8> flags;
    alignas(16) char header[0x18] = {};
    FakePool(int count, std::size_t stride)
        : objects(count * stride, 0), flags(count, 0) {
        *reinterpret_cast<char**>(header) = objects.data();
        *reinterpret_cast<int8**>(header + 0x08) = flags.data();
        *reinterpret_cast<int32*>(header + 0x10) = count;
    }
    char* at(int i, std::size_t stride) {
        return objects.data() + i * stride;
    }
};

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
    float& fieldF(std::size_t off) {
        return *reinterpret_cast<float*>(&buf[off]);
    }
};

static FakePool g_vehPool(0, 0xC68);
static FakePool g_objPool(0, 0x220);

static void ResetStubs() {
    g_kill = g_play = g_createFx = g_cleanup = g_inflict = 0;
    g_allocMatrix = g_updateMatrix = g_matrixTimes = 0;
    g_findPlayerVehicle = g_findPlayerPed = g_doStuff = 0;
    g_startFire = g_tyre = g_objectDamage = g_creeping = 0;
    g_setOffset = g_setConstTime = g_addLight = 0;
    g_lastFxName.clear();
    g_playerVehicle = reinterpret_cast<void*>(0xBEEF); // skip ignite
    g_playerPed = nullptr;
    g_pedIsPlayer = false;
    g_pedIsAlive = true;
    stub_timeStep = 1.0f;
    stub_timeMs = 100000;
    std::memset(stub_gFireManager, 0, sizeof(stub_gFireManager));
    std::memset(stub_TheCamera, 0, sizeof(stub_TheCamera));
    // Camera far away by default (removal distance 60).
    float* cam = reinterpret_cast<float*>(&stub_TheCamera[0x08]);
    cam[0] = 1000.0f;
    stub_vehiclePool = g_vehPool.header;
    stub_objectPool = g_objPool.header;
    std::srand(12345);
}

// A standalone active fire, generations 0 (no creeping/merge),
// strength 1, burning until far future unless changed.
static CFire MakeFire() {
    CFire fire{};
    std::memset(static_cast<void*>(&fire), 0, sizeof(fire));
    CFire_Initialise(&fire);
    fire.m_nFlags = 0x15; // active+noise+first-gen
    fire.m_nNumGenerationsAllowed = 0;
    fire.m_nTimeToBurn = 200000;
    return fire;
}

int main() {
    // Ctor/Initialise identical; top flag bits + pads survive.
    {
        alignas(CFire) char storage[sizeof(CFire)];
        std::memset(storage, 0xFF, sizeof(storage));
        CFire* fire = reinterpret_cast<CFire*>(storage);
        CFire_Ctor(fire);
        CHECK(fire->m_nFlags == 0xF4);
        CHECK(fire->m_nPad01 == 0xFF);
        CHECK(fire->m_nPad2A[0] == 0xFF);
        CHECK(fire->ScriptReferenceIndex == 1);
        CHECK(fire->m_Strength == 1.0f);
        CHECK(fire->m_nNumGenerationsAllowed == 100);
        CHECK(fire->m_RemovalDist == 60);
        CHECK(fire->m_pEntityOnFire == nullptr);
        CHECK(fire->m_fxSysPtr == nullptr);
        CHECK(fire->m_vLocation.x == 0.0f);
        CFire_CtorComplete(fire);
        CHECK(fire->m_nFlags == 0xF4);
        fire->m_nFlags = 0xFF;
        CFire_Initialise(fire);
        CHECK(fire->m_nFlags == 0xF4);
        CFire_Dtor(fire);
        CFire_DtorComplete(fire);
    }
    // Extinguish: inactive no-op; active keeps script flag,
    // kills fx, clears vehicle slot + reference.
    {
        ResetStubs();
        CFire fire = MakeFire();
        fire.m_nFlags = 0x10;
        CFire_Extinguish(&fire);
        CHECK(fire.m_nFlags == 0x10 && g_kill == 0);
        FakeEntity vehicle(2, 0, 0, 0);
        fire.m_nFlags = 0xE7; // top bits + active/script/noise
        fire.m_pEntityOnFire = vehicle.get();
        fire.m_fxSysPtr = static_cast<FxSystem_c*>(g_fakeFx);
        *vehicle.slot(0x5F8) = &fire;
        CFire_Extinguish(&fire);
        CHECK(fire.m_nFlags == 0xF6); // (0xE7 & 0xE6) | 0x10
        CHECK(fire.m_nTimeToBurn == 0);
        CHECK(g_kill == 1 && fire.m_fxSysPtr == nullptr);
        CHECK(*vehicle.slot(0x5F8) == nullptr);
        CHECK(g_cleanup == 1 && fire.m_pEntityOnFire == nullptr);
    }
    // CreateFxSysForStrength name thresholds (NaN -> "fire").
    {
        ResetStubs();
        CFire fire = MakeFire();
        fire.m_Strength = 2.5f;
        CFire_CreateFxSysForStrength(&fire, nullptr, nullptr);
        CHECK(g_lastFxName == "fire_large" && g_play == 1);
        fire.m_Strength = 2.0f;
        CFire_CreateFxSysForStrength(&fire, nullptr, nullptr);
        CHECK(g_lastFxName == "fire_med" && g_kill == 1);
        fire.m_Strength = 1.0f;
        CFire_CreateFxSysForStrength(&fire, nullptr, nullptr);
        CHECK(g_lastFxName == "fire");
        fire.m_Strength = std::nan("");
        CFire_CreateFxSysForStrength(&fire, nullptr, nullptr);
        CHECK(g_lastFxName == "fire");
    }
    // ProcessFire strength growth quirk (batch57 disasm
    // correction): the grown value is written only when the
    // integer part stays the same; crossing an integer in one
    // frame keeps the old strength. Capped at 3.
    {
        ResetStubs();
        CFire fire = MakeFire();
        fire.m_Strength = 1.5f;
        stub_timeStep = 10.0f; // +0.02, same integer part
        CFire_ProcessFire(&fire);
        // Growth kept (1.52), then the burn-down step below
        // takes it to 0.52 and recreates fx.
        CHECK(std::fabs(fire.m_Strength - 0.52f) < 0.001f);
        CHECK(g_createFx == 1);
        ResetStubs();
        fire = MakeFire();
        fire.m_Strength = 1.99f;
        fire.m_nFlags = 0x17; // script: point light, no burn-down
        stub_timeStep = 10.0f; // 1.99 + 0.02 would cross to 2.01
        CFire_ProcessFire(&fire);
        CHECK(std::fabs(fire.m_Strength - 1.99f) < 0.001f);
        CHECK(g_addLight == 1);
    }
    // Burn-down: strength 2.5 -> 1.5, +7 s, fx recreated;
    // SetConstTime ran first with min(frac, remain/3500).
    {
        ResetStubs();
        stub_timeStep = 0.0f; // isolate burn-down from growth
        CFire fire = MakeFire();
        fire.m_Strength = 2.5f;
        fire.m_fxSysPtr = static_cast<FxSystem_c*>(g_fakeFx);
        CFire_ProcessFire(&fire);
        CHECK(g_setConstTime == 1);
        CHECK(std::fabs(g_constTime - 0.5f) < 0.001f);
        CHECK(fire.m_Strength == 1.5f);
        CHECK(fire.m_nTimeToBurn == 107000);
        CHECK(g_kill == 1 && g_lastFxName == "fire_med");
    }
    // Expired, strength 1, far from camera: extinguished.
    // Within removal distance: point light instead.
    {
        ResetStubs();
        stub_timeStep = 0.0f; // growth would push 1.0 past 1
        CFire fire = MakeFire();
        fire.m_nTimeToBurn = 90000;
        fire.m_fxSysPtr = static_cast<FxSystem_c*>(g_fakeFx);
        CFire_ProcessFire(&fire);
        CHECK(!fire.m_bActive && g_addLight == 0);
        ResetStubs();
        stub_timeStep = 0.0f;
        fire = MakeFire();
        fire.m_nTimeToBurn = 90000;
        float* cam = reinterpret_cast<float*>(&stub_TheCamera[0x08]);
        cam[0] = 30.0f; // within 60
        CFire_ProcessFire(&fire);
        CHECK(g_addLight == 1 && fire.m_bActive);
        CHECK(g_lightIntensity >= 0.125f &&
              g_lightIntensity <= 0.154f);
    }
    // Player ignition: on foot, near, no fire/flags.
    {
        ResetStubs();
        g_playerVehicle = nullptr;
        FakeEntity player(3, 0.5f, 0, 0);
        g_playerPed = player.get();
        CFire fire = MakeFire();
        CFire_ProcessFire(&fire);
        CHECK(g_doStuff == 1 && g_startFire == 1);
        CHECK(g_startFireEntity == player.get());
        CHECK(g_startFireTime == 7000 && g_startFireGen == 100);
        // Already on fire: no ignition.
        ResetStubs();
        g_playerVehicle = nullptr;
        g_playerPed = player.get();
        *player.slot(0x900) = &fire;
        CFire_ProcessFire(&fire);
        CHECK(g_startFire == 0);
        *player.slot(0x900) = nullptr;
    }
    // Vehicle fire: damage (non-script), model-point location,
    // fx offset by velocity. Script fire: no damage.
    {
        ResetStubs();
        FakeEntity vehicle(2, 10, 20, 30);
        alignas(16) char matrix[0x40] = {};
        *reinterpret_cast<char**>(&vehicle.buf[0x18]) = matrix;
        float* matPos = reinterpret_cast<float*>(matrix + 0x30);
        matPos[0] = 10; matPos[1] = 20; matPos[2] = 30;
        *reinterpret_cast<int16*>(&vehicle.buf[0x32]) = 400;
        float* vel = reinterpret_cast<float*>(&vehicle.buf[0x68]);
        vel[0] = 1.0f;
        alignas(16) char info[0xA0] = {};
        CVector point(1, 2, 3);
        *reinterpret_cast<CVector**>(info + 0x90) = &point;
        void* infos[401] = {};
        infos[400] = info;
        stub_modelInfoPtrs = infos;
        CFire fire = MakeFire();
        fire.m_pEntityOnFire = vehicle.get();
        *vehicle.slot(0x5F8) = &fire;
        fire.m_fxSysPtr = static_cast<FxSystem_c*>(g_fakeFx);
        stub_timeStep = 2.0f;
        CFire_ProcessFire(&fire);
        CHECK(g_inflict == 1 && g_inflictWeapon == 0x25);
        CHECK(std::fabs(g_inflictDamage - 2.4f) < 0.001f);
        CHECK(fire.m_vLocation.x == 101.0f); // matrix stub +100
        CHECK(std::fabs(fire.m_vLocation.z - 3.15f) < 0.001f);
        CHECK(g_setOffset == 1);
        CHECK(g_offsetPos.x == 105.0f); // + vel.x * 2 * timeStep
        CHECK(g_findPlayerVehicle == 0); // vehicle fire skips it
        ResetStubs();
        stub_modelInfoPtrs = infos;
        fire.m_nFlags = 0x17; // script
        fire.m_nTimeToBurn = 200000;
        CFire_ProcessFire(&fire);
        CHECK(g_inflict == 0);
        // Slot mismatch: extinguished and returns early.
        ResetStubs();
        *vehicle.slot(0x5F8) = nullptr;
        fire.m_nFlags = 0x15;
        CFire_ProcessFire(&fire);
        CHECK(!fire.m_bActive && g_inflict == 0);
    }
    // Ped fire: z -1 for model-ish flag, dead ped flag bit 29,
    // in-vehicle ped sets vehicle field 75.
    {
        ResetStubs();
        FakeEntity ped(3, 5, 5, 5);
        ped.field32(0x54C) = 0x37; // & ~1 == 0x36
        g_pedIsAlive = false;
        CFire fire = MakeFire();
        fire.m_pEntityOnFire = ped.get();
        *ped.slot(0x900) = &fire;
        CFire_ProcessFire(&fire);
        CHECK(fire.m_vLocation.z == 4.0f);
        CHECK((ped.field32(0x64) & 0x20000000) != 0);
        ResetStubs();
        FakeEntity vehicle(2, 0, 0, 0);
        ped.buf[0x585] = 1;
        *reinterpret_cast<CEntity**>(&ped.buf[0x708]) =
            vehicle.get();
        fire = MakeFire();
        fire.m_pEntityOnFire = ped.get();
        *ped.slot(0x900) = &fire;
        CFire_ProcessFire(&fire);
        CHECK(vehicle.fieldF(0x634) == 75.0f);
    }
    // Vehicle spread + object damage via pools. Search a seed
    // where both rand gates pass on the first two draws.
    {
        int seed = -1;
        for (int s = 0; s < 100000 && seed < 0; ++s) {
            std::srand(s);
            if ((std::rand() & 0x1F) == 0 && (std::rand() & 3) == 0)
                seed = s;
        }
        CHECK(seed >= 0);
        ResetStubs();
        FakePool vehPool(2, 0xC68);
        FakePool objPool(1, 0x220);
        stub_vehiclePool = vehPool.header;
        stub_objectPool = objPool.header;
        vehPool.flags[0] = -1; // free slot
        char* veh = vehPool.at(1, 0xC68);
        veh[0x5A] = 2;
        float* vp = reinterpret_cast<float*>(veh + 0x08);
        vp[0] = 1.0f; // dist 1 < 2
        char* obj = objPool.at(0, 0x220);
        obj[0x5A] = 4;
        float* op = reinterpret_cast<float*>(obj + 0x08);
        op[0] = 2.0f; // dist 2 < 3
        CFire fire = MakeFire();
        std::srand(seed);
        CFire_ProcessFire(&fire);
        CHECK(g_startFire == 1 && g_startFireGen == 0);
        CHECK(g_objectDamage == 1);
        CHECK(std::fabs(g_objectDamageAmt - 24.0f) < 0.001f);
        // Player-vehicle marker (+0x738 == 10): ignite player,
        // burst tyre via vtable slot +0x168.
        ResetStubs();
        stub_vehiclePool = vehPool.header;
        stub_objectPool = objPool.header;
        *reinterpret_cast<int32*>(veh + 0x738) = 10;
        FakeEntity player(3, 0, 0, 0);
        g_playerPed = player.get();
        static int g_burstTyre;
        static void* vtable[0x40];
        vtable[0x168 / 8] = reinterpret_cast<void*>(
            +[](CEntity*, int32 tyre, int32) { g_burstTyre = tyre; });
        *reinterpret_cast<void**>(veh) = vtable;
        fire = MakeFire();
        std::srand(seed);
        CFire_ProcessFire(&fire);
        CHECK(g_doStuff == 1 && g_startFireGen == 100);
        CHECK(g_tyre == 1 && g_burstTyre == 15); // 2 + 13
    }
    // Creeping fire: generations >= 1, rand gate, < 25 active.
    {
        int seed = -1;
        for (int s = 0; s < 1000000 && seed < 0; ++s) {
            std::srand(s);
            std::rand(); // vehicle spread gate
            std::rand(); // object gate
            if ((std::rand() & 0x7F) == 0)
                seed = s;
        }
        CHECK(seed >= 0);
        ResetStubs();
        CFire fire = MakeFire();
        fire.m_nFlags = 0x17; // script -> second bool true
        fire.m_nNumGenerationsAllowed = 5;
        fire.m_Strength = 3.0f; // no merge
        std::srand(seed);
        CFire_ProcessFire(&fire);
        CHECK(g_creeping == 1 && g_creepingGen == 4);
        CHECK(!g_creepingBool1 && g_creepingBool2);
        CHECK(g_creepingFloat == 10.0f);
        CHECK(g_creepingPos.z >= 2.0f);
        // 25 active fires block it.
        ResetStubs();
        for (int i = 0; i < 25; ++i)
            Manager().m_Fires[i].m_nFlags = 0x01;
        fire = MakeFire();
        fire.m_nNumGenerationsAllowed = 5;
        fire.m_Strength = 3.0f;
        std::srand(seed);
        CFire_ProcessFire(&fire);
        CHECK(g_creeping == 0);
    }
    // Merge: random weaker fire absorbed, generations = min,
    // other extinguished, strength +1, fx recreated.
    {
        int seed = -1, index = -1;
        for (int s = 0; s < 1000000 && seed < 0; ++s) {
            std::srand(s);
            std::rand(); // vehicle
            std::rand(); // object
            if ((std::rand() & 0x7F) == 0)
                continue; // creeping would consume more draws
            if ((std::rand() & 0xF) != 0)
                continue;
            index = static_cast<int>(
                static_cast<float>(std::rand() & 0xFFFF) *
                1.52587890625e-05f * 60.0f);
            seed = s;
        }
        CHECK(seed >= 0);
        ResetStubs();
        stub_timeStep = 0.0f; // isolate merge from growth
        CFire& other = Manager().m_Fires[index];
        other.m_nFlags = 0x01;
        other.m_Strength = 1.0f;
        other.m_vLocation = CVector(1, 0, 0);
        other.m_nNumGenerationsAllowed = 3;
        CFire fire = MakeFire();
        fire.m_nFlags = 0x17; // script: no burn-down after merge
        fire.m_nNumGenerationsAllowed = 5;
        fire.m_nTimeToBurn = 100500;
        std::srand(seed);
        CFire_ProcessFire(&fire);
        CHECK(std::fabs(fire.m_vLocation.x - 0.3f) < 0.001f);
        CHECK(fire.m_Strength == 2.0f);
        CHECK(fire.m_nTimeToBurn == 107000); // max(old, now+7000)
        CHECK(fire.m_nNumGenerationsAllowed == 3);
        CHECK(!other.m_bActive);
        CHECK(g_lastFxName == "fire_med");
    }

    if (g_failures == 0)
        std::printf("test_fire: all checks passed\n");
    return g_failures ? 1 : 0;
}
