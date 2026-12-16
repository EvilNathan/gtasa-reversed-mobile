// Host tests for CTaskSimpleUseAtm
// (source/game/Task/TaskSimpleUseAtm.cpp). Stubs for
// already-reversed symbols (CTask new/delete/StopTimer,
// CTaskSimple GetSubTask/IsSimpleTask/SetPedPosition and
// dtor, CTaskSimpleRunAnim ctor/GetTaskType/ProcessPed,
// CAnimBlendAssociation::SetFinishCallback,
// _SaveDataToWorkBuffer) are weak, attribute in front of
// the out-of-line definition; the not-yet-reversed base
// entries with weak inert stubs in
// tests/collision_stubs.cpp (CTaskSimpleAnim::
// MakeAbortable, CDefaultAnimCallback::DefaultAnimCB,
// AddDataFence, ClassSerializeError) are strong. No
// libc/libm/std::/global new/delete stubs and no stub
// for this class's own vtable/typeinfo; the base-class
// vtable/typeinfo storage is provided like the other
// task tests. malloc/free are real. Reversed !=
// verified: these tests pin the behaviour read from the
// disassembly, not device behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleUseAtm.h"

#define CHECK(cond)                                              \
    do {                                                         \
        if (!(cond)) {                                           \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__,  \
                        #cond);                                  \
            return 1;                                            \
        }                                                        \
    } while (0)

namespace {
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

using Self = CTaskSimpleUseAtm;

alignas(8) char g_animRaw[0x100];
alignas(8) char g_pedRaw[0x100];

int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
void* g_lastDeleted = nullptr;
int g_runAnimCtorCalls = 0;
int32 g_ctorGroup = -1, g_ctorAnim = -1, g_ctorType = -1;
float g_ctorBlend = 0.0f;
std::string g_ctorName;
bool g_ctorHold = true;
int g_simpleDtorCalls = 0;
struct CallbackCall {
    void* assoc;
    void* callback;
    void* data;
};
std::vector<CallbackCall> g_finishCalls;
uint8 g_saved[64];
int g_savedLen = 0, g_fenceCalls = 0, g_errorCalls = 0;
int32 g_errorExpected = -1, g_errorActual = -1;
std::string g_events; // F fence, S save, E error

void ResetRecords() {
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_lastDeleted = nullptr;
    g_runAnimCtorCalls = 0;
    g_ctorGroup = g_ctorAnim = g_ctorType = -1;
    g_ctorBlend = 0.0f;
    g_ctorName.clear();
    g_ctorHold = true;
    g_simpleDtorCalls = 0;
    g_finishCalls.clear();
    g_savedLen = g_fenceCalls = g_errorCalls = 0;
    g_errorExpected = g_errorActual = -1;
    g_events.clear();
    std::memset(g_animRaw, 0, sizeof(g_animRaw));
    std::memset(g_pedRaw, 0, sizeof(g_pedRaw));
}

extern "C" {
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCB"
        "EP21CAnimBlendAssociationPv");
} // extern "C"
} // namespace

// --- data globals / base-class storage -------------------
extern "C" {
uint8 g_useDataFence asm("UseDataFence") = 0;
char g_taskSimpleAnimVtable[128] asm("_ZTV15CTaskSimpleAnim");
char g_runAnimVtable[128] asm("_ZTV18CTaskSimpleRunAnim");
char g_runAnimTypeInfo[32] asm("_ZTI18CTaskSimpleRunAnim");
} // extern "C"

// --- weak stubs: already reversed in the ledger ----------
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
extern "C" __attribute__((weak)) void*
StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    return p;
}
extern "C" __attribute__((weak)) void
StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
extern "C" __attribute__((weak)) void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    g_lastDeleted = p;
    std::free(p);
}
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
extern "C" __attribute__((weak)) void
StubStopTimer(void*, const void*) {}
extern "C" __attribute__((weak)) void*
StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
extern "C" __attribute__((weak)) void*
StubGetSubTask(const void*) {
    return nullptr;
}
extern "C" __attribute__((weak)) bool
StubIsSimple(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
extern "C" __attribute__((weak)) bool
StubIsSimple(const void*) {
    return true;
}
extern "C" __attribute__((weak)) bool
StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
extern "C" __attribute__((weak)) bool
StubSetPedPosition(void*, void*) {
    return false;
}
extern "C" __attribute__((weak)) void
StubTaskSimpleDtor(void*) asm("_ZN11CTaskSimpleD2Ev");
extern "C" __attribute__((weak)) void
StubTaskSimpleDtor(void*) {
    ++g_simpleDtorCalls;
}
extern "C" __attribute__((weak)) void StubRunAnimCtor(
    void* self, int32 group, int32 anim, float blend,
    int32 type, const char* name, bool hold)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId"
        "11AnimationIdfiPKcb");
extern "C" __attribute__((weak)) void StubRunAnimCtor(
    void* self, int32 group, int32 anim, float blend,
    int32 type, const char* name, bool hold) {
    ++g_runAnimCtorCalls;
    g_ctorGroup = group;
    g_ctorAnim = anim;
    g_ctorBlend = blend;
    g_ctorType = type;
    g_ctorName = name ? name : "(null)";
    g_ctorHold = hold;
    // Mirror the real base ctor chain's field writes:
    // parent/anim null, flag bits 0..2 from hold (bits
    // 3..7 preserved), group/anim/blend/type stored.
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pAnim
    uint8 flags = static_cast<uint8>(Get<uint8>(self, 0x18) &
                                     0xF8);
    if (hold)
        flags = static_cast<uint8>(flags | 0x4);
    Put<uint8>(self, 0x18, flags);
    Put<int32>(self, 0x1C, group);   // m_animGroup
    Put<int32>(self, 0x20, anim);    // m_animID
    Put<float>(self, 0x24, blend);   // m_fBlendDelta
    Put<uint16>(self, 0x28,
                static_cast<uint16>(type)); // m_iTaskType
}
extern "C" __attribute__((weak)) int32
StubRunAnimGetTaskType(const void* self)
    asm("_ZNK18CTaskSimpleRunAnim11GetTaskTypeEv");
extern "C" __attribute__((weak)) int32
StubRunAnimGetTaskType(const void* self) {
    return Get<uint16>(self, 0x28); // zero-extended
}
extern "C" __attribute__((weak)) bool
StubRunAnimProcessPed(void*, void*)
    asm("_ZN18CTaskSimpleRunAnim10ProcessPedEP4CPed");
extern "C" __attribute__((weak)) bool
StubRunAnimProcessPed(void*, void*) {
    return false;
}
extern "C" __attribute__((weak)) void StubSetFinishCallback(
    void* assoc, void* callback, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackE"
        "PFvPS_PvES1_");
extern "C" __attribute__((weak)) void StubSetFinishCallback(
    void* assoc, void* callback, void* data) {
    g_finishCalls.push_back({assoc, callback, data});
}
extern "C" __attribute__((weak)) void
StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubSaveData(void* data,
                                                   int32 size) {
    g_events += 'S';
    std::memcpy(g_saved + g_savedLen, data, size);
    g_savedLen += size;
}

// --- strong stubs (unmapped / base vtable entries) -------
extern "C" {
bool StubAnimMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
bool StubAnimMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCB"
        "EP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() {
    ++g_fenceCalls;
    g_events += 'F';
}
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
    g_events += 'E';
}
} // extern "C"

namespace {
// Serialize error path needs a lying GetTaskType.
class BadTask : public Self {
public:
    mutable int typeCalls = 0;
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor: inline base build (0, 151, 4.0f, 420,
    // "UseAtm", false) on a 0x30 allocation; flag bits
    // 3..7 and pad bytes keep the poison (0xAB & 0xF8).
    ResetRecords();
    {
        Self* task = new Self();
        CHECK(g_taskNewCalls == 1 && g_lastAllocSize == 0x30);
        CHECK(g_runAnimCtorCalls == 1);
        CHECK(g_ctorGroup == 0 && g_ctorAnim == 151);
        CHECK(g_ctorBlend == 4.0f && g_ctorType == 420);
        CHECK(g_ctorName == "UseAtm" && !g_ctorHold);
        CHECK(task->m_pParent == nullptr);
        CHECK(Get<void*>(task, 0x10) == nullptr); // m_pAnim
        CHECK(Get<uint8>(task, 0x18) == 0xA8);
        CHECK(task->m_animGroup ==
              static_cast<AssocGroupId>(0));
        CHECK(task->m_animID == static_cast<AnimationId>(151));
        CHECK(task->m_fBlendDelta == 4.0f);
        CHECK(task->m_iTaskType == 420);
        CHECK(task->GetTaskType() == 420);
        for (int off : {0x19, 0x1A, 0x1B, 0x2A, 0x2B, 0x2C,
                        0x2D, 0x2E, 0x2F})
            CHECK(Get<uint8>(task, off) == 0xAB);
        delete task;
        CHECK(g_taskDeleteCalls == 1);
        CHECK(g_simpleDtorCalls == 1);
        CHECK(g_finishCalls.empty()); // no anim, no cleanup
    }

    // Clone: ctor re-run, nothing copied from the source
    // (quirk) — mutated fields all reset, source intact.
    ResetRecords();
    {
        Self task;
        task.m_pParent = reinterpret_cast<CTask*>(g_pedRaw);
        Put<void*>(&task, 0x10, g_animRaw); // m_pAnim
        Put<uint8>(&task, 0x18, 0xFF);      // all flag bits
        task.m_animGroup = static_cast<AssocGroupId>(9);
        task.m_animID = static_cast<AnimationId>(9);
        task.m_fBlendDelta = 9.0f;
        task.m_iTaskType = 999;
        Self* clone = static_cast<Self*>(task.Clone());
        CHECK(clone != &task);
        CHECK(g_lastAllocSize == 0x30);
        CHECK(g_ctorGroup == 0 && g_ctorAnim == 151);
        CHECK(g_ctorBlend == 4.0f && g_ctorType == 420);
        CHECK(g_ctorName == "UseAtm" && !g_ctorHold);
        CHECK(clone->m_pParent == nullptr);
        CHECK(Get<void*>(clone, 0x10) == nullptr);
        CHECK(Get<uint8>(clone, 0x18) == 0xA8);
        CHECK(clone->m_iTaskType == 420);
        CHECK(clone->GetTaskType() == 420);
        for (int off : {0x19, 0x1A, 0x1B, 0x2A, 0x2F})
            CHECK(Get<uint8>(clone, off) == 0xAB);
        CHECK(task.m_iTaskType == 999); // source untouched
        CHECK(Get<uint8>(&task, 0x18) == 0xFF);
        delete clone;
        // Stack source: clear m_pAnim so its dtor does not
        // run the anim cleanup on the fake association.
        Put<void*>(&task, 0x10, nullptr);
    }

    // IsInterruptable: always false, ped ignored.
    ResetRecords();
    {
        Self task;
        CHECK(!task.IsInterruptable(nullptr));
        CHECK(!task.IsInterruptable(
            reinterpret_cast<CPed*>(g_pedRaw)));
    }

    // Serialize: only the task type is saved (quirk),
    // fence before the save when UseDataFence is set.
    for (uint8 fence : {uint8(0), uint8(1)}) {
        ResetRecords();
        Self task;
        g_useDataFence = fence;
        task.Serialize();
        CHECK(g_fenceCalls == (fence ? 1 : 0));
        CHECK(g_events == (fence ? "FS" : "S"));
        CHECK(g_savedLen == 4);
        int32 savedType;
        std::memcpy(&savedType, g_saved, 4);
        CHECK(savedType == 420);
        CHECK(g_errorCalls == 0);
        g_useDataFence = 0;
    }

    // Foreign task type: saved, then error; GetTaskType
    // is dispatched virtually at all three sites.
    ResetRecords();
    {
        BadTask task;
        g_useDataFence = 1;
        task.Serialize();
        CHECK(task.typeCalls == 3);
        CHECK(g_events == "FSE");
        CHECK(g_savedLen == 4);
        int32 savedType;
        std::memcpy(&savedType, g_saved, 4);
        CHECK(savedType == 999);
        CHECK(g_errorCalls == 1 && g_errorExpected == 420 &&
              g_errorActual == 999);
        g_useDataFence = 0;
    }

    // Destructor (implicit, Anim cleanup): finish
    // callback reset to DefaultAnimCB with null data,
    // assoc flag bit2 set, blend-out forced to -1 (not
    // holding last frame), then CTask::operator delete.
    ResetRecords();
    {
        Self* task = new Self();
        Put<void*>(task, 0x10, g_animRaw); // m_pAnim
        Put<float>(g_animRaw, 0x30, 1.0f);
        Put<float>(g_animRaw, 0x34, 0.5f);
        void* taskPtr = task;
        delete task;
        CHECK(g_finishCalls.size() == 1);
        CHECK(g_finishCalls[0].assoc == g_animRaw);
        CHECK(g_finishCalls[0].callback ==
              static_cast<void*>(defaultAnimCB));
        CHECK(g_finishCalls[0].data == nullptr);
        CHECK(Get<uint16>(g_animRaw, 0x46) & 4);
        CHECK(Get<float>(g_animRaw, 0x34) == -1.0f);
        CHECK(g_taskDeleteCalls == 1 &&
              g_lastDeleted == taskPtr);
        CHECK(g_simpleDtorCalls == 1);
    }

    std::printf("test_task_simple_use_atm OK\n");
    return 0;
}
