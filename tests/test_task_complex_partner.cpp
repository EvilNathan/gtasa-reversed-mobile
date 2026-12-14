// Host tests for CTaskComplexPartner
// (source/game/Task/TaskComplexPartner.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the definition), the rest are
// strong and live only here. No libc/libm/std::/global
// new/delete or vtable stubs (the inline-constructed
// WanderStandard vtable is a weak extern in the .cpp and
// stays null here, so that vtable pointer reads as 0x10);
// the base class typeinfo is provided like the other task
// tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexPartner.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
#define CHECK_F(a, b) Check(std::fabs((a) - (b)) < 1e-5f, #a, __LINE__)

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
    g_sub, g_wanderTask;
void* g_subVtable[16];
void* g_wanderVtable[16];
int g_subType = 203;
bool g_subAbort = true;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void*, int32, const void*) {
    return g_subAbort;
}
int g_wanderType = 0;
int32 FakeWanderType(const void*) { return g_wanderType; }

std::vector<std::size_t> g_allocSizes;
void* g_lastAlloc = nullptr;
void* g_wanderAlloc = nullptr;
int g_registerCalls = 0, g_cleanupCalls = 0, g_findCalls = 0;
int g_setTaskCalls = 0, g_standStillCalls = 0, g_goToCalls = 0;
int g_turnCalls = 0, g_wanderCalls = 0, g_scanTimeCalls = 0;
int g_handSignalCalls = 0, g_dropCalls = 0, g_conversationCalls = 0;
int g_ikLookingCalls = 0, g_ikAbortCalls = 0;
int g_blockIndexCalls = 0, g_addRefCalls = 0, g_removeRefCalls = 0;
int g_requestModelCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_findManager = nullptr;
int32 g_findType = -1;
void* g_partnerTask = nullptr;
int32 g_standStillTime = -1, g_goToMove = -1, g_wanderDir = -1;
float g_goToRadius = 0, g_turnA = 0, g_turnB = 0;
CVector g_goToTarget;
void* g_turnEntity = nullptr;
int32 g_scanTime = -1, g_setTaskType = -1, g_heading = 77;
float g_headingX = 0, g_headingY = 0;
uint8 g_conversation = 1, g_looking = 1;
int32 g_blockIndex = 3, g_requestedModel = -1, g_requestedFlags = -1;
const char* g_blockName = nullptr;

struct TestPartner : CTaskComplexPartner {
    TestPartner(char* id, CPed* partner, uint8 leader, float meet,
                uint8 fine, int32 loops, CVector target)
        : CTaskComplexPartner(id, partner, leader, meet, fine,
                              loops, target) {}
    using CTask::operator new;
    static void* operator new(std::size_t, void* p) { return p; }
    CTask* Clone() const override { return nullptr; }
    CTask* GetPartnerSequence() override {
        ++seqCalls;
        return seqTask;
    }
    // No NSDMI: it would make the compiler zero the whole
    // object and hide the ctor's untouched fields.
    int seqCalls;
    CTask* seqTask;
    char extra[16]; // covers Chat bytes at +0x86..+0x88
};

void SetPos(Raw& ped, float x, float y, float z) {
    Put<void*>(ped.b, 0x18, nullptr);
    Put<float>(ped.b, 0x8, x);
    Put<float>(ped.b, 0xC, y);
    Put<float>(ped.b, 0x10, z);
}

void Reset() {
    g_allocSizes.clear();
    g_lastAlloc = nullptr;
    g_registerCalls = g_cleanupCalls = g_findCalls = 0;
    g_setTaskCalls = g_standStillCalls = g_goToCalls = 0;
    g_turnCalls = g_wanderCalls = g_scanTimeCalls = 0;
    g_handSignalCalls = g_dropCalls = g_conversationCalls = 0;
    g_ikLookingCalls = g_ikAbortCalls = 0;
    g_blockIndexCalls = g_addRefCalls = g_removeRefCalls = 0;
    g_requestModelCalls = 0;
    g_partnerTask = nullptr;
    g_subType = 203;
    g_subAbort = true;
    g_wanderType = 0;
    g_conversation = 1;
    g_looking = 1;
    g_blockIndex = 3;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_partnerPed.b, 0, sizeof(g_partnerPed.b));
    std::memset(g_pedIntel.b, 0, sizeof(g_pedIntel.b));
    std::memset(g_partnerIntel.b, 0, sizeof(g_partnerIntel.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    Put<void*>(g_ped.b, 0x538, g_pedIntel.b);
    Put<void*>(g_partnerPed.b, 0x538, g_partnerIntel.b);
    SetPos(g_ped, 0, 0, 0);
    SetPos(g_partnerPed, 10, 0, 0);
}
} // namespace

// --- globals ---------------------------------------------------
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
        0.25f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.5f;
float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE") = 0.5f;
int32 wanderScanFreeTime
    asm("_ZN26CTaskComplexWanderStandard16ms_iScanFreeTimeE") = 100;
int32 timeInMilliseconds asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    1000;
__attribute__((weak)) char animBlocks[0x20 * 8]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");
char ikChainMan[64] asm("g_ikChainMan");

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
__attribute__((weak)) void* StubFind(const void* manager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* StubFind(const void* manager,
                                     int32 type) {
    ++g_findCalls;
    g_findManager = const_cast<void*>(manager);
    g_findType = type;
    return g_partnerTask;
}
__attribute__((weak)) void StubSetTask(void*, void*, int32 type, bool)
    asm("_ZN12CTaskManager7SetTaskEP5CTaskib");
__attribute__((weak)) void StubSetTask(void*, void*, int32 type,
                                       bool) {
    ++g_setTaskCalls;
    g_setTaskType = type;
}
__attribute__((weak)) void StubTurnCtor(void* self, void* entity,
                                        float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
__attribute__((weak)) void StubTurnCtor(void* self, void* entity,
                                        float a, float b) {
    ++g_turnCalls;
    g_turnEntity = entity;
    g_turnA = a;
    g_turnB = b;
    std::memset(self, 0, 0x38);
}
__attribute__((weak)) void StubWanderCtor(void* self, int32,
                                          uint8 dir, bool, float)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
__attribute__((weak)) void StubWanderCtor(void* self, int32,
                                          uint8 dir, bool, float) {
    ++g_wanderCalls;
    g_wanderDir = dir;
    g_wanderAlloc = self;
    std::memset(self, 0xCC, 0x48);
}
__attribute__((weak)) int32 StubHeading(float x, float y)
    asm("_ZN8CGeneral24GetNodeHeadingFromVectorEff");
__attribute__((weak)) int32 StubHeading(float x, float y) {
    g_headingX = x;
    g_headingY = y;
    return g_heading;
}
__attribute__((weak)) void StubNormalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(void* self) {
    CVector& v = *static_cast<CVector*>(self);
    float mag2 = v.x * v.x + v.y * v.y + v.z * v.z;
    if (mag2 <= 0.0f) {
        v.x = 1.0f;
        return;
    }
    float inv = 1.0f / std::sqrt(mag2);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
}
__attribute__((weak)) uint8 StubConversation(void*, void*)
    asm("_ZN23CAEPedSpeechAudioEntity22RequestPedConversationEP4CPedS1_");
__attribute__((weak)) uint8 StubConversation(void*, void*) {
    ++g_conversationCalls;
    return g_conversation;
}
__attribute__((weak)) void StubHandSignal(void*)
    asm("_ZN4CPed21StopPlayingHandSignalEv");
__attribute__((weak)) void StubHandSignal(void*) {
    ++g_handSignalCalls;
}
__attribute__((weak)) void StubDrop(void*, uint8)
    asm("_ZN4CPed30DropEntityThatThisPedIsHoldingEh");
__attribute__((weak)) void StubDrop(void*, uint8) { ++g_dropCalls; }
__attribute__((weak)) uint8 StubIkLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) uint8 StubIkLooking(void*, void*) {
    ++g_ikLookingCalls;
    return g_looking;
}
__attribute__((weak)) void StubIkAbort(void*, void*, int32)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
__attribute__((weak)) void StubIkAbort(void*, void*, int32) {
    ++g_ikAbortCalls;
}
__attribute__((weak)) int32 StubBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
__attribute__((weak)) int32 StubBlockIndex(const char* name) {
    ++g_blockIndexCalls;
    g_blockName = name;
    return g_blockIndex;
}
__attribute__((weak)) void StubAddRef(int32)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddRef(int32) { ++g_addRefCalls; }
__attribute__((weak)) void StubRemoveRef(int32)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveRef(int32) {
    ++g_removeRefCalls;
}
__attribute__((weak)) void StubRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model,
                                            int32 flags) {
    ++g_requestModelCalls;
    g_requestedModel = model;
    g_requestedFlags = flags;
}

// --- strong stubs (not reversed yet) ----------------------------
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    g_lastAlloc = std::malloc(size);
    std::memset(g_lastAlloc, 0xCC, size);
    return g_lastAlloc;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void StubStandStillCtor(void* self, int32 time, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void* self, int32 time, bool, bool, float) {
    ++g_standStillCalls;
    g_standStillTime = time;
    std::memset(self, 0, 0x28);
}
void StubGoToCtor(void* self, int32 move, const CVector& target,
                  float radius, float, bool, bool)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVectorffbb");
void StubGoToCtor(void* self, int32 move, const CVector& target,
                  float radius, float, bool, bool) {
    ++g_goToCalls;
    g_goToMove = move;
    g_goToTarget = target;
    g_goToRadius = radius;
    std::memset(self, 0, 0x38);
}
void StubSetNextScanTime(void*, int32 time)
    asm("_ZN26CTaskComplexWanderStandard15SetNextScanTimeEi");
void StubSetNextScanTime(void*, int32 time) {
    ++g_scanTimeCalls;
    g_scanTime = time;
}
// Inherited vtable slots (bodies not reversed yet).
void* StubGetSubTask(const void*)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void*, void*)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void*, void*) {}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}

int main() {
    for (auto& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    for (auto& slot : g_wanderVtable)
        slot = nullptr;
    g_wanderVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_wanderVtable[13] = reinterpret_cast<void*>(&FakeWanderType);
    Put<void*>(g_wanderTask.b, 0, g_wanderVtable);

    CPed* ped = reinterpret_cast<CPed*>(g_ped.b);
    CPed* partnerPed = reinterpret_cast<CPed*>(g_partnerPed.b);
    CTask* sub = reinterpret_cast<CTask*>(g_sub.b);

    // --- ctor / dtor -------------------------------------------
    Reset();
    alignas(8) char buf[sizeof(TestPartner)];
    // Volatile so the pattern store is not dead-store
    // eliminated ahead of the placement new.
    for (std::size_t i = 0; i < sizeof(buf); ++i)
        static_cast<volatile char*>(buf)[i] =
            static_cast<char>(0xAA);
    char id[] = "ignored";
    TestPartner* task = new (buf) TestPartner(
        id, partnerPed, 1, 0.5f, 1, 3, CVector(1, 2, 3));
    CHECK(task->m_pPartner == partnerPed);
    CHECK(task->m_isLeader == 1 && task->m_fineTune == 1);
    CHECK(task->m_numLoops == 3);
    CHECK_F(task->m_meetDist, 0.5f);
    CHECK_F(task->m_targetPos.x, 1.0f);
    CHECK_F(task->m_targetPos.z, 3.0f);
    CHECK(task->m_state == 1 && task->m_firstToTarget == -1);
    CHECK(task->m_abortTask == 0 && task->m_animsReferenced == 0);
    CHECK(task->m_animString[0] == 0);
    // Untouched by the original ctor (quirk).
    CHECK(Get<uint8>(task, 0x20) == 0xAA);
    CHECK(Get<uint32>(task, 0x40) == 0xAAAAAAAAu);
    CHECK(Get<uint8>(task, 0x73) == 0xAA);
    CHECK(g_registerCalls == 1);
    CHECK(g_registerEntity == g_partnerPed.b);
    CHECK(g_registerRef ==
          reinterpret_cast<void**>(&task->m_pPartner));
    CHECK(task->GetTaskType() == 256);
    task->m_taskType = 1202;
    std::strcpy(task->m_animString, "gangs");
    task->m_animsReferenced = 1;
    task->~TestPartner();
    CHECK(g_cleanupCalls == 1);
    CHECK(g_removeRefCalls == 1); // via RemoveStreamedAnims
    CHECK(task->m_animsReferenced == 0);

    Reset();
    TestPartner lone(nullptr, nullptr, 0, 0.5f, 0, 1,
                     CVector(0, 0, 0));
    CHECK(g_registerCalls == 0);
    CHECK(lone.CreateNextSubTask(ped) == nullptr);

    // Fixture for the state machine.
    Reset();
    TestPartner self(nullptr, partnerPed, 1, 0.5f, 0, 2,
                     CVector(0, 0, 0));
    TestPartner other(nullptr, ped, 0, 0.5f, 0, 2,
                      CVector(0, 0, 0));
    self.m_taskType = 1202;
    other.m_taskType = 1202;
    self.m_pSubTask = sub;
    g_partnerTask = &other;

    CHECK(self.IsPartnerStillValid(ped) == 1);
    CHECK(g_findManager == g_partnerIntel.b + 8);
    CHECK(g_findType == 1202);
    other.m_state = 4;
    CHECK(self.GetPartnerState() == 4);
    g_partnerTask = nullptr;
    CHECK(self.IsPartnerStillValid(ped) == 0);
    CHECK(self.GetPartnerState() == 0);
    CHECK(self.CreateNextSubTask(ped) == nullptr);
    g_partnerTask = &other;
    other.m_pPartner = partnerPed;
    CHECK(self.CreateNextSubTask(ped) == nullptr);
    other.m_pPartner = ped;

    // SetTargetPos / SetFirstToTargetFlag.
    CVector pos(7, 8, 9);
    self.SetTargetPos(&pos);
    CHECK_F(self.m_targetPos.y, 8.0f);
    self.SetFirstToTargetFlag(1);
    CHECK(self.m_firstToTarget == 1);
    self.SetFirstToTargetFlag(0);
    CHECK(self.m_firstToTarget == 1); // no longer -1
    self.m_firstToTarget = -1;

    // --- state 1: leader syncs target positions -----------------
    Reset();
    g_partnerTask = &other;
    self.m_state = 1;
    self.m_isLeader = 1;
    self.m_meetDist = 0.5f;
    CTask* next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr);
    CHECK(g_standStillCalls == 1 && g_standStillTime == 50);
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
    CHECK(self.m_state == 2);
    CHECK_F(self.m_targetPos.x, 4.5f);
    CHECK_F(self.m_targetPosOther.x, 5.5f);
    CHECK_F(other.m_targetPos.x, 5.5f);
    std::free(next);
    self.m_state = 1;
    g_subType = 999;
    CHECK(self.CreateNextSubTask(ped) == nullptr);
    g_subType = 203;

    // --- state 2 -------------------------------------------------
    self.m_state = 2;
    self.m_targetPos = CVector(0, 0, 5);
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 2);
    std::free(next);
    self.m_targetPos = CVector(1, 2, 3);
    self.m_timeout = 99;
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 3);
    CHECK(self.m_timeout == 0);
    CHECK(g_goToCalls == 1 && g_goToMove == 4);
    CHECK_F(g_goToRadius, 0.1f);
    CHECK_F(g_goToTarget.y, 2.0f);
    std::free(next);

    // --- state 3 -------------------------------------------------
    self.m_state = 3;
    g_subType = 903;
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 3);
    CHECK(g_turnCalls == 1 && g_turnEntity == g_partnerPed.b);
    CHECK_F(g_turnA, 0.25f);
    CHECK_F(g_turnB, 0.5f);
    std::free(next);
    g_subType = 920;
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 4);
    std::free(next);
    self.m_state = 3;
    g_subType = 203;
    CHECK(self.CreateNextSubTask(ped) == nullptr);

    // --- state 4 -------------------------------------------------
    self.m_state = 4;
    self.m_firstToTarget = -1;
    other.m_firstToTarget = -1;
    other.m_state = 5;
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 5);
    CHECK(self.m_firstToTarget == 0);
    CHECK(other.m_firstToTarget == 1);
    std::free(next);
    self.m_state = 4;
    self.m_firstToTarget = -1;
    other.m_firstToTarget = -1;
    other.m_state = 3;
    self.m_targetPosOther = CVector(6, 7, 8);
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 4);
    CHECK(self.m_firstToTarget == 1);
    CHECK(other.m_firstToTarget == 0);
    CHECK_F(other.m_targetPos.z, 8.0f);
    std::free(next);

    // --- state 5, fine tune, first to target ---------------------
    self.m_state = 5;
    self.m_fineTune = 1;
    self.m_firstToTarget = 1;
    other.m_state = 5;
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 5);
    std::free(next);
    other.m_state = 6;
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 6);
    std::free(next);

    // --- state 5, fine tune, second: nudge -----------------------
    Reset();
    g_partnerTask = &other;
    SetPos(g_partnerPed, 3, 0, 0);
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<float>(g_matrix.b, 0x0, 1);  // right
    Put<float>(g_matrix.b, 0x14, 1); // forward.y
    self.m_state = 5;
    self.m_firstToTarget = 0;
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 5);
    CHECK_F(Get<float>(g_ped.b, 0x634), 0.02f);
    CHECK_F(Get<float>(g_ped.b, 0x638), 0.0f);
    std::free(next);
    SetPos(g_partnerPed, 1, 0, 0); // already 1.0 away
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 6);
    std::free(next);

    // --- state 5, no fine tune: wander spawn ---------------------
    Reset();
    g_partnerTask = &other;
    self.m_state = 5;
    self.m_fineTune = 0;
    other.m_state = 4;
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 5);
    std::free(next);
    other.m_state = 5;
    Put<void*>(g_pedIntel.b, 0x28, nullptr);
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 6);
    CHECK(g_wanderCalls == 0);
    std::free(next);
    self.m_state = 5;
    g_subType = 912;
    g_wanderType = 1;
    Put<void*>(g_pedIntel.b, 0x28, g_wanderTask.b);
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 6);
    CHECK(g_wanderCalls == 0);
    std::free(next);
    self.m_state = 5;
    g_wanderType = 0;
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<float>(g_matrix.b, 0x10, 0); // forward.x
    Put<float>(g_matrix.b, 0x14, 1); // forward.y
    next = self.CreateNextSubTask(ped);
    CHECK(next != nullptr && self.m_state == 6);
    CHECK(g_wanderCalls == 1 && g_wanderDir == 77);
    CHECK_F(g_headingX, 0.0f);
    CHECK_F(g_headingY, -1.0f);
    CHECK(g_scanTimeCalls == 1 && g_scanTime == 1100);
    CHECK(g_setTaskCalls == 1 && g_setTaskType == 4);
    // WanderStandard inline fields + weak vtable (null + 0x10).
    CHECK(g_wanderAlloc != nullptr);
    CHECK(Get<void*>(g_wanderAlloc, 0) ==
          reinterpret_cast<void*>(static_cast<std::uintptr_t>(0x10)));
    CHECK(Get<void*>(g_wanderAlloc, 0x34) == nullptr);
    CHECK(Get<int16>(g_wanderAlloc, 0x3C) == 0);
    CHECK(Get<int32>(g_wanderAlloc, 0x40) == 0);
    std::free(next);
    g_subType = 203;

    // --- state 6 --------------------------------------------------
    self.m_state = 6;
    self.m_animsReferenced = 0;
    self.m_numLoops = 2;
    CHECK(self.CreateNextSubTask(ped) == nullptr);
    self.m_animsReferenced = 1;
    self.m_numLoops = 0;
    CHECK(self.CreateNextSubTask(ped) == nullptr);
    self.m_numLoops = 2;
    self.seqCalls = 0;
    self.seqTask = sub;
    CHECK(self.CreateNextSubTask(ped) == sub);
    CHECK(self.m_numLoops == 1 && self.seqCalls == 1);
    self.m_state = 0;
    CHECK(self.CreateNextSubTask(ped) == nullptr);
    self.m_state = 7;
    CHECK(self.CreateNextSubTask(ped) == nullptr);

    // --- CalcTargetPositions --------------------------------------
    Reset();
    g_partnerTask = &other;
    self.m_taskType = 1202;
    self.m_meetDist = 0.25f;
    CVector outA, outB;
    self.CalcTargetPositions(ped, &outA, &outB);
    CHECK_F(outA.x, 2.0f);
    CHECK_F(outB.x, 3.0f);
    // Too close together: separation loop aborts, outputs kept.
    SetPos(g_partnerPed, 1, 0, 0);
    self.m_meetDist = 0.5f;
    self.m_abortTask = 0;
    outA = CVector(9, 9, 9);
    outB = CVector(9, 9, 9);
    self.CalcTargetPositions(ped, &outA, &outB);
    CHECK(self.m_abortTask == 1);
    CHECK_F(outA.x, 9.0f);
    CHECK_F(outB.x, 9.0f);
    self.m_abortTask = 0;
    // Chat (GetTaskType 1204) skips separation entirely.
    struct ChatPartner : TestPartner {
        using TestPartner::TestPartner;
        int32 GetTaskType() const override { return 1204; }
    };
    ChatPartner chat(nullptr, partnerPed, 1, 0.5f, 0, 1,
                     CVector(0, 0, 0));
    chat.CalcTargetPositions(ped, &outA, &outB);
    CHECK(chat.m_abortTask == 0);
    CHECK_F(outA.x, 0.0f);
    CHECK_F(outB.x, 1.0f);

    // --- CreateFirstSubTask ---------------------------------------
    Reset();
    g_partnerTask = &other;
    self.m_taskType = 1202;
    self.m_isLeader = 1;
    next = self.CreateFirstSubTask(ped);
    CHECK(next != nullptr && g_handSignalCalls == 1);
    std::free(next);
    self.m_taskType = 1204;
    Put<uint8>(&self, 0x86, 1); // m_useAudio
    Put<uint8>(&self, 0x87, 0); // m_defaultToNonAudio
    Put<uint8>(&self, 0x88, 0); // m_chatStarted
    g_conversation = 1;
    next = self.CreateFirstSubTask(ped);
    CHECK(next != nullptr);
    CHECK(Get<uint8>(&self, 0x88) == 1);
    std::free(next);
    Put<uint8>(&self, 0x88, 0);
    g_conversation = 0;
    int handBefore = g_handSignalCalls;
    CHECK(self.CreateFirstSubTask(ped) == nullptr);
    CHECK(g_handSignalCalls == handBefore);
    Put<uint8>(&self, 0x87, 1);
    next = self.CreateFirstSubTask(ped);
    CHECK(next != nullptr);
    CHECK(Get<uint8>(&self, 0x86) == 0);
    std::free(next);
    self.m_taskType = 1202;

    // --- ControlSubTask -------------------------------------------
    Reset();
    g_partnerTask = &other;
    other.m_pPartner = ped;
    self.m_state = 1;
    self.m_abortTask = 0;
    self.m_animString[0] = 0;
    self.m_animsReferenced = 0;
    CHECK(self.ControlSubTask(ped) == sub);
    CHECK(g_dropCalls == 1);
    CHECK(self.m_animsReferenced == 1); // streamed (empty anim)
    CHECK(g_ikLookingCalls == 1 && g_ikAbortCalls == 1);
    self.m_abortTask = 1;
    g_subAbort = true;
    CHECK(self.ControlSubTask(ped) == nullptr);
    CHECK(g_dropCalls == 1);
    g_subAbort = false;
    CHECK(self.ControlSubTask(ped) == sub);
    self.m_abortTask = 0;
    self.m_state = 3;
    other.m_pPartner = partnerPed; // partner task invalid
    g_subAbort = true;
    CHECK(self.ControlSubTask(ped) == nullptr);
    other.m_pPartner = ped;
    self.m_state = 1;
    g_subType = 903;
    self.m_timeout = 150;
    CHECK(self.ControlSubTask(ped) == nullptr);
    CHECK(self.m_timeout == 151);
    self.m_timeout = 10;
    CHECK(self.ControlSubTask(ped) == sub);
    CHECK(self.m_timeout == 11);
    g_subType = 203;
    CPed* savedPartner = self.m_pPartner;
    self.m_pPartner = nullptr;
    g_subAbort = true;
    CHECK(self.ControlSubTask(ped) == nullptr);
    self.m_pPartner = savedPartner;

    // --- Stream / Remove ------------------------------------------
    Reset();
    self.m_animString[0] = 0;
    self.m_animsReferenced = 0;
    self.StreamRequiredAnims();
    CHECK(self.m_animsReferenced == 1);
    CHECK(g_blockIndexCalls == 0);
    std::strcpy(self.m_animString, "gangs");
    self.m_animsReferenced = 0;
    animBlocks[g_blockIndex * 0x20 + 0x10] = 1;
    self.StreamRequiredAnims();
    CHECK(g_addRefCalls == 1 && self.m_animsReferenced == 1);
    CHECK(std::strcmp(g_blockName, "gangs") == 0);
    self.StreamRequiredAnims();
    CHECK(g_addRefCalls == 1); // already referenced
    self.RemoveStreamedAnims();
    CHECK(g_removeRefCalls == 1 && self.m_animsReferenced == 0);
    self.RemoveStreamedAnims();
    CHECK(g_removeRefCalls == 1);
    animBlocks[g_blockIndex * 0x20 + 0x10] = 0;
    self.StreamRequiredAnims();
    CHECK(g_requestModelCalls == 1);
    CHECK(g_requestedModel == 3 + 25575 && g_requestedFlags == 8);
    CHECK(self.m_animsReferenced == 0); // not set on request path

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures ? 1 : 0;
}
