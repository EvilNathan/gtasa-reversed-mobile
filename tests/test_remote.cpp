// Host tests for CRemote (source/game/Core/Remote.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition, out-of-line), FindPlayerVehicle (not yet
// reversed) is strong and lives only here. No
// libc/libm/std:: or global new/delete/vtable/typeinfo
// stubs; CVehicle::operator new is the reversed pool
// allocator, stubbed weak to hand out fake vehicle
// buffers. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstring>

#include "game/Core/Remote.h"

namespace {

int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}

struct Raw {
    alignas(16) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};

Raw g_vehicle, g_oldVehicle, g_playerVehicle, g_matrix;
alignas(16) char g_poolStorage[4 * 0xC68];
char g_poolFlags[4];
char g_pool[0x20];

// Recording state.
bool g_isHeli = false, g_isPlane = false;
int g_heliCalls = 0, g_planeCalls = 0, g_autoCalls = 0;
int g_ctorModel = -1, g_ctorCreatedBy = -1, g_ctorExtra = -1;
std::size_t g_allocSize = 0;
bool g_ctorSetsMatrix = true;
unsigned long long g_ctorFlags = 0;
float g_groundZ = 10.0f, g_groundArgZ = 0.0f;
bool g_groundFoundNull = false, g_groundEntityNull = false;
float g_distToBase = 1.5f;
void* g_rotateThis = nullptr;
float g_rotateAngle = 0.0f;
int g_joinCalls = 0, g_worldAddCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
int g_takeControlMode = -1, g_takeControlSwitch = -1,
    g_takeControlUnk = -1;
void* g_takeControlEntity = nullptr;
int g_zoom = -1;
void* g_findPlayerResult = nullptr;
int g_findPlayerCalls = 0;
int g_setCreatedBy = -1;
bool g_setCreatedByArg = true;
int g_removeId = -1, g_removeType = -1;
void* g_removeSwapSlotTo = nullptr; // vehicle* to install

void ResetVehicle(Raw& v, unsigned long long flags) {
    std::memset(v.b, 0, sizeof(v.b));
    Put<unsigned long long>(v.b, 0x568, flags);
    Put<unsigned char>(v.b, 0x5A, 0x02); // nType 2, status 0
    Put<signed char>(v.b, 0x4E7, 7);    // OldLane
    Put<signed char>(v.b, 0x4E8, 7);    // NewLane
    Put<signed char>(v.b, 0x4E9, 7);    // DrivingMode
    Put<signed char>(v.b, 0x4EA, 7);    // Mission
    Put<signed char>(v.b, 0x4EB, 7);    // TempAction
    Put<float>(v.b, 0x4F8, 3.0f);       // ActualSpeed
    Put<unsigned char>(v.b, 0x500, 3);   // CruiseSpeed
}

void CheckAutoPilotReset(const void* v) {
    CHECK(Get<signed char>(v, 0x4E7) == 0);
    CHECK(Get<signed char>(v, 0x4E8) == 0);
    CHECK(Get<signed char>(v, 0x4E9) == 0);
    CHECK(Get<signed char>(v, 0x4EA) == 0);
    CHECK(Get<signed char>(v, 0x4EB) == 0);
    CHECK(Get<float>(v, 0x4F8) == 9.0f);
    CHECK(Get<unsigned char>(v, 0x500) == 9);
}

} // namespace

// --- data symbols (weak) ------------------------------------
alignas(16) char playersBuf[2 * 0x1D8]
    asm("_ZN6CWorld7PlayersE");
__attribute__((weak)) unsigned char playerInFocus
    asm("_ZN6CWorld13PlayerInFocusE") = 0;
alignas(16) char theCameraBuf[0x100] asm("TheCamera");
__attribute__((weak)) void* vehiclePoolPtr
    asm("_ZN6CPools15ms_pVehiclePoolE") = g_pool;
alignas(16) char missionCleanUpBuf[0x25C]
    asm("_ZN11CTheScripts14MissionCleanUpE");
__attribute__((weak)) unsigned int timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 424242;

namespace {
void* Slot() { // &Players[playerInFocus].pRemoteVehicle
    return playersBuf + playerInFocus * 0x1D8 + 0xE0;
}
void* PlayerBase() {
    return playersBuf + playerInFocus * 0x1D8;
}
void ResetAll() {
    std::memset(playersBuf, 0, sizeof(playersBuf));
    playerInFocus = 0;
    g_isHeli = g_isPlane = false;
    g_heliCalls = g_planeCalls = g_autoCalls = 0;
    g_ctorModel = g_ctorCreatedBy = g_ctorExtra = -1;
    g_allocSize = 0;
    g_ctorSetsMatrix = true;
    g_ctorFlags = 0;
    g_groundZ = 10.0f;
    g_distToBase = 1.5f;
    g_rotateThis = nullptr;
    g_joinCalls = g_worldAddCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_takeControlMode = g_takeControlSwitch =
        g_takeControlUnk = -1;
    g_takeControlEntity = nullptr;
    g_zoom = -1;
    g_findPlayerResult = nullptr;
    g_findPlayerCalls = 0;
    g_setCreatedBy = -1;
    g_removeId = g_removeType = -1;
    g_removeSwapSlotTo = nullptr;
    ResetVehicle(g_vehicle, 0);
    ResetVehicle(g_oldVehicle, 0);
    ResetVehicle(g_playerVehicle, 0);
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_poolStorage, 0, sizeof(g_poolStorage));
    std::memset(g_pool, 0, sizeof(g_pool));
    Put<void*>(g_pool, 0x0, g_poolStorage);
    Put<void*>(g_pool, 0x8, g_poolFlags);
}
} // namespace

// --- weak stubs (already reversed) --------------------------
__attribute__((weak)) unsigned char StubIsHeli(int)
    asm("_ZN10CModelInfo11IsHeliModelEi");
__attribute__((weak)) unsigned char StubIsHeli(int) {
    return g_isHeli ? 1 : 0;
}
__attribute__((weak)) unsigned char StubIsPlane(int)
    asm("_ZN10CModelInfo12IsPlaneModelEi");
__attribute__((weak)) unsigned char StubIsPlane(int) {
    return g_isPlane ? 1 : 0;
}
__attribute__((weak)) void* StubVehicleNew(std::size_t)
    asm("_ZN8CVehiclenwEm");
__attribute__((weak)) void* StubVehicleNew(std::size_t size) {
    g_allocSize = size;
    return g_vehicle.b;
}
namespace {
void FakeCtor(void* self, int model, int createdBy) {
    g_ctorModel = model;
    g_ctorCreatedBy = createdBy;
    ResetVehicle(g_vehicle, g_ctorFlags);
    if (g_ctorSetsMatrix)
        Put<void*>(self, 0x18, g_matrix.b); // m_pMat
}
} // namespace
__attribute__((weak)) void StubHeliCtor(void*, int, unsigned char)
    asm("_ZN5CHeliC1Eih");
__attribute__((weak)) void StubHeliCtor(void* self, int model,
                                        unsigned char createdBy) {
    ++g_heliCalls;
    FakeCtor(self, model, createdBy);
}
__attribute__((weak)) void StubPlaneCtor(void*, int, unsigned char)
    asm("_ZN6CPlaneC1Eih");
__attribute__((weak)) void StubPlaneCtor(void* self, int model,
                                         unsigned char createdBy) {
    ++g_planeCalls;
    FakeCtor(self, model, createdBy);
}
__attribute__((weak)) void StubAutoCtor(void*, int, unsigned char,
                                        unsigned char)
    asm("_ZN11CAutomobileC1Eihh");
__attribute__((weak)) void StubAutoCtor(void* self, int model,
                                        unsigned char createdBy,
                                        unsigned char a) {
    ++g_autoCalls;
    g_ctorExtra = a;
    FakeCtor(self, model, createdBy);
}
__attribute__((weak)) float StubGroundZ(float, float, float, bool*,
                                        void**)
    asm("_ZN6CWorld21FindGroundZFor3DCoordEfffPbPP7CEntity");
__attribute__((weak)) float StubGroundZ(float, float, float z,
                                        bool* found, void** entity) {
    g_groundArgZ = z;
    g_groundFoundNull = found == nullptr;
    g_groundEntityNull = entity == nullptr;
    return g_groundZ;
}
__attribute__((weak)) float StubDistToBase(void*)
    asm("_ZN7CEntity40GetDistanceFromCentreOfMassToBaseOfModelEv");
__attribute__((weak)) float StubDistToBase(void*) {
    return g_distToBase;
}
__attribute__((weak)) void StubSetRotateZOnly(void*, float)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
__attribute__((weak)) void StubSetRotateZOnly(void* self,
                                              float angle) {
    g_rotateThis = self;
    g_rotateAngle = angle;
}
__attribute__((weak)) void StubJoinRoad(void*)
    asm("_ZN8CCarCtrl21JoinCarWithRoadSystemEP8CVehicle");
__attribute__((weak)) void StubJoinRoad(void*) { ++g_joinCalls; }
__attribute__((weak)) void StubWorldAdd(void*)
    asm("_ZN6CWorld3AddEP7CEntity");
__attribute__((weak)) void StubWorldAdd(void*) {
    ++g_worldAddCalls;
}
__attribute__((weak)) void StubRegister(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity, void** ref) {
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
__attribute__((weak)) void StubTakeControl(void*, void*, short,
                                           short, int)
    asm("_ZN7CCamera11TakeControlEP7CEntityssi");
__attribute__((weak)) void StubTakeControl(void*, void* entity,
                                           short mode,
                                           short switchType,
                                           int unk) {
    g_takeControlEntity = entity;
    g_takeControlMode = mode;
    g_takeControlSwitch = switchType;
    g_takeControlUnk = unk;
}
__attribute__((weak)) void StubSetZoom(void*, short)
    asm("_ZN7CCamera27SetZoomValueCamStringScriptEs");
__attribute__((weak)) void StubSetZoom(void*, short zoom) {
    g_zoom = zoom;
}
__attribute__((weak)) void StubSetCreatedBy(void*, int, bool)
    asm("_ZN8CVehicle19SetVehicleCreatedByEib");
__attribute__((weak)) void StubSetCreatedBy(void*, int createdBy,
                                            bool a) {
    g_setCreatedBy = createdBy;
    g_setCreatedByArg = a;
}
__attribute__((weak)) void StubRemoveFromList(void*, int,
                                              unsigned char)
    asm("_ZN15CMissionCleanup20RemoveEntityFromListEih");
__attribute__((weak)) void StubRemoveFromList(void*, int id,
                                              unsigned char type) {
    g_removeId = id;
    g_removeType = type;
    if (g_removeSwapSlotTo)
        Put<void*>(Slot(), 0, g_removeSwapSlotTo);
}

// --- strong stub (not yet reversed) -------------------------
void* StubFindPlayerVehicle(int, bool)
    asm("_Z17FindPlayerVehicleib");
void* StubFindPlayerVehicle(int player, bool a) {
    CHECK(player == -1);
    CHECK(a == false);
    ++g_findPlayerCalls;
    return g_findPlayerResult;
}

int main() {
    // Give: automobile path, matrix position, engine on.
    ResetAll();
    g_findPlayerResult = g_playerVehicle.b;
    CRemote::GivePlayerRemoteControlledCar(1.0f, 2.0f, 3.0f,
                                           0.5f, 411);
    CHECK(g_autoCalls == 1 && g_heliCalls == 0 &&
          g_planeCalls == 0);
    CHECK(g_allocSize == 0xBC8);
    CHECK(g_ctorModel == 411 && g_ctorCreatedBy == 2 &&
          g_ctorExtra == 1);
    CHECK(g_groundArgZ == 5.0f); // z + 2
    CHECK(!g_groundFoundNull && g_groundEntityNull);
    CHECK(g_rotateThis == g_matrix.b && g_rotateAngle == 0.5f);
    CHECK(Get<float>(g_matrix.b, 0x30) == 1.0f);
    CHECK(Get<float>(g_matrix.b, 0x34) == 2.0f);
    CHECK(Get<float>(g_matrix.b, 0x38) == 11.5f);
    CHECK(Get<unsigned char>(g_vehicle.b, 0x5A) ==
          (8 << 3 | 2)); // status 8, type kept
    CHECK(Get<unsigned long long>(g_vehicle.b, 0x568) ==
          ((1ull << 3) | (1ull << 4)));
    CheckAutoPilotReset(g_vehicle.b);
    CHECK(g_joinCalls == 1 && g_worldAddCalls == 1);
    CHECK(Get<void*>(Slot(), 0) == g_vehicle.b);
    CHECK(g_registerEntity == g_vehicle.b &&
          g_registerRef == Slot());
    CHECK(g_takeControlEntity == g_vehicle.b &&
          g_takeControlMode == 18 &&
          g_takeControlSwitch == 1 && g_takeControlUnk == 1);
    CHECK(g_zoom == 1);
    CHECK(g_findPlayerCalls == 2); // quirk: called twice
    CHECK(Get<unsigned char>(g_playerVehicle.b, 0x5A) ==
          (9 << 3 | 2));

    // Give: heli path, bit 45 set -> engine stays off.
    ResetAll();
    g_isHeli = true;
    g_ctorFlags = (1ull << 45) | (1ull << 4);
    CRemote::GivePlayerRemoteControlledCar(0, 0, 0, 0, 425);
    CHECK(g_heliCalls == 1 && g_allocSize == 0xC60);
    CHECK(g_ctorModel == 425 && g_ctorCreatedBy == 2);
    CHECK(Get<unsigned long long>(g_vehicle.b, 0x568) ==
          ((1ull << 45) | (1ull << 3)));
    CHECK(g_findPlayerCalls == 1); // no player vehicle

    // Give: plane path, no matrix -> simple transform
    // (SetRotateZOnly still called on nullptr: quirk).
    ResetAll();
    g_isPlane = true;
    g_ctorSetsMatrix = false;
    playerInFocus = 1; // pin Players stride
    CRemote::GivePlayerRemoteControlledCar(4.0f, 5.0f, 6.0f,
                                           1.0f, 519);
    CHECK(g_planeCalls == 1 && g_allocSize == 0xC68);
    CHECK(g_rotateThis == nullptr);
    CHECK(Get<float>(g_vehicle.b, 0x8) == 4.0f);
    CHECK(Get<float>(g_vehicle.b, 0xC) == 5.0f);
    CHECK(Get<float>(g_vehicle.b, 0x10) == 11.5f);
    CHECK(Get<void*>(Slot(), 0) == g_vehicle.b);
    CHECK(Get<void*>(playersBuf, 0xE0) == nullptr);

    // TakeFromPlayer: mission vehicle, pool handle, slot
    // re-read after cleanup (swap takes effect).
    ResetAll();
    char* poolVehicle = g_poolStorage + 3 * 0xC68;
    ResetVehicle(g_oldVehicle, (1ull << 3) | (1ull << 4));
    Put<unsigned char>(poolVehicle, 0x610, 2);
    Put<unsigned long long>(poolVehicle, 0x568, 1ull << 3);
    g_poolFlags[3] = static_cast<char>(0x85);
    Put<void*>(Slot(), 0, poolVehicle);
    g_removeSwapSlotTo = g_oldVehicle.b;
    CRemote::TakeRemoteControlledCarFromPlayer(true);
    CHECK(g_setCreatedBy == 1 && g_setCreatedByArg == false);
    CHECK(g_removeId == ((3 << 8) | 0x85) && g_removeType == 1);
    // Bit 3 cleared on the re-read vehicle, not the old one.
    CHECK(Get<unsigned long long>(g_oldVehicle.b, 0x568) ==
          (1ull << 4));
    CHECK(Get<unsigned long long>(poolVehicle, 0x568) ==
          (1ull << 3));
    CHECK(Get<bool>(PlayerBase(), 0x119) == true);
    CHECK(Get<bool>(PlayerBase(), 0x11A) == true);
    CHECK(Get<bool>(PlayerBase(), 0x11B) == true);
    CHECK(Get<unsigned int>(PlayerBase(), 0x11C) == 424242u);

    // TakeFromPlayer: non-mission vehicle, no cleanup.
    ResetAll();
    Put<unsigned char>(g_vehicle.b, 0x610, 1);
    Put<unsigned long long>(g_vehicle.b, 0x568,
                            (1ull << 3) | (1ull << 4));
    Put<void*>(Slot(), 0, g_vehicle.b);
    CRemote::TakeRemoteControlledCarFromPlayer(false);
    CHECK(g_setCreatedBy == -1 && g_removeId == -1);
    CHECK(Get<unsigned long long>(g_vehicle.b, 0x568) ==
          (1ull << 4));
    CHECK(Get<bool>(PlayerBase(), 0x11A) == false);
    CHECK(Get<bool>(PlayerBase(), 0x119) == true);
    CHECK(Get<bool>(PlayerBase(), 0x11B) == true);

    // TakeControlOfCar: different old vehicle.
    ResetAll();
    Put<void*>(Slot(), 0, g_oldVehicle.b);
    g_findPlayerResult = g_playerVehicle.b;
    CRemote::TakeRemoteControlOfCar(
        reinterpret_cast<CVehicle*>(g_vehicle.b));
    CHECK(Get<unsigned char>(g_oldVehicle.b, 0x5A) ==
          (3 << 3 | 2));
    CHECK(g_cleanupEntity == g_oldVehicle.b &&
          g_cleanupRef == Slot());
    CHECK(Get<void*>(Slot(), 0) == g_vehicle.b);
    CHECK(g_registerEntity == g_vehicle.b);
    CHECK(g_takeControlSwitch == 2 && g_takeControlMode == 18);
    CHECK(g_zoom == 1);
    CHECK(Get<unsigned char>(g_vehicle.b, 0x5A) ==
          (8 << 3 | 2));
    CHECK(Get<unsigned long long>(g_vehicle.b, 0x568) ==
          ((1ull << 3) | (1ull << 4)));
    CheckAutoPilotReset(g_vehicle.b);
    CHECK(g_findPlayerCalls == 2);

    // TakeControlOfCar: same vehicle again -> switch 1,
    // cleanup still runs on it.
    ResetAll();
    Put<void*>(Slot(), 0, g_vehicle.b);
    CRemote::TakeRemoteControlOfCar(
        reinterpret_cast<CVehicle*>(g_vehicle.b));
    CHECK(g_takeControlSwitch == 1);
    CHECK(g_cleanupEntity == g_vehicle.b);
    CHECK(Get<unsigned char>(g_vehicle.b, 0x5A) ==
          (8 << 3 | 2)); // 3 overwritten by 8

    // TakeControlOfCar: no old vehicle, bit 45 set.
    ResetAll();
    Put<unsigned long long>(g_vehicle.b, 0x568,
                            (1ull << 45) | (1ull << 4));
    CRemote::TakeRemoteControlOfCar(
        reinterpret_cast<CVehicle*>(g_vehicle.b));
    CHECK(g_takeControlSwitch == 1);
    CHECK(g_cleanupEntity == nullptr);
    CHECK(Get<unsigned long long>(g_vehicle.b, 0x568) ==
          ((1ull << 45) | (1ull << 3)));
    CHECK(g_findPlayerCalls == 1);

    if (failures == 0)
        std::printf("test_remote: OK\n");
    return failures ? 1 : 0;
}
