// Host tests for CTaskSimpleEvasiveDive
// (source/game/Task/TaskSimpleEvasiveDive.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the out-of-line definition),
// base / not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: or
// vtable/typeinfo stubs for this class: malloc/free are real.
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleEvasiveDive.h"

namespace {
struct Raw {
    alignas(8) char b[0x800];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

Raw g_ped, g_clump, g_matrix, g_anim, g_vehicle, g_driver,
    g_inflictor, g_event, g_wanted;
void* g_eventVtable[3] = {nullptr, nullptr, nullptr};
int32 g_eventType = 9;
std::vector<std::size_t> g_allocSizes;
std::vector<int> g_order; // 1 register, 2 clean, 3 finish cb
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_registerCalls = 0, g_cleanCalls = 0;
void* g_registerEntity = nullptr, **g_registerRef = nullptr;
void* g_cleanEntity = nullptr, **g_cleanRef = nullptr;
int g_sayCalls = 0;
void* g_sayPed = nullptr;
uint16 g_sayEvent = 0;
uint32 g_sayArg = 0;
float g_sayVolume = 0;
uint8 g_sayA = 0, g_sayB = 0, g_sayC = 0;
int g_blendCalls = 0, g_blendGroup = -1, g_blendAnim = -1;
void* g_blendClump = nullptr;
float g_blendDelta = 0;
void* g_blendResult = nullptr;
int g_finishCbCalls = 0;
void* g_finishCbAnim = nullptr, *g_finishCbFn = nullptr,
      *g_finishCbData = nullptr;
int g_isPlayerCalls = 0;
const void* g_isPlayerArg = nullptr;
bool g_isPlayerResult = false;
int g_findWantedCalls = 0;
int32 g_findWantedArg = 0;
struct Crime {
    void* wanted;
    int32 type;
    const void* pos;
    unsigned long long id;
    bool dontCare;
};
std::vector<Crime> g_crimes;
int g_poolRefCalls = 0;
void* g_poolRefVehicle = nullptr;
int32 g_poolRefResult = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<char> g_save;

int32 FakeGetEventType(const void*) { return g_eventType; }

void ResetFakes() {
    g_allocSizes.clear();
    g_order.clear();
    g_crimes.clear();
    g_save.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_registerCalls = g_cleanCalls = 0;
    g_registerEntity = g_cleanEntity = nullptr;
    g_registerRef = g_cleanRef = nullptr;
    g_sayCalls = 0;
    g_sayPed = nullptr;
    g_sayEvent = 0;
    g_sayArg = 0;
    g_sayVolume = 0;
    g_sayA = g_sayB = g_sayC = 0;
    g_blendCalls = 0;
    g_blendGroup = g_blendAnim = -1;
    g_blendClump = nullptr;
    g_blendDelta = 0;
    g_blendResult = g_anim.b;
    g_finishCbCalls = 0;
    g_finishCbAnim = g_finishCbFn = g_finishCbData = nullptr;
    g_isPlayerCalls = 0;
    g_isPlayerArg = nullptr;
    g_isPlayerResult = false;
    g_findWantedCalls = 0;
    g_findWantedArg = 0;
    g_poolRefCalls = 0;
    g_poolRefVehicle = nullptr;
    g_poolRefResult = 0x1234;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = 0;
    g_eventType = 9;
    for (Raw* r : {&g_ped, &g_clump, &g_matrix, &g_anim,
                   &g_vehicle, &g_driver, &g_inflictor, &g_event,
                   &g_wanted})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x20, g_clump.b);   // clump sentinel
    Put<void*>(g_ped.b, 0x18, g_matrix.b);  // matrix sentinel
    Put<void*>(g_vehicle.b, 0x5A0, g_driver.b);
    g_eventVtable[2] =
        reinterpret_cast<void*>(&FakeGetEventType);
    Put<void*>(g_event.b, 0, g_eventVtable);
    Put<void*>(g_event.b, 0x18, g_inflictor.b);
    Put<uint8>(g_inflictor.b, 0x5A, 2);
    Put<int32>(g_event.b, 0x24, 49);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicle.b);
}
CEvent* Event() { return reinterpret_cast<CEvent*>(g_event.b); }
using Task = CTaskSimpleEvasiveDive;
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_order.push_back(1);
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubClean(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubClean(void* entity, void** ref) {
    ++g_cleanCalls;
    g_order.push_back(2);
    g_cleanEntity = entity;
    g_cleanRef = ref;
}
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                            void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                            void* data) {
    ++g_finishCbCalls;
    g_order.push_back(3);
    g_finishCbAnim = anim;
    g_finishCbFn = fn;
    g_finishCbData = data;
}
__attribute__((weak)) int16 StubSay(void* ped, uint16 event,
                                     uint32 arg, float volume,
                                     uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 StubSay(void* ped, uint16 event,
                                     uint32 arg, float volume,
                                     uint8 a, uint8 b, uint8 c) {
    ++g_sayCalls;
    g_sayPed = ped;
    g_sayEvent = event;
    g_sayArg = arg;
    g_sayVolume = volume;
    g_sayA = a;
    g_sayB = b;
    g_sayC = c;
    return 0;
}
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
__attribute__((weak)) void* StubBlend(void* clump, int32 group,
                                      int32 anim, float delta) {
    ++g_blendCalls;
    g_blendClump = clump;
    g_blendGroup = group;
    g_blendAnim = anim;
    g_blendDelta = delta;
    return g_blendResult;
}
__attribute__((weak)) bool StubIsPlayer(const void* ped)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) bool StubIsPlayer(const void* ped) {
    ++g_isPlayerCalls;
    g_isPlayerArg = ped;
    return g_isPlayerResult;
}
__attribute__((weak)) void StubRegisterCrime(
    void* wanted, int32 type, const void* pos,
    unsigned long long id, bool dontCare)
    asm("_ZN7CWanted25RegisterCrime_ImmediatelyE10eCrimeTypeRK7"
        "CVectoryb");
__attribute__((weak)) void StubRegisterCrime(
    void* wanted, int32 type, const void* pos,
    unsigned long long id, bool dontCare) {
    g_crimes.push_back({wanted, type, pos, id, dontCare});
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void StubDefaultCb(void*, void*) {}
void* StubFindWanted(int32 player) asm("_Z16FindPlayerWantedi");
void* StubFindWanted(int32 player) {
    ++g_findWantedCalls;
    g_findWantedArg = player;
    return g_wanted.b;
}
int32 StubPoolRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubPoolRef(void* vehicle) {
    ++g_poolRefCalls;
    g_poolRefVehicle = vehicle;
    return g_poolRefResult;
}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimpleTask(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize must dispatch GetTaskType virtually (3 calls) and
// take the ClassSerializeError path for a foreign type.
struct WrongType : Task {
    mutable int typeCalls = 0;
    WrongType() : Task(nullptr) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType, with and without a vehicle.
    ResetFakes();
    {
        Task* task = new Task(Vehicle());
        assert(task->GetTaskType() == 503);
        assert(task->m_pTargetVehicle == Vehicle());
        assert(!task->m_bIsFinished && task->m_pAnim == nullptr);
        assert(task->m_pParent == nullptr);
        for (int i = 0x19; i < 0x20; ++i)
            assert(Get<uint8>(task, i) == 0xAB); // untouched pad
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        assert(g_registerCalls == 1 &&
               g_registerEntity == g_vehicle.b &&
               g_registerRef == reinterpret_cast<void**>(
                                    &task->m_pTargetVehicle));
        // Clone copies only the vehicle.
        task->m_bIsFinished = true;
        task->m_pAnim = Anim();
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_pTargetVehicle == Vehicle());
        assert(!clone->m_bIsFinished && clone->m_pAnim == nullptr);
        assert(Get<uint8>(clone, 0x19) == 0xAB);
        assert(g_registerCalls == 2);
        delete clone;
        assert(g_deleteCalls == 1 && g_cleanCalls == 1);
        task->m_pAnim = nullptr; // keep dtor quiet below
        delete task;
        assert(g_deleteCalls == 2 && g_cleanCalls == 2);
        assert(g_finishCbCalls == 0);
    }
    ResetFakes();
    {
        Task task(nullptr);
        assert(task.m_pTargetVehicle == nullptr);
        assert(g_registerCalls == 0);
    }
    assert(g_cleanCalls == 0 && g_baseDtorCalls == 1);

    // Dtor: vehicle cleanup before the default finish callback,
    // m_pAnim not nulled (quirk).
    ResetFakes();
    {
        alignas(Task) char buf[sizeof(Task)];
        Task* task = ::new (buf) Task(Vehicle());
        task->m_pAnim = Anim();
        g_order.clear();
        task->~Task();
        assert((g_order == std::vector<int>{2, 3}));
        assert(g_cleanEntity == g_vehicle.b &&
               g_cleanRef == reinterpret_cast<void**>(
                                 &task->m_pTargetVehicle));
        assert(g_finishCbAnim == g_anim.b &&
               g_finishCbFn ==
                   reinterpret_cast<void*>(&StubDefaultCb) &&
               g_finishCbData == nullptr);
        assert(task->m_pAnim == Anim()); // quirk: not nulled
        assert(g_baseDtorCalls == 1);
    }

    // MakeAbortable priority 2: blend delta only, always true,
    // callback/m_pAnim untouched (quirk), event ignored.
    ResetFakes();
    {
        Task task(nullptr);
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 8.0f);
        assert(task.MakeAbortable(nullptr, 2, Event()));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(task.m_pAnim == Anim() && g_finishCbCalls == 0);
        task.m_pAnim = nullptr;
    }
    // Other priorities: only the type-9 / inflictor-type-2 /
    // weapon 49-or-50 combination aborts.
    for (int32 priority : {0, 1, 3, -1}) {
        ResetFakes();
        Task task(nullptr);
        assert(!task.MakeAbortable(Ped(), priority, nullptr));
        for (int32 weapon : {48, 49, 50, 51}) {
            Put<int32>(g_event.b, 0x24, weapon);
            assert(task.MakeAbortable(Ped(), priority, Event()) ==
                   (weapon == 49 || weapon == 50));
        }
        Put<int32>(g_event.b, 0x24, 49);
        g_eventType = 8;
        assert(!task.MakeAbortable(Ped(), priority, Event()));
        g_eventType = 9;
        Put<void*>(g_event.b, 0x18, nullptr);
        assert(!task.MakeAbortable(Ped(), priority, Event()));
        Put<void*>(g_event.b, 0x18, g_inflictor.b);
        for (uint8 bits : {uint8(0), uint8(1), uint8(2), uint8(3),
                           uint8(0x0A), uint8(0xFA)}) {
            Put<uint8>(g_inflictor.b, 0x5A, bits);
            assert(task.MakeAbortable(Ped(), priority, Event()) ==
                   ((bits & 7) == 2));
        }
    }

    // StartAnim without the crime gate: Say, blend, callback.
    ResetFakes();
    {
        Task task(Vehicle());
        Put<int32>(g_ped.b, 0x720, 5); // ped type != 6
        task.StartAnim(Ped());
        assert(g_sayCalls == 1 && g_sayPed == g_ped.b &&
               g_sayEvent == 0x4A && g_sayArg == 0 &&
               g_sayVolume == 1.0f && g_sayA == 0 && g_sayB == 0 &&
               g_sayC == 0);
        assert(g_blendCalls == 1 && g_blendClump == g_clump.b &&
               g_blendGroup == 0 && g_blendAnim == 0x7F &&
               g_blendDelta == 8.0f);
        assert(task.m_pAnim == Anim());
        assert(g_finishCbCalls == 1 &&
               g_finishCbAnim == g_anim.b &&
               g_finishCbFn == reinterpret_cast<void*>(
                                   &Task::FinishAnimEvasiveDiveCB) &&
               g_finishCbData == &task);
        assert(g_isPlayerCalls == 0 && g_crimes.empty());
        task.m_pAnim = nullptr;
    }
    // Crime gate: each condition is required.
    for (int gate = 0; gate < 4; ++gate) {
        ResetFakes();
        Task task(gate == 0 ? nullptr : Vehicle());
        Put<int32>(g_ped.b, 0x720, gate == 1 ? 5 : 6);
        if (gate == 2)
            Put<void*>(g_vehicle.b, 0x5A0, nullptr);
        g_isPlayerResult = gate != 3;
        task.StartAnim(Ped());
        assert(g_crimes.empty());
        assert(g_findWantedCalls == 0);
        task.m_pAnim = nullptr;
    }
    // Gate open: crimes 8 then 9, wanted re-fetched each time,
    // position from the matrix, ped pointer as crime id.
    ResetFakes();
    {
        Task task(Vehicle());
        Put<int32>(g_ped.b, 0x720, 6);
        g_isPlayerResult = true;
        task.StartAnim(Ped());
        assert(g_isPlayerCalls == 1 && g_isPlayerArg == g_driver.b);
        assert(g_findWantedCalls == 2 && g_findWantedArg == -1);
        assert(g_crimes.size() == 2);
        assert(g_crimes[0].type == 8 && g_crimes[1].type == 9);
        for (const Crime& crime : g_crimes) {
            assert(crime.wanted == g_wanted.b);
            assert(crime.pos == g_matrix.b + 0x30);
            assert(crime.id ==
                   static_cast<unsigned long long>(
                       reinterpret_cast<std::uintptr_t>(g_ped.b)));
            assert(!crime.dontCare);
        }
        task.m_pAnim = nullptr;
    }
    // No matrix: position falls back to ped+0x8.
    ResetFakes();
    {
        Task task(Vehicle());
        Put<int32>(g_ped.b, 0x720, 6);
        Put<void*>(g_ped.b, 0x18, nullptr);
        g_isPlayerResult = true;
        task.StartAnim(Ped());
        assert(g_crimes.size() == 2);
        assert(g_crimes[0].pos == g_ped.b + 0x8);
        assert(g_crimes[1].pos == g_ped.b + 0x8);
        task.m_pAnim = nullptr;
    }
    // Blend failure: callback still installed on nullptr (quirk).
    ResetFakes();
    {
        Task task(nullptr);
        g_blendResult = nullptr;
        task.StartAnim(Ped());
        assert(task.m_pAnim == nullptr);
        assert(g_finishCbCalls == 1 && g_finishCbAnim == nullptr &&
               g_finishCbData == &task);
    }

    // ProcessPed: finished / anim present / starts anim, then
    // the finish callback flips it to finished.
    ResetFakes();
    {
        Task task(nullptr);
        assert(!task.ProcessPed(Ped())); // starts anim
        assert(g_blendCalls == 1 && task.m_pAnim == Anim());
        assert(!task.ProcessPed(Ped())); // anim present
        assert(g_blendCalls == 1);
        using Cb = void (*)(CAnimBlendAssociation*, void*);
        reinterpret_cast<Cb>(g_finishCbFn)(Anim(), g_finishCbData);
        assert(task.m_pAnim == nullptr && task.m_bIsFinished);
        assert(task.ProcessPed(Ped())); // finished
        assert(g_blendCalls == 1);
    }
    // FinishAnimEvasiveDiveCB ignores its anim argument.
    ResetFakes();
    {
        Task task(nullptr);
        task.m_pAnim = Anim();
        Task::FinishAnimEvasiveDiveCB(nullptr, &task);
        assert(task.m_pAnim == nullptr && task.m_bIsFinished);
    }

    // Serialize, with and without fence: type int + vehicle ref
    // (or -1 without a vehicle).
    for (uint8 fence : {uint8(0), uint8(1)}) {
        ResetFakes();
        Task task(Vehicle());
        useDataFence = fence;
        task.Serialize();
        assert(g_fenceCalls == (fence ? 2 : 0));
        assert(g_poolRefCalls == 1 &&
               g_poolRefVehicle == g_vehicle.b);
        assert(g_save.size() == 8);
        int32 savedType, savedRef;
        std::memcpy(&savedType, g_save.data(), 4);
        std::memcpy(&savedRef, g_save.data() + 4, 4);
        assert(savedType == 503 && savedRef == 0x1234);
        useDataFence = 0;
    }
    ResetFakes();
    {
        Task task(nullptr);
        task.Serialize();
        assert(g_poolRefCalls == 0);
        assert(g_save.size() == 8);
        int32 savedRef;
        std::memcpy(&savedRef, g_save.data() + 4, 4);
        assert(savedRef == -1);
    }
    // Foreign type: virtual dispatch, error path, nothing else.
    ResetFakes();
    {
        WrongType task;
        task.Serialize();
        assert(task.typeCalls == 3);
        assert(g_serializeErrors == 1 && g_errorExpected == 503 &&
               g_errorActual == 999);
        assert(g_save.size() == 4);
        int32 savedType;
        std::memcpy(&savedType, g_save.data(), 4);
        assert(savedType == 999);
        assert(g_poolRefCalls == 0);
    }

    std::printf("test_task_simple_evasive_dive OK\n");
    return 0;
}
