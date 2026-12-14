// Host tests for CTaskComplexBeInCouple
// (source/game/Task/TaskComplexBeInCouple.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// the base-class / not-yet-reversed ones are strong and live
// only here. No libc/libm/std::/global new/delete or vtable
// stubs (inline-constructed subtask vtables are weak externs
// in the .cpp and stay null here, so those vtable pointers
// read as 0x10); the base typeinfo is provided like the
// other task tests. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not the device.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexBeInCouple.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
#define CHECK_F(a, b) \
    Check(std::fabs((a) - (b)) < 1e-5f, #a, __LINE__)

struct Raw {
    alignas(8) char b[0x1000];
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

Raw g_ped, g_partnerPed, g_pedIntel, g_partnerIntel, g_matrix,
    g_sub, g_walk, g_wait, g_event;
void* g_eventVtable[16];
int g_eventType = 9;
uint8 g_eventSlot10 = 1;
int g_eventTypeCalls = 0;
uint8 FakeSlot10(const void*) { return g_eventSlot10; }
int32 FakeSlot2(const void*) {
    ++g_eventTypeCalls;
    return g_eventType;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
uint8 g_alive = 1;
void* g_partnerTask = nullptr;
void* g_ownTask = nullptr;
void* g_partnerActive = nullptr;
void* g_walkTask = nullptr;
void* g_waitTask = nullptr;
int g_findTypeCalls = 0, g_findActiveCalls = 0;
int g_eventAddCalls = 0;
void* g_eventGroup = nullptr;
uint8 g_eventFlagAtAdd = 0xFF;
int g_wanderCalls = 0, g_wanderMove = -1, g_wanderDir = -1;
bool g_wanderSensibly = false;
float g_wanderRadius = 0;
uint8 g_armPointing[2] = {0, 0};
int g_isArmCalls = 0, g_abortArmCalls = 0;
int g_abortArmLast = -1, g_abortArmBlend = -1;
int g_pointArmCalls = 0, g_pointArmArm = -1;
int g_pointArmBone = 0, g_pointArmBlend = -1;
float g_pointArmSpeed = 0, g_pointArmDist = 0;
float g_pointArmMid[3] = {0, 0, 0};
char g_pointArmName[64] = {};
uint8 g_lookingPed = 1, g_lookingPartner = 1;
int g_lookAtCalls = 0, g_lookAtDuration = -1, g_lookAtBone = -1;
int g_lookAtBlend = -1, g_lookAtPriority = -1;
uint8 g_lookAtKeep = 0xFF, g_lookAtForce = 0xFF;
float g_lookAtSpeed = 0;
void* g_lookAtPed = nullptr;
void* g_lookAtEntity = nullptr;
char g_lookAtName[64] = {};

void SetPartnerPos(float x, float y, float z) {
    Put<void*>(g_partnerPed.b, 0x18, g_matrix.b);
    Put<float>(g_matrix.b, 0x0, 1.0f); // right vector
    Put<float>(g_matrix.b, 0x4, 0.0f);
    Put<float>(g_matrix.b, 0x8, 0.0f);
    Put<float>(g_matrix.b, 0x30, x);
    Put<float>(g_matrix.b, 0x34, y);
    Put<float>(g_matrix.b, 0x38, z);
}
void SetPedPos(float x, float y, float z) {
    Put<void*>(g_ped.b, 0x18, nullptr);
    Put<float>(g_ped.b, 0x8, x);
    Put<float>(g_ped.b, 0xC, y);
    Put<float>(g_ped.b, 0x10, z);
}

void Reset() {
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_alive = 1;
    g_partnerTask = nullptr;
    g_ownTask = g_sub.b;
    g_partnerActive = g_sub.b;
    g_walkTask = nullptr;
    g_waitTask = nullptr;
    g_findTypeCalls = g_findActiveCalls = 0;
    g_eventAddCalls = 0;
    g_eventType = 9;
    g_eventSlot10 = 1;
    g_eventTypeCalls = 0;
    g_wanderCalls = 0;
    g_armPointing[0] = g_armPointing[1] = 0;
    g_isArmCalls = g_abortArmCalls = 0;
    g_pointArmCalls = 0;
    g_lookingPed = g_lookingPartner = 1;
    g_lookAtCalls = 0;
    for (Raw* r : {&g_ped, &g_partnerPed, &g_pedIntel,
                   &g_partnerIntel, &g_matrix, &g_walk, &g_wait,
                   &g_event})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x538, g_pedIntel.b);
    Put<void*>(g_partnerPed.b, 0x538, g_partnerIntel.b);
    SetPedPos(0, 0, 0);
    SetPartnerPos(1, 0, 0);
    Put<void*>(g_event.b, 0, g_eventVtable);
    Put<uint8>(g_event.b, 0xD, 0x5A);
}
} // namespace

// --- globals ---------------------------------------------------
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
char ikChainMan[64] asm("g_ikChainMan");
float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;

// --- weak stubs (already reversed) ------------------------------
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) uint8 StubIsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) uint8 StubIsAlive(const void*) {
    return g_alive;
}
__attribute__((weak)) void* StubFindType(const void* intel,
                                         int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
__attribute__((weak)) void* StubFindType(const void* intel,
                                         int32 type) {
    ++g_findTypeCalls;
    if (intel == g_partnerIntel.b && type == 1215)
        return g_partnerTask;
    if (intel == g_pedIntel.b && type == 1208)
        return g_walkTask;
    if (intel == g_pedIntel.b && type == 1213)
        return g_waitTask;
    return nullptr;
}
__attribute__((weak)) void* StubFindActive(const void* manager,
                                           int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* StubFindActive(const void* manager,
                                           int32 type) {
    ++g_findActiveCalls;
    CHECK(type == 1215);
    if (manager == g_pedIntel.b + 8)
        return g_ownTask;
    if (manager == g_partnerIntel.b + 8)
        return g_partnerActive;
    return nullptr;
}
__attribute__((weak)) void StubEventAdd(void* group,
                                        const void* event, bool)
    asm("_ZN11CEventGroup3AddER6CEventb");
__attribute__((weak)) void StubEventAdd(void* group,
                                        const void* event, bool) {
    ++g_eventAddCalls;
    g_eventGroup = group;
    g_eventFlagAtAdd = Get<uint8>(event, 0xD);
}
__attribute__((weak)) void StubWanderCtor(void* self, int32 move,
                                          uint8 dir, bool sensibly,
                                          float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWanderCtor(void* self, int32 move,
                                          uint8 dir, bool sensibly,
                                          float radius) {
    ++g_wanderCalls;
    g_wanderMove = move;
    g_wanderDir = dir;
    g_wanderSensibly = sensibly;
    g_wanderRadius = radius;
    std::memset(self, 0xCC, 0x48);
}
__attribute__((weak)) uint8 StubIsArm(void*, int32 arm, void*)
    asm("_ZN16IKChainManager_c13IsArmPointingEiP4CPed");
__attribute__((weak)) uint8 StubIsArm(void*, int32 arm, void*) {
    ++g_isArmCalls;
    return g_armPointing[arm];
}
__attribute__((weak)) void StubAbortArm(void*, int32 arm, void*,
                                        int32 blend)
    asm("_ZN16IKChainManager_c13AbortPointArmEiP4CPedi");
__attribute__((weak)) void StubAbortArm(void*, int32 arm, void*,
                                        int32 blend) {
    ++g_abortArmCalls;
    g_abortArmLast = arm;
    g_abortArmBlend = blend;
}
__attribute__((weak)) void StubPointArm(void*, char* name,
                                        int32 arm, void*, void*,
                                        int32 bone, float* offset,
                                        float speed, int32 blend,
                                        float dist)
    asm("_ZN16IKChainManager_c8PointArmEPciP4CPedP7CEntityiP5RwV3dfif");
__attribute__((weak)) void StubPointArm(void*, char* name,
                                        int32 arm, void*, void*,
                                        int32 bone, float* offset,
                                        float speed, int32 blend,
                                        float dist) {
    ++g_pointArmCalls;
    std::strncpy(g_pointArmName, name, sizeof(g_pointArmName) - 1);
    g_pointArmArm = arm;
    g_pointArmBone = bone;
    g_pointArmSpeed = speed;
    g_pointArmBlend = blend;
    g_pointArmDist = dist;
    std::memcpy(g_pointArmMid, offset, sizeof(g_pointArmMid));
}
__attribute__((weak)) uint8 StubIsLooking(void*, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) uint8 StubIsLooking(void*, void* ped) {
    return ped == g_partnerPed.b ? g_lookingPartner
                                 : g_lookingPed;
}
__attribute__((weak)) void StubLookAt(void*, char* name, void* ped,
                                      void* entity, int32 duration,
                                      int32 bone, void*,
                                      uint8 keep, float speed,
                                      int32 blend, int32 priority,
                                      uint8 force)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");
__attribute__((weak)) void StubLookAt(void*, char* name, void* ped,
                                      void* entity, int32 duration,
                                      int32 bone, void*,
                                      uint8 keep, float speed,
                                      int32 blend, int32 priority,
                                      uint8 force) {
    ++g_lookAtCalls;
    std::strncpy(g_lookAtName, name, sizeof(g_lookAtName) - 1);
    g_lookAtPed = ped;
    g_lookAtEntity = entity;
    g_lookAtDuration = duration;
    g_lookAtBone = bone;
    g_lookAtKeep = keep;
    g_lookAtSpeed = speed;
    g_lookAtBlend = blend;
    g_lookAtPriority = priority;
    g_lookAtForce = force;
}

// --- strong stubs (base / not reversed yet) ---------------------
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xCC, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void*, void*) asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void*, void*) {}
bool StubComplexAbort(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbort(void*, void*, int32, const void*) {
    return false;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}

int main() {
    for (auto& slot : g_eventVtable)
        slot = nullptr;
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeSlot2);
    g_eventVtable[10] = reinterpret_cast<void*>(&FakeSlot10);
    CPed* ped = reinterpret_cast<CPed*>(g_ped.b);
    CPed* partnerPed = reinterpret_cast<CPed*>(g_partnerPed.b);
    CTask* sub = reinterpret_cast<CTask*>(g_sub.b);
    const CEvent* event = reinterpret_cast<const CEvent*>(g_event.b);

    // --- ctor / dtor / Clone ------------------------------------
    Reset();
    alignas(8) char buf[sizeof(CTaskComplexBeInCouple)];
    for (std::size_t i = 0; i < sizeof(buf); ++i)
        static_cast<volatile char*>(buf)[i] =
            static_cast<char>(0xAA);
    auto* task = ::new (buf) CTaskComplexBeInCouple(
        partnerPed, 1, 1, 0, 10.0f);
    CHECK(task->m_pPed == partnerPed);
    CHECK(task->m_isLeader == 1 && task->m_holdHands == 1);
    CHECK(task->m_lookAtEachOther == 0);
    CHECK_F(task->m_giveUpDist, 10.0f);
    CHECK(task->m_prevSide == 0);
    // Untouched by the original ctor (quirk).
    CHECK(Get<uint32>(task, 0x18) == 0xAAAAAAAAu);
    CHECK(Get<uint8>(task, 0x2B) == 0xAA);
    CHECK(Get<uint8>(task, 0x31) == 0xAA);
    CHECK(g_registerCalls == 1);
    CHECK(g_registerEntity == g_partnerPed.b);
    CHECK(g_registerRef ==
          reinterpret_cast<void**>(&task->m_pPed));
    CHECK(task->GetTaskType() == 1215);

    task->m_prevSide = 2;
    CTask* cloneBase = task->Clone();
    auto* clone = static_cast<CTaskComplexBeInCouple*>(cloneBase);
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
    CHECK(clone->m_pPed == partnerPed && clone->m_isLeader == 1);
    CHECK(clone->m_holdHands == 1 && clone->m_lookAtEachOther == 0);
    CHECK_F(clone->m_giveUpDist, 10.0f);
    CHECK(clone->m_prevSide == 0); // reset, not copied (quirk)
    CHECK(Get<uint32>(clone, 0x18) == 0xCCCCCCCCu);
    CHECK(g_registerCalls == 2);
    delete clone;
    CHECK(g_cleanupCalls == 1);
    task->~CTaskComplexBeInCouple();
    CHECK(g_cleanupCalls == 2);

    Reset();
    CTaskComplexBeInCouple lone(nullptr, 0, 0, 0, 5.0f);
    CHECK(g_registerCalls == 0);
    CHECK(lone.CreateNextSubTask(ped) == nullptr);
    CHECK(g_isArmCalls == 2); // AbortArmIK still runs

    // --- AbortArmIK / MakeAbortable -----------------------------
    Reset();
    CTaskComplexBeInCouple self(partnerPed, 1, 1, 1, 10.0f);
    g_armPointing[0] = 1;
    g_armPointing[1] = 0;
    self.AbortArmIK(ped);
    CHECK(g_abortArmCalls == 1 && g_abortArmLast == 0);
    CHECK(g_abortArmBlend == 250);

    Reset();
    CHECK(self.MakeAbortable(ped, 2, nullptr));
    CHECK(g_eventAddCalls == 0 && g_isArmCalls == 2);
    for (int type : {9, 31, 15}) {
        Reset();
        g_eventType = type;
        CHECK(self.MakeAbortable(ped, 0, event));
        CHECK(g_eventAddCalls == 1);
        CHECK(g_eventGroup == g_partnerIntel.b + 0xC8);
        CHECK(g_eventFlagAtAdd == 0); // cleared during Add
        CHECK(Get<uint8>(g_event.b, 0xD) == 0x5A); // restored
    }
    Reset();
    g_eventType = 15;
    self.MakeAbortable(ped, 0, event);
    CHECK(g_eventTypeCalls == 3); // re-queried per comparison
    Reset();
    g_eventType = 7;
    CHECK(self.MakeAbortable(ped, 0, event));
    CHECK(g_eventAddCalls == 0);
    CHECK(Get<uint8>(g_event.b, 0xD) == 0x5A);
    Reset();
    g_eventSlot10 = 0;
    CHECK(self.MakeAbortable(ped, 0, event));
    CHECK(g_eventAddCalls == 0 && g_eventTypeCalls == 0);

    // --- CreateNextSubTask: leader wander / follower walk -------
    Reset();
    std::srand(42);
    CTask* wander = self.CreateNextSubTask(ped);
    CHECK(wander != nullptr);
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x48);
    CHECK(g_wanderCalls == 1 && g_wanderMove == 4);
    CHECK(g_wanderDir >= 0 && g_wanderDir <= 7);
    CHECK(g_wanderSensibly);
    CHECK_F(g_wanderRadius, 0.5f);
    CHECK(Get<int16>(wander, 0x3C) == 0);
    CHECK(Get<void*>(wander, 0x34) == nullptr);
    CHECK(Get<int32>(wander, 0x40) == 0);
    CHECK(Get<void*>(wander, 0) ==
          reinterpret_cast<void*>(0x10)); // weak vtable null
    std::free(wander);

    Reset();
    CTaskComplexBeInCouple follower(partnerPed, 0, 1, 1, 7.5f);
    CTask* walk = follower.CreateNextSubTask(ped);
    CHECK(walk != nullptr);
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
    CHECK(Get<void*>(walk, 0x18) == g_partnerPed.b);
    CHECK_F(Get<float>(walk, 0x20), 7.5f);
    CHECK(Get<void*>(walk, 0x24) == nullptr);
    CHECK(Get<int32>(walk, 0x2C) == 0);
    CHECK(g_registerRef ==
          reinterpret_cast<void**>(
              static_cast<char*>(static_cast<void*>(walk)) +
              0x18));
    std::free(walk);

    Reset();
    CTask* first = follower.CreateFirstSubTask(ped);
    CHECK(first != nullptr && g_allocSizes[0] == 0x30);
    std::free(first);

    // --- GetPartnerSide ------------------------------------------
    Reset();
    SetPartnerPos(0, 0, 0);
    SetPedPos(5, 0, 0);
    CHECK(self.GetPartnerSide(ped) == 1); // SIDE_RIGHT
    SetPedPos(-5, 0, 0);
    CHECK(self.GetPartnerSide(ped) == 2); // SIDE_LEFT
    SetPedPos(0, 0, 0);
    CHECK(self.GetPartnerSide(ped) == 1); // never SIDE_NONE

    // --- ControlSubTask: invalid pair ----------------------------
    auto setupPair = [&](CTaskComplexBeInCouple& mine,
                         CTaskComplexBeInCouple& theirs) {
        Reset();
        mine.m_pSubTask = sub;
        theirs.m_pPed = ped;
        g_partnerTask = &theirs;
    };
    CTaskComplexBeInCouple leader(partnerPed, 1, 1, 1, 10.0f);
    CTaskComplexBeInCouple otherFollower(ped, 0, 1, 1, 10.0f);
    CTaskComplexBeInCouple otherLeader(ped, 1, 1, 1, 10.0f);

    setupPair(leader, otherFollower);
    g_alive = 0;
    CHECK(leader.ControlSubTask(ped) == nullptr);
    CHECK(g_isArmCalls == 2);
    setupPair(leader, otherFollower);
    g_partnerTask = nullptr;
    CHECK(leader.ControlSubTask(ped) == nullptr);
    setupPair(leader, otherLeader); // both leader
    CHECK(leader.ControlSubTask(ped) == nullptr);
    setupPair(follower, otherFollower); // both follower
    CHECK(follower.ControlSubTask(ped) == nullptr);
    setupPair(leader, otherFollower);
    otherFollower.m_pPed = partnerPed; // points elsewhere
    CHECK(leader.ControlSubTask(ped) == nullptr);
    setupPair(leader, otherFollower);
    leader.m_pPed = nullptr;
    CHECK(leader.ControlSubTask(ped) == nullptr);
    leader.m_pPed = partnerPed;

    // --- ControlSubTask: follower holds hands --------------------
    setupPair(follower, otherLeader);
    follower.m_prevSide = 0;
    g_walkTask = g_walk.b;
    Put<float>(g_walk.b, 0x24, 9.0f);
    Put<int32>(g_walk.b, 0x28, 9);
    Put<int32>(g_walk.b, 0x2C, 9);
    // Partner at x=1, ped at x=0: diff=-1, side LEFT, dist2=1.
    CHECK(follower.ControlSubTask(ped) == sub);
    CHECK_F(Get<float>(g_walk.b, 0x24), -1.05f);
    CHECK(Get<int32>(g_walk.b, 0x28) == 0);
    CHECK(Get<int32>(g_walk.b, 0x2C) == 0);
    CHECK(g_pointArmCalls == 1 && g_pointArmArm == 0);
    CHECK(std::strcmp(g_pointArmName,
                      "CTaskComplexBeInCouple") == 0);
    CHECK(g_pointArmBone == -1 && g_pointArmBlend == 250);
    CHECK_F(g_pointArmSpeed, 0.5f);
    CHECK_F(g_pointArmDist, 30.0f);
    CHECK_F(g_pointArmMid[0], 0.5f);
    CHECK_F(g_pointArmMid[1], 0.0f);
    CHECK(follower.m_prevSide == 2);
    CHECK(g_abortArmCalls == 0); // arms not pointing
    int armCallsBefore = g_isArmCalls;
    CHECK(follower.ControlSubTask(ped) == sub);
    CHECK(g_pointArmCalls == 2);
    CHECK(g_isArmCalls == armCallsBefore); // same side: no abort

    // Active-task check happens after the walk write (quirk).
    setupPair(follower, otherLeader);
    g_walkTask = g_walk.b;
    g_ownTask = nullptr;
    CHECK(follower.ControlSubTask(ped) == nullptr);
    CHECK_F(Get<float>(g_walk.b, 0x24), -1.05f);

    // Past give-up distance.
    setupPair(follower, otherLeader);
    follower.m_giveUpDist = 0.5f;
    CHECK(follower.ControlSubTask(ped) == nullptr);
    follower.m_giveUpDist = 10.0f;

    // Too far to hold hands (dist2=2.56) but within give-up.
    setupPair(leader, otherFollower);
    SetPartnerPos(1.6f, 0, 0);
    g_armPointing[0] = g_armPointing[1] = 1;
    CHECK(leader.ControlSubTask(ped) == sub);
    CHECK(g_pointArmCalls == 0);
    CHECK(g_abortArmCalls == 2);

    // --- ControlSubTask: leader waits ----------------------------
    setupPair(leader, otherFollower);
    SetPartnerPos(3, 0, 0); // dist2=9 > 4
    g_waitTask = nullptr;
    CTask* wait = leader.ControlSubTask(ped);
    CHECK(wait != nullptr);
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
    CHECK(Get<void*>(wait, 0x18) == g_partnerPed.b);
    CHECK_F(Get<float>(wait, 0x20), 0.75f);
    CHECK(Get<int32>(wait, 0x24) == 20000);
    CHECK(Get<uint8>(wait, 0x28) == 0);
    CHECK(Get<void*>(wait, 0x2C) == nullptr);
    CHECK(Get<int16>(wait, 0x34) == 0);
    std::free(wait);

    setupPair(leader, otherFollower);
    SetPartnerPos(3, 0, 0);
    g_waitTask = g_wait.b;
    leader.m_holdHands = 0;
    leader.m_lookAtEachOther = 0;
    CHECK(leader.ControlSubTask(ped) == sub);
    leader.m_holdHands = 1;
    leader.m_lookAtEachOther = 1;

    // --- ControlSubTask: look at each other ----------------------
    setupPair(leader, otherFollower);
    leader.m_holdHands = 0;
    g_lookingPed = 1;
    g_lookingPartner = 1;
    CHECK(leader.ControlSubTask(ped) == sub);
    CHECK(g_lookAtCalls == 0);

    // Find a seed whose first rand() clears the >=81 gate,
    // then replay it into ControlSubTask.
    unsigned seed = 0;
    for (unsigned s = 1; s < 100000; ++s) {
        std::srand(s);
        float frac = static_cast<float>(std::rand() & 0xFFFF) /
                     65536.0f;
        if (static_cast<int>(frac * 100.0f) >= 81) {
            seed = s;
            break;
        }
    }
    CHECK(seed != 0);
    setupPair(leader, otherFollower);
    leader.m_holdHands = 0;
    g_lookingPed = 0;
    g_lookingPartner = 1;
    std::srand(seed);
    CHECK(leader.ControlSubTask(ped) == sub);
    CHECK(g_lookAtCalls == 1);
    CHECK(std::strcmp(g_lookAtName, "TaskBeInCouple") == 0);
    CHECK(g_lookAtPed == g_ped.b);
    CHECK(g_lookAtEntity == g_partnerPed.b);
    CHECK(g_lookAtDuration >= 2000 && g_lookAtDuration < 4000);
    CHECK(g_lookAtBone == 5 && g_lookAtKeep == 0);
    CHECK_F(g_lookAtSpeed, 0.25f);
    CHECK(g_lookAtBlend == 500 && g_lookAtPriority == 3);
    CHECK(g_lookAtForce == 0);
    leader.m_holdHands = 1;

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures ? 1 : 0;
}
