// Host tests for CTaskComplexChat
// (source/game/Task/TaskComplexChat.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the definition), the not-yet-reversed
// base CTaskComplex / CInterestingEvents::Add /
// CTaskSimpleRunAnim stubs are strong and inert, and live only
// here. No libc/libm/std::/global new/delete or
// vtable/typeinfo stubs (compile with -fno-rtti; the
// inline-constructed CTaskSimpleChat vtable is a weak extern
// in the .cpp and stays null here, so that vtable pointer
// reads as 0x10 and is not asserted). rand() is the real libc
// one, seeded per case. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexChat.h"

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

Raw g_ped, g_partnerPed, g_partnerIntel, g_sub, g_partnerTask;
void* g_subVtable[16];
bool g_subAbort = true;
void* g_subAbortPed = nullptr;
int32 g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
bool FakeSubAbort(const void*, void* ped, int32 priority,
                  const void* event) {
    g_subAbortPed = ped;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbort;
}

std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_allocs;
int g_registerCalls = 0, g_cleanupCalls = 0;
int g_sayCalls = 0, g_addCalls = 0, g_findCalls = 0;
int g_standStillCalls = 0, g_runAnimCalls = 0;
int g_runTimedAnimCalls = 0, g_talkingCalls = 0;
void* g_registerEntity = nullptr;
void* g_sayPed = nullptr;
uint16 g_sayContext = 0;
uint32 g_sayA = 0;
float g_sayB = 0;
uint8 g_sayC = 0, g_sayD = 0, g_sayE = 0;
const void* g_addSelf = nullptr;
int32 g_addType = -1;
void* g_addEntity = nullptr;
const void* g_findIntel = nullptr;
int32 g_findType = -1;
bool g_findReturnsTask = true;
uint8 g_talking = 0;
int32 g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = 0;
int32 g_runAnimGroup = -1, g_runAnimId = -1;
float g_runAnimBlend = 0;
bool g_runAnimFlag = true;
int32 g_timedGroup = -1, g_timedId = -1, g_timedTime = -1;
int32 g_timedTime2 = -1;
float g_timedBlend = 0, g_timedBlend2 = 0;
const char* g_timedName = nullptr;
bool g_timedFlag = true;

void Reset() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_sayCalls = g_addCalls = g_findCalls = 0;
    g_standStillCalls = g_runAnimCalls = 0;
    g_runTimedAnimCalls = g_talkingCalls = 0;
    g_subAbort = true;
    g_findReturnsTask = true;
    g_talking = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_partnerPed.b, 0, sizeof(g_partnerPed.b));
    std::memset(g_partnerIntel.b, 0, sizeof(g_partnerIntel.b));
    std::memset(g_partnerTask.b, 0, sizeof(g_partnerTask.b));
    Put<void*>(g_partnerPed.b, 0x538, g_partnerIntel.b);
}

// Partner-task fields at the CTaskComplexChat offsets.
void SetPartnerTask(uint8 isChatter, int32 stage,
                    uint8 taskFinished) {
    Put<uint8>(g_partnerTask.b, 0x18, isChatter);
    Put<int32>(g_partnerTask.b, 0x28, stage);
    Put<uint8>(g_partnerTask.b, 0x2E, taskFinished);
}
uint8 PartnerFinished() {
    return Get<uint8>(g_partnerTask.b, 0x2E);
}
} // namespace

// --- strong globals (not reversed yet) --------------------------
char g_InterestingEvents[0x200] asm("g_InterestingEvents");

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
__attribute__((weak)) int16 StubSay(void* ped, uint16 context,
                                    uint32 a, float b, uint8 c,
                                    uint8 d, uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 StubSay(void* ped, uint16 context,
                                    uint32 a, float b, uint8 c,
                                    uint8 d, uint8 e) {
    ++g_sayCalls;
    g_sayPed = ped;
    g_sayContext = context;
    g_sayA = a;
    g_sayB = b;
    g_sayC = c;
    g_sayD = d;
    g_sayE = e;
    return 0;
}
__attribute__((weak)) uint8 StubGetPedTalking(void*)
    asm("_ZN4CPed13GetPedTalkingEv");
__attribute__((weak)) uint8 StubGetPedTalking(void*) {
    ++g_talkingCalls;
    return g_talking;
}
__attribute__((weak)) void* StubFind(const void* intel, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
__attribute__((weak)) void* StubFind(const void* intel, int32 type) {
    ++g_findCalls;
    g_findIntel = intel;
    g_findType = type;
    return g_findReturnsTask ? static_cast<void*>(g_partnerTask.b)
                              : nullptr;
}
__attribute__((weak)) void StubStandStillCtor(void* self,
                                              int32 time, bool a,
                                              bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void StubStandStillCtor(void* self,
                                              int32 time, bool a,
                                              bool b, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
    std::memset(self, 0, 0x28);
}
__attribute__((weak)) void StubRunTimedAnimCtor(
    void* self, int32 group, int32 anim, float blend,
    float blend2, int32 time, int32 time2, const char* name,
    bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb");
__attribute__((weak)) void StubRunTimedAnimCtor(
    void* self, int32 group, int32 anim, float blend,
    float blend2, int32 time, int32 time2, const char* name,
    bool flag) {
    ++g_runTimedAnimCalls;
    g_timedGroup = group;
    g_timedId = anim;
    g_timedBlend = blend;
    g_timedBlend2 = blend2;
    g_timedTime = time;
    g_timedTime2 = time2;
    g_timedName = name;
    g_timedFlag = flag;
    std::memset(self, 0, 0x40);
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}

// --- strong stubs (not reversed yet, inert) ---------------------
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) {}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubInterestingEventsAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void StubInterestingEventsAdd(void* self, int32 type, void* entity) {
    ++g_addCalls;
    g_addSelf = self;
    g_addType = type;
    g_addEntity = entity;
}
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float blend, bool flag) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimId = anim;
    g_runAnimBlend = blend;
    g_runAnimFlag = flag;
    std::memset(self, 0, 0x30);
}

int main() {
    for (auto& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    CPed* ped = reinterpret_cast<CPed*>(g_ped.b);
    CPed* partnerPed = reinterpret_cast<CPed*>(g_partnerPed.b);
    CTask* sub = reinterpret_cast<CTask*>(g_sub.b);

    // --- ctor / dtor with partner -------------------------------
    Reset();
    {
        CTaskComplexChat task(1, partnerPed, 3, 164);
        CHECK(task.m_isChatter == 1);
        CHECK(task.m_pPartner == partnerPed);
        CHECK(task.m_stage == 3);
        CHECK(task.m_GlobalSpeechContext == 164);
        CHECK(task.m_taskFinished == 0);
        CHECK(task.m_timeout == 0);
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.GetTaskType() == 1218);
        CHECK(g_registerCalls == 1);
        CHECK(g_registerEntity == g_partnerPed.b);
        CHECK(task.CreateNextSubTask(ped) == nullptr);
    }
    CHECK(g_cleanupCalls == 1);

    // --- ctor without partner, bool8 stored as-is ---------------
    Reset();
    {
        CTaskComplexChat task(0xAB, nullptr, -2, -5);
        CHECK(task.m_isChatter == 0xAB);
        CHECK(task.m_stage == -2);
        CHECK(task.m_GlobalSpeechContext == -5);
        CHECK(g_registerCalls == 0);
        CHECK(task.CreateFirstSubTask(ped) == nullptr);
        CHECK(task.ControlSubTask(ped) == nullptr);
        CHECK(g_allocSizes.empty());
        CHECK(g_sayCalls == 0 && g_addCalls == 0);
        CHECK(g_findCalls == 0);
    }
    CHECK(g_cleanupCalls == 0);

    // --- Clone: taskFinished copied, timeout reset --------------
    Reset();
    {
        CTaskComplexChat task(1, partnerPed, 2, 167);
        task.m_taskFinished = 1;
        task.m_timeout = 42;
        CTask* cloneBase = task.Clone();
        auto* clone = static_cast<CTaskComplexChat*>(cloneBase);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
        CHECK(clone->m_isChatter == 1);
        CHECK(clone->m_pPartner == partnerPed);
        CHECK(clone->m_stage == 2);
        CHECK(clone->m_GlobalSpeechContext == 167);
        CHECK(clone->m_taskFinished == 1); // copied
        CHECK(clone->m_timeout == 0);      // not copied (quirk)
        CHECK(g_registerCalls == 2);       // ctor + clone ctor
        delete cloneBase;
        CHECK(g_cleanupCalls == 1); // clone dtor only, so far
    }
    CHECK(g_cleanupCalls == 2);

    // --- CreateFirst: listener stands still ---------------------
    Reset();
    {
        CTaskComplexChat task(0, partnerPed, 0, 164);
        CTask* first = task.CreateFirstSubTask(ped);
        CHECK(first != nullptr);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        CHECK(g_standStillCalls == 1);
        CHECK(g_standStillTime == 999999);
        CHECK(!g_standStillA && !g_standStillB);
        CHECK_F(g_standStillRadius, 8.0f);
        CHECK(g_sayCalls == 0 && g_addCalls == 0);
    }

    // --- CreateFirst: chatter, negative context, no Say ---------
    Reset();
    {
        CTaskComplexChat task(1, partnerPed, 0, -1);
        CTask* first = task.CreateFirstSubTask(ped);
        CHECK(first != nullptr);
        CHECK(g_sayCalls == 0);
        CHECK(g_addCalls == 1 && g_addType == 1);
        CHECK(g_addSelf == g_InterestingEvents);
        CHECK(g_addEntity == g_ped.b);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        CHECK(g_runTimedAnimCalls == 1);
        CHECK(g_timedGroup == 0 && g_timedId == 12);
        CHECK_F(g_timedBlend, 4.0f);
        CHECK_F(g_timedBlend2, -4.0f);
        CHECK(g_timedTime == 999999 && g_timedTime2 == 416);
        CHECK(std::strcmp(g_timedName, "Chat") == 0);
        CHECK(!g_timedFlag);
    }

    // --- CreateFirst: chatter, plain context says the line ------
    for (int16 context : {100, 163, 165, 166, 169, 1000}) {
        Reset();
        CTaskComplexChat task(1, partnerPed, 0, context);
        std::srand(1234);
        CTask* first = task.CreateFirstSubTask(ped);
        CHECK(first != nullptr);
        CHECK(g_sayCalls == 1 && g_sayPed == g_ped.b);
        CHECK(g_sayContext == static_cast<uint16>(context));
        CHECK(g_sayA == 0 && g_sayC == 0 && g_sayD == 0 &&
              g_sayE == 0);
        CHECK_F(g_sayB, 1.0f);
        CHECK(g_addCalls == 1);
        // 165/166 are inside 164..168 but outside the 0x19
        // mask, so they still take the timed-anim arm and
        // rand() is not consumed.
        CHECK(g_runAnimCalls == 0);
        CHECK(g_runTimedAnimCalls == 1 && g_timedTime == 999999);
        std::srand(1234);
        const int expectedFirst = std::rand();
        std::srand(1234);
        task.CreateFirstSubTask(ped);
        CHECK(std::rand() == expectedFirst);
    }

    // --- CreateFirst: contexts 164/167/168 pick a chat anim -----
    {
        bool seenPick[3] = {false, false, false};
        for (unsigned seed = 1; seed < 200; ++seed) {
            std::srand(seed);
            const int pick = static_cast<int>(
                static_cast<float>(std::rand() & 0xFFFF) *
                (1.0f / 65536.0f) * 3.0f);
            seenPick[pick] = true;
            Reset();
            CTaskComplexChat task(
                1, partnerPed, 0,
                static_cast<int16>(164 + (seed % 3 == 0   ? 0
                                          : seed % 3 == 1 ? 3
                                                          : 4)));
            std::srand(seed);
            CTask* first = task.CreateFirstSubTask(ped);
            CHECK(first != nullptr);
            CHECK(g_sayCalls == 1 && g_addCalls == 1);
            CHECK(g_allocSizes.size() == 1 &&
                  g_allocSizes[0] == 0x30);
            CHECK(g_runAnimCalls == 1);
            CHECK(g_runAnimGroup == 0);
            CHECK(g_runAnimId == 166 + pick);
            CHECK_F(g_runAnimBlend, 4.0f);
            CHECK(!g_runAnimFlag);
            CHECK(g_runTimedAnimCalls == 0);
            if (seenPick[0] && seenPick[1] && seenPick[2] &&
                seed > 10)
                break;
        }
        CHECK(seenPick[0] && seenPick[1] && seenPick[2]);
    }

    // --- Control: finished + abortable subtask ends task --------
    Reset();
    {
        CTaskComplexChat task(1, partnerPed, 0, 164);
        task.m_pSubTask = sub;
        task.m_taskFinished = 1;
        g_subAbort = true;
        CHECK(task.ControlSubTask(ped) == nullptr);
        CHECK(g_subAbortPed == g_ped.b);
        CHECK(g_subAbortPriority == 1);
        CHECK(g_subAbortEvent == nullptr);
        CHECK(g_findCalls == 0);
    }

    // --- Control: finished but subtask refuses abort ------------
    Reset();
    {
        CTaskComplexChat task(0, partnerPed, 0, 164);
        task.m_pSubTask = sub;
        task.m_taskFinished = 1;
        g_subAbort = false;
        SetPartnerTask(1, 5, 1);
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(g_findCalls == 1);
        CHECK(g_findIntel == g_partnerIntel.b);
        CHECK(g_findType == 1218);
        CHECK(task.m_timeout == 0); // listener: no counting
    }

    // --- Control: partner stage behind finishes this task -------
    Reset();
    {
        CTaskComplexChat task(0, partnerPed, 3, 164);
        task.m_pSubTask = sub;
        SetPartnerTask(1, 2, 0);
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(task.m_taskFinished == 1);
        CHECK(PartnerFinished() == 0);
    }
    Reset();
    {
        CTaskComplexChat task(0, partnerPed, 3, 164);
        task.m_pSubTask = sub;
        SetPartnerTask(1, 3, 0); // equal stage: not behind
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(task.m_taskFinished == 0);
    }

    // --- Control: both same role finishes this task -------------
    Reset();
    {
        CTaskComplexChat task(1, partnerPed, 0, 164);
        task.m_pSubTask = sub;
        SetPartnerTask(1, 0, 0);
        g_talking = 1; // isolate from the timeout path
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(task.m_taskFinished == 1);
        CHECK(task.m_timeout == 0);
    }
    Reset();
    {
        CTaskComplexChat task(1, partnerPed, 0, 164);
        task.m_pSubTask = sub;
        SetPartnerTask(1, 0, 1); // partner already finished
        g_talking = 1;
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(task.m_taskFinished == 0);
    }

    // --- Control: chatter done talking finishes both ------------
    Reset();
    {
        CTaskComplexChat task(1, partnerPed, 0, 164);
        task.m_pSubTask = sub;
        SetPartnerTask(0, 0, 0);
        g_talking = 0;
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(task.m_taskFinished == 1);
        CHECK(PartnerFinished() == 1);
        CHECK(task.m_timeout == 1); // still counted
    }

    // --- Control: talking (any nonzero byte) blocks timeout -----
    Reset();
    {
        CTaskComplexChat task(1, partnerPed, 0, 164);
        task.m_pSubTask = sub;
        SetPartnerTask(0, 0, 0);
        g_talking = 2;
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(task.m_taskFinished == 0);
        CHECK(PartnerFinished() == 0);
        CHECK(task.m_timeout == 0);
    }

    // --- Control: timeout threshold is pre-increment >= 50 ------
    Reset();
    {
        CTaskComplexChat task(1, partnerPed, 0, 164);
        task.m_pSubTask = sub;
        g_findReturnsTask = false;
        task.m_timeout = 49;
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(task.m_timeout == 50);
        CHECK(task.m_taskFinished == 0);
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(task.m_timeout == 51);
        CHECK(task.m_taskFinished == 1);
    }

    // --- Control: timeout also finishes the partner -------------
    Reset();
    {
        CTaskComplexChat task(1, partnerPed, 0, 164);
        task.m_pSubTask = sub;
        // Same-role partner: self finishes by that rule, the
        // partner only via the timeout arm.
        SetPartnerTask(1, 0, 0);
        task.m_timeout = 50;
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(task.m_taskFinished == 1);
        CHECK(PartnerFinished() == 1);
        CHECK(task.m_timeout == 51);
    }

    // --- Control: no partner task, listener, plain return -------
    Reset();
    {
        CTaskComplexChat task(0, partnerPed, 0, 164);
        task.m_pSubTask = sub;
        g_findReturnsTask = false;
        CHECK(task.ControlSubTask(ped) == sub);
        CHECK(task.m_taskFinished == 0);
        CHECK(task.m_timeout == 0);
        CHECK(g_talkingCalls == 0); // listener never asks
    }

    if (g_failures == 0)
        std::printf("all CTaskComplexChat tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
