// Host tests for CTaskComplexPartnerShove
// (source/game/Task/TaskComplexPartnerShove.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the not-yet-reversed base symbols are strong
// and live only here. No libc/libm/std::/global new/delete
// or vtable/typeinfo stubs (compile with -fno-rtti; vptr
// is never asserted). Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexPartnerShove.h"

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

Raw g_partnerPed;
std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_allocs;
std::vector<void*> g_addedTasks;
int g_registerCalls = 0, g_cleanupCalls = 0;
int g_removeAnimsCalls = 0, g_turnCalls = 0, g_runAnimCalls = 0;
void* g_registerEntity = nullptr;
void* g_turnEntity = nullptr;
float g_turnA = 0, g_turnB = 0;
int32 g_ctorFineTune = -1, g_ctorNumLoops = -1;
int32 g_runAnimGroup = -1, g_runAnimId = -1;
float g_runAnimBlend = 0;
bool g_runAnimFlag = true;

void Reset() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
    g_allocSizes.clear();
    g_addedTasks.clear();
    g_registerCalls = g_cleanupCalls = g_removeAnimsCalls = 0;
    g_turnCalls = g_runAnimCalls = 0;
    g_registerEntity = g_turnEntity = nullptr;
    g_ctorFineTune = g_ctorNumLoops = -1;
    g_runAnimGroup = g_runAnimId = -1;
    g_runAnimFlag = true;
    std::memset(g_partnerPed.b, 0, sizeof(g_partnerPed.b));
}
} // namespace

// --- globals ---------------------------------------------------
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
        0.25f;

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
    g_ctorFineTune = fineTune;
    g_ctorNumLoops = numLoops;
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
__attribute__((weak)) void* StubPartnerFirst(void*, void*)
    asm("_ZN19CTaskComplexPartner18CreateFirstSubTaskEP4CPed");
__attribute__((weak)) void* StubPartnerFirst(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void* StubPartnerControl(void*, void*)
    asm("_ZN19CTaskComplexPartner14ControlSubTaskEP4CPed");
__attribute__((weak)) void* StubPartnerControl(void*, void*) {
    return nullptr;
}
__attribute__((weak)) void StubStreamAnims(void*)
    asm("_ZN19CTaskComplexPartner19StreamRequiredAnimsEv");
__attribute__((weak)) void StubStreamAnims(void*) {}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
__attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
__attribute__((weak)) void StubSerialize(void*) {}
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
__attribute__((weak)) void StubRunAnimCtor(void* self, int32 group,
                                           int32 anim, float blend,
                                           bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
__attribute__((weak)) void StubRunAnimCtor(void* self, int32 group,
                                           int32 anim, float blend,
                                           bool flag) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimId = anim;
    g_runAnimBlend = blend;
    g_runAnimFlag = flag;
    std::memset(self, 0, 0x30);
}

// --- strong stubs (base not reversed yet, inert) ----------------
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
    CPed* partnerPed = reinterpret_cast<CPed*>(g_partnerPed.b);
    char id[] = "SHOVEID";

    // --- ctor: fineTune hard-coded 0, 1209, empty animString ---
    Reset();
    {
        CTaskComplexPartnerShove task(id, partnerPed, 1, 0.5f, 3,
                                      CVector(1, 2, 3));
        CHECK(task.GetTaskType() == 1209);
        CHECK(task.m_taskType == 1209);
        CHECK(g_ctorFineTune == 0 && task.m_fineTune == 0);
        CHECK(g_ctorNumLoops == 3 && task.m_numLoops == 3);
        CHECK(task.m_animString[0] == 0);
        CHECK(task.m_isLeader == 1);
        CHECK(task.m_state == 1 && task.m_firstToTarget == -1);
        CHECK(task.m_abortTask == 0 && task.m_animsReferenced == 0);
        CHECK(task.m_pPartner == partnerPed);
        CHECK_F(task.m_meetDist, 0.5f);
        CHECK_F(task.m_targetPos.x, 1.0f);
        CHECK_F(task.m_targetPos.z, 3.0f);
        CHECK(g_registerCalls == 1);
        CHECK(g_registerEntity == g_partnerPed.b);
    }
    CHECK(g_cleanupCalls == 1 && g_removeAnimsCalls == 1);

    // --- ctor: no partner, isLeader byte as-is, int truncated --
    Reset();
    {
        CTaskComplexPartnerShove task(id, nullptr, 0x7F, 1.5f,
                                      0x1FF, CVector(0, 0, 0));
        CHECK(task.m_isLeader == 0x7F);
        CHECK(g_ctorNumLoops == 0x1FF);
        CHECK(task.m_numLoops == -1); // int8 truncation
        CHECK(g_registerCalls == 0);
    }
    CHECK(g_cleanupCalls == 0 && g_removeAnimsCalls == 1);

    // --- Clone: 0x88, quirks reset, numLoops zero-extended -----
    Reset();
    {
        CTaskComplexPartnerShove task(id, partnerPed, 1, 0.5f, 4,
                                      CVector(4, 5, 6));
        std::strcpy(task.m_idString, "XYZ");
        task.m_numLoops = -1;
        task.m_state = 6;
        task.m_animsReferenced = 1;
        CTask* cloneBase = task.Clone();
        auto* clone =
            static_cast<CTaskComplexPartnerShove*>(cloneBase);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x88);
        CHECK(g_ctorNumLoops == 255); // ldrb zero-extension
        CHECK(clone->m_numLoops == -1);
        CHECK(clone->m_taskType == 1209);
        CHECK(clone->m_animString[0] == 0);
        CHECK(clone->m_state == 1 && clone->m_animsReferenced == 0);
        CHECK(clone->m_pPartner == partnerPed);
        CHECK_F(clone->m_targetPos.y, 5.0f);
        // m_idString is passed but never written by the ctor:
        // the clone keeps the 0xCC allocation fill.
        CHECK(static_cast<uint8>(clone->m_idString[0]) == 0xCC);
        CHECK(g_registerCalls == 2);
        delete cloneBase; // D0: base dtor + CTask::operator delete
        CHECK(g_cleanupCalls == 1 && g_removeAnimsCalls == 1);
        CHECK(g_allocs.empty());
    }

    // --- GetPartnerSequence: leader anim 164 -------------------
    Reset();
    {
        CTaskComplexPartnerShove task(id, partnerPed, 1, 0.5f, 1,
                                      CVector(0, 0, 0));
        CTask* seq = task.GetPartnerSequence();
        CHECK(seq == g_allocs[0]);
        CHECK(g_allocSizes.size() == 3);
        CHECK(g_allocSizes[0] == 0x70 && g_allocSizes[1] == 0x38 &&
              g_allocSizes[2] == 0x30);
        CHECK(g_addedTasks.size() == 2);
        CHECK(g_addedTasks[0] == g_allocs[1]); // turn first
        CHECK(g_addedTasks[1] == g_allocs[2]); // then shove
        CHECK(g_turnCalls == 1 && g_turnEntity == g_partnerPed.b);
        CHECK_F(g_turnA, 0.25f);
        CHECK_F(g_turnB, 0.001f);
        CHECK(g_runAnimCalls == 1);
        CHECK(g_runAnimGroup == 0 && g_runAnimId == 164);
        CHECK_F(g_runAnimBlend, 4.0f);
        CHECK(!g_runAnimFlag);
    }

    // --- GetPartnerSequence: non-leader 142, nonzero byte 164 --
    Reset();
    {
        CTaskComplexPartnerShove task(id, partnerPed, 0, 0.5f, 1,
                                      CVector(0, 0, 0));
        task.GetPartnerSequence();
        CHECK(g_runAnimId == 142);
        task.m_isLeader = 0x80; // any nonzero byte is leader
        task.GetPartnerSequence();
        CHECK(g_runAnimId == 164);
        CHECK(g_runAnimCalls == 2);
    }

    // --- GetPartnerSequence: null partner passed through -------
    Reset();
    {
        CTaskComplexPartnerShove task(id, nullptr, 0, 0.5f, 1,
                                      CVector(0, 0, 0));
        CTask* seq = task.GetPartnerSequence();
        CHECK(seq != nullptr);
        CHECK(g_turnEntity == nullptr); // unchecked, as original
        CHECK(g_runAnimId == 142);
    }

    if (g_failures == 0)
        std::printf("test_task_complex_partner_shove: OK\n");
    return g_failures ? 1 : 0;
}
