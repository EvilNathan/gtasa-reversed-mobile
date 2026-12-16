// Host tests for CTaskSimpleScratchHead
// (source/game/Task/TaskSimpleScratchHead.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front of the out-of-line
// definition), base / not-yet-reversed ones are strong. No
// libc/libm/std:: or global new/delete stubs and no stub
// for this class's own vtable/typeinfo (only the base
// CTaskSimpleRunAnim typeinfo/vtable and CTaskSimpleAnim
// vtable storage, like the other task tests). The vptr is never
// asserted. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskSimpleScratchHead.h"

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::fprintf(stderr, "CHECK failed %s:%d: %s\n", __FILE__,  \
                         __LINE__, #cond);                              \
            std::abort();                                               \
        }                                                               \
    } while (0)

extern "C" {
__attribute__((weak)) uint8 useDataFence asm("UseDataFence") = 0;
} // extern "C"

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

using Task = CTaskSimpleScratchHead;

struct CtorCall {
    void* self;
    int32 group;
    int32 anim;
    float blend;
    int32 type;
    std::string name;
    bool hold;
};
struct CallbackCall {
    void* assoc;
    void* callback;
    void* data;
};

std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_deletes;
std::vector<CtorCall> g_ctorCalls;
std::vector<CallbackCall> g_finishCalls;
std::vector<std::string> g_events;
int g_baseDtorCalls = 0;
int g_fenceCalls = 0, g_saveCalls = 0, g_errorCalls = 0;
int32 g_savedValue = 0, g_savedSize = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
// When >= 0, the SaveData fake writes this into the task's
// m_iTaskType mid-Serialize (proves which GetTaskType call
// feeds the saved value / the re-check).
int32 g_mutateTypeOnSave = -1;
void* g_serializingTask = nullptr;

alignas(8) char g_anim[0x100];

extern "C" {
extern char defaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
} // extern "C"

void ResetFakes() {
    g_allocSizes.clear();
    g_deletes.clear();
    g_ctorCalls.clear();
    g_finishCalls.clear();
    g_events.clear();
    g_baseDtorCalls = 0;
    g_fenceCalls = g_saveCalls = g_errorCalls = 0;
    g_savedValue = g_savedSize = 0;
    g_errorExpected = g_errorActual = 0;
    g_mutateTypeOnSave = -1;
    g_serializingTask = nullptr;
    useDataFence = 0;
    std::memset(g_anim, 0, sizeof(g_anim));
}
} // namespace

// --- base class storage (not this class's vtable/typeinfo) ----
extern "C" {
char taskSimpleRunAnimTypeInfo[32] asm("_ZTI18CTaskSimpleRunAnim");
char taskSimpleRunAnimVtable[128] asm("_ZTV18CTaskSimpleRunAnim");
char taskSimpleAnimVtable[128] asm("_ZTV15CTaskSimpleAnim");
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void* StubTaskNew(std::size_t size)
    asm("_ZN5CTasknwEm");
__attribute__((weak)) void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
__attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
__attribute__((weak)) void StubTaskDelete(void* p) {
    g_deletes.push_back(p);
    std::free(p);
}
// CTaskSimpleRunAnim long ctor: records the arguments and
// writes the fields the real ctor writes (flag bits 3..7
// keep the allocation poison, pad bytes untouched).
__attribute__((weak)) void StubRunAnimCtor(void* self, int32 group,
                                          int32 anim, float blend,
                                          int32 type,
                                          const char* name,
                                          bool hold)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationIdfiPKcb");
__attribute__((weak)) void StubRunAnimCtor(void* self, int32 group,
                                          int32 anim, float blend,
                                          int32 type,
                                          const char* name,
                                          bool hold) {
    g_ctorCalls.push_back(
        {self, group, anim, blend, type, name ? name : "", hold});
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pAnim
    uint8 flags = Get<uint8>(self, 0x18);
    Put<uint8>(self, 0x18,
               static_cast<uint8>((flags & 0xF8) | (hold ? 4 : 0)));
    Put<int32>(self, 0x1C, group);
    Put<int32>(self, 0x20, anim);
    Put<float>(self, 0x24, blend);
    Put<uint16>(self, 0x28, static_cast<uint16>(type));
}
__attribute__((weak)) int32 StubGetTaskType(const void* self)
    asm("_ZNK18CTaskSimpleRunAnim11GetTaskTypeEv");
__attribute__((weak)) int32 StubGetTaskType(const void* self) {
    g_events.push_back("type");
    return Get<uint16>(self, 0x28);
}
__attribute__((weak)) bool StubProcessPed(void*, void*)
    asm("_ZN18CTaskSimpleRunAnim10ProcessPedEP4CPed");
__attribute__((weak)) bool StubProcessPed(void*, void*) {
    return false;
}
__attribute__((weak)) void StubSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSaveData(void* data, int32 size) {
    g_events.push_back("save");
    ++g_saveCalls;
    g_savedSize = size;
    std::memcpy(&g_savedValue, data, sizeof(g_savedValue));
    if (g_mutateTypeOnSave >= 0 && g_serializingTask)
        Put<uint16>(g_serializingTask, 0x28,
                    static_cast<uint16>(g_mutateTypeOnSave));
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
__attribute__((weak)) void StubTaskSimpleDtor(void*)
    asm("_ZN11CTaskSimpleD2Ev");
__attribute__((weak)) void StubTaskSimpleDtor(void*) {
    ++g_baseDtorCalls;
}
__attribute__((weak)) void* StubGetSubTask(const void*)
    asm("_ZNK11CTaskSimple10GetSubTaskEv");
__attribute__((weak)) void* StubGetSubTask(const void*) {
    return nullptr;
}
__attribute__((weak)) bool StubIsSimpleTask(const void*)
    asm("_ZNK11CTaskSimple12IsSimpleTaskEv");
__attribute__((weak)) bool StubIsSimpleTask(const void*) {
    return true;
}
__attribute__((weak)) bool StubSetPedPosition(void*, void*)
    asm("_ZN11CTaskSimple14SetPedPositionEP4CPed");
__attribute__((weak)) bool StubSetPedPosition(void*, void*) {
    return false;
}
__attribute__((weak)) void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
__attribute__((weak)) void StubStopTimer(void*, const void*) {}
} // extern "C"

// --- strong stubs (base / not yet reversed) ---------------------
extern "C" {
bool StubAnimMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN15CTaskSimpleAnim13MakeAbortableEP4CPediPK6CEvent");
bool StubAnimMakeAbortable(void*, void*, int32, const void*) {
    return false;
}
void StubDefaultAnimCB(void*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(void*, void*) {}
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() {
    g_events.push_back("fence");
    ++g_fenceCalls;
}
void StubClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubClassSerializeError(int32 expected, int32 actual) {
    g_events.push_back("error");
    ++g_errorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

int main() {
    CHECK(sizeof(Task) == 0x30);

    // Ctor: fixed RunAnim arguments, 0x30 allocation, flag
    // bits 3..7 keep the poison (0xAB & 0xF8), hold bit clear,
    // pad bytes untouched.
    ResetFakes();
    Task* task = new Task();
    CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
    CHECK(g_ctorCalls.size() == 1);
    CHECK(g_ctorCalls[0].self == task);
    CHECK(g_ctorCalls[0].group == 0);
    CHECK(g_ctorCalls[0].anim == 135);
    CHECK(g_ctorCalls[0].blend == 4.0f);
    CHECK(g_ctorCalls[0].type == 421);
    CHECK(g_ctorCalls[0].name == "ScratchHead");
    CHECK(!g_ctorCalls[0].hold);
    CHECK(task->m_pParent == nullptr);
    CHECK(Get<void*>(task, 0x10) == nullptr); // m_pAnim
    CHECK(Get<uint8>(task, 0x18) == 0xA8);
    CHECK(task->m_animGroup == static_cast<AssocGroupId>(0));
    CHECK(task->m_animID == static_cast<AnimationId>(135));
    CHECK(task->m_fBlendDelta == 4.0f);
    CHECK(task->m_iTaskType == 421);
    CHECK(task->GetTaskType() == 421);
    for (int off : {0x19, 0x1A, 0x1B, 0x2A, 0x2B, 0x2C, 0x2D,
                    0x2E, 0x2F})
        CHECK(Get<uint8>(task, off) == 0xAB);

    // IsInterruptable: always false, ped never dereferenced
    // (nullptr is safe), no state change across calls.
    CHECK(!task->IsInterruptable(nullptr));
    CHECK(!task->IsInterruptable(
        reinterpret_cast<const CPed*>(g_anim)));
    CHECK(!task->IsInterruptable(nullptr));
    CHECK(task->m_iTaskType == 421);

    // Clone: fresh fixed construction, nothing copied — even
    // after mutating every field of the original (quirk).
    task->m_pParent = task;
    Put<void*>(task, 0x10, g_anim);
    Put<uint8>(task, 0x18, 0xFF);
    task->m_animGroup = static_cast<AssocGroupId>(9);
    task->m_animID = static_cast<AnimationId>(7);
    task->m_fBlendDelta = 1.5f;
    task->m_iTaskType = 400;
    Task* clone = static_cast<Task*>(task->Clone());
    CHECK(clone != task);
    CHECK(g_allocSizes.size() == 2 && g_allocSizes[1] == 0x30);
    CHECK(g_ctorCalls.size() == 2);
    CHECK(g_ctorCalls[1].self == clone);
    CHECK(g_ctorCalls[1].group == 0 && g_ctorCalls[1].anim == 135);
    CHECK(g_ctorCalls[1].blend == 4.0f);
    CHECK(g_ctorCalls[1].type == 421);
    CHECK(g_ctorCalls[1].name == "ScratchHead");
    CHECK(!g_ctorCalls[1].hold);
    CHECK(clone->m_pParent == nullptr);
    CHECK(Get<void*>(clone, 0x10) == nullptr);
    CHECK(Get<uint8>(clone, 0x18) == 0xA8);
    CHECK(clone->m_iTaskType == 421);
    // Original untouched by Clone.
    CHECK(task->m_iTaskType == 400);
    CHECK(Get<void*>(task, 0x10) == g_anim);
    Put<void*>(task, 0x10, nullptr); // keep dtor quiet below
    delete clone;
    delete task;
    CHECK(g_deletes.size() == 2);
    CHECK(g_baseDtorCalls == 2);
    CHECK(g_finishCalls.empty()); // m_pAnim null: no cleanup

    // Serialize, happy path, fence off: type fetched, saved
    // as 4 bytes, re-checked (two GetTaskType calls total).
    ResetFakes();
    {
        Task t;
        g_events.clear();
        t.Serialize();
        CHECK(g_fenceCalls == 0);
        CHECK(g_saveCalls == 1 && g_savedSize == 4);
        CHECK(g_savedValue == 421);
        CHECK(g_errorCalls == 0);
        CHECK(g_events == std::vector<std::string>(
                              {"type", "save", "type"}));
    }

    // Serialize with the fence on (any nonzero byte): fence
    // added after the type fetch, before the save.
    ResetFakes();
    {
        Task t;
        useDataFence = 0x80;
        g_events.clear();
        t.Serialize();
        CHECK(g_fenceCalls == 1);
        CHECK(g_savedValue == 421);
        CHECK(g_errorCalls == 0);
        CHECK(g_events == std::vector<std::string>(
                              {"type", "fence", "save", "type"}));
    }

    // Serialize with a mutated task type: the wrong id is
    // saved first, then the re-check errors with a third
    // GetTaskType call feeding ClassSerializeError(421, 400).
    ResetFakes();
    {
        Task t;
        t.m_iTaskType = 400;
        g_events.clear();
        t.Serialize();
        CHECK(g_savedValue == 400);
        CHECK(g_errorCalls == 1);
        CHECK(g_errorExpected == 421 && g_errorActual == 400);
        CHECK(g_events == std::vector<std::string>(
                              {"type", "save", "type", "type",
                               "error"}));
    }

    // The saved value is the first fetch: mutating the type
    // to 421 during the save makes the re-check pass, but
    // the saved id stays the stale 400 (quirk).
    ResetFakes();
    {
        Task t;
        t.m_iTaskType = 400;
        g_serializingTask = &t;
        g_mutateTypeOnSave = 421;
        g_events.clear();
        t.Serialize();
        CHECK(g_savedValue == 400);
        CHECK(g_errorCalls == 0);
        CHECK(g_events == std::vector<std::string>(
                              {"type", "save", "type"}));
    }

    // And the reverse: mutating away from 421 during the
    // save errors even though the saved id was correct.
    ResetFakes();
    {
        Task t;
        g_serializingTask = &t;
        g_mutateTypeOnSave = 999;
        g_events.clear();
        t.Serialize();
        CHECK(g_savedValue == 421);
        CHECK(g_errorCalls == 1);
        CHECK(g_errorExpected == 421 && g_errorActual == 999);
    }

    // Destructor with an association: finish callback reset
    // to DefaultAnimCB/null, assoc flag bit2 set, blend-out
    // forced to -1 (not holding last frame), then operator
    // delete. (Anim cleanup inlined here; target D0 calls
    // CTaskSimpleAnim D2 — see header.)
    ResetFakes();
    task = new Task();
    Put<void*>(task, 0x10, g_anim);
    Put<float>(g_anim, 0x30, 1.0f);
    Put<float>(g_anim, 0x34, 0.5f);
    void* taskPtr = task;
    delete task;
    CHECK(g_finishCalls.size() == 1);
    CHECK(g_finishCalls[0].assoc == g_anim);
    CHECK(g_finishCalls[0].callback ==
          static_cast<void*>(defaultAnimCB));
    CHECK(g_finishCalls[0].data == nullptr);
    CHECK(Get<uint16>(g_anim, 0x46) & 4);
    CHECK(Get<float>(g_anim, 0x34) == -1.0f);
    CHECK(g_deletes.size() == 1 && g_deletes[0] == taskPtr);
    CHECK(g_baseDtorCalls == 1);

    std::printf("all tests passed\n");
    return 0;
}
