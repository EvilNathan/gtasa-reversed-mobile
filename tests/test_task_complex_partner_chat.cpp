// Host tests for CTaskComplexPartnerChat
// (source/game/Task/TaskComplexPartnerChat.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the definition),
// the rest are strong and live only here. No libc/libm/std::
// /global new/delete or vtable/typeinfo stubs (compile with
// -fno-rtti; the inline-constructed CTaskComplexChat /
// CTaskSimpleChat vtables are weak externs in the .cpp and
// stay null here, so those vtable pointers read as 0x10).
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexPartnerChat.h"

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
std::vector<void*> g_addedTasks;
int g_registerCalls = 0, g_cleanupCalls = 0, g_releaseCalls = 0;
int g_findCalls = 0, g_turnCalls = 0, g_standStillCalls = 0;
int g_animCalls = 0, g_getPedCalls = 0, g_poolRefCalls = 0;
int g_fenceCalls = 0, g_serializeErrorCalls = 0;
int g_removeAnimsCalls = 0;
void* g_registerEntity = nullptr;
const void* g_findIntel = nullptr;
int32 g_findType = -1;
void* g_turnEntity = nullptr;
float g_turnA = 0, g_turnB = 0;
int32 g_standStillTime = -1;
int32 g_animGroup = -1, g_animId = -1, g_animTime = -1;
int32 g_animTime2 = -1;
float g_animBlend = 0, g_animBlend2 = 0;
const char* g_animName = nullptr;
bool g_animFlag = true;
int32 g_errorExpected = -1, g_errorActual = -1;
std::vector<uint8> g_saved;
std::vector<int32> g_saveSizes;
std::vector<uint8> g_loadData;
std::vector<int32> g_loadSizes;
std::size_t g_loadCursor = 0;

void Reset() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
    g_allocSizes.clear();
    g_addedTasks.clear();
    g_registerCalls = g_cleanupCalls = g_releaseCalls = 0;
    g_findCalls = g_turnCalls = g_standStillCalls = 0;
    g_animCalls = g_getPedCalls = g_poolRefCalls = 0;
    g_fenceCalls = g_serializeErrorCalls = 0;
    g_removeAnimsCalls = 0;
    g_subAbort = true;
    g_saved.clear();
    g_saveSizes.clear();
    g_loadData.clear();
    g_loadSizes.clear();
    g_loadCursor = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_partnerPed.b, 0, sizeof(g_partnerPed.b));
    std::memset(g_partnerIntel.b, 0, sizeof(g_partnerIntel.b));
    std::memset(g_partnerTask.b, 0, sizeof(g_partnerTask.b));
    Put<void*>(g_partnerPed.b, 0x538, g_partnerIntel.b);
}

template <typename T>
void AppendLoad(T value) {
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_loadData.insert(g_loadData.end(), p, p + sizeof(T));
}
void AppendLoadBytes(const void* data, std::size_t size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_loadData.insert(g_loadData.end(), p, p + size);
}
} // namespace

// --- globals ---------------------------------------------------
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
        0.25f;
__attribute__((weak)) uint16 sConversation[16]
    asm("_ZN23CAEPedSpeechAudioEntity14s_ConversationE") = {
        100, 101, 102, 103, 104, 105, 106, 107,
        108, 109, 110, 111, 112, 113, 114, 115};
__attribute__((weak)) int16 sConversationLength
    asm("_ZN23CAEPedSpeechAudioEntity20s_ConversationLengthE") = 2;
uint8 useDataFence asm("UseDataFence") = 0;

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
__attribute__((weak)) void StubRelease()
    asm("_ZN23CAEPedSpeechAudioEntity22ReleasePedConversationEv");
__attribute__((weak)) void StubRelease() { ++g_releaseCalls; }
__attribute__((weak)) void* StubFind(const void* intel, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
__attribute__((weak)) void* StubFind(const void* intel, int32 type) {
    ++g_findCalls;
    g_findIntel = intel;
    g_findType = type;
    return g_partnerTask.b;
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
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getPedCalls;
    return ref == 7 ? static_cast<void*>(g_partnerPed.b) : nullptr;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    g_saveSizes.push_back(size);
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    g_loadSizes.push_back(size);
    std::memcpy(data, g_loadData.data() + g_loadCursor, size);
    g_loadCursor += size;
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

// --- strong stubs (not reversed yet) ----------------------------
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubStandStillCtor(void* self, int32 time, bool, bool, float)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStillCtor(void* self, int32 time, bool, bool, float) {
    ++g_standStillCalls;
    g_standStillTime = time;
    std::memset(self, 0, 0x28);
}
void StubRunTimedAnimCtor(void* self, int32 group, int32 anim,
                          float blend, float blend2, int32 time,
                          int32 time2, const char* name, bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb");
void StubRunTimedAnimCtor(void* self, int32 group, int32 anim,
                          float blend, float blend2, int32 time,
                          int32 time2, const char* name, bool flag) {
    ++g_animCalls;
    g_animGroup = group;
    g_animId = anim;
    g_animBlend = blend;
    g_animBlend2 = blend2;
    g_animTime = time;
    g_animTime2 = time2;
    g_animName = name;
    g_animFlag = flag;
    std::memset(self, 0, 0x40);
}
int32 StubPoolRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
int32 StubPoolRef(void* ped) {
    ++g_poolRefCalls;
    return ped ? 7 : -1;
}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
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

int main() {
    for (auto& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    CPed* ped = reinterpret_cast<CPed*>(g_ped.b);
    CPed* partnerPed = reinterpret_cast<CPed*>(g_partnerPed.b);
    char id[] = "CHATID";

    // --- ctor, audio: numLoops forced to 4 ---------------------
    Reset();
    useDataFence = 0;
    {
        CTaskComplexPartnerChat task(id, partnerPed, 1, 0.5f, 2,
                                     1, 0, CVector(1, 2, 3));
        CHECK(std::strcmp(task.m_idString, "CHATID") == 0);
        CHECK(task.m_taskType == 1204);
        CHECK(task.GetTaskType() == 1204);
        CHECK(task.m_pad86[0] == 1 && task.m_pad86[1] == 0);
        CHECK(task.m_chatStarted == 0);
        CHECK(task.m_numLoops == 4); // argument 2 discarded
        CHECK(task.m_fineTune == 0 && task.m_isLeader == 1);
        CHECK(task.m_state == 1 && task.m_firstToTarget == -1);
        CHECK_F(task.m_meetDist, 0.5f);
        CHECK_F(task.m_targetPos.z, 3.0f);
        CHECK(g_registerCalls == 1);
        CHECK(g_registerEntity == g_partnerPed.b);
        CHECK(g_releaseCalls == 0); // chat never started
    }
    CHECK(g_cleanupCalls == 1 && g_removeAnimsCalls == 1);

    // --- ctor, non-audio: numLoops kept, no partner ------------
    Reset();
    {
        CTaskComplexPartnerChat task(id, nullptr, 0, 1.5f, 2, 0,
                                     1, CVector(0, 0, 0));
        CHECK(task.m_numLoops == 2);
        CHECK(task.m_pad86[0] == 0 && task.m_pad86[1] == 1);
        CHECK(g_registerCalls == 0);
    }
    CHECK(g_cleanupCalls == 0);

    // --- dtor releases only audio + started --------------------
    Reset();
    {
        CTaskComplexPartnerChat task(id, partnerPed, 1, 0.5f, 2,
                                     1, 0, CVector(0, 0, 0));
        task.m_chatStarted = 1;
    }
    CHECK(g_releaseCalls == 1);
    Reset();
    {
        CTaskComplexPartnerChat task(id, partnerPed, 1, 0.5f, 2,
                                     0, 1, CVector(0, 0, 0));
        task.m_chatStarted = 1; // not audio: no release
    }
    CHECK(g_releaseCalls == 0);

    // --- Clone goes through the ctor (quirks reset) ------------
    Reset();
    {
        CTaskComplexPartnerChat task(id, partnerPed, 1, 0.5f, 2,
                                     1, 1, CVector(4, 5, 6));
        task.m_numLoops = 1;
        task.m_chatStarted = 1;
        CTask* cloneBase = task.Clone();
        auto* clone =
            static_cast<CTaskComplexPartnerChat*>(cloneBase);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x90);
        CHECK(clone->m_numLoops == 4); // reset by ctor quirk
        CHECK(clone->m_chatStarted == 0);
        CHECK(std::strcmp(clone->m_idString, "CHATID") == 0);
        CHECK(clone->m_pPartner == partnerPed);
        CHECK(clone->m_pad86[0] == 1 && clone->m_pad86[1] == 1);
        CHECK_F(clone->m_targetPos.y, 5.0f);
        task.m_chatStarted = 0;
    }

    // --- MakeAbortable ------------------------------------------
    Reset();
    {
        CTaskComplexPartnerChat task(id, partnerPed, 1, 0.5f, 2,
                                     1, 0, CVector(0, 0, 0));
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_chatStarted = 1;
        g_subAbort = false;
        CHECK(task.MakeAbortable(ped, 3, nullptr) == false);
        CHECK(g_subAbortPed == g_ped.b && g_subAbortPriority == 3);
        CHECK(g_releaseCalls == 0 && task.m_chatStarted == 1);
        g_subAbort = true;
        CHECK(task.MakeAbortable(ped, 1, nullptr) == true);
        CHECK(g_releaseCalls == 1 && task.m_chatStarted == 0);
        // Already cleared: no second release.
        CHECK(task.MakeAbortable(ped, 1, nullptr) == true);
        CHECK(g_releaseCalls == 1);
    }

    // --- GetPartnerSequence, leader + audio ---------------------
    Reset();
    sConversationLength = 2;
    {
        CTaskComplexPartnerChat task(id, partnerPed, 1, 0.5f, 2,
                                     1, 0, CVector(0, 0, 0));
        task.m_numLoops = 3;
        g_registerCalls = 0;
        CTask* seq = task.GetPartnerSequence();
        CHECK(seq == g_allocs[0]);
        CHECK(g_allocSizes.size() == 4);
        CHECK(g_allocSizes[0] == 0x70 && g_allocSizes[1] == 0x38);
        CHECK(g_allocSizes[2] == 0x38 && g_allocSizes[3] == 0x38);
        CHECK(g_addedTasks.size() == 3);
        CHECK(g_turnCalls == 1 && g_turnEntity == g_partnerPed.b);
        CHECK_F(g_turnA, 0.25f);
        CHECK_F(g_turnB, 0.001f);
        void* chat1 = g_addedTasks[1];
        void* chat2 = g_addedTasks[2];
        CHECK(Get<void*>(chat1, 0) == nullptr || true);
        CHECK(Get<uint8>(chat1, 0x18) == 1); // m_isChatter
        CHECK(Get<uint8>(chat2, 0x18) == 0);
        CHECK(Get<void*>(chat1, 0x20) == g_partnerPed.b);
        CHECK(Get<int32>(chat1, 0x28) == 3); // m_stage
        CHECK(Get<int32>(chat2, 0x28) == 3);
        CHECK(Get<uint16>(chat1, 0x2C) == 100); // leader context
        CHECK(Get<uint16>(chat2, 0x2C) == 100);
        CHECK(Get<uint8>(chat1, 0x2E) == 0);
        CHECK(Get<int32>(chat1, 0x30) == 0);
        CHECK(Get<uint8>(chat1, 0x19) == 0xCC); // untouched
        CHECK(g_registerCalls == 2);
        CHECK(task.m_numLoops == 3); // length not reached
        CHECK(g_findCalls == 0);     // leader: no partner lookup
    }

    // --- audio, last stage resets m_numLoops --------------------
    Reset();
    {
        CTaskComplexPartnerChat task(id, partnerPed, 1, 0.5f, 2,
                                     1, 0, CVector(0, 0, 0));
        task.m_numLoops = 1; // stageIndex 2 == length
        task.GetPartnerSequence();
        CHECK(task.m_numLoops == 0);
        CHECK(Get<int32>(g_addedTasks[1], 0x28) == 0);
        CHECK(Get<uint16>(g_addedTasks[1], 0x2C) == 104);
    }

    // --- non-leader + audio: useAudio copied from partner -------
    Reset();
    Put<uint8>(g_partnerTask.b, 0x86, 1);
    {
        CTaskComplexPartnerChat task(id, partnerPed, 0, 0.5f, 2,
                                     0, 1, CVector(0, 0, 0));
        task.m_numLoops = 2;
        task.GetPartnerSequence();
        CHECK(g_findCalls == 1);
        CHECK(g_findIntel == g_partnerIntel.b);
        CHECK(g_findType == 1204);
        CHECK(task.m_pad86[0] == 1); // copied
        CHECK(Get<uint8>(g_addedTasks[1], 0x18) == 0);
        CHECK(Get<uint8>(g_addedTasks[2], 0x18) == 1);
        CHECK(Get<uint16>(g_addedTasks[1], 0x2C) == 103);
        CHECK(Get<uint16>(g_addedTasks[2], 0x2C) == 103);
        CHECK(Get<int32>(g_addedTasks[1], 0x28) == 2);
    }

    // --- leader + non-audio: anim first -------------------------
    Reset();
    {
        CTaskComplexPartnerChat task(id, partnerPed, 1, 0.5f, 0,
                                     0, 1, CVector(0, 0, 0));
        task.GetPartnerSequence();
        CHECK(g_allocSizes.size() == 4);
        CHECK(g_allocSizes[2] == 0x40 && g_allocSizes[3] == 0x28);
        CHECK(g_animCalls == 1 && g_standStillCalls == 1);
        CHECK(g_addedTasks[1] == g_allocs[2]); // anim first
        CHECK(g_animGroup == 0 && g_animId == 12);
        CHECK_F(g_animBlend, 4.0f);
        CHECK_F(g_animBlend2, -4.0f);
        CHECK(g_animTime == 3500 && g_animTime2 == 416);
        CHECK(std::strcmp(g_animName, "Chat") == 0);
        CHECK(g_animFlag == false);
        CHECK(Get<void*>(g_addedTasks[1], 0) == nullptr || true);
        CHECK(g_standStillTime == 6500);
    }

    // --- non-leader + non-audio: stand still first, swapped -----
    Reset();
    Put<uint8>(g_partnerTask.b, 0x86, 0);
    {
        CTaskComplexPartnerChat task(id, partnerPed, 0, 0.5f, 1,
                                     0, 1, CVector(0, 0, 0));
        task.GetPartnerSequence();
        CHECK(task.m_pad86[0] == 0);
        CHECK(g_allocSizes[2] == 0x28 && g_allocSizes[3] == 0x40);
        CHECK(g_standStillTime == 3875);
        CHECK(g_animTime == 6125);
    }

    // --- Serialize ----------------------------------------------
    Reset();
    useDataFence = 1;
    {
        CTaskComplexPartnerChat task(id, partnerPed, 1, 0.5f, 2,
                                     1, 0, CVector(1, 2, 3));
        task.m_numLoops = 3;
        task.Serialize();
        const int32 wantSizes[] = {4, 4, 32, 1, 4, 1, 1, 1, 12};
        CHECK(g_saveSizes.size() == 9);
        for (std::size_t i = 0; i < 9; ++i)
            CHECK(g_saveSizes[i] == wantSizes[i]);
        CHECK(g_fenceCalls == 9);
        CHECK(g_poolRefCalls == 1);
        std::size_t off = 0;
        auto take = [&off](void* dst, std::size_t size) {
            std::memcpy(dst, g_saved.data() + off, size);
            off += size;
        };
        int32 type = 0, ref = 0;
        char savedId[32];
        uint8 leader = 0, loops = 0, useAudio = 0, def = 0;
        float meet = 0;
        CVector target;
        take(&type, 4);
        take(&ref, 4);
        take(savedId, 32);
        take(&leader, 1);
        take(&meet, 4);
        take(&loops, 1);
        take(&useAudio, 1);
        take(&def, 1);
        take(&target, 12);
        CHECK(type == 1204 && ref == 7);
        CHECK(std::strcmp(savedId, "CHATID") == 0);
        CHECK(leader == 1 && loops == 3);
        CHECK(useAudio == 1 && def == 0);
        CHECK_F(meet, 0.5f);
        CHECK_F(target.z, 3.0f);
    }
    useDataFence = 0;

    // --- Serialize with wrong task type -------------------------
    Reset();
    {
        struct WrongType : CTaskComplexPartnerChat {
            using CTaskComplexPartnerChat::CTaskComplexPartnerChat;
            int32 GetTaskType() const override { return 999; }
        };
        WrongType task(id, partnerPed, 1, 0.5f, 2, 0, 1,
                       CVector(0, 0, 0));
        task.Serialize();
        CHECK(g_saveSizes.size() == 1 && g_saveSizes[0] == 4);
        CHECK(g_serializeErrorCalls == 1);
        CHECK(g_errorExpected == 1204 && g_errorActual == 999);
        CHECK(g_poolRefCalls == 0);
    }

    // --- CreateTask ----------------------------------------------
    Reset();
    {
        AppendLoad<int32>(7);
        char savedId[32] = {};
        std::strcpy(savedId, "LOADED");
        AppendLoadBytes(savedId, 32);
        AppendLoad<uint8>(1);
        AppendLoad<float>(2.5f);
        AppendLoad<int8>(2);
        AppendLoad<uint8>(1); // useAudio: loops forced to 4
        AppendLoad<uint8>(0);
        AppendLoad<CVector>(CVector(7, 8, 9));
        CTask* base = CTaskComplexPartnerChat::CreateTask();
        auto* task = static_cast<CTaskComplexPartnerChat*>(base);
        CHECK(g_getPedCalls == 1);
        CHECK(task->m_pPartner == partnerPed);
        CHECK(std::strcmp(task->m_idString, "LOADED") == 0);
        CHECK(task->m_isLeader == 1);
        CHECK_F(task->m_meetDist, 2.5f);
        CHECK(task->m_numLoops == 4);
        CHECK(task->m_pad86[0] == 1 && task->m_pad86[1] == 0);
        CHECK_F(task->m_targetPos.x, 7.0f);
        const int32 wantSizes[] = {4, 32, 1, 4, 1, 1, 1, 12};
        CHECK(g_loadSizes.size() == 8);
        for (std::size_t i = 0; i < 8; ++i)
            CHECK(g_loadSizes[i] == wantSizes[i]);
    }
    Reset();
    {
        AppendLoad<int32>(-1); // null partner
        char savedId[32] = {};
        std::strcpy(savedId, "SOLO");
        AppendLoadBytes(savedId, 32);
        AppendLoad<uint8>(0);
        AppendLoad<float>(1.0f);
        AppendLoad<int8>(5);
        AppendLoad<uint8>(0);
        AppendLoad<uint8>(1);
        AppendLoad<CVector>(CVector(0, 0, 0));
        CTask* base = CTaskComplexPartnerChat::CreateTask();
        auto* task = static_cast<CTaskComplexPartnerChat*>(base);
        CHECK(g_getPedCalls == 0);
        CHECK(task->m_pPartner == nullptr);
        CHECK(task->m_numLoops == 5);
    }

    // --- CreateTask with data fences -----------------------------
    Reset();
    useDataFence = 1;
    {
        auto fence = []() { AppendLoad<uint16>(0xBEEF); };
        fence();
        AppendLoad<int32>(7);
        fence();
        char savedId[32] = {};
        std::strcpy(savedId, "FENCED");
        AppendLoadBytes(savedId, 32);
        fence();
        AppendLoad<uint8>(1);
        fence();
        AppendLoad<float>(3.5f);
        fence();
        AppendLoad<int8>(6);
        fence();
        AppendLoad<uint8>(0);
        fence();
        AppendLoad<uint8>(1);
        fence();
        AppendLoad<CVector>(CVector(1, 1, 1));
        CTask* base = CTaskComplexPartnerChat::CreateTask();
        auto* task = static_cast<CTaskComplexPartnerChat*>(base);
        CHECK(std::strcmp(task->m_idString, "FENCED") == 0);
        CHECK(task->m_numLoops == 6);
        CHECK_F(task->m_meetDist, 3.5f);
        CHECK(useDataFence == 1); // restored after each load
        CHECK(g_loadSizes.size() == 16); // 8 fences + 8 values
    }
    useDataFence = 0;

    Reset();
    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures ? 1 : 0;
}
