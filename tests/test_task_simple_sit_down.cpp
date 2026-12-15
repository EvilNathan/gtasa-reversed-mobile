// Host tests for CTaskSimpleSitDown
// (source/game/Task/TaskSimpleSitDown.cpp). Recording fakes for
// every external; stubs for already-reversed symbols are weak
// (attribute in front of the out-of-line definition), base /
// not-yet-reversed ones with weak inert stubs in
// collision_stubs.cpp are strong. No libc/libm/std:: or
// vtable/typeinfo stubs for this class: malloc/free are real.
// Reversed != verified: these tests pin the behaviour read from
// the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskSimpleSitDown.h"

namespace {
struct Raw {
    alignas(8) char b[0x100];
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

Raw g_ped, g_clump, g_anim;
std::vector<std::size_t> g_allocSizes;
int g_deleteCalls = 0, g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_blendCalls = 0, g_blendGroup = -1, g_blendAnim = -1;
void* g_blendClump = nullptr;
float g_blendDelta = 0;
void* g_blendResult = nullptr;
int g_finishCbCalls = 0;
void* g_finishCbAnim = nullptr, *g_finishCbFn = nullptr,
      *g_finishCbData = nullptr;
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<char> g_save;

void ResetFakes() {
    g_allocSizes.clear();
    g_deleteCalls = g_baseCtorCalls = g_baseDtorCalls = 0;
    g_blendCalls = 0;
    g_blendGroup = g_blendAnim = -1;
    g_blendClump = nullptr;
    g_blendDelta = 0;
    g_blendResult = g_anim.b;
    g_finishCbCalls = 0;
    g_finishCbAnim = g_finishCbFn = g_finishCbData = nullptr;
    g_fenceCalls = g_serializeErrors = 0;
    g_errorExpected = g_errorActual = 0;
    g_save.clear();
    for (Raw* r : {&g_ped, &g_clump, &g_anim})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x20, g_clump.b); // clump sentinel
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskSimpleSitDown;
CAnimBlendAssociation* Anim() {
    return reinterpret_cast<CAnimBlendAssociation*>(g_anim.b);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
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
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
void StubDefaultCb(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
void StubDefaultCb(void*, void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
void StubTaskSimpleDtor(void*) { ++g_baseDtorCalls; }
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
void StubTaskDelete(void* p) {
    ++g_deleteCalls;
    std::free(p);
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize must dispatch GetTaskType virtually (3 calls) and
// take the ClassSerializeError path for a foreign type.
struct WrongType : Task {
    mutable int typeCalls = 0;
    WrongType() : Task(1) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType.
    ResetFakes();
    {
        Task* task = new Task(7); // arbitrary byte kept as-is
        assert(task->GetTaskType() == 220);
        assert(task->m_sitOnStep == 7 && !task->m_bIsFinished);
        assert(task->m_pAnim == nullptr && task->m_pParent == nullptr);
        for (int i = 0x12; i < 0x18; ++i)
            assert(Get<uint8>(task, i) == 0xAB); // untouched pad
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x20);
        // Clone copies only m_sitOnStep.
        task->m_bIsFinished = true;
        task->m_pAnim = Anim();
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_sitOnStep == 7 && !clone->m_bIsFinished);
        assert(clone->m_pAnim == nullptr);
        assert(Get<uint8>(clone, 0x12) == 0xAB);
        delete clone;
        assert(g_deleteCalls == 1);
        task->m_pAnim = nullptr; // keep dtor quiet below
        delete task;
        assert(g_deleteCalls == 2 && g_finishCbCalls == 0);
    }

    // StartAnim: both anim choices, delta 4, finish callback.
    for (uint8 sit : {uint8(0), uint8(1)}) {
        ResetFakes();
        Task task(sit);
        task.StartAnim(Ped());
        assert(g_blendCalls == 1 && g_blendClump == g_clump.b);
        assert(g_blendGroup == (sit ? 0x35 : 0));
        assert(g_blendAnim == (sit ? 0x134 : 0x94));
        assert(g_blendDelta == 4.0f);
        assert(task.m_pAnim == Anim());
        assert(g_finishCbCalls == 1 && g_finishCbAnim == g_anim.b &&
               g_finishCbFn ==
                   reinterpret_cast<void*>(
                       &Task::FinishAnimSitDownCB) &&
               g_finishCbData == &task);
        task.m_pAnim = nullptr;
    }
    // Blend failure: callback still installed on nullptr (quirk).
    ResetFakes();
    {
        Task task(0);
        g_blendResult = nullptr;
        task.StartAnim(Ped());
        assert(task.m_pAnim == nullptr);
        assert(g_finishCbCalls == 1 && g_finishCbAnim == nullptr &&
               g_finishCbData == &task);
    }

    // ProcessPed: finished / anim present / starts anim, then
    // the finish callback flips it to finished.
    ResetFakes();
    {
        Task task(1);
        assert(!task.ProcessPed(Ped())); // starts anim
        assert(g_blendCalls == 1 && g_blendGroup == 0x35 &&
               g_blendAnim == 0x134 && task.m_pAnim == Anim());
        assert(!task.ProcessPed(Ped())); // anim present: no restart
        assert(g_blendCalls == 1);
        using Cb = void (*)(CAnimBlendAssociation*, void*);
        reinterpret_cast<Cb>(g_finishCbFn)(Anim(), g_finishCbData);
        assert(task.m_pAnim == nullptr && task.m_bIsFinished);
        assert(task.ProcessPed(Ped())); // finished
        assert(g_blendCalls == 1);
    }
    // FinishAnimSitDownCB ignores its anim argument.
    ResetFakes();
    {
        Task task(0);
        task.m_pAnim = Anim();
        Task::FinishAnimSitDownCB(nullptr, &task);
        assert(task.m_pAnim == nullptr && task.m_bIsFinished);
    }

    // MakeAbortable priorities 2 / 1 / other, with and without
    // an anim.
    for (int32 priority : {2, 1}) {
        ResetFakes();
        Task task(0);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 4.0f);
        assert(task.MakeAbortable(Ped(), priority, nullptr));
        assert(Get<float>(g_anim.b, 0x34) ==
               (priority == 2 ? -1000.0f : 4.0f));
        assert(g_finishCbCalls == 1 &&
               g_finishCbFn ==
                   reinterpret_cast<void*>(&StubDefaultCb) &&
               g_finishCbData == nullptr);
        assert(task.m_pAnim == nullptr);
        // No anim: still true, no callback.
        assert(task.MakeAbortable(Ped(), priority, nullptr));
        assert(g_finishCbCalls == 1);
    }
    for (int32 priority : {0, 3, -1}) {
        ResetFakes();
        Task task(0);
        task.m_pAnim = Anim();
        Put<float>(g_anim.b, 0x34, 4.0f);
        Put<uint16>(g_anim.b, 0x46, 0x8001);
        assert(!task.MakeAbortable(Ped(), priority, nullptr));
        assert(Get<uint16>(g_anim.b, 0x46) == 0x8005); // bit2 set
        assert(Get<float>(g_anim.b, 0x34) == -4.0f);
        assert(task.m_pAnim == Anim() && g_finishCbCalls == 0);
        task.m_pAnim = nullptr;
        assert(!task.MakeAbortable(Ped(), priority, nullptr));
    }

    // Dtor: live anim gets the default callback, m_pAnim is
    // not nulled (quirk); no anim, no callback.
    ResetFakes();
    {
        alignas(Task) char buf[sizeof(Task)];
        Task* task = ::new (buf) Task(0);
        task->m_pAnim = Anim();
        task->~Task();
        assert(g_finishCbCalls == 1 &&
               g_finishCbAnim == g_anim.b &&
               g_finishCbFn ==
                   reinterpret_cast<void*>(&StubDefaultCb) &&
               g_finishCbData == nullptr);
        assert(task->m_pAnim == Anim()); // quirk: not nulled
        assert(g_baseDtorCalls == 1);
    }
    ResetFakes();
    {
        Task task(0);
    }
    assert(g_finishCbCalls == 0 && g_baseDtorCalls == 1);

    // Serialize, with and without fence: type int + sit byte.
    for (uint8 fence : {uint8(0), uint8(1)}) {
        ResetFakes();
        Task task(1);
        useDataFence = fence;
        task.Serialize();
        assert(g_fenceCalls == (fence ? 2 : 0));
        assert(g_save.size() == 5);
        int32 savedType;
        std::memcpy(&savedType, g_save.data(), 4);
        assert(savedType == 220);
        assert(static_cast<uint8>(g_save[4]) == 1);
        assert(g_serializeErrors == 0);
        useDataFence = 0;
    }
    // Foreign task type: saved, then error, no sit byte.
    ResetFakes();
    {
        WrongType task;
        useDataFence = 1;
        task.Serialize();
        assert(task.typeCalls == 3); // virtual at every site
        assert(g_save.size() == 4 && g_fenceCalls == 1);
        int32 savedType;
        std::memcpy(&savedType, g_save.data(), 4);
        assert(savedType == 999);
        assert(g_serializeErrors == 1 && g_errorExpected == 220 &&
               g_errorActual == 999);
        useDataFence = 0;
    }

    std::printf("all tests passed\n");
    return 0;
}
