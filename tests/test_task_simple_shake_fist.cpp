// Host tests for CTaskSimpleShakeFist
// (source/game/Task/TaskSimpleShakeFist.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the definition), the rest are strong
// and live only here. No libc/libm/std:: stubs (malloc/free are
// the real ones), and no stub for this class's own
// vtable/typeinfo (only the base CTaskSimple typeinfo storage,
// like the other task tests). Reversed != verified: these tests
// pin the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleShakeFist.h"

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

using Task = CTaskSimpleShakeFist;

Raw g_ped, g_anim;
void* g_clump = reinterpret_cast<void*>(0xC10);
struct BlendCall {
    void* clump;
    int32 group, anim;
    float blend;
};
std::vector<BlendCall> g_blends;
struct CallbackCall {
    void* assoc;
    void* callback;
    void* data;
};
std::vector<CallbackCall> g_finishCalls, g_deleteCalls;
std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0, g_taskSimpleDtorCalls = 0;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save;

extern "C" {
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

void ResetFakes() {
    g_blends.clear();
    g_finishCalls.clear();
    g_deleteCalls.clear();
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = g_taskSimpleDtorCalls = 0;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_anim.b, 0, sizeof(g_anim.b));
    Put<void*>(g_ped.b, 0x20, g_clump); // ped clump
    Put<float>(g_anim.b, 0x34, 0.5f);
    Put<uint16>(g_anim.b, 0x46, 0x8001);
    useDataFence = 0;
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskSimpleTypeInfo[32] asm("_ZTI11CTaskSimple");
uint8 useDataFenceStorage asm("UseDataFence") = 0;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float blend)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
__attribute__((weak)) void* StubBlendAnimation(void* clump,
                                               int32 group,
                                               int32 anim,
                                               float blend) {
    g_blends.push_back({clump, group, anim, blend});
    return g_anim.b;
}
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetFinishCallback(void* assoc,
                                                 void* callback,
                                                 void* data) {
    g_finishCalls.push_back({assoc, callback, data});
}
__attribute__((weak)) void StubSetDeleteCallback(void* assoc,
                                                 void* callback,
                                                 void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
__attribute__((weak)) void StubSetDeleteCallback(void* assoc,
                                                 void* callback,
                                                 void* data) {
    g_deleteCalls.push_back({assoc, callback, data});
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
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
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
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

namespace {
struct BadTask : Task {
    int32 GetTaskType() const override { return 999; }
};
} // namespace

int main() {
    // Ctor / GetTaskType / Clone (state not copied, quirk).
    ResetFakes();
    {
        Task* task = new Task();
        assert(g_allocSizes.back() == 0x20);
        assert(g_taskSimpleCtorCalls == 1);
        assert(task->GetTaskType() == 302);
        assert(!task->m_bIsFinished && task->m_pAnim == nullptr);
        assert(Get<uint8>(task, 0x11) == 0xAB); // pad untouched
        task->m_bIsFinished = true;
        task->m_pAnim = Anim();
        Task* clone = static_cast<Task*>(task->Clone());
        assert(g_allocSizes.back() == 0x20);
        assert(!clone->m_bIsFinished); // fresh, not copied
        assert(clone->m_pAnim == nullptr);
        assert(clone->GetTaskType() == 302);
        delete clone;
        assert(g_finishCalls.empty()); // clone had no anim
        delete task;
        // Dtor with anim: finish callback reset to default.
        assert(g_finishCalls.size() == 1);
        assert(g_finishCalls[0].assoc == g_anim.b);
        assert(g_finishCalls[0].callback ==
               static_cast<void*>(defaultAnimCB));
        assert(g_finishCalls[0].data == nullptr);
        assert(g_taskSimpleDtorCalls == 2);
    }

    // Dtor does not clear m_pAnim (quirk): explicit dtor on a
    // placement object, then inspect the storage.
    ResetFakes();
    {
        alignas(8) char buf[sizeof(Task)];
        std::memset(buf, 0xAB, sizeof(buf));
        Task* task = ::new (buf) Task();
        task->m_pAnim = Anim();
        task->~Task();
        assert(task->m_pAnim == Anim());
        assert(g_finishCalls.size() == 1);
    }

    // ProcessPed: starts anim 144/group 0/blend 4.0 once, flags
    // bits 3+2 set (others preserved), delete callback (not
    // finish) registered with this; returns false while running,
    // true once finished.
    ResetFakes();
    {
        Task* task = new Task();
        assert(task->ProcessPed(Ped()) == false);
        assert(g_blends.size() == 1);
        assert(g_blends[0].clump == g_clump);
        assert(g_blends[0].group == 0 && g_blends[0].anim == 144);
        assert(g_blends[0].blend == 4.0f);
        assert(task->m_pAnim == Anim());
        assert(Get<uint16>(g_anim.b, 0x46) == (0x8001 | 0xC));
        assert(g_deleteCalls.size() == 1);
        assert(g_deleteCalls[0].assoc == g_anim.b);
        assert(g_deleteCalls[0].callback ==
               reinterpret_cast<void*>(
                   &Task::FinishAnimShakeFistCB));
        assert(g_deleteCalls[0].data == task);
        assert(g_finishCalls.empty());
        // Still running: no second blend.
        assert(task->ProcessPed(Ped()) == false);
        assert(g_blends.size() == 1);
        // Delete callback fires: anim cleared, finished set.
        Task::FinishAnimShakeFistCB(Anim(), task);
        assert(task->m_pAnim == nullptr && task->m_bIsFinished);
        assert(task->ProcessPed(Ped()) == true);
        assert(g_blends.size() == 1);
        delete task;
        assert(g_finishCalls.empty()); // anim already cleared
    }

    // StartAnim directly: overwrites a previous m_pAnim without
    // cleanup (quirk).
    ResetFakes();
    {
        Task* task = new Task();
        task->m_pAnim = Anim();
        task->StartAnim(Ped());
        assert(g_blends.size() == 1 && task->m_pAnim == Anim());
        assert(g_finishCalls.empty());
        task->m_pAnim = nullptr;
        delete task;
    }

    // MakeAbortable: only priority 1/2 abort. Non-aborting
    // priorities still write -4.0f at anim+0x34 but keep the
    // callback and m_pAnim (quirk). No anim: same return values,
    // no callback call.
    for (int32 priority : {-1, 0, 1, 2, 3, 100}) {
        const bool aborts = priority == 1 || priority == 2;
        ResetFakes();
        Task* task = new Task();
        task->m_pAnim = Anim();
        assert(task->MakeAbortable(Ped(), priority, nullptr) ==
               aborts);
        assert(Get<float>(g_anim.b, 0x34) == -4.0f);
        if (aborts) {
            assert(task->m_pAnim == nullptr);
            assert(g_finishCalls.size() == 1);
            assert(g_finishCalls[0].assoc == g_anim.b);
            assert(g_finishCalls[0].callback ==
                   static_cast<void*>(defaultAnimCB));
            assert(g_finishCalls[0].data == nullptr);
        } else {
            assert(task->m_pAnim == Anim());
            assert(g_finishCalls.empty());
            task->m_pAnim = nullptr;
        }
        delete task;

        ResetFakes();
        task = new Task();
        assert(task->MakeAbortable(nullptr, priority, nullptr) ==
               aborts);
        assert(g_finishCalls.empty());
        delete task;
    }

    // Serialize: only the task type int32, fence optional.
    ResetFakes();
    {
        Task* task = new Task();
        task->Serialize();
        assert(g_fenceCalls == 0 && g_serializeErrors == 0);
        assert(g_save.size() == sizeof(int32));
        assert(Get<int32>(g_save.data(), 0) == 302);
        useDataFence = 1;
        g_save.clear();
        task->Serialize();
        assert(g_fenceCalls == 1);
        assert(Get<int32>(g_save.data(), 0) == 302);
        delete task;
    }
    // Virtual GetTaskType mismatch: saved value is the virtual
    // one and ClassSerializeError(302, actual) fires.
    ResetFakes();
    {
        BadTask* task = new BadTask();
        task->Serialize();
        assert(Get<int32>(g_save.data(), 0) == 999);
        assert(g_serializeErrors == 1);
        assert(g_serializeErrorArgs[0] == 302);
        assert(g_serializeErrorArgs[1] == 999);
        delete task;
    }

    std::printf("test_task_simple_shake_fist: OK\n");
    return 0;
}
