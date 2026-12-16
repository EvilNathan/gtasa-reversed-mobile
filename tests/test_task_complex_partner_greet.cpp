// Host tests for CTaskComplexPartnerGreet
// (source/game/Task/TaskComplexPartnerGreet.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), the not-yet-reversed base/simple-task symbols
// are strong and live only here. No libc/libm/std::/global
// new/delete or vtable/typeinfo stubs (rand/srand are the
// real libc ones, seeded to predict the sequence times;
// compile with -fno-rtti; the inline-constructed
// CTaskSimpleChat vtable is a weak extern in the .cpp and
// stays null here, so that vtable pointer reads as 0x10 and
// is not asserted). Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexPartnerGreet.h"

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
std::vector<int32> g_standTimes;
std::vector<int32> g_chatTimes;
int g_registerCalls = 0, g_cleanupCalls = 0;
int g_removeAnimsCalls = 0, g_requestConvCalls = 0;
int g_stopHandCalls = 0, g_shouldLoadCalls = 0;
int g_getIndexCalls = 0, g_addRefCalls = 0, g_removeRefCalls = 0;
int g_requestModelCalls = 0, g_turnCalls = 0, g_runAnimCalls = 0;
int g_handSignalCalls = 0, g_chatCalls = 0;
void* g_registerEntity = nullptr;
void* g_convPed = nullptr;
void* g_convPartner = nullptr;
void* g_stopHandPed = nullptr;
void* g_turnEntity = nullptr;
float g_turnA = 0, g_turnB = 0;
int32 g_runAnimGroup = -1, g_runAnimId = -1;
float g_runAnimBlend = 0;
bool g_runAnimFlag = true;
int32 g_chatGroup = -1, g_chatId = -1, g_chatTime2 = -1;
float g_chatBlend = 0, g_chatBlend2 = 0;
const char* g_chatName = nullptr;
bool g_chatFlag = true;
const char* g_indexName = nullptr;
int32 g_addRefIndex = -1, g_removeRefIndex = -1;
int32 g_requestModelId = -1, g_requestModelFlags = -1;
// Fake return values (uint8-wide so the & 0xFF masking in the
// original can be exercised with values above 0xFF via the
// int32 backing store truncated at the stub boundary).
int32 g_requestConvResult = 0;
int32 g_shouldLoadResult = 0;
int32 g_animIndex = 3;

void Reset() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
    g_allocSizes.clear();
    g_addedTasks.clear();
    g_standTimes.clear();
    g_chatTimes.clear();
    g_registerCalls = g_cleanupCalls = g_removeAnimsCalls = 0;
    g_requestConvCalls = g_stopHandCalls = g_shouldLoadCalls = 0;
    g_getIndexCalls = g_addRefCalls = g_removeRefCalls = 0;
    g_requestModelCalls = g_turnCalls = g_runAnimCalls = 0;
    g_handSignalCalls = g_chatCalls = 0;
    g_registerEntity = g_convPed = g_convPartner = nullptr;
    g_stopHandPed = g_turnEntity = nullptr;
    g_runAnimGroup = g_runAnimId = -1;
    g_chatGroup = g_chatId = g_chatTime2 = -1;
    g_indexName = nullptr;
    g_addRefIndex = g_removeRefIndex = -1;
    g_requestModelId = g_requestModelFlags = -1;
    g_requestConvResult = 0;
    g_shouldLoadResult = 0;
    g_animIndex = 3;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_partnerPed.b, 0, sizeof(g_partnerPed.b));
}

// Predict the five rand() draws of GetPartnerSequence for a
// seed, using the same formula as the .cpp.
struct RandPrediction {
    int32 time[4];
    int32 extra;
};
RandPrediction PredictRand(unsigned seed) {
    std::srand(seed);
    RandPrediction p;
    for (int i = 0; i < 4; ++i) {
        const float frac =
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f;
        p.time[i] = static_cast<int32>(frac * 4000.0f) + 3000;
    }
    p.extra = std::rand();
    return p;
}
unsigned FindSeed(bool extraOdd) {
    for (unsigned seed = 1;; ++seed) {
        if ((PredictRand(seed).extra & 1) == (extraOdd ? 1 : 0))
            return seed;
    }
}
} // namespace

// --- globals ---------------------------------------------------
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
        0.25f;
__attribute__((weak)) char animBlocks[0x20 * 8]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE") = {};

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
__attribute__((weak)) uint8 StubRequestConv(void* ped, void* partner)
    asm("_ZN23CAEPedSpeechAudioEntity22RequestPedConversationEP4CPedS1_");
__attribute__((weak)) uint8 StubRequestConv(void* ped,
                                            void* partner) {
    ++g_requestConvCalls;
    g_convPed = ped;
    g_convPartner = partner;
    return static_cast<uint8>(g_requestConvResult);
}
__attribute__((weak)) void StubStopHand(void* ped)
    asm("_ZN4CPed21StopPlayingHandSignalEv");
__attribute__((weak)) void StubStopHand(void* ped) {
    ++g_stopHandCalls;
    g_stopHandPed = ped;
}
__attribute__((weak)) void StubStandStillCtor(void* self,
                                              int32 time, bool,
                                              bool, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
__attribute__((weak)) void StubStandStillCtor(void* self,
                                              int32 time, bool a,
                                              bool b, float radius) {
    CHECK(!a && !b);
    CHECK_F(radius, 8.0f);
    g_standTimes.push_back(time);
    std::memset(self, 0, 0x28);
}
__attribute__((weak)) uint8 StubShouldLoad()
    asm("_ZN22CTaskComplexGangLeader19ShouldLoadGangAnimsEv");
__attribute__((weak)) uint8 StubShouldLoad() {
    ++g_shouldLoadCalls;
    return static_cast<uint8>(g_shouldLoadResult);
}
__attribute__((weak)) int32 StubGetIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
__attribute__((weak)) int32 StubGetIndex(const char* name) {
    ++g_getIndexCalls;
    g_indexName = name;
    return g_animIndex;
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
__attribute__((weak)) void StubRequestModel(int32 model,
                                            int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model,
                                            int32 flags) {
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
__attribute__((weak)) void StubRunTimedAnimCtor(
    void* self, int32 group, int32 anim, float blend,
    float blend2, int32 time, int32 time2, const char* name,
    bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb");
__attribute__((weak)) void StubRunTimedAnimCtor(
    void* self, int32 group, int32 anim, float blend,
    float blend2, int32 time, int32 time2, const char* name,
    bool flag) {
    ++g_chatCalls;
    g_chatGroup = group;
    g_chatId = anim;
    g_chatBlend = blend;
    g_chatBlend2 = blend2;
    g_chatTimes.push_back(time);
    g_chatTime2 = time2;
    g_chatName = name;
    g_chatFlag = flag;
    std::memset(self, 0, 0x40);
}

// --- strong stubs (base / simple tasks not reversed yet) -------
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
void StubDoHandSignalCtor(void* self)
    asm("_ZN23CTaskSimpleDoHandSignalC1Ev");
void StubDoHandSignalCtor(void* self) {
    ++g_handSignalCalls;
    std::memset(self, 0, 0x18);
}

int main() {
    CPed* ped = reinterpret_cast<CPed*>(g_ped.b);
    CPed* partnerPed = reinterpret_cast<CPed*>(g_partnerPed.b);
    char id[] = "GREETID";

    // --- ctor: hard-coded fineTune/numLoops, gangs, 1203 ------
    Reset();
    {
        CTaskComplexPartnerGreet task(id, partnerPed, 1, 0.5f, 2,
                                      CVector(1, 2, 3));
        CHECK(task.GetTaskType() == 1203);
        CHECK(task.m_taskType == 1203);
        CHECK(task.m_subType == 2);
        CHECK(std::strcmp(task.m_animString, "gangs") == 0);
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
    }
    CHECK(g_cleanupCalls == 1 && g_removeAnimsCalls == 1);

    // --- ctor: no partner, isLeader byte kept as-is ------------
    Reset();
    {
        CTaskComplexPartnerGreet task(id, nullptr, 0x7F, 1.5f, -3,
                                      CVector(0, 0, 0));
        CHECK(task.m_isLeader == 0x7F);
        CHECK(task.m_subType == -3);
        CHECK(g_registerCalls == 0);
    }
    CHECK(g_cleanupCalls == 0 && g_removeAnimsCalls == 1);

    // --- Clone goes through the ctor (quirks reset) ------------
    Reset();
    {
        CTaskComplexPartnerGreet task(id, partnerPed, 1, 0.5f, 4,
                                      CVector(4, 5, 6));
        std::strcpy(task.m_idString, "XYZ");
        task.m_numLoops = 0;
        task.m_state = 6;
        task.m_animsReferenced = 1;
        CTask* cloneBase = task.Clone();
        auto* clone =
            static_cast<CTaskComplexPartnerGreet*>(cloneBase);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x90);
        CHECK(clone->m_subType == 4);
        CHECK(clone->m_taskType == 1203);
        CHECK(std::strcmp(clone->m_animString, "gangs") == 0);
        CHECK(clone->m_numLoops == 1 && clone->m_state == 1);
        CHECK(clone->m_animsReferenced == 0);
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

    // --- CreateFirstSubTask: normal path -----------------------
    Reset();
    {
        CTaskComplexPartnerGreet task(id, partnerPed, 1, 0.5f, 0,
                                      CVector(0, 0, 0));
        CTask* sub = task.CreateFirstSubTask(ped);
        CHECK(sub == g_allocs[0]);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x28);
        CHECK(g_standTimes.size() == 1 && g_standTimes[0] == 50);
        CHECK(g_stopHandCalls == 1 && g_stopHandPed == g_ped.b);
        CHECK(g_requestConvCalls == 0); // taskType 1203, not 1204
    }

    // --- CreateFirstSubTask: forced chat branch (quirk) --------
    Reset();
    {
        CTaskComplexPartnerGreet task(id, partnerPed, 1, 0.5f, 0,
                                      CVector(0, 0, 0));
        task.m_taskType = 1204;
        task.m_pad86[0] = 1; // Chat m_useAudio byte
        task.m_pad86[1] = 0; // m_defaultToNonAudio byte
        task.m_subType = 0x12345678;
        g_requestConvResult = 0x100; // & 0xFF == 0: refused
        CHECK(task.CreateFirstSubTask(ped) == nullptr);
        CHECK(g_requestConvCalls == 1);
        CHECK(g_convPed == g_ped.b);
        CHECK(g_convPartner == g_partnerPed.b);
        CHECK(g_stopHandCalls == 0);
        CHECK(g_allocs.empty());
        // Default to non-audio: clears the useAudio byte.
        task.m_pad86[1] = 1;
        CHECK(task.CreateFirstSubTask(ped) != nullptr);
        CHECK(task.m_pad86[0] == 0);
        CHECK(g_stopHandCalls == 1);
        // Conversation granted: byte +0x88 = 1 clobbers the
        // low byte of m_subType in this class.
        task.m_pad86[0] = 1;
        g_requestConvResult = 1;
        CHECK(task.CreateFirstSubTask(ped) != nullptr);
        CHECK(task.m_subType == 0x12345601);
        // Non-leader never enters the branch.
        task.m_isLeader = 0;
        g_requestConvCalls = 0;
        CHECK(task.CreateFirstSubTask(ped) != nullptr);
        CHECK(g_requestConvCalls == 0);
    }

    // --- StreamRequiredAnims matrix ----------------------------
    Reset();
    {
        CTaskComplexPartnerGreet task(id, partnerPed, 1, 0.5f, 0,
                                      CVector(0, 0, 0));
        // Referenced + should load: keep, no index lookup.
        task.m_animsReferenced = 1;
        g_shouldLoadResult = 1;
        task.StreamRequiredAnims();
        CHECK(g_shouldLoadCalls == 1 && g_getIndexCalls == 0);
        CHECK(task.m_animsReferenced == 1);
        // Referenced + should not load: remove ref, clear.
        g_shouldLoadResult = 0;
        task.StreamRequiredAnims();
        CHECK(g_getIndexCalls == 1);
        CHECK(std::strcmp(g_indexName, "gangs") == 0);
        CHECK(g_removeRefCalls == 1 && g_removeRefIndex == 3);
        CHECK(task.m_animsReferenced == 0);
        CHECK(g_addRefCalls == 0 && g_requestModelCalls == 0);
        // Not referenced + should not load: nothing.
        Reset();
        task.m_animsReferenced = 0;
        g_shouldLoadResult = 0;
        task.StreamRequiredAnims();
        CHECK(g_getIndexCalls == 0 && task.m_animsReferenced == 0);
        // Not referenced + should load + block loaded: add ref.
        // (0x101 truncates to a nonzero uint8.)
        g_shouldLoadResult = 0x101;
        animBlocks[3 * 0x20 + 0x10] = 1;
        task.StreamRequiredAnims();
        CHECK(g_addRefCalls == 1 && g_addRefIndex == 3);
        CHECK(task.m_animsReferenced == 1);
        CHECK(g_requestModelCalls == 0);
        // Block not loaded: request model, flag stays clear.
        task.m_animsReferenced = 0;
        animBlocks[3 * 0x20 + 0x10] = 0;
        task.StreamRequiredAnims();
        CHECK(g_requestModelCalls == 1);
        CHECK(g_requestModelId == 3 + 25575);
        CHECK(g_requestModelFlags == 8);
        CHECK(task.m_animsReferenced == 0);
        CHECK(g_addRefCalls == 1); // unchanged
    }

    // --- GetPartnerSequence: leader, extra round ---------------
    {
        const unsigned seed = FindSeed(true);
        const RandPrediction want = PredictRand(seed);
        Reset();
        CTaskComplexPartnerGreet task(id, partnerPed, 1, 0.5f, 2,
                                      CVector(0, 0, 0));
        std::srand(seed);
        CTask* seq = task.GetPartnerSequence();
        CHECK(seq == g_allocs[0]);
        const std::size_t wantSizes[] = {0x70, 0x38, 0x30, 0x18,
                                         0x28, 0x28, 0x40, 0x28,
                                         0x40};
        CHECK(g_allocSizes.size() == 9);
        for (std::size_t i = 0; i < g_allocSizes.size() && i < 9;
             ++i)
            CHECK(g_allocSizes[i] == wantSizes[i]);
        CHECK(g_addedTasks.size() == 8);
        for (std::size_t i = 0; i < g_addedTasks.size(); ++i)
            CHECK(g_addedTasks[i] == g_allocs[i + 1]);
        CHECK(g_turnCalls == 1 && g_turnEntity == g_partnerPed.b);
        CHECK_F(g_turnA, 0.25f);
        CHECK_F(g_turnB, 0.001f);
        CHECK(g_runAnimCalls == 1 && g_runAnimGroup == 52);
        CHECK(g_runAnimId == 291); // subtype 2, leader
        CHECK_F(g_runAnimBlend, 4.0f);
        CHECK(g_runAnimFlag == false);
        CHECK(g_handSignalCalls == 1);
        CHECK(g_standTimes.size() == 3);
        CHECK(g_standTimes[0] == 1000);
        CHECK(g_standTimes[1] == want.time[0]);
        CHECK(g_standTimes[2] == want.time[2]);
        CHECK(g_chatTimes.size() == 2);
        CHECK(g_chatTimes[0] == want.time[1]);
        CHECK(g_chatTimes[1] == want.time[3]);
        CHECK(g_chatGroup == 0 && g_chatId == 12);
        CHECK_F(g_chatBlend, 4.0f);
        CHECK_F(g_chatBlend2, -4.0f);
        CHECK(g_chatTime2 == 416);
        CHECK(std::strcmp(g_chatName, "Chat") == 0);
        CHECK(g_chatFlag == false);
    }

    // --- GetPartnerSequence: non-leader, no extra round --------
    {
        const unsigned seed = FindSeed(false);
        const RandPrediction want = PredictRand(seed);
        Reset();
        CTaskComplexPartnerGreet task(id, partnerPed, 0, 0.5f, 2,
                                      CVector(0, 0, 0));
        std::srand(seed);
        task.GetPartnerSequence();
        const std::size_t wantSizes[] = {0x70, 0x38, 0x30, 0x28,
                                         0x18, 0x40, 0x28};
        CHECK(g_allocSizes.size() == 7);
        for (std::size_t i = 0; i < g_allocSizes.size() && i < 7;
             ++i)
            CHECK(g_allocSizes[i] == wantSizes[i]);
        CHECK(g_runAnimId == 292); // subtype 2, non-leader
        CHECK(g_standTimes.size() == 2);
        CHECK(g_standTimes[0] == 1000);
        CHECK(g_standTimes[1] == want.time[1]);
        CHECK(g_chatTimes.size() == 1);
        CHECK(g_chatTimes[0] == want.time[0]);
    }

    // --- subtype anim table + out-of-range ---------------------
    {
        const int32 wantIds[] = {289, 290, 291, 293, 294, 295};
        for (int32 sub = 0; sub <= 5; ++sub) {
            Reset();
            CTaskComplexPartnerGreet task(id, partnerPed, 1, 0.5f,
                                          sub, CVector(0, 0, 0));
            std::srand(42);
            task.GetPartnerSequence();
            CHECK(g_runAnimCalls == 1);
            CHECK(g_runAnimId == wantIds[sub]);
        }
        // Out of range (incl. negative): no greet anim, but the
        // five rand() draws still happen in order.
        for (int32 sub : {6, -1, 100}) {
            const RandPrediction want = PredictRand(42);
            Reset();
            CTaskComplexPartnerGreet task(id, partnerPed, 1, 0.5f,
                                          sub, CVector(0, 0, 0));
            std::srand(42);
            task.GetPartnerSequence();
            CHECK(g_runAnimCalls == 0);
            CHECK(g_allocSizes.size() ==
                  (want.extra & 1 ? 8u : 6u));
            CHECK(g_standTimes[1] == want.time[0]);
            CHECK(g_chatTimes[0] == want.time[1]);
        }
        // isLeader byte 2 counts as leader everywhere.
        Reset();
        CTaskComplexPartnerGreet task(id, partnerPed, 2, 0.5f, 2,
                                      CVector(0, 0, 0));
        std::srand(42);
        task.GetPartnerSequence();
        CHECK(g_runAnimId == 291);
        CHECK(g_allocSizes[3] == 0x18); // hand signal first
    }

    Reset();
    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures ? 1 : 0;
}
