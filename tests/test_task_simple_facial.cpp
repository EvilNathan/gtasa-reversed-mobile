// Host tests for CTaskSimpleFacial
// (source/game/Task/TaskSimpleFacial.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the definition), the rest are strong
// and live only here. No libc/libm/std:: stubs (malloc/free/
// rand are the real ones), and no stub for this class's own
// vtable/typeinfo. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <utility>
#include <vector>

#include "game/Task/TaskSimpleFacial.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value,
                sizeof(T));
}
template <typename T>
T Get(const void* p, int offset) {
    T value;
    std::memcpy(&value, static_cast<const char*>(p) + offset,
                sizeof(T));
    return value;
}

using Task = CTaskSimpleFacial;

Raw g_ped, g_assoc;
void* g_clump = reinterpret_cast<void*>(0xC10);
std::vector<std::pair<void*, uint32>> g_assocCalls;
bool g_hasFacialAssoc = false, g_hasTalkingAssoc = false;
struct BlendCall {
    void* clump;
    int32 group, animId;
    float blend;
};
std::vector<BlendCall> g_blendCalls;
std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0, g_taskSimpleDtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save, g_load;
std::size_t g_loadPos = 0;
std::vector<std::pair<int32, bool>> g_loadCalls; // size, fenceOff

void ResetFakes() {
    g_assocCalls.clear();
    g_hasFacialAssoc = g_hasTalkingAssoc = false;
    g_blendCalls.clear();
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = g_taskSimpleDtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    g_loadCalls.clear();
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_assoc.b, 0x5A, sizeof(g_assoc.b));
    Put<void*>(g_ped.b, 0x20, g_clump);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
uint8 useDataFence asm("UseDataFence") = 0;
int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubGetAssociation(void* clump,
                                               uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssociation(void* clump,
                                               uint32 animId) {
    g_assocCalls.emplace_back(clump, animId);
    if (animId == 160)
        return g_hasTalkingAssoc ? static_cast<void*>(g_assoc.b)
                                 : nullptr;
    return g_hasFacialAssoc ? static_cast<void*>(g_assoc.b)
                            : nullptr;
}
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 animId,
                                               float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 animId,
                                               float blend) {
    g_blendCalls.push_back({clump, group, animId, blend});
    return g_assoc.b;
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
    g_loadCalls.emplace_back(size, useDataFence == 0);
    std::memcpy(data, g_load.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_taskSimpleDtorCalls; }
void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
void* StubGetSubTask(const void*) { return nullptr; }
bool StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return true; }
bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
bool StubSetPedPosition(void*, void*) { return false; }
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubFence() asm("_Z12AddDataFencev");
void StubFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

int main() {
    // GetAnimId table + out-of-range (negative included).
    {
        const int32 want[9] = {154, 155, 156, 157, 156,
                               157, -1,  160, 161};
        for (int32 i = 0; i < 9; ++i)
            assert(Task::GetAnimId(i) == want[i]);
        assert(Task::GetAnimId(9) == -1);
        assert(Task::GetAnimId(-1) == -1);
        assert(Task::GetAnimId(1000000) == -1);
    }

    // Ctor / Clone / GetTaskType / dtor.
    ResetFakes();
    {
        Task* task = new Task(3, 2500);
        assert(g_allocSizes.back() == 0x28);
        assert(g_taskSimpleCtorCalls == 1);
        assert(task->GetTaskType() == 303);
        assert(task->m_type == 3 && task->m_duration == 2500);
        assert(task->m_timer.m_iStartTime == 0 &&
               task->m_timer.m_iDuration == 0 &&
               task->m_timer.m_bIsActive == 0 &&
               task->m_timer.m_bIsStopped == 0);
        assert(Get<uint16>(task, 0x1A) == 0); // timer pad zeroed
        assert(Get<uint32>(task, 0x24) == 0xABABABAB); // untouched
        task->m_timer.m_bIsActive = 1;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_type == 3 && clone->m_duration == 2500);
        assert(clone->m_timer.m_bIsActive == 0); // fresh timer
        assert(g_allocSizes.back() == 0x28);
        delete clone;
        delete task;
        assert(g_taskSimpleDtorCalls == 2);
    }

    // MakeAbortable: priority/event ignored, always true,
    // association float +0x34 set to -1 only when present.
    ResetFakes();
    {
        Task task(8, 5000); // chewing -> anim 161
        g_hasFacialAssoc = true;
        assert(task.MakeAbortable(Ped(), 0, nullptr));
        assert(g_assocCalls.size() == 1 &&
               g_assocCalls[0] == std::make_pair(g_clump, 161u));
        assert(Get<float>(g_assoc.b, 0x34) == -1.0f);
        ResetFakes();
        assert(task.MakeAbortable(
            Ped(), 2,
            reinterpret_cast<const CEvent*>(0xE17)));
        assert(Get<float>(g_assoc.b, 0x34) != -1.0f);
        // Type 6 maps to anim -1, queried as 0xFFFFFFFF.
        Task odd(6, 1);
        g_assocCalls.clear();
        assert(odd.MakeAbortable(Ped(), 1, nullptr));
        assert(g_assocCalls[0].second == 0xFFFFFFFFu);
    }

    // ProcessPed: first call blends in + starts timer,
    // returns false; association already present with an
    // inactive timer finishes immediately (quirk).
    ResetFakes();
    {
        timerMs = 1000;
        Task task(4, 2000); // happiness -> 156
        assert(!task.ProcessPed(Ped()));
        assert(g_blendCalls.size() == 1 &&
               g_blendCalls[0].clump == g_clump &&
               g_blendCalls[0].group == 0 &&
               g_blendCalls[0].animId == 156 &&
               g_blendCalls[0].blend == 4.0f);
        assert(task.m_timer.m_bIsActive == 1 &&
               task.m_timer.m_iStartTime == 1000 &&
               task.m_timer.m_iDuration == 2000);
        // Active, not expired -> keep running.
        g_hasFacialAssoc = true;
        timerMs = 2999;
        assert(!task.ProcessPed(Ped()));
        assert(Get<float>(g_assoc.b, 0x34) != -1.0f);
        // Boundary start+duration == now -> expired (unsigned
        // <=), blend killed, finished.
        timerMs = 3000;
        assert(task.ProcessPed(Ped()));
        assert(Get<float>(g_assoc.b, 0x34) == -1.0f);
        // Active but association gone -> finished.
        ResetFakes();
        timerMs = 1000;
        assert(task.ProcessPed(Ped()));
        // Inactive timer + association present -> finished,
        // no blend.
        Task fresh(4, 2000);
        g_hasFacialAssoc = true;
        assert(fresh.ProcessPed(Ped()));
        assert(g_blendCalls.empty());
        assert(fresh.m_timer.m_bIsActive == 0);
    }

    // ProcessPed: stopped timer restarts from now before the
    // expiry check.
    ResetFakes();
    {
        Task task(0, 500);
        task.m_timer.m_bIsActive = 1;
        task.m_timer.m_bIsStopped = 1;
        task.m_timer.m_iStartTime = 10;
        task.m_timer.m_iDuration = 500;
        g_hasFacialAssoc = true;
        timerMs = 10000;
        assert(!task.ProcessPed(Ped())); // restarted, not expired
        assert(task.m_timer.m_bIsStopped == 0 &&
               task.m_timer.m_iStartTime == 10000);
        // Zero duration restarted -> expires at once.
        task.m_timer.m_bIsStopped = 1;
        task.m_timer.m_iDuration = 0;
        assert(task.ProcessPed(Ped()));
        assert(Get<float>(g_assoc.b, 0x34) == -1.0f);
    }

    // ProcessPed: talking association pre-empts a non-talking
    // facial (blend -1, flags |= 4, finished), with or without
    // its own association.
    ResetFakes();
    {
        Task task(3, 2000);
        g_hasTalkingAssoc = true;
        g_hasFacialAssoc = true;
        Put<uint16>(g_assoc.b, 0x46, 0x10);
        assert(task.ProcessPed(Ped()));
        assert(Get<float>(g_assoc.b, 0x34) == -1.0f);
        assert(Get<uint16>(g_assoc.b, 0x46) == 0x14);
        ResetFakes();
        g_hasTalkingAssoc = true;
        assert(task.ProcessPed(Ped())); // no facial assoc
    }

    // ProcessPed: talking facial keeps running; ~40% of
    // frames re-roll assoc +0x3C from a second rand().
    ResetFakes();
    {
        Task task(7, 0);
        g_hasTalkingAssoc = true;
        bool sawRoll = false, sawSkip = false;
        for (unsigned seed = 1; seed < 200 && !(sawRoll && sawSkip);
             ++seed) {
            std::srand(seed);
            const int32 roll = static_cast<int32>(
                static_cast<float>(std::rand() & 0xFFFF) *
                1.52587890625e-05f * 100.0f);
            const float want =
                0.5f + static_cast<float>(std::rand()) *
                           4.656612873077393e-10f * 2.5f;
            std::srand(seed);
            Put<float>(g_assoc.b, 0x3C, -7.0f);
            assert(!task.ProcessPed(Ped()));
            if (roll > 39) {
                assert(Get<float>(g_assoc.b, 0x3C) == -7.0f);
                sawSkip = true;
            } else {
                assert(std::fabs(Get<float>(g_assoc.b, 0x3C) -
                                 want) < 1e-6f);
                sawRoll = true;
            }
        }
        assert(sawRoll && sawSkip);
    }

    // Serialize quirk: saves 303, checks against 202, errors,
    // saves nothing else (with and without data fence).
    ResetFakes();
    {
        Task task(5, 1234);
        useDataFence = 0;
        task.Serialize();
        assert(g_save.size() == sizeof(int32));
        assert(Get<int32>(g_save.data(), 0) == 303);
        assert(g_serializeErrors == 1 &&
               g_serializeErrorArgs[0] == 202 &&
               g_serializeErrorArgs[1] == 303);
        assert(g_fenceCalls == 0);
        ResetFakes();
        useDataFence = 1;
        task.Serialize();
        assert(g_fenceCalls == 1);
        assert(g_save.size() == sizeof(int32));
        useDataFence = 0;
    }

    // CreateTask: loads duration first, then type (quirk),
    // fence word skipped with UseDataFence toggled off.
    ResetFakes();
    {
        useDataFence = 1;
        const uint16 fence = 0xBEEF;
        const int32 duration = 4321, type = 8;
        auto pushRaw = [](const void* p, std::size_t n) {
            const char* c = static_cast<const char*>(p);
            g_load.insert(g_load.end(), c, c + n);
        };
        pushRaw(&fence, 2);
        pushRaw(&duration, 4);
        pushRaw(&fence, 2);
        pushRaw(&type, 4);
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(task->m_type == 8 && task->m_duration == 4321);
        assert(g_allocSizes.back() == 0x28);
        assert(g_loadCalls.size() == 4 &&
               g_loadCalls[0] == std::make_pair(2, true) &&
               g_loadCalls[1] == std::make_pair(4, false) &&
               g_loadCalls[2] == std::make_pair(2, true) &&
               g_loadCalls[3] == std::make_pair(4, false));
        assert(useDataFence == 1); // restored
        delete task;
        useDataFence = 0;
    }

    std::printf("test_task_simple_facial: ok\n");
    return 0;
}
