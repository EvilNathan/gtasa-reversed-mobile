// Host tests for CTaskComplexArrestPed
// (source/game/Task/TaskComplexArrestPed.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in
// front, out-of-line), the rest are strong and live
// only here (they have weak-inert entries in
// collision_stubs.cpp). No libc/libm/std:: stubs, and
// the inline subtasks' vtables are weak externs in the
// .cpp that stay null here, so those vtable pointers
// read as 0x10. The base-class typeinfo is provided
// like the other task tests. Reversed != verified:
// these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexArrestPed.h"

#define CHECK(x) assert(x)

namespace {
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}
bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

std::vector<std::size_t> g_allocSizes;
int g_complexCtor = 0, g_complexDtor = 0, g_simpleCtor = 0;
int g_register = 0, g_cleanup = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
// Subtask ctor record: kind = task type built.
int g_ctorKind = 0, g_ctorCalls = 0;
void* g_ctorTarget = nullptr;
int32 g_ctorArg = 0;
float g_waitOffset[3] = {};
int g_findActiveCalls = 0;
int32 g_findActiveType = 0;
void* g_findActiveMgr = nullptr;
void* g_active208 = nullptr;
void* g_active704 = nullptr;
uint32 g_isFalling = 0;
int g_setDownCalls = 0;
void* g_setDownTask = nullptr;
int32 g_setDownTime = 0;
uint32 g_alive = 1, g_isPlayer = 0, g_isDriver = 0;
uint32 g_canOpen = 1, g_upside = 0, g_side = 0;
uint32 g_melee = 0;
const void* g_meleeWeapon = nullptr;
uint32 g_have25 = 0, g_have22 = 0;
int g_setWeaponCalls = 0;
int32 g_setWeaponType = 0;
void* g_setWeaponPed = nullptr;
int g_giveCalls = 0;
int32 g_giveType = 0;
uint32 g_giveAmmo = 0;
bool g_giveFlag = true;
int g_sayCalls = 0;
void* g_sayPed = nullptr;
uint16 g_sayEvent = 0;
float g_sayVolume = 0.0f;
int g_findWantedCalls = 0;
uint32 g_closestCop = 0;
void* g_closestWanted = nullptr;
int32 g_closestNum = 0;
uint32 g_room8 = 0, g_room10 = 0;
int g_roomCalls = 0;
int32 g_roomDoor = 0;

// Fake subtask with hand-built vtable (5 GetTaskType,
// 7 MakeAbortable).
alignas(8) char g_sub[0x60];
void* g_subVtable[16] = {};
int32 g_subType = 1000;
int g_subTypeCalls = 0;
bool g_abortable = true;
int g_abortCalls = 0;
void* g_abortPed = nullptr;
int32 g_abortPriority = 0;
const void* g_abortEvent = nullptr;
int32 FakeGetTaskType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}
bool FakeMakeAbortable(void*, void* ped, int32 priority,
                       const void* event) {
    ++g_abortCalls;
    g_abortPed = ped;
    g_abortPriority = priority;
    g_abortEvent = event;
    return g_abortable;
}

alignas(8) char g_target[0x900];
alignas(8) char g_ped[0x900];
alignas(8) char g_vehicle[0x800];
alignas(8) char g_wanted[0x40];
alignas(8) char g_intelligence[0x40];
alignas(8) char g_playerData[0x40];
void* g_playerDataHolder = g_playerData;
alignas(8) char g_fall[0x40];
alignas(8) char g_leave[0x40];

void SetPos(char* entity, float x, float y, float z) {
    Put<void*>(entity, 0x18, nullptr);
    Put<float>(entity, 0x8, x);
    Put<float>(entity, 0xC, y);
    Put<float>(entity, 0x10, z);
}

void Reset() {
    g_allocSizes.clear();
    g_complexCtor = g_complexDtor = g_simpleCtor = 0;
    g_register = g_cleanup = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_ctorKind = g_ctorCalls = 0;
    g_ctorTarget = nullptr;
    g_ctorArg = 0;
    g_findActiveCalls = 0;
    g_findActiveType = 0;
    g_findActiveMgr = nullptr;
    g_active208 = g_active704 = nullptr;
    g_isFalling = 0;
    g_setDownCalls = 0;
    g_setDownTask = nullptr;
    g_setDownTime = 0;
    g_alive = 1;
    g_isPlayer = 0;
    g_isDriver = 0;
    g_canOpen = 1;
    g_upside = g_side = 0;
    g_melee = 0;
    g_meleeWeapon = nullptr;
    g_have25 = g_have22 = 0;
    g_setWeaponCalls = 0;
    g_setWeaponType = 0;
    g_setWeaponPed = nullptr;
    g_giveCalls = 0;
    g_giveType = 0;
    g_giveAmmo = 0;
    g_giveFlag = true;
    g_sayCalls = 0;
    g_sayPed = nullptr;
    g_sayEvent = 0;
    g_sayVolume = 0.0f;
    g_findWantedCalls = 0;
    g_closestCop = 0;
    g_closestWanted = nullptr;
    g_closestNum = 0;
    g_room8 = g_room10 = 0;
    g_roomCalls = 0;
    g_roomDoor = 0;
    g_subType = 1000;
    g_subTypeCalls = 0;
    g_abortable = true;
    g_abortCalls = 0;
    g_abortPed = nullptr;
    g_abortPriority = 0;
    g_abortEvent = nullptr;
    std::memset(g_sub, 0, sizeof(g_sub));
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] =
        reinterpret_cast<void*>(&FakeGetTaskType);
    g_subVtable[7] =
        reinterpret_cast<void*>(&FakeMakeAbortable);
    Put<void*>(g_sub, 0, g_subVtable);
    std::memset(g_target, 0, sizeof(g_target));
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    std::memset(g_wanted, 0, sizeof(g_wanted));
    std::memset(g_playerData, 0, sizeof(g_playerData));
    SetPos(g_target, 10.0f, 20.0f, 30.0f);
    SetPos(g_ped, 11.0f, 21.0f, 31.0f);
    Put<void*>(g_target, 0x538, g_intelligence);
    Put<void*>(g_target, 0x540, &g_playerDataHolder);
    Put<uint8>(g_target, 0x585, 1); // in vehicle
    Put<float>(g_target, 0x6AC, 100.0f);
    Put<void*>(g_target, 0x708, g_vehicle);
    Put<int8>(g_ped, 0x8DC, 2); // weapon slot 2
}

using Task = CTaskComplexArrestPed;
CPed* Target() { return reinterpret_cast<CPed*>(g_target); }
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub); }
void FreeTask(CTask* t) {
    if (t && t != Sub())
        std::free(t);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_register;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void* entity,
                                       void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity,
                                       void** ref) {
    ++g_cleanup;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
}
__attribute__((weak)) void StubKill(void* self, void* target,
                                    int32 a, uint32, uint32,
                                    uint32, int32 e)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
__attribute__((weak)) void StubKill(void*, void* target,
                                    int32 a, uint32 b,
                                    uint32 c, uint32 d,
                                    int32 e) {
    ++g_ctorCalls;
    g_ctorKind = 1000;
    g_ctorTarget = target;
    g_ctorArg = a;
    CHECK(b == 0 && c == 0 && d == 0 && e == 1);
}
__attribute__((weak)) void StubDestroy(void* self,
                                       void* vehicle,
                                       uint32, uint32, uint32)
    asm("_ZN22CTaskComplexDestroyCarC1EP8CVehiclejjj");
__attribute__((weak)) void StubDestroy(void*, void* vehicle,
                                       uint32 a, uint32 b,
                                       uint32 c) {
    ++g_ctorCalls;
    g_ctorKind = 1003;
    g_ctorTarget = vehicle;
    CHECK(a == 0 && b == 0 && c == 0);
}
__attribute__((weak)) void* StubFindActive(const void* mgr,
                                           int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* StubFindActive(const void* mgr,
                                           int32 type) {
    ++g_findActiveCalls;
    g_findActiveMgr = const_cast<void*>(mgr);
    g_findActiveType = type;
    if (type == 208)
        return g_active208;
    if (type == 704)
        return g_active704;
    return nullptr;
}
__attribute__((weak)) uint32 StubIsFalling(const void*)
    asm("_ZNK24CTaskComplexFallAndGetUp9IsFallingEv");
__attribute__((weak)) uint32 StubIsFalling(const void*) {
    return g_isFalling;
}
__attribute__((weak)) void StubSetDown(void* task, int32 time)
    asm("_ZN24CTaskComplexFallAndGetUp11SetDownTimeEi");
__attribute__((weak)) void StubSetDown(void* task,
                                       int32 time) {
    ++g_setDownCalls;
    g_setDownTask = task;
    g_setDownTime = time;
}
__attribute__((weak)) uint32 StubAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) uint32 StubAlive(const void*) {
    return g_alive;
}
__attribute__((weak)) uint32 StubIsPlayer(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) uint32 StubIsPlayer(const void*) {
    return g_isPlayer;
}
__attribute__((weak)) uint32 StubIsDriver(const void*,
                                          const void*)
    asm("_ZNK8CVehicle8IsDriverEPK4CPed");
__attribute__((weak)) uint32 StubIsDriver(const void* veh,
                                          const void* ped) {
    CHECK(veh == g_vehicle && ped == g_target);
    return g_isDriver;
}
__attribute__((weak)) uint32 StubCanOpen(const void*,
                                         const void*)
    asm("_ZNK8CVehicle15CanPedOpenLocksEPK4CPed");
__attribute__((weak)) uint32 StubCanOpen(const void* veh,
                                         const void* ped) {
    CHECK(veh == g_vehicle && ped == g_ped);
    return g_canOpen;
}
__attribute__((weak)) uint32 StubUpside(const void*)
    asm("_ZNK8CVehicle12IsUpsideDownEv");
__attribute__((weak)) uint32 StubUpside(const void*) {
    return g_upside;
}
__attribute__((weak)) uint32 StubSide(const void*)
    asm("_ZNK8CVehicle11IsOnItsSideEv");
__attribute__((weak)) uint32 StubSide(const void*) {
    return g_side;
}
__attribute__((weak)) uint32 StubMelee(const void* weapon)
    asm("_ZNK7CWeapon11IsTypeMeleeEv");
__attribute__((weak)) uint32 StubMelee(const void* weapon) {
    g_meleeWeapon = weapon;
    return g_melee;
}
__attribute__((weak)) uint32 StubHave(void* ped, int32 type)
    asm("_ZN4CPed23DoWeHaveWeaponAvailableE11eWeaponType");
__attribute__((weak)) uint32 StubHave(void* ped, int32 type) {
    CHECK(ped == g_ped);
    return type == 25 ? g_have25 : g_have22;
}
__attribute__((weak)) void StubSetWeapon(void* ped, int32 type)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
__attribute__((weak)) void StubSetWeapon(void* ped,
                                         int32 type) {
    ++g_setWeaponCalls;
    g_setWeaponPed = ped;
    g_setWeaponType = type;
}
__attribute__((weak)) int32 StubGive(void* ped, int32 type,
                                     uint32 ammo, bool flag)
    asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
__attribute__((weak)) int32 StubGive(void* ped, int32 type,
                                     uint32 ammo, bool flag) {
    CHECK(ped == g_ped);
    ++g_giveCalls;
    g_giveType = type;
    g_giveAmmo = ammo;
    g_giveFlag = flag;
    return 0;
}
__attribute__((weak)) int16 StubSay(void* ped, uint16 event,
                                    uint32, float volume,
                                    uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 StubSay(void* ped, uint16 event,
                                    uint32 arg, float volume,
                                    uint8 a, uint8 b,
                                    uint8 c) {
    ++g_sayCalls;
    g_sayPed = ped;
    g_sayEvent = event;
    g_sayVolume = volume;
    CHECK(arg == 0 && a == 0 && b == 0 && c == 0);
    return 0;
}
__attribute__((weak)) uint32 StubClosest(const void* wanted,
                                         void* ped, int32 num)
    asm("_ZNK7CWanted12IsClosestCopEP4CPedi");
__attribute__((weak)) uint32 StubClosest(const void* wanted,
                                         void* ped,
                                         int32 num) {
    g_closestWanted = const_cast<void*>(wanted);
    CHECK(ped == g_ped);
    g_closestNum = num;
    return g_closestCop;
}
__attribute__((weak)) uint32 StubRoom(const void* veh,
                                      int32 door, void* pos)
    asm("_ZN13CCarEnterExit22IsRoomForPedToLeaveCar"
        "ERK8CVehicleiP7CVector");
__attribute__((weak)) uint32 StubRoom(const void* veh,
                                      int32 door,
                                      void* pos) {
    CHECK(veh == g_vehicle && pos == nullptr);
    ++g_roomCalls;
    g_roomDoor = door;
    return door == 8 ? g_room8 : g_room10;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtor;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtor; }
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtor;
    Put<void*>(self, 0x8, nullptr);
}
void StubDrag(void* self, void* target, int32 time)
    asm("_ZN26CTaskComplexDragPedFromCarC1EP4CPedi");
void StubDrag(void*, void* target, int32 time) {
    ++g_ctorCalls;
    g_ctorKind = 703;
    g_ctorTarget = target;
    g_ctorArg = time;
}
void StubOpenDriver(void* self, void* vehicle)
    asm("_ZN26CTaskComplexOpenDriverDoorC1EP8CVehicle");
void StubOpenDriver(void*, void* vehicle) {
    ++g_ctorCalls;
    g_ctorKind = 722;
    g_ctorTarget = vehicle;
}
void StubOpenPassenger(void* self, void* vehicle, int32 door)
    asm("_ZN29CTaskComplexOpenPassengerDoorC1EP8CVehiclei");
void StubOpenPassenger(void*, void* vehicle, int32 door) {
    ++g_ctorCalls;
    g_ctorKind = 728;
    g_ctorTarget = vehicle;
    g_ctorArg = door;
}
void StubWait(void* self, void* target, const float* offset)
    asm("_ZN31CTaskSimpleWaitUntilPedIsOutCarC1EP4CPed"
        "RK7CVector");
void StubWait(void*, void* target, const float* offset) {
    ++g_ctorCalls;
    g_ctorKind = 829;
    g_ctorTarget = target;
    g_waitOffset[0] = offset[0];
    g_waitOffset[1] = offset[1];
    g_waitOffset[2] = offset[2];
}
void* StubFindWanted(int32 player) asm("_Z16FindPlayerWantedi");
void* StubFindWanted(int32 player) {
    CHECK(player == -1);
    ++g_findWantedCalls;
    return g_wanted;
}
// Inherited vtable slots of CTaskComplex/CTask.
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

namespace {

struct Fixture {
    alignas(8) char buf[0x40];
    Task* t;
    explicit Fixture(CPed* target = Target()) {
        std::memset(buf, 0xCD, sizeof(buf));
        t = ::new (buf) Task(target);
        t->m_pSubTask = Sub();
    }
    ~Fixture() { t->~Task(); }
};

void CheckSeek(CTask* sub, float radius) {
    CHECK(sub != nullptr);
    CHECK(g_allocSizes.back() == 0x60);
    // Weak vtables are null here: vptr = 0x10.
    CHECK(Get<void*>(sub, 0) ==
          reinterpret_cast<void*>(std::size_t(0x10)));
    CHECK(Get<void*>(sub, 0x18) == g_target);
    CHECK(Get<int32>(sub, 0x20) == 50000);
    CHECK(Get<int32>(sub, 0x24) == 1000);
    CHECK(Near(Get<float>(sub, 0x28), radius));
    CHECK(Near(Get<float>(sub, 0x2C), 2.0f));
    CHECK(Near(Get<float>(sub, 0x34), 2.0f));
    CHECK(Get<void*>(sub, 0x38) == nullptr);
    CHECK(Get<int16>(sub, 0x40) == 0);
    CHECK(Get<int32>(sub, 0x44) == 0);
    CHECK(Get<int16>(sub, 0x4C) == 0);
    CHECK(Get<void*>(sub, 0x50) ==
          reinterpret_cast<void*>(std::size_t(0x10)));
    CHECK(Get<int32>(sub, 0x58) == 6);
    // Poison 0xAB read-modify-written: (0xAB & 0xF0)|3.
    CHECK(Get<uint8>(sub, 0x5C) == 0xA3);
    CHECK(g_registerEntity == g_target);
    CHECK(g_registerRef ==
          reinterpret_cast<void**>(
              static_cast<char*>(static_cast<void*>(sub)) +
              0x18));
}

void TestCtorDtorClone() {
    Reset();
    {
        Fixture f;
        CHECK(f.t->GetTaskType() == 1101);
        CHECK(f.t->GetTargetPed() == Target());
        CHECK(f.t->m_pVehicleAttemptedWithLockedDoor ==
              nullptr);
        // Untouched by ctor (quirk): poison remains.
        CHECK(Get<uint8>(f.t, 0x18) == 0xCD);
        CHECK(Get<uint32>(f.t, 0x28) == 0xCDCDCDCD);
        CHECK(g_register == 1);
        CHECK(g_registerEntity == g_target);
        CHECK(g_registerRef ==
              reinterpret_cast<void**>(&f.t->m_pTargetPed));
        // MakeAbortable forwards to subtask.
        CHECK(f.t->MakeAbortable(Ped(), 3, nullptr));
        CHECK(g_abortCalls == 1 && g_abortPed == g_ped &&
              g_abortPriority == 3);
        // Clone registers again, vehicle reset.
        f.t->m_pVehicleAttemptedWithLockedDoor =
            reinterpret_cast<const CVehicle*>(g_vehicle);
        CTask* clone = f.t->Clone();
        CHECK(clone != nullptr);
        CHECK(g_allocSizes.back() == 0x40);
        CHECK(Get<void*>(clone, 0x20) == g_target);
        CHECK(Get<void*>(clone, 0x38) == nullptr);
        CHECK(g_register == 2);
        std::free(clone);
    }
    CHECK(g_cleanup == 1);
    CHECK(g_cleanupEntity == g_target);
    CHECK(g_complexDtor == 1);
    Reset();
    {
        Fixture f(nullptr);
        CHECK(g_register == 0); // null target: no call
    }
    CHECK(g_cleanup == 0);
}

void TestCreateSubTask() {
    Reset();
    Fixture f;
    CTask* s = f.t->CreateSubTask(703, Ped());
    CHECK(g_ctorKind == 703 && g_ctorTarget == g_target &&
          g_ctorArg == 100000);
    CHECK(g_allocSizes.back() == 0x78);
    FreeTask(s);
    s = f.t->CreateSubTask(722, Ped());
    CHECK(g_ctorKind == 722 && g_ctorTarget == g_vehicle);
    CHECK(g_allocSizes.back() == 0x70);
    FreeTask(s);
    s = f.t->CreateSubTask(728, Ped());
    CHECK(g_ctorKind == 728 && g_ctorTarget == g_vehicle &&
          g_ctorArg == 8);
    FreeTask(s);
    s = f.t->CreateSubTask(829, Ped());
    CHECK(g_ctorKind == 829 && g_ctorTarget == g_target);
    CHECK(g_allocSizes.back() == 0x28);
    CHECK(Near(g_waitOffset[0], -1.0f) &&
          Near(g_waitOffset[1], -1.0f) &&
          Near(g_waitOffset[2], -1.0f));
    FreeTask(s);
    g_register = 0;
    s = f.t->CreateSubTask(907, Ped());
    CheckSeek(s, 3.0f);
    FreeTask(s);
    Put<uint8>(g_target, 0x58C, 0x40);
    s = f.t->CreateSubTask(907, Ped());
    CheckSeek(s, 4.0f);
    FreeTask(s);
    Put<uint8>(g_target, 0x58C, 0);
    s = f.t->CreateSubTask(1000, Ped());
    CHECK(g_ctorKind == 1000 && g_ctorArg == -1);
    CHECK(g_allocSizes.back() == 0x50);
    FreeTask(s);
    s = f.t->CreateSubTask(1003, Ped());
    CHECK(g_ctorKind == 1003 && g_ctorTarget == g_vehicle);
    CHECK(g_allocSizes.back() == 0x38);
    FreeTask(s);
    // 1100 non-driver: no vehicle side effects.
    Put<uint64>(g_vehicle, 0x568, 0);
    Put<uint8>(g_vehicle, 0x5A, 0xFF);
    g_register = 0;
    s = f.t->CreateSubTask(1100, Ped());
    CHECK(s != nullptr && g_allocSizes.back() == 0x28);
    CHECK(Get<void*>(s, 0) ==
          reinterpret_cast<void*>(std::size_t(0x10)));
    CHECK(Get<void*>(s, 0x10) == g_target);
    CHECK(Get<uint8>(s, 0x18) == 0);
    CHECK(Get<void*>(s, 0x20) == nullptr);
    CHECK(Get<uint64>(g_vehicle, 0x568) == 0);
    CHECK(Get<uint8>(g_vehicle, 0x5A) == 0xFF);
    CHECK(g_register == 1);
    FreeTask(s);
    // 1100 driver: flag bit5 set, byte (old&7)|0x48.
    g_isDriver = 1;
    Put<uint8>(g_vehicle, 0x5A, 0xF5);
    s = f.t->CreateSubTask(1100, Ped());
    CHECK(Get<uint64>(g_vehicle, 0x568) == 0x20);
    CHECK(Get<uint8>(g_vehicle, 0x5A) == 0x4D);
    FreeTask(s);
    CHECK(f.t->CreateSubTask(1302, Ped()) == nullptr);
    CHECK(f.t->CreateSubTask(999, Ped()) == nullptr);
    CHECK(f.t->CreateSubTask(-1, Ped()) == nullptr);
}

void TestCreateFirst() {
    Reset();
    {
        Fixture f(nullptr);
        CHECK(f.t->CreateFirstSubTask(Ped()) == nullptr);
    }
    Reset();
    Fixture f;
    f.t->m_bNewTarget = true;
    Put<uint8>(g_target, 0x585, 0); // on foot
    CTask* s = f.t->CreateFirstSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    CHECK(f.t->m_bNewTarget == false);
    FreeTask(s);
    Put<uint8>(g_target, 0x585, 1);
    Put<int32>(g_vehicle, 0x734, 9);
    s = f.t->CreateFirstSubTask(Ped());
    CHECK(g_ctorKind == 703);
    FreeTask(s);
    Put<int32>(g_vehicle, 0x734, 0);
    Put<int32>(g_vehicle, 0x738, 2);
    s = f.t->CreateFirstSubTask(Ped());
    CHECK(g_ctorKind == 703);
    FreeTask(s);
    Put<int32>(g_vehicle, 0x738, 0);
    g_upside = 0x100; // low byte clear: not upside down
    g_side = 0;
    s = f.t->CreateFirstSubTask(Ped());
    CHECK(g_ctorKind == 722);
    FreeTask(s);
    g_side = 2;
    s = f.t->CreateFirstSubTask(Ped());
    CHECK(g_ctorKind == 1003);
    FreeTask(s);
    g_side = 0;
    g_upside = 1;
    s = f.t->CreateFirstSubTask(Ped());
    CHECK(g_ctorKind == 1003);
    FreeTask(s);
    // Vehicle type 5: weapon handling, then destroy.
    g_upside = 0;
    Put<int32>(g_vehicle, 0x738, 5);
    g_melee = 1;
    g_have25 = 1;
    s = f.t->CreateFirstSubTask(Ped());
    CHECK(g_ctorKind == 1003);
    CHECK(g_meleeWeapon == g_ped + 0x730 + 2 * 0x20);
    CHECK(g_setWeaponType == 25 && g_giveCalls == 0);
    FreeTask(s);
    g_have25 = 0;
    g_have22 = 1;
    s = f.t->CreateFirstSubTask(Ped());
    CHECK(g_setWeaponType == 22 && g_giveCalls == 0);
    FreeTask(s);
    g_have22 = 0;
    s = f.t->CreateFirstSubTask(Ped());
    CHECK(g_giveCalls == 1 && g_giveType == 22 &&
          g_giveAmmo == 10 && !g_giveFlag);
    CHECK(g_setWeaponType == 22);
    FreeTask(s);
    g_melee = 0;
    g_setWeaponCalls = 0;
    s = f.t->CreateFirstSubTask(Ped());
    CHECK(g_ctorKind == 1003 && g_setWeaponCalls == 0);
    FreeTask(s);
}

void TestCreateNext() {
    Reset();
    {
        Fixture f(nullptr);
        CHECK(f.t->CreateNextSubTask(Ped()) == nullptr);
    }
    Reset();
    Fixture f;
    // Surrendering, subtask 722: seek inline.
    Put<uint8>(g_target, 0x58C, 0x40);
    g_subType = 722;
    CTask* s = f.t->CreateNextSubTask(Ped());
    CheckSeek(s, 4.0f);
    CHECK(g_subTypeCalls == 2); // asked twice (quirk)
    FreeTask(s);
    // Surrendering, seek subtask finished (bit2): 1100.
    g_subType = 907;
    Put<uint8>(g_sub, 0x5C, 0x4);
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_allocSizes.back() == 0x28); // simple arrest
    FreeTask(s);
    Put<uint8>(g_sub, 0x5C, 0);
    s = f.t->CreateNextSubTask(Ped());
    CheckSeek(s, 4.0f);
    FreeTask(s);
    // Surrendering, subtask 1100: dispatch, default null.
    g_subType = 1100;
    g_subTypeCalls = 0;
    CHECK(f.t->CreateNextSubTask(Ped()) == nullptr);
    CHECK(g_subTypeCalls == 2);
    Put<uint8>(g_target, 0x58C, 0);
    // 703: fallen target near -> pin + 1100.
    g_subType = 703;
    g_active208 = g_fall;
    g_isFalling = 1;
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_findActiveMgr == g_intelligence + 8);
    CHECK(g_setDownCalls == 1 && g_setDownTask == g_fall &&
          g_setDownTime == 100000);
    CHECK(g_allocSizes.back() == 0x28);
    FreeTask(s);
    // 703: far in z -> 1000.
    SetPos(g_ped, 11.0f, 21.0f, 40.0f);
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    SetPos(g_ped, 11.0f, 21.0f, 31.0f);
    // 703: subtask bit2 -> kill.
    Put<uint8>(g_sub, 0x20, 0x4);
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    Put<uint8>(g_sub, 0x20, 0);
    // 703: no fall task -> kill.
    g_active208 = nullptr;
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    // 722: locked door recorded, bit1 set -> kill.
    g_subType = 722;
    Put<uint8>(g_sub, 0x20, 0x2);
    g_canOpen = 0;
    s = f.t->CreateNextSubTask(Ped());
    CHECK(f.t->m_pVehicleAttemptedWithLockedDoor ==
          reinterpret_cast<const CVehicle*>(g_vehicle));
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    // 722: dead target -> 1100 (bit1 still set).
    g_alive = 0;
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_allocSizes.back() == 0x28);
    FreeTask(s);
    g_alive = 1;
    // 722: bit1 set, in vehicle -> kill.
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    Put<uint8>(g_sub, 0x20, 0);
    // 722: on foot -> kill.
    Put<uint8>(g_target, 0x585, 0);
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    Put<uint8>(g_target, 0x585, 1);
    // 722: leave-car task active -> kill.
    g_active704 = g_leave;
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    g_active704 = nullptr;
    // 829 -> kill; 1003 -> nullptr.
    g_subType = 829;
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    g_subType = 1003;
    CHECK(f.t->CreateNextSubTask(Ped()) == nullptr);
    // 907: fallen near + bit2 -> 1100; far -> 1000.
    g_subType = 907;
    Put<uint8>(g_sub, 0x5C, 0x4);
    g_active208 = g_fall;
    g_isFalling = 1;
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_allocSizes.back() == 0x28);
    FreeTask(s);
    SetPos(g_ped, 30.0f, 21.0f, 31.0f);
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    SetPos(g_ped, 11.0f, 21.0f, 31.0f);
    // 1000: health 0 -> 1100.
    g_subType = 1000;
    Put<float>(g_target, 0x6AC, 0.0f);
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_allocSizes.back() == 0x28);
    FreeTask(s);
    Put<float>(g_target, 0x6AC, 100.0f);
    // 1000: fallen near -> 1100, far -> 907 seek.
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_allocSizes.back() == 0x28);
    FreeTask(s);
    SetPos(g_ped, 30.0f, 21.0f, 31.0f);
    s = f.t->CreateNextSubTask(Ped());
    CheckSeek(s, 3.0f);
    FreeTask(s);
    SetPos(g_ped, 11.0f, 21.0f, 31.0f);
    // 1000: not falling, ped field 6 -> kill.
    g_isFalling = 0;
    Put<int32>(g_ped, 0x720, 6);
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    Put<int32>(g_ped, 0x720, 0);
    // 1000: not player -> kill.
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    // 1000: player, data byte 0 -> kill; 1 -> nullptr.
    g_isPlayer = 1;
    s = f.t->CreateNextSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    Put<uint8>(g_playerData, 0x18, 1);
    CHECK(f.t->CreateNextSubTask(Ped()) == nullptr);
}

void TestControl() {
    Reset();
    {
        Fixture f(nullptr);
        g_abortable = false;
        CHECK(f.t->ControlSubTask(Ped()) == Sub());
        g_abortable = true;
        CHECK(f.t->ControlSubTask(Ped()) == nullptr);
        CHECK(g_abortPriority == 1);
        CHECK(g_sayCalls == 0 && g_findWantedCalls == 0);
    }
    Reset();
    Fixture f;
    f.t->m_bNewTarget = false;
    // Health 0 -> finish (1302 -> nullptr).
    Put<float>(g_target, 0x6AC, 0.0f);
    CHECK(f.t->ControlSubTask(Ped()) == nullptr);
    Put<float>(g_target, 0x6AC, 100.0f);
    // New target, abortable: CreateFirst (on foot: kill).
    f.t->m_bNewTarget = true;
    Put<uint8>(g_target, 0x585, 0);
    CTask* s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    CHECK(f.t->m_bNewTarget == false);
    FreeTask(s);
    // New target, not abortable: keep.
    f.t->m_bNewTarget = true;
    g_abortable = false;
    CHECK(f.t->ControlSubTask(Ped()) == Sub());
    g_abortable = true;
    f.t->m_bNewTarget = false;
    Put<uint8>(g_target, 0x585, 1);
    // Surrendering, subtask 722 -> seek 907.
    Put<uint8>(g_target, 0x58C, 0x40);
    g_subType = 722;
    s = f.t->ControlSubTask(Ped());
    CheckSeek(s, 4.0f);
    FreeTask(s);
    Put<uint8>(g_target, 0x58C, 0);
    // 703 in vehicle: keep; on foot: 1000.
    g_subType = 703;
    CHECK(f.t->ControlSubTask(Ped()) == Sub());
    Put<uint8>(g_target, 0x585, 0);
    s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 1000);
    FreeTask(s);
    Put<uint8>(g_target, 0x585, 1);
    // 722: leave task near + flag bit8 -> 829.
    g_subType = 722;
    g_active704 = g_leave;
    Put<uint64>(g_target, 0x584, 0x101);
    s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 829);
    FreeTask(s);
    // 722: far -> room checks; room10 -> keep.
    SetPos(g_ped, 30.0f, 21.0f, 31.0f);
    g_room10 = 1;
    CHECK(f.t->ControlSubTask(Ped()) == Sub());
    CHECK(g_roomDoor == 10);
    // 722: no room10, room8 -> 728; neither -> keep.
    g_room10 = 0;
    g_room8 = 1;
    s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 728);
    FreeTask(s);
    g_room8 = 0;
    CHECK(f.t->ControlSubTask(Ped()) == Sub());
    SetPos(g_ped, 11.0f, 21.0f, 31.0f);
    g_active704 = nullptr;
    Put<uint64>(g_target, 0x584, 0x100);
    Put<uint8>(g_target, 0x585, 1);
    // 728: room8 -> keep; room10 -> 722.
    g_subType = 728;
    g_room8 = 1;
    CHECK(f.t->ControlSubTask(Ped()) == Sub());
    g_room8 = 0;
    g_room10 = 1;
    s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 722);
    FreeTask(s);
    // 728: no room, melee -> switch weapon + 1003.
    g_room10 = 0;
    g_melee = 1;
    g_have25 = 0;
    s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 1003);
    CHECK(g_setWeaponType == 22 && g_giveCalls == 0);
    FreeTask(s);
    g_melee = 0;
    // 1000: fallen near -> 1100; far -> 907.
    g_subType = 1000;
    g_active208 = g_fall;
    g_isFalling = 1;
    s = f.t->ControlSubTask(Ped());
    CHECK(g_allocSizes.back() == 0x28);
    CHECK(g_setDownCalls == 1);
    FreeTask(s);
    SetPos(g_ped, 30.0f, 21.0f, 31.0f);
    s = f.t->ControlSubTask(Ped());
    CheckSeek(s, 3.0f);
    FreeTask(s);
    SetPos(g_ped, 11.0f, 21.0f, 31.0f);
    g_isFalling = 0;
    g_active208 = nullptr;
    // 1000: vehicle type 5, melee have25 -> switch + 1003.
    Put<int32>(g_vehicle, 0x734, 5);
    g_melee = 1;
    g_have25 = 1;
    s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 1003 && g_setWeaponType == 25);
    FreeTask(s);
    Put<int32>(g_vehicle, 0x734, 0);
    g_melee = 0;
    // 1000: not melee, not closest cop -> 1003.
    g_closestCop = 0;
    s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 1003);
    CHECK(g_closestWanted == g_wanted && g_closestNum == 2);
    FreeTask(s);
    // 1000: closest cop, vehicle 9 -> 703.
    g_closestCop = 1;
    Put<int32>(g_vehicle, 0x734, 9);
    s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 703);
    FreeTask(s);
    Put<int32>(g_vehicle, 0x734, 0);
    // 1000: leave task active -> keep.
    g_active704 = g_leave;
    CHECK(f.t->ControlSubTask(Ped()) == Sub());
    g_active704 = nullptr;
    // 1000: locked-door vehicle attempted -> keep.
    f.t->m_pVehicleAttemptedWithLockedDoor =
        reinterpret_cast<const CVehicle*>(g_vehicle);
    CHECK(f.t->ControlSubTask(Ped()) == Sub());
    f.t->m_pVehicleAttemptedWithLockedDoor = nullptr;
    // 1000: upside -> 1003; side -> 1003; neither -> 722.
    g_upside = 1;
    s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 1003);
    FreeTask(s);
    g_upside = 0;
    g_side = 1;
    s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 1003);
    FreeTask(s);
    g_side = 0;
    s = f.t->ControlSubTask(Ped());
    CHECK(g_ctorKind == 722);
    FreeTask(s);
    // Replace refused by MakeAbortable: keep subtask.
    g_upside = 1;
    g_abortable = false;
    CHECK(f.t->ControlSubTask(Ped()) == Sub());
    g_abortable = true;
    g_upside = 0;
    // Say: player target, wanted byte 1.
    g_isPlayer = 1;
    Put<uint8>(g_wanted, 0x18, 1);
    g_subType = 703; // keep path still says
    g_findWantedCalls = 0;
    CHECK(f.t->ControlSubTask(Ped()) == Sub());
    CHECK(g_sayCalls == 1 && g_sayPed == g_ped &&
          g_sayEvent == 199 && Near(g_sayVolume, 1.0f));
    CHECK(g_findWantedCalls == 1);
    // Wanted byte != 1: FindPlayerWanted called twice.
    Put<uint8>(g_wanted, 0x18, 2);
    g_sayCalls = 0;
    g_findWantedCalls = 0;
    CHECK(f.t->ControlSubTask(Ped()) == Sub());
    CHECK(g_sayCalls == 0 && g_findWantedCalls == 2);
}

} // namespace

int main() {
    TestCtorDtorClone();
    TestCreateSubTask();
    TestCreateFirst();
    TestCreateNext();
    TestControl();
    std::printf("test_task_complex_arrest_ped OK\n");
    return 0;
}
