// Host tests for CTaskComplexPartnerDeal
// (source/game/Task/TaskComplexPartnerDeal.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// the rest are strong and live only here. No libc/libm/std::
// /global new/delete or vtable/typeinfo stubs (compile with
// -fno-rtti). Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexPartnerDeal.h"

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

Raw g_ped, g_partnerPed;
std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_allocs;
std::vector<void*> g_addedTasks;
int g_registerCalls = 0, g_cleanupCalls = 0;
int g_requestConvCalls = 0, g_stopHandCalls = 0;
int g_standStillCalls = 0, g_turnCalls = 0, g_runAnimCalls = 0;
int g_shouldLoadCalls = 0, g_getIndexCalls = 0;
int g_addRefCalls = 0, g_removeRefCalls = 0;
int g_requestModelCalls = 0, g_removeAnimsCalls = 0;
void* g_registerEntity = nullptr;
void* g_requestConvPed = nullptr;
void* g_requestConvPartner = nullptr;
uint8 g_requestConvResult = 1;
void* g_stopHandPed = nullptr;
int32 g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = 0;
void* g_turnEntity = nullptr;
float g_turnA = 0, g_turnB = 0;
int32 g_runGroup = -1, g_runAnim = -1;
float g_runBlend = 0;
bool g_runFlag = true;
uint8 g_shouldLoad = 1;
int32 g_blockIndex = 3;
char g_blockName[32] = {};
int32 g_addRefIndex = -1, g_removeRefIndex = -1;
int32 g_requestModelId = -1, g_requestModelFlags = -1;
uint8 g_baseFineTune = 0;
int32 g_baseNumLoops = -1;

void Reset() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
    g_allocSizes.clear();
    g_addedTasks.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_requestConvCalls = g_stopHandCalls = 0;
    g_standStillCalls = g_turnCalls = g_runAnimCalls = 0;
    g_shouldLoadCalls = g_getIndexCalls = 0;
    g_addRefCalls = g_removeRefCalls = 0;
    g_requestModelCalls = g_removeAnimsCalls = 0;
    g_requestConvResult = 1;
    g_shouldLoad = 1;
    g_blockIndex = 3;
    g_blockName[0] = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_partnerPed.b, 0, sizeof(g_partnerPed.b));
}
} // namespace

// --- globals ---------------------------------------------------
// Not defined by any reversed TU yet: strong, so it wins
// over the weak inert copy in tests/collision_stubs.cpp.
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
        0.25f;
// Defined by the reversed AnimManager.cpp: weak.
__attribute__((weak)) char animBlocks[0x1000]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");

// --- weak stubs (already reversed) ------------------------------
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void**) {
    ++g_registerCalls;
    g_registerEntity = entity;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) uint8 StubRequestConv(void* ped, void* partner)
    asm("_ZN23CAEPedSpeechAudioEntity22RequestPedConversationEP4CPedS1_");
__attribute__((weak)) uint8 StubRequestConv(void* ped, void* partner) {
    ++g_requestConvCalls;
    g_requestConvPed = ped;
    g_requestConvPartner = partner;
    return g_requestConvResult;
}
__attribute__((weak)) void StubStopHand(void* ped)
    asm("_ZN4CPed21StopPlayingHandSignalEv");
__attribute__((weak)) void StubStopHand(void* ped) {
    ++g_stopHandCalls;
    g_stopHandPed = ped;
}
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xCC, size);
    g_allocs.push_back(p);
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    for (auto it = g_allocs.begin(); it != g_allocs.end(); ++it) {
        if (*it == p) {
            g_allocs.erase(it);
            break;
        }
    }
    std::free(p);
}
__attribute__((weak)) void StubStandStillCtor(void* self, int32 time,
                                              bool a, bool b,
                                              float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void StubStandStillCtor(void* self, int32 time,
                                              bool a, bool b,
                                              float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
    std::memset(self, 0, 0x28);
}
__attribute__((weak)) uint8 StubShouldLoad()
    asm("_ZN22CTaskComplexGangLeader19ShouldLoadGangAnimsEv");
__attribute__((weak)) uint8 StubShouldLoad() {
    ++g_shouldLoadCalls;
    return g_shouldLoad;
}
__attribute__((weak)) int32 StubGetIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
__attribute__((weak)) int32 StubGetIndex(const char* name) {
    ++g_getIndexCalls;
    std::strncpy(g_blockName, name, sizeof(g_blockName) - 1);
    return g_blockIndex;
}
__attribute__((weak)) void StubAddRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
__attribute__((weak)) void StubAddRef(int32 index) {
    ++g_addRefCalls;
    g_addRefIndex = index;
}
__attribute__((weak)) void StubRemoveRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
__attribute__((weak)) void StubRemoveRef(int32 index) {
    ++g_removeRefCalls;
    g_removeRefIndex = index;
}
__attribute__((weak)) void StubRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model, int32 flags) {
    ++g_requestModelCalls;
    g_requestModelId = model;
    g_requestModelFlags = flags;
}
__attribute__((weak)) void StubSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
__attribute__((weak)) void StubSequenceCtor(void* self) {
    std::memset(self, 0, 0x70);
}
__attribute__((weak)) void StubAddTask(void*, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
__attribute__((weak)) void StubAddTask(void*, void* task) {
    g_addedTasks.push_back(task);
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
__attribute__((weak)) void StubPartnerCtor(void* self, char*,
                                           void* partner,
                                           uint8 isLeader,
                                           float meetDist,
                                           uint8 fineTune,
                                           int32 numLoops,
                                           CVector targetPos)
    asm("_ZN19CTaskComplexPartnerC2EPcP4CPedhfhi7CVector");
__attribute__((weak)) void StubPartnerCtor(void* self, char*,
                                           void* partner,
                                           uint8 isLeader,
                                           float meetDist,
                                           uint8 fineTune,
                                           int32 numLoops,
                                           CVector targetPos) {
    g_baseFineTune = fineTune;
    g_baseNumLoops = numLoops;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
    Put<void*>(self, 0x48, partner);
    Put<uint8>(self, 0x6C, isLeader);
    Put<uint8>(self, 0x71, fineTune);
    Put<int8>(self, 0x6F, static_cast<int8>(numLoops));
    Put<float>(self, 0x50, meetDist);
    Put<CVector>(self, 0x54, targetPos);
    Put<int8>(self, 0x6D, 1);
    Put<int8>(self, 0x6E, -1);
    Put<uint8>(self, 0x70, 0);
    Put<uint8>(self, 0x82, 0);
    Put<char>(self, 0x72, 0);
    if (partner)
        StubRegister(partner,
                     reinterpret_cast<void**>(
                         static_cast<char*>(self) + 0x48));
}
__attribute__((weak)) void StubRemoveAnims(void*)
    asm("_ZN19CTaskComplexPartner19RemoveStreamedAnimsEv");
__attribute__((weak)) void StubRemoveAnims(void*) {
    ++g_removeAnimsCalls;
}
__attribute__((weak)) void StubPartnerDtor(void* self)
    asm("_ZN19CTaskComplexPartnerD2Ev");
__attribute__((weak)) void StubPartnerDtor(void* self) {
    if (Get<void*>(self, 0x48))
        StubCleanup(Get<void*>(self, 0x48), nullptr);
    StubRemoveAnims(self);
}
__attribute__((weak)) void* StubPartnerNext(void*, void*)
    asm("_ZN19CTaskComplexPartner17CreateNextSubTaskEP4CPed");
__attribute__((weak)) void* StubPartnerNext(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubPartnerControl(void*, void*)
    asm("_ZN19CTaskComplexPartner14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubPartnerControl(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}

// --- strong stubs (not reversed yet) ----------------------------
// CTaskSimpleRunAnim and the CTaskComplex base have no
// reversed definition; collision_stubs.cpp carries only weak
// inert copies, so these must be strong to win.
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, bool flag) {
    ++g_runAnimCalls;
    g_runGroup = group;
    g_runAnim = anim;
    g_runBlend = blend;
    g_runFlag = flag;
    std::memset(self, 0, 0x30);
}
void* StubGetSubTask(const void* self)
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
    return true;
}

int main() {
    CPed* ped = reinterpret_cast<CPed*>(g_ped.b);
    CPed* partnerPed = reinterpret_cast<CPed*>(g_partnerPed.b);
    char id[] = "DEALID";

    // --- ctor: leader with partner ------------------------------
    Reset();
    {
        CTaskComplexPartnerDeal task(id, partnerPed, 1, 0.5f,
                                     CVector(1, 2, 3));
        CHECK(task.m_taskType == 1202);
        CHECK(task.GetTaskType() == 1202);
        CHECK(std::strcmp(task.m_animString, "gangs") == 0);
        CHECK(g_baseFineTune == 1 && g_baseNumLoops == 1);
        CHECK(task.m_fineTune == 1 && task.m_numLoops == 1);
        CHECK(task.m_isLeader == 1);
        CHECK(task.m_state == 1 && task.m_firstToTarget == -1);
        CHECK(task.m_abortTask == 0 && task.m_animsReferenced == 0);
        CHECK(task.m_pPartner == partnerPed);
        CHECK_F(task.m_meetDist, 0.5f);
        CHECK_F(task.m_targetPos.x, 1.0f);
        CHECK_F(task.m_targetPos.z, 3.0f);
        CHECK(g_registerCalls == 1);
        CHECK(g_registerEntity == g_partnerPed.b);
        // Inherited slots reach the base stubs.
        CHECK(task.CreateNextSubTask(ped) == nullptr);
        CHECK(task.ControlSubTask(ped) == nullptr);
        task.RemoveStreamedAnims();
        CHECK(g_removeAnimsCalls == 1);
    }
    CHECK(g_cleanupCalls == 1 && g_removeAnimsCalls == 2);

    // --- ctor: idString untouched, no partner -------------------
    Reset();
    {
        Raw raw;
        std::memset(raw.b, 0xCC, sizeof(raw.b));
        auto* task = ::new (raw.b) CTaskComplexPartnerDeal(
            id, nullptr, 0xAB, 1.5f, CVector(4, 5, 6));
        // idString is never copied (quirk): m_idString keeps
        // whatever the allocation held.
        CHECK(static_cast<uint8>(task->m_idString[0]) == 0xCC);
        CHECK(static_cast<uint8>(task->m_idString[31]) == 0xCC);
        CHECK(task->m_isLeader == 0xAB); // byte kept as-is
        CHECK(task->m_pPartner == nullptr);
        CHECK(g_registerCalls == 0);
        task->~CTaskComplexPartnerDeal();
    }
    CHECK(g_cleanupCalls == 0 && g_removeAnimsCalls == 1);

    // --- Clone goes through the ctor (quirks reset) -------------
    Reset();
    {
        CTaskComplexPartnerDeal task(id, partnerPed, 1, 0.5f,
                                     CVector(4, 5, 6));
        task.m_numLoops = 7;
        task.m_animsReferenced = 1;
        task.m_abortTask = 1;
        task.m_state = 6;
        CTask* cloneBase = task.Clone();
        auto* clone =
            static_cast<CTaskComplexPartnerDeal*>(cloneBase);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x88);
        CHECK(clone->m_taskType == 1202);
        CHECK(std::strcmp(clone->m_animString, "gangs") == 0);
        CHECK(clone->m_numLoops == 1); // reset by ctor
        CHECK(clone->m_animsReferenced == 0);
        CHECK(clone->m_abortTask == 0 && clone->m_state == 1);
        CHECK(clone->m_pPartner == partnerPed);
        CHECK(clone->m_isLeader == 1);
        CHECK_F(clone->m_meetDist, 0.5f);
        CHECK_F(clone->m_targetPos.y, 5.0f);
        CHECK(g_registerCalls == 2);
        delete cloneBase; // D0 -> CTask::operator delete stub
        CHECK(g_allocs.empty());
        CHECK(g_cleanupCalls == 1);
    }
    CHECK(g_cleanupCalls == 2);

    // --- CreateFirstSubTask: normal Deal path -------------------
    Reset();
    {
        CTaskComplexPartnerDeal task(id, partnerPed, 1, 0.5f,
                                     CVector(0, 0, 0));
        CTask* sub = task.CreateFirstSubTask(ped);
        // m_taskType 1202: the Chat branch never runs.
        CHECK(g_requestConvCalls == 0);
        CHECK(g_stopHandCalls == 1 && g_stopHandPed == g_ped.b);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        CHECK(sub == static_cast<CTask*>(g_allocs[0]));
        CHECK(g_standStillCalls == 1 && g_standStillTime == 50);
        CHECK(!g_standStillA && !g_standStillB);
        CHECK_F(g_standStillRadius, 8.0f);
    }

    // --- CreateFirstSubTask: mutated m_taskType==1204 branch ----
    // Oversized buffer: the branch writes at +0x88, one past
    // this class's size (quirk copied from the base).
    Reset();
    {
        Raw raw;
        auto* task = ::new (raw.b) CTaskComplexPartnerDeal(
            id, partnerPed, 1, 0.5f, CVector(0, 0, 0));
        task->m_taskType = 1204;
        Put<uint8>(raw.b, 0x86, 1);
        Put<uint8>(raw.b, 0x87, 0);
        Put<uint8>(raw.b, 0x88, 0);
        g_requestConvResult = 1;
        CTask* sub = task->CreateFirstSubTask(ped);
        CHECK(g_requestConvCalls == 1);
        CHECK(g_requestConvPed == g_ped.b);
        CHECK(g_requestConvPartner == g_partnerPed.b);
        CHECK(Get<uint8>(raw.b, 0x88) == 1);
        CHECK(sub != nullptr && g_stopHandCalls == 1);

        // Conversation refused, no non-audio default: nullptr,
        // and StopPlayingHandSignal is not reached.
        Reset();
        Put<uint8>(raw.b, 0x86, 1);
        Put<uint8>(raw.b, 0x87, 0);
        g_requestConvResult = 0;
        CHECK(task->CreateFirstSubTask(ped) == nullptr);
        CHECK(g_stopHandCalls == 0 && g_allocs.empty());

        // Conversation refused with default: byte 0x86 cleared,
        // stand-still still created.
        Reset();
        Put<uint8>(raw.b, 0x86, 1);
        Put<uint8>(raw.b, 0x87, 1);
        g_requestConvResult = 0;
        CHECK(task->CreateFirstSubTask(ped) != nullptr);
        CHECK(Get<uint8>(raw.b, 0x86) == 0);
        CHECK(g_stopHandCalls == 1);

        // Non-leader: branch skipped entirely.
        Reset();
        task->m_isLeader = 0;
        Put<uint8>(raw.b, 0x86, 1);
        CHECK(task->CreateFirstSubTask(ped) != nullptr);
        CHECK(g_requestConvCalls == 0);
        task->~CTaskComplexPartnerDeal();
    }

    // --- StreamRequiredAnims ------------------------------------
    Reset();
    std::memset(animBlocks, 0, 0x1000);
    {
        CTaskComplexPartnerDeal task(id, partnerPed, 1, 0.5f,
                                     CVector(0, 0, 0));
        // Should load, block flag == 1: reference it.
        animBlocks[3 * 0x20 + 0x10] = 1;
        task.StreamRequiredAnims();
        CHECK(g_shouldLoadCalls == 1 && g_getIndexCalls == 1);
        CHECK(std::strcmp(g_blockName, "gangs") == 0);
        CHECK(g_addRefCalls == 1 && g_addRefIndex == 3);
        CHECK(task.m_animsReferenced == 1);
        CHECK(g_requestModelCalls == 0);

        // Already referenced and still should load: no-op.
        Reset();
        task.StreamRequiredAnims();
        CHECK(g_shouldLoadCalls == 1 && g_getIndexCalls == 0);
        CHECK(g_addRefCalls == 0 && g_removeRefCalls == 0);
        CHECK(task.m_animsReferenced == 1);

        // Referenced but should no longer load: drop the ref.
        Reset();
        g_shouldLoad = 0;
        task.StreamRequiredAnims();
        CHECK(g_getIndexCalls == 1);
        CHECK(g_removeRefCalls == 1 && g_removeRefIndex == 3);
        CHECK(task.m_animsReferenced == 0);

        // Not referenced, should not load: nothing at all.
        Reset();
        g_shouldLoad = 0;
        task.StreamRequiredAnims();
        CHECK(g_shouldLoadCalls == 1 && g_getIndexCalls == 0);
        CHECK(task.m_animsReferenced == 0);

        // Should load, flag != 1: request the model instead,
        // m_animsReferenced stays 0.
        Reset();
        animBlocks[3 * 0x20 + 0x10] = 2;
        task.StreamRequiredAnims();
        CHECK(g_addRefCalls == 0);
        CHECK(g_requestModelCalls == 1);
        CHECK(g_requestModelId == 3 + 25575);
        CHECK(g_requestModelFlags == 8);
        CHECK(task.m_animsReferenced == 0);
    }

    // --- GetPartnerSequence: leader -----------------------------
    Reset();
    {
        CTaskComplexPartnerDeal task(id, partnerPed, 1, 0.5f,
                                     CVector(0, 0, 0));
        CTask* seq = task.GetPartnerSequence();
        CHECK(g_allocSizes.size() == 3);
        CHECK(g_allocSizes[0] == 0x70 && g_allocSizes[1] == 0x38);
        CHECK(g_allocSizes[2] == 0x30);
        CHECK(seq == static_cast<CTask*>(g_allocs[0]));
        CHECK(g_turnCalls == 1 && g_turnEntity == g_partnerPed.b);
        CHECK_F(g_turnA, 0.25f);
        CHECK_F(g_turnB, 0.02f);
        CHECK(g_runAnimCalls == 1 && g_runGroup == 52);
        CHECK(g_runAnim == 287);
        CHECK_F(g_runBlend, 4.0f);
        CHECK(!g_runFlag);
        CHECK(g_addedTasks.size() == 2);
        CHECK(g_addedTasks[0] == g_allocs[1]);
        CHECK(g_addedTasks[1] == g_allocs[2]);
    }

    // --- GetPartnerSequence: non-leader -------------------------
    Reset();
    {
        CTaskComplexPartnerDeal task(id, partnerPed, 0, 0.5f,
                                     CVector(0, 0, 0));
        task.GetPartnerSequence();
        CHECK(g_runAnimCalls == 1 && g_runAnim == 288);
        CHECK(g_turnEntity == g_partnerPed.b);
    }

    Reset();
    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures ? 1 : 0;
}
