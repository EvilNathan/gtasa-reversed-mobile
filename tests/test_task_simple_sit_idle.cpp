// Host tests for CTaskSimpleSitIdle
// (source/game/Task/TaskSimpleSitIdle.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front), base/not-yet-reversed ones are strong
// (they have weak inert stubs in collision_stubs.cpp). No
// libc/libm/std:: stubs: rand/sin/cos/malloc/free are real, and
// rand branches are driven by scanning srand seeds for the
// wanted value sequence. Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleSitIdle.h"

namespace {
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

Raw g_ped, g_intel, g_closest, g_matrix, g_anim;
std::vector<std::size_t> g_allocSizes;
int g_blendCalls = 0, g_blendGroup = -1, g_blendAnim = -1;
void* g_blendClump = nullptr;
float g_blendDelta = 0;
void* g_blendResult = nullptr;
int g_finishCbCalls = 0;
void* g_finishCbAnim = nullptr, *g_finishCbFn = nullptr,
      *g_finishCbData = nullptr;
bool g_looking = false;
int g_isLookingCalls = 0, g_abortCalls = 0, g_abortTime = -1;
void* g_abortPed = nullptr;
int g_closestCalls = 0;
const void* g_scannerSeen = nullptr;
void* g_closestResult = nullptr;
struct Look {
    std::string name;
    void *ped, *entity;
    int32 time, arg5, arg9, arg10;
    bool hasPos;
    float pos[3], arg8;
    uint8 arg7, arg11;
};
std::vector<Look> g_looks;
int g_fenceCalls = 0, g_serializeErrors = 0;
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_blendCalls = 0;
    g_blendGroup = g_blendAnim = -1;
    g_blendClump = nullptr;
    g_blendDelta = 0;
    g_blendResult = g_anim.b;
    g_finishCbCalls = 0;
    g_finishCbAnim = g_finishCbFn = g_finishCbData = nullptr;
    g_looking = false;
    g_isLookingCalls = g_abortCalls = 0;
    g_abortTime = -1;
    g_abortPed = nullptr;
    g_closestCalls = 0;
    g_scannerSeen = nullptr;
    g_closestResult = nullptr;
    g_looks.clear();
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    for (Raw* r : {&g_ped, &g_intel, &g_closest, &g_matrix,
                   &g_anim})
        std::memset(r->b, 0, sizeof(r->b));
    // Ped: pos (10,20,30), heading 0, no matrix, clump and
    // intelligence sentinels.
    Put<float>(g_ped.b, 0x8, 10.0f);
    Put<float>(g_ped.b, 0xC, 20.0f);
    Put<float>(g_ped.b, 0x10, 30.0f);
    Put<float>(g_ped.b, 0x14, 0.0f);
    Put<void*>(g_ped.b, 0x20, g_matrix.b); // clump sentinel
    Put<void*>(g_ped.b, 0x538, g_intel.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleSitIdle;
template <typename T>
void PushLoad(T value) {
    const char* p = reinterpret_cast<const char*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
int32 PercentOf(int r) {
    return static_cast<int32>(static_cast<float>(r & 0xFFFF) *
                              1.52587890625e-05f * 100.0f);
}
// First seed whose first n rand() values satisfy pred; leaves
// the generator re-seeded so the code under test sees them.
template <typename Pred>
std::vector<int> SeedFor(int n, Pred pred) {
    for (unsigned seed = 0; seed < 1000000; ++seed) {
        std::srand(seed);
        std::vector<int> values;
        for (int i = 0; i < n; ++i)
            values.push_back(std::rand());
        if (pred(values)) {
            std::srand(seed);
            return values;
        }
    }
    assert(false && "no seed found");
    return {};
}
float SpeedOf(int r) {
    return std::fma(static_cast<float>(r) *
                        4.656612873077393e-10f,
                    0.6f, 0.9f);
}
int32 LookTimeOf(int r) {
    return static_cast<int32>(static_cast<float>(r & 0xFFFF) *
                              1.52587890625e-05f * 5000.0f) +
           3000;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char ikChainManGlobal[64] asm("g_ikChainMan");
int32 timerMsGlobal asm("_ZN6CTimer22m_snTimeInMillisecondsE") =
    100000;
uint8 useDataFence asm("UseDataFence") = 0;
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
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
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                            void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCb(void* anim, void* fn,
                                            void* data) {
    ++g_finishCbCalls;
    g_finishCbAnim = anim;
    g_finishCbFn = fn;
    g_finishCbData = data;
}
__attribute__((weak)) void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
__attribute__((weak)) void StubDefaultCb(void*, void*) {}
__attribute__((weak)) uint8 StubIsLooking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
__attribute__((weak)) uint8 StubIsLooking(void*, void*) {
    ++g_isLookingCalls;
    return g_looking ? 1 : 0;
}
__attribute__((weak)) void StubAbortLookAt(void*, void* ped,
                                            int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
__attribute__((weak)) void StubAbortLookAt(void*, void* ped,
                                            int32 time) {
    ++g_abortCalls;
    g_abortPed = ped;
    g_abortTime = time;
}
__attribute__((weak)) void StubLookAt(
    void*, const char* name, void* ped, void* entity, int32 time,
    int32 arg5, void* pos, uint8 arg7, float arg8, int32 arg9,
    int32 arg10, uint8 arg11)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3d"
        "hfiih");
__attribute__((weak)) void StubLookAt(
    void*, const char* name, void* ped, void* entity, int32 time,
    int32 arg5, void* pos, uint8 arg7, float arg8, int32 arg9,
    int32 arg10, uint8 arg11) {
    Look look{};
    look.name = name;
    look.ped = ped;
    look.entity = entity;
    look.time = time;
    look.arg5 = arg5;
    look.arg9 = arg9;
    look.arg10 = arg10;
    look.arg7 = arg7;
    look.arg11 = arg11;
    look.arg8 = arg8;
    look.hasPos = pos != nullptr;
    if (pos)
        std::memcpy(look.pos, pos, sizeof(look.pos));
    g_looks.push_back(look);
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) {}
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
void StubTaskDelete(void* p) { std::free(p); }
void* StubGetClosest(const void* scanner)
    asm("_ZNK11CPedScanner20GetClosestPedInRangeEv");
void* StubGetClosest(const void* scanner) {
    ++g_closestCalls;
    g_scannerSeen = scanner;
    return g_closestResult;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fenceCalls; }
void StubSerializeError(int32, int32)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32, int32) { ++g_serializeErrors; }
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType.
    ResetFakes();
    timerMsGlobal = 100000;
    {
        Task* task = new Task(5000, 1);
        assert(task->GetTaskType() == 221);
        assert(task->m_sitOnStep == 1 && task->m_iDuration == 5000);
        assert(task->m_pAnim == nullptr);
        assert(task->m_timer.m_iStartTime == 0 &&
               task->m_timer.m_iDuration == 0 &&
               task->m_timer.m_bIsActive == 0 &&
               task->m_timer.m_bIsStopped == 0);
        assert(Get<uint8>(task, 0x11) == 0xAB); // untouched quirk
        assert(Get<uint8>(task, 0x12) == 0xAB);
        assert(Get<uint8>(task, 0x2A) == 0xAB);
        assert(task->m_pParent == nullptr);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iDuration == 5000 && clone->m_sitOnStep == 1);
        assert(clone->m_pAnim == nullptr);
        assert(Get<uint8>(clone, 0x11) == 0xAB);
        delete clone;
        delete task;
    }

    // SetTimer: duration + restart, stopped flag untouched.
    ResetFakes();
    {
        Task task(5000, 0);
        task.m_timer.m_bIsStopped = 1;
        timerMsGlobal = 4242;
        task.SetTimer(700);
        assert(task.m_iDuration == 700);
        assert(task.m_timer.m_iStartTime == 4242 &&
               task.m_timer.m_iDuration == 700 &&
               task.m_timer.m_bIsActive == 1 &&
               task.m_timer.m_bIsStopped == 1);
    }

    // StartAnim: both anim choices, delta 256, speed randomise.
    for (uint8 sit : {uint8(0), uint8(1)}) {
        ResetFakes();
        timerMsGlobal = 9000;
        Task task(5000, sit);
        const auto r = SeedFor(1, [](const std::vector<int>&) {
            return true;
        });
        task.StartAnim(Ped());
        assert(g_blendCalls == 1 && g_blendClump == g_matrix.b);
        assert(g_blendGroup == (sit ? 0x35 : 0));
        assert(g_blendAnim == (sit ? 0x136 : 0x96));
        assert(g_blendDelta == 256.0f);
        assert(task.m_pAnim ==
               reinterpret_cast<CAnimBlendAssociation*>(g_anim.b));
        assert(Get<float>(g_anim.b, 0x3C) == SpeedOf(r[0]));
        assert(task.m_timer.m_iStartTime == 9000 &&
               task.m_timer.m_iDuration == 5000 &&
               task.m_timer.m_bIsActive == 1);
    }
    // Blend failure: anim stays null, no rand consumed.
    ResetFakes();
    {
        Task task(5000, 0);
        g_blendResult = nullptr;
        const auto r = SeedFor(1, [](const std::vector<int>&) {
            return true;
        });
        task.StartAnim(Ped());
        assert(task.m_pAnim == nullptr);
        assert(std::rand() == r[0]);
    }

    // MakeAbortable.
    ResetFakes();
    {
        Task task(5000, 0);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<float>(g_anim.b, 0x34, 4.0f);
        g_looking = true;
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(Get<float>(g_anim.b, 0x34) == -1000.0f);
        assert(g_finishCbCalls == 1 &&
               g_finishCbAnim == g_anim.b &&
               g_finishCbFn ==
                   reinterpret_cast<void*>(&StubDefaultCb) &&
               g_finishCbData == nullptr);
        assert(task.m_pAnim == nullptr);
        assert(g_abortCalls == 1 && g_abortPed == g_ped.b &&
               g_abortTime == 750);
        // Again, no anim and not looking: plain true.
        g_looking = false;
        assert(task.MakeAbortable(Ped(), 2, nullptr));
        assert(g_finishCbCalls == 1 && g_abortCalls == 1);
        // Other priorities: timer re-armed to -1, false.
        for (int32 priority : {0, 1, 3, -1}) {
            timerMsGlobal = 31337;
            assert(!task.MakeAbortable(Ped(), priority, nullptr));
            assert(task.m_iDuration == -1 &&
                   task.m_timer.m_iDuration == -1 &&
                   task.m_timer.m_iStartTime == 31337 &&
                   task.m_timer.m_bIsActive == 1);
        }
    }

    // ProcessPed timer paths (looking, so no look logic).
    ResetFakes();
    {
        Task task(5000, 0);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        g_looking = true;
        timerMsGlobal = 100000;
        assert(!task.ProcessPed(Ped())); // timer inactive
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_iStartTime = 100000;
        task.m_timer.m_iDuration = 5000;
        assert(!task.ProcessPed(Ped())); // not expired
        timerMsGlobal = 104999;
        assert(!task.ProcessPed(Ped()));
        timerMsGlobal = 105000; // start+duration <= now
        assert(task.ProcessPed(Ped()));
        assert(g_abortCalls == 1 && g_abortTime == 750);
        // Stopped timer restarts from now, clears stopped.
        task.m_timer.m_bIsStopped = 1;
        task.m_timer.m_iStartTime = 0;
        timerMsGlobal = 200000;
        assert(!task.ProcessPed(Ped()));
        assert(task.m_timer.m_bIsStopped == 0 &&
               task.m_timer.m_iStartTime == 200000);
        // Unsigned compare: start+duration wraps to 0 <= now.
        task.m_timer.m_iStartTime = -5000;
        task.m_timer.m_iDuration = 5000;
        timerMsGlobal = 1000;
        assert(task.ProcessPed(Ped()));
        // ...but 0x7FFFFFFF+5000 is huge unsigned: not expired.
        task.m_timer.m_iStartTime = 0x7FFFFFFF;
        assert(!task.ProcessPed(Ped()));
    }

    // ProcessPed starts the anim when missing.
    ResetFakes();
    {
        Task task(5000, 1);
        g_looking = true;
        timerMsGlobal = 50000;
        SeedFor(1, [](const std::vector<int>&) { return true; });
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls == 1 && task.m_pAnim != nullptr);
        assert(task.m_timer.m_iStartTime == 50000);
    }

    // Look logic: percent gate fails -> no scanner, no look.
    ResetFakes();
    {
        Task task(5000, 0);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        SeedFor(1, [](const std::vector<int>& v) {
            return PercentOf(v[0]) > 4;
        });
        assert(!task.ProcessPed(Ped())); // timer inactive
        assert(g_closestCalls == 0 && g_looks.empty());
    }

    // Look at closest ped in front (dot > 0.2, percent <= 24).
    ResetFakes();
    {
        Task task(5000, 0);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<float>(g_closest.b, 0x8, 10.0f);
        Put<float>(g_closest.b, 0xC, 25.0f); // 5 ahead (+y fwd)
        Put<float>(g_closest.b, 0x10, 30.0f);
        g_closestResult = g_closest.b;
        const auto r = SeedFor(3, [](const std::vector<int>& v) {
            return PercentOf(v[0]) <= 4 && PercentOf(v[2]) <= 24;
        });
        assert(!task.ProcessPed(Ped()));
        assert(g_closestCalls == 1 &&
               g_scannerSeen ==
                   static_cast<const void*>(g_intel.b + 0x218));
        assert(g_looks.size() == 1);
        const Look& look = g_looks[0];
        assert(look.name == "TaskSitIdle" && look.ped == g_ped.b &&
               look.entity == g_closest.b && !look.hasPos);
        assert(look.time == LookTimeOf(r[1]) && look.arg5 == 5 &&
               look.arg7 == 0 && look.arg8 == 0.25f &&
               look.arg9 == 750 && look.arg10 == 3 &&
               look.arg11 == 0);
    }

    // Closest in front but percent > 24: no look at all (the
    // position fallback is not taken either).
    ResetFakes();
    {
        Task task(5000, 0);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        Put<float>(g_closest.b, 0x8, 10.0f);
        Put<float>(g_closest.b, 0xC, 25.0f);
        Put<float>(g_closest.b, 0x10, 30.0f);
        g_closestResult = g_closest.b;
        SeedFor(3, [](const std::vector<int>& v) {
            return PercentOf(v[0]) <= 4 && PercentOf(v[2]) > 24;
        });
        assert(!task.ProcessPed(Ped()));
        assert(g_looks.empty());
    }

    // No closest ped: look at a random point. Heading 0 gives
    // forward (0,1,0), right (1,0,0).
    ResetFakes();
    {
        Task task(5000, 0);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        const auto r = SeedFor(4, [](const std::vector<int>& v) {
            return PercentOf(v[0]) <= 4;
        });
        assert(!task.ProcessPed(Ped()));
        assert(g_looks.size() == 1);
        const Look& look = g_looks[0];
        const float fwdScale = std::fma(
            static_cast<float>(r[2]) * 4.656612873077393e-10f,
            4.0f, 1.0f);
        const float rightScale = std::fma(
            static_cast<float>(r[3]) * 4.656612873077393e-10f,
            8.0f, -4.0f);
        assert(look.entity == nullptr && look.hasPos &&
               look.arg5 == -1 && look.time == LookTimeOf(r[1]));
        assert(look.pos[0] == std::fma(1.0f, rightScale, 10.0f));
        assert(look.pos[1] == std::fma(1.0f, fwdScale, 20.0f));
        assert(look.pos[2] == 30.0f);
    }

    // Closest behind (dot <= 0.2): position fallback, matrix
    // paths for ped pos/forward/right.
    ResetFakes();
    {
        Task task(5000, 0);
        task.m_pAnim =
            reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
        // Ped matrix: right (1,0,0), forward (0,1,0),
        // pos (1,2,3).
        Put<float>(g_matrix.b, 0x0, 1.0f);
        Put<float>(g_matrix.b, 0x14, 1.0f);
        Put<float>(g_matrix.b, 0x30, 1.0f);
        Put<float>(g_matrix.b, 0x34, 2.0f);
        Put<float>(g_matrix.b, 0x38, 3.0f);
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<float>(g_closest.b, 0x8, 1.0f);
        Put<float>(g_closest.b, 0xC, -3.0f); // behind
        Put<float>(g_closest.b, 0x10, 3.0f);
        g_closestResult = g_closest.b;
        const auto r = SeedFor(4, [](const std::vector<int>& v) {
            return PercentOf(v[0]) <= 4;
        });
        assert(!task.ProcessPed(Ped()));
        assert(g_looks.size() == 1 && g_looks[0].entity == nullptr);
        const float fwdScale = std::fma(
            static_cast<float>(r[2]) * 4.656612873077393e-10f,
            4.0f, 1.0f);
        const float rightScale = std::fma(
            static_cast<float>(r[3]) * 4.656612873077393e-10f,
            8.0f, -4.0f);
        assert(g_looks[0].pos[0] ==
               std::fma(1.0f, rightScale, 1.0f));
        assert(g_looks[0].pos[1] == std::fma(1.0f, fwdScale, 2.0f));
        assert(g_looks[0].pos[2] == 3.0f);
    }

    // Serialize / CreateTask round trip, with and without fence.
    for (uint8 fence : {uint8(0), uint8(1)}) {
        ResetFakes();
        Task task(5000, 1);
        useDataFence = fence;
        task.Serialize();
        assert(g_fenceCalls == (fence ? 3 : 0));
        assert(g_save.size() == 9);
        int32 savedType, savedDuration;
        std::memcpy(&savedType, g_save.data(), 4);
        std::memcpy(&savedDuration, g_save.data() + 4, 4);
        assert(savedType == 221 && savedDuration == 5000);
        assert(static_cast<uint8>(g_save[8]) == 1);
        assert(g_serializeErrors == 0);
        if (fence) {
            PushLoad<uint16>(0);
            PushLoad<int32>(7000);
            PushLoad<uint16>(0);
            PushLoad<uint8>(0);
        } else {
            PushLoad<int32>(7000);
            PushLoad<uint8>(0);
        }
        CTask* created = Task::CreateTask();
        Task* createdTask = static_cast<Task*>(created);
        assert(createdTask->m_iDuration == 7000 &&
               createdTask->m_sitOnStep == 0 &&
               createdTask->m_pAnim == nullptr);
        assert(useDataFence == fence); // restored after fences
        delete created;
        useDataFence = 0;
    }

    std::printf("all tests passed\n");
    return 0;
}
