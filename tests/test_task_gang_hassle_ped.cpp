// Host tests for CTaskGangHasslePed
// (source/game/Task/TaskGangHasslePed.cpp). Recording fakes
// for every external; stubs for already-reversed symbols are
// weak (attribute in front of the out-of-line definition),
// the unreversed base (CTask/CTaskComplex, which has weak
// inert stubs in tests/collision_stubs.cpp) is strong here.
// No libc/libm/std::/global new/delete or vtable/typeinfo
// stubs for this class (the inline-constructed SeekEntity
// vtables are weak externs in the .cpp and stay null here);
// the base class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the behaviour
// read from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskGangHasslePed.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
bool Near(float a, float b) { return std::fabs(a - b) < 0.0001f; }

struct Raw {
    alignas(8) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
    void Clear() { std::memset(b, 0, sizeof(b)); }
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

Raw g_ped, g_target, g_intel, g_sub, g_playerPed, g_playerVehicle;
void* g_subVtable[16];
int g_subType = 907;
int32 FakeSubType(const void*) { return g_subType; }

bool g_busy = true;
uint8 g_handSignal = 0;
int g_blockIndex = 2;
void* g_secondary = nullptr;
std::vector<std::size_t> g_allocSizes;
std::vector<uint16> g_sayPhrases;
int g_registerCalls = 0, g_cleanUpCalls = 0;
void* g_lastRegisterEntity = nullptr;
void** g_lastRegisterRef = nullptr;
int g_addRefCalls = 0, g_removeRefCalls = 0, g_requestModel = -1;
int g_requestFlags = -1, g_busyCalls = 0;
int g_killCalls = 0, g_handSignalTaskCalls = 0, g_abuseCalls = 0;
void* g_killTarget = nullptr;
int32 g_killDuration = 0, g_killCompetence = 0;
void* g_abusePed = nullptr;
void* g_abuseOther = nullptr;
int g_runAnimCalls = 0, g_runAnimGroup = -1, g_runAnimAnim = -1;
float g_runAnimBlend = 0;
int g_setSecondarySlot = -1;
void* g_setSecondaryTask = nullptr;
void* g_setSecondaryManager = nullptr;

void ResetRecords() {
    g_allocSizes.clear();
    g_sayPhrases.clear();
    g_registerCalls = g_cleanUpCalls = 0;
    g_addRefCalls = g_removeRefCalls = g_busyCalls = 0;
    g_requestModel = -1;
    g_killCalls = g_handSignalTaskCalls = g_abuseCalls = 0;
    g_runAnimCalls = 0;
    g_setSecondarySlot = -1;
    g_setSecondaryTask = nullptr;
}

// Find an srand seed whose n-th rand01 satisfies pred(value).
template <typename Pred>
unsigned FindSeed(int nth, Pred pred) {
    for (unsigned seed = 1; seed < 1000000; ++seed) {
        std::srand(seed);
        float v = 0;
        for (int i = 0; i < nth; ++i)
            v = static_cast<float>(std::rand() & 0xFFFF) *
                (1.0f / 65536.0f);
        if (pred(v))
            return seed;
    }
    return 1;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
__attribute__((weak)) int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 100000;
__attribute__((weak)) char worldPlayers[2 * 0x1D8]
    asm("_ZN6CWorld7PlayersE");
__attribute__((weak)) uint8 playerInFocus
    asm("_ZN6CWorld13PlayerInFocusE") = 0;
__attribute__((weak)) char animBlocks[0x20 * 8]
    asm("_ZN12CAnimManager14ms_aAnimBlocksE");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* e, void** r)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* e, void** r) {
    ++g_registerCalls;
    g_lastRegisterEntity = e;
    g_lastRegisterRef = r;
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32,
                                  float, uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 phrase, uint32,
                                  float, uint8, uint8, uint8) {
    g_sayPhrases.push_back(phrase);
}
__attribute__((weak)) uint8 StubHandSignal(void*)
    asm("_ZN4CPed19IsPlayingHandSignalEv");
__attribute__((weak)) uint8 StubHandSignal(void*) {
    return g_handSignal;
}
__attribute__((weak)) int32 StubBlockIndex(const char*)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
__attribute__((weak)) int32 StubBlockIndex(const char*) {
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
__attribute__((weak)) bool StubIsVeryBusy()
    asm("_ZN10CStreaming10IsVeryBusyEv");
__attribute__((weak)) bool StubIsVeryBusy() {
    ++g_busyCalls;
    return g_busy;
}
__attribute__((weak)) void StubRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void StubRequestModel(int32 model, int32 flags) {
    g_requestModel = model;
    g_requestFlags = flags;
}
__attribute__((weak)) void* StubGetSecondary(const void*, int32)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
__attribute__((weak)) void* StubGetSecondary(const void*, int32) {
    return g_secondary;
}
__attribute__((weak)) void StubSetSecondary(void* manager, void* task,
                                           int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
__attribute__((weak)) void StubSetSecondary(void* manager, void* task,
                                           int32 slot) {
    g_setSecondaryManager = manager;
    g_setSecondaryTask = task;
    g_setSecondarySlot = slot;
}
__attribute__((weak)) void StubRunAnimCtor(void*, int32 group,
                                          int32 anim, float blend,
                                          bool)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
__attribute__((weak)) void StubRunAnimCtor(void*, int32 group,
                                          int32 anim, float blend,
                                          bool) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
}
__attribute__((weak)) void StubKillCtor(void*, void* target,
                                        int32 duration, uint32, uint32,
                                        uint32, int32 competence)
    asm("_ZN25CTaskComplexKillPedOnFootC1EP4CPedijjji");
__attribute__((weak)) void StubKillCtor(void*, void* target,
                                        int32 duration, uint32, uint32,
                                        uint32, int32 competence) {
    ++g_killCalls;
    g_killTarget = target;
    g_killDuration = duration;
    g_killCompetence = competence;
}
__attribute__((weak)) void StubHandSignalCtor(void*, int32, float)
    asm("_ZN30CTaskComplexPlayHandSignalAnimC1E11AnimationIdf");
__attribute__((weak)) void StubHandSignalCtor(void*, int32, float) {
    ++g_handSignalTaskCalls;
}
__attribute__((weak)) void StubAbuseSpeech(void* ped, void* other)
    asm("_ZN22CTaskComplexGangLeader17DoGangAbuseSpeechEP4CPedS1_");
__attribute__((weak)) void StubAbuseSpeech(void* ped, void* other) {
    ++g_abuseCalls;
    g_abusePed = ped;
    g_abuseOther = other;
}
} // extern "C"

// --- strong stubs (base not reversed yet) -----------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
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
bool StubComplexAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

namespace {
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CPed* Target() { return reinterpret_cast<CPed*>(g_target.b); }

void Setup() {
    g_ped.Clear();
    g_target.Clear();
    g_intel.Clear();
    g_sub.Clear();
    g_playerPed.Clear();
    g_playerVehicle.Clear();
    std::memset(worldPlayers, 0, sizeof(worldPlayers));
    std::memset(animBlocks, 0, sizeof(animBlocks));
    g_busy = true;
    g_handSignal = 0;
    g_secondary = nullptr;
    g_subType = 907;
    timeInMilliseconds = 100000;
    playerInFocus = 0;
    for (void*& s : g_subVtable)
        s = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(worldPlayers, 0, g_playerPed.b);
    animBlocks[g_blockIndex * 0x20 + 0x10] = 1; // loaded
    ResetRecords();
}

CTaskGangHasslePed* MakeTask(int32 type = 1, int32 min = 12000,
                             int32 max = 20000) {
    auto* task = new CTaskGangHasslePed(Target(), type, min, max);
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
    ResetRecords();
    return task;
}
void FreeTask(CTaskGangHasslePed* task) { std::free(task); }

void CheckSeek(CTask* seek) {
    CHECK(seek != nullptr);
    CHECK(g_allocSizes.back() == 0x60);
    CHECK(Get<void*>(seek, 0x18) == g_target.b);
    CHECK(Get<int32>(seek, 0x20) == 999999);
    CHECK(Get<int32>(seek, 0x24) == 1000);
    const float dist = Get<float>(seek, 0x28);
    CHECK(dist >= 3.0f && dist < 5.0f);
    CHECK(Near(Get<float>(seek, 0x2C), 2.0f));
    CHECK(Near(Get<float>(seek, 0x30), 0.0f));
    CHECK(Near(Get<float>(seek, 0x34), 2.0f));
    CHECK(Get<uint64>(seek, 0x38) == 0);
    CHECK(Get<uint16>(seek, 0x40) == 0);
    CHECK(Get<uint8>(seek, 0x42) == 0xAB); // untouched quirk
    CHECK(Get<uint64>(seek, 0x44) == 0);
    CHECK(Get<uint16>(seek, 0x4C) == 0);
    CHECK(Get<uint8>(seek, 0x4E) == 0xAB); // untouched quirk
    CHECK(Get<int32>(seek, 0x58) == 6);
    CHECK(Get<uint8>(seek, 0x5C) == 0xA2); // (0xAB & 0xF0) | 2
    CHECK(g_registerCalls == 1);
    CHECK(g_lastRegisterEntity == g_target.b);
}
} // namespace

int main() {
    // ctor quirks + dtor
    Setup();
    {
        alignas(8) char buf[0x40];
        std::memset(buf, 0xAB, sizeof(buf));
        auto* task =
            ::new (buf) CTaskGangHasslePed(Target(), 2, 12000, 20000);
        CHECK(task->m_pPed == Target());
        CHECK(task->m_hassleType == 2);
        CHECK(task->m_hassleTimeMin == 12000);
        CHECK(task->m_hassleTimeMax == 20000);
        CHECK(task->m_animsReferenced == 0);
        CHECK(Get<uint8>(buf, 0x2D) == 0xAB); // padding untouched
        CHECK(task->m_timer.m_iStartTime == 0);
        CHECK(task->m_timer.m_iDuration == 0);
        CHECK(task->m_timer.m_bIsActive == 0);
        CHECK(task->m_timer.m_bIsStopped == 0);
        CHECK(Get<uint8>(buf, 0x3A) == 0); // timer pad zeroed
        CHECK(g_registerCalls == 1);
        CHECK(g_lastRegisterRef ==
              reinterpret_cast<void**>(&task->m_pPed));
        task->m_animsReferenced = 1;
        task->~CTaskGangHasslePed();
        CHECK(g_cleanUpCalls == 1);
        CHECK(g_removeRefCalls == 1);
        CHECK(task->m_animsReferenced == 0);
    }
    // ctor/dtor with null ped: no register/cleanup
    Setup();
    {
        CTaskGangHasslePed task(nullptr, 0, 1, 2);
        CHECK(g_registerCalls == 0);
        task.~CTaskGangHasslePed();
        CHECK(g_cleanUpCalls == 0);
        CHECK(task.CreateFirstSubTask(Ped()) == nullptr);
        CHECK(task.ControlSubTask(Ped()) == nullptr);
    }
    // Clone + GetTaskType
    Setup();
    {
        auto* task = MakeTask(2, 5000, 9000);
        task->m_animsReferenced = 1;
        task->m_timer.m_bIsActive = 1;
        CHECK(task->GetTaskType() == 1212);
        CTask* clone = task->Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x40);
        auto* c = static_cast<CTaskGangHasslePed*>(clone);
        CHECK(c->m_pPed == Target() && c->m_hassleType == 2);
        CHECK(c->m_hassleTimeMin == 5000 &&
              c->m_hassleTimeMax == 9000);
        CHECK(c->m_animsReferenced == 0);
        CHECK(c->m_timer.m_bIsActive == 0);
        CHECK(g_registerCalls == 1);
        std::free(clone);
        FreeTask(task);
    }
    // CreateFirstSubTask: timer + seek; CreateNext: kill gate
    Setup();
    {
        auto* task = MakeTask();
        CTask* first = task->CreateFirstSubTask(Ped());
        CheckSeek(first);
        CHECK(task->m_timer.m_iStartTime == timeInMilliseconds);
        CHECK(task->m_timer.m_iDuration >= 12000 &&
              task->m_timer.m_iDuration < 20000);
        CHECK(task->m_timer.m_bIsActive == 1);
        std::free(first);
        ResetRecords();
        g_subType = 1000;
        CHECK(task->CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_allocSizes.empty());
        g_subType = 907;
        CTask* next = task->CreateNextSubTask(Ped());
        CheckSeek(next);
        std::free(next);
        FreeTask(task);
    }
    // Control: timer out by hassle type
    Setup();
    {
        auto* task = MakeTask(2);
        task->m_timer.m_iStartTime = 0;
        task->m_timer.m_iDuration = 10;
        task->m_timer.m_bIsActive = 1;
        CTask* kill = task->ControlSubTask(Ped());
        CHECK(kill != nullptr && g_killCalls == 1);
        CHECK(g_killTarget == g_target.b && g_killDuration == -1);
        CHECK(g_killCompetence == 1);
        CHECK(g_allocSizes.back() == 0x50);
        CHECK(g_abuseCalls == 0); // returns before speech
        std::free(kill);
        g_subType = 1000; // already killing: fall through
        ResetRecords();
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_killCalls == 0 && g_abuseCalls == 1);
        CHECK(g_abusePed == g_ped.b && g_abuseOther == g_target.b);
        task->m_hassleType = 3; // other type: task ends
        g_subType = 907;
        CHECK(task->ControlSubTask(Ped()) == nullptr);
        task->m_hassleType = 1; // hassle only: fall through
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        // stopped timer restarts from now, not out of time
        task->m_hassleType = 2;
        task->m_timer.m_bIsStopped = 1;
        task->m_timer.m_iDuration = 100000;
        task->ControlSubTask(Ped());
        CHECK(task->m_timer.m_bIsStopped == 0);
        CHECK(task->m_timer.m_iStartTime == timeInMilliseconds);
        CHECK(g_killCalls == 0);
        FreeTask(task);
    }
    // Control: anim add / remove / request / fast player vehicle
    Setup();
    {
        auto* task = MakeTask(0);
        g_busy = false;
        CHECK(task->ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_addRefCalls == 1 && task->m_animsReferenced == 1);
        CHECK(g_sayPhrases.size() == 1 && g_sayPhrases[0] == 86);
        g_busy = true;
        task->ControlSubTask(Ped());
        CHECK(g_removeRefCalls == 1 && task->m_animsReferenced == 0);
        animBlocks[g_blockIndex * 0x20 + 0x10] = 0;
        g_busy = false;
        task->ControlSubTask(Ped());
        CHECK(g_requestModel == g_blockIndex + 25575);
        CHECK(g_requestFlags == 8 && task->m_animsReferenced == 0);
        // fast player vehicle: no IsVeryBusy call, anims removed
        task->m_animsReferenced = 1;
        Put<void*>(g_playerPed.b, 0x708, g_playerVehicle.b);
        Put<uint64>(g_playerPed.b, 0x584, 0x100);
        Put<float>(g_playerVehicle.b, 0x68, 1.0f);
        ResetRecords();
        task->ControlSubTask(Ped());
        CHECK(g_busyCalls == 0 && g_removeRefCalls == 1);
        FreeTask(task);
    }
    // Control: secondary-task rolls while anims referenced
    Setup();
    {
        auto* task = MakeTask(1);
        task->m_animsReferenced = 1;
        g_busy = false; // keep referenced
        unsigned seed = FindSeed(1, [](float v) {
            int32 roll = static_cast<int32>(v * 200.0f);
            return roll >= 51 && roll <= 55;
        });
        std::srand(seed);
        task->ControlSubTask(Ped());
        CHECK(g_runAnimCalls == 1 && g_runAnimGroup == 52);
        CHECK(g_runAnimAnim >= 279 && g_runAnimAnim <= 286);
        CHECK(Near(g_runAnimBlend, 4.0f));
        CHECK(g_setSecondarySlot == 4);
        CHECK(g_setSecondaryManager ==
              static_cast<void*>(g_intel.b + 0x8));
        CHECK(g_allocSizes.back() == 0x30);
        std::free(g_setSecondaryTask);
        seed = FindSeed(1, [](float v) {
            return static_cast<int32>(v * 200.0f) == 100;
        });
        std::srand(seed);
        ResetRecords();
        task->ControlSubTask(Ped());
        CHECK(g_handSignalTaskCalls == 1 && g_runAnimCalls == 0);
        CHECK(g_setSecondarySlot == 4);
        CHECK(g_allocSizes.back() == 0x28);
        std::free(g_setSecondaryTask);
        // other rolls: nothing; hand signal playing: nothing;
        // secondary occupied: nothing
        seed = FindSeed(1, [](float v) {
            int32 roll = static_cast<int32>(v * 200.0f);
            return roll > 55 && roll != 100;
        });
        std::srand(seed);
        ResetRecords();
        task->ControlSubTask(Ped());
        CHECK(g_runAnimCalls == 0 && g_handSignalTaskCalls == 0);
        g_handSignal = 1;
        seed = FindSeed(1, [](float v) {
            return static_cast<int32>(v * 200.0f) == 100;
        });
        std::srand(seed);
        task->ControlSubTask(Ped());
        CHECK(g_handSignalTaskCalls == 0);
        g_handSignal = 0;
        g_secondary = g_sub.b;
        std::srand(seed);
        task->ControlSubTask(Ped());
        CHECK(g_handSignalTaskCalls == 0);
        FreeTask(task);
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures ? 1 : 0;
}
