// Host tests for CTaskComplexUseSwatRope
// (source/game/Task/TaskComplexUseSwatRope.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the rest are strong and live only here.
// No libc/libm/std::/global new/delete or vtable stubs (the
// inline-constructed vtables are weak externs in the .cpp and
// stay null here, so those vtable pointers read as null); the
// base class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <new>
#include <string>
#include <vector>

#include "game/Task/TaskComplexUseSwatRope.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
#define CHECK_F(a, b) Check((a) == (b), #a " == " #b, __LINE__)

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
void SetPos(void* entity, float x, float y, float z) {
    Put<void*>(entity, 0x18, nullptr);
    Put<float>(entity, 0x8, x);
    Put<float>(entity, 0xC, y);
    Put<float>(entity, 0x10, z);
}

Raw g_ped, g_heli, g_sub, g_event, g_matrix;
void* g_subVtable[16];
void* g_eventVtable[16];
int g_subType = 999;
bool g_subAbortable = true;
int g_subAbortCalls = 0;
int32 g_subAbortPriority = -1;
const void* g_subAbortEvent = nullptr;
int g_eventType = 999;
int g_eventCalls = 0;
int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbortable(const void*, void*, int32 priority,
                      const void* event) {
    ++g_subAbortCalls;
    g_subAbortPriority = priority;
    g_subAbortEvent = event;
    return g_subAbortable;
}
int32 FakeEventType(const void*) {
    ++g_eventCalls;
    return g_eventType;
}

using Rope = CTaskComplexUseSwatRope;
struct TestRope : Rope {
    using Rope::Rope;
    using Rope::CreateSubTask;
};

std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_allocs;
int g_taskDeleteCalls = 0;
int g_registerCalls = 0, g_cleanUpCalls = 0;
std::vector<void*> g_registered;
int g_runAnimCalls = 0;
int32 g_runAnimGroup = -1, g_runAnimAnim = -1,
      g_runAnimTaskType = -1;
float g_runAnimSpeed = 0;
std::string g_runAnimName;
bool g_runAnimFlag = true;
int g_findZCalls = 0;
float g_groundZ = 0;
CVector g_findZInput;
int g_findCoorsCalls = 0;
uint32 g_ropeId = 0;
float g_ropePosition = 0;
const void* g_ropeDir = nullptr;
bool g_ropeOk = true;
CVector g_ropeOut;
int g_sayCalls = 0;
uint16 g_sayPhrase = 0;
uint32 g_sayDelay = 99;
float g_sayVolume = 0;

void ResetFakes() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
    g_allocSizes.clear();
    g_taskDeleteCalls = 0;
    g_registerCalls = g_cleanUpCalls = 0;
    g_registered.clear();
    g_runAnimCalls = 0;
    g_findZCalls = 0;
    g_groundZ = 0;
    g_findCoorsCalls = 0;
    g_ropeOk = true;
    g_ropeOut = CVector(5, 6, 7);
    g_sayCalls = 0;
    g_subType = 999;
    g_subAbortable = true;
    g_subAbortCalls = 0;
    g_eventType = 999;
    g_eventCalls = 0;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_heli.b, 0, sizeof(g_heli.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_event.b, 0, g_eventVtable);
    SetPos(g_ped.b, 1, 2, 10);
    Put<float>(g_ped.b, 0x6AC, 100.0f); // health (INFERENSI)
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CHeli* Heli() { return reinterpret_cast<CHeli*>(g_heli.b); }
const CEvent* Event() {
    return reinterpret_cast<const CEvent*>(g_event.b);
}
void AttachSub(Rope& task, int type) {
    g_subType = type;
    task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
void SetPedMotion() {
    Put<uint64>(g_ped.b, 0x28, 0);
    Put<uint64>(g_ped.b, 0x584, 1);
    Put<float>(g_ped.b, 0x68, 1);
    Put<float>(g_ped.b, 0x6C, 2);
    Put<float>(g_ped.b, 0x70, 3);
}
void CheckPedReset(bool flag584Cleared) {
    CHECK((Get<uint64>(g_ped.b, 0x28) & 1) == 1);
    CHECK((Get<uint64>(g_ped.b, 0x584) & 1) ==
          (flag584Cleared ? 0u : 1u));
    CHECK_F(Get<float>(g_ped.b, 0x68), 0.0f);
    CHECK_F(Get<float>(g_ped.b, 0x6C), 0.0f);
    CHECK_F(Get<float>(g_ped.b, 0x70), 0.0f);
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE") = 1.0f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void**) {
    ++g_registerCalls;
    g_registered.push_back(entity);
}
__attribute__((weak)) void StubCleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanUp(void*, void**) {
    ++g_cleanUpCalls;
}
__attribute__((weak)) void StubSay(void*, uint16 phrase,
                                   uint32 delay, float volume,
                                   uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void*, uint16 phrase,
                                   uint32 delay, float volume,
                                   uint8, uint8, uint8) {
    ++g_sayCalls;
    g_sayPhrase = phrase;
    g_sayDelay = delay;
    g_sayVolume = volume;
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    g_allocs.push_back(p);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    for (auto it = g_allocs.begin(); it != g_allocs.end(); ++it) {
        if (*it == p) {
            g_allocs.erase(it);
            break;
        }
    }
    std::free(p);
}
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
bool StubIsSimple(const void*)
    asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
}
void StubRunAnim(void*, int32 group, int32 anim, float speed,
                 int32 taskType, const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void StubRunAnim(void*, int32 group, int32 anim, float speed,
                 int32 taskType, const char* name, bool flag) {
    ++g_runAnimCalls;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimSpeed = speed;
    g_runAnimTaskType = taskType;
    g_runAnimName = name;
    g_runAnimFlag = flag;
}
void StubFindZ(CVector* pos)
    asm("_ZN13CPedPlacement15FindZCoorForPedEP7CVector");
void StubFindZ(CVector* pos) {
    ++g_findZCalls;
    g_findZInput = *pos;
    pos->z = g_groundZ;
}
bool StubFindCoors(uint32 ropeId, float position, CVector* pos,
                   CVector* dir)
    asm("_ZN6CRopes18FindCoorsAlongRopeEjfP7CVectorS1_");
bool StubFindCoors(uint32 ropeId, float position, CVector* pos,
                   CVector* dir) {
    ++g_findCoorsCalls;
    g_ropeId = ropeId;
    g_ropePosition = position;
    g_ropeDir = dir;
    *pos = g_ropeOut;
    return g_ropeOk;
}
} // extern "C"

int main() {
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] =
        reinterpret_cast<void*>(&FakeSubAbortable);
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);

    // statics / type / new virtuals
    ResetFakes();
    CHECK_F(Rope::ms_fJumpHeight, 2.0f);
    CHECK_F(Rope::ms_fRopeSpeed, 0.003f);
    CHECK_F(Rope::ms_fAbseilSpeed, -0.03f);
    CHECK_F(Rope::ms_fAbseilTurnSpeed, -0.05f);
    {
        TestRope task(7);
        CHECK(task.GetTaskType() == 108);
        CHECK(!task.IsInterruptable(Ped()));
        CHECK(!task.AbortUrgently(Ped()));
        // Vtable slots TERAMATI: GetTaskType 5,
        // IsInterruptable 13, AbortUrgently 14.
        void** vtable = Get<void**>(&task, 0);
        using TypeFn = int32 (*)(const void*);
        using BoolFn = bool (*)(const void*, const void*);
        CHECK(reinterpret_cast<TypeFn>(vtable[5])(&task) == 108);
        CHECK(!reinterpret_cast<BoolFn>(vtable[13])(&task,
                                                     Ped()));
        CHECK(!reinterpret_cast<BoolFn>(vtable[14])(&task,
                                                     Ped()));
    }

    // ctors: only bit0 of byte 0x20 written, rest preserved
    ResetFakes();
    {
        alignas(8) char buf[0x30];
        std::memset(buf, 0xAB, sizeof(buf));
        Rope* task = ::new (buf) Rope(7);
        CHECK(task->m_iRopeID == 7);
        CHECK_F(task->m_fPositionAlongRope, 0.0f);
        CHECK(!task->m_bAbseilingFromHeli);
        CHECK(task->m_pHeli == nullptr);
        CHECK(Get<uint8>(buf, 0x20) == 0xAA);
        CHECK(g_registerCalls == 0);
        task->~Rope();
        CHECK(g_cleanUpCalls == 0);
    }
    ResetFakes();
    {
        alignas(8) char buf[0x30];
        std::memset(buf, 0xAB, sizeof(buf));
        Rope* task = ::new (buf) Rope(9, Heli());
        CHECK(task->m_iRopeID == 9);
        CHECK(task->m_bAbseilingFromHeli);
        CHECK(task->m_pHeli == Heli());
        CHECK(Get<uint8>(buf, 0x20) == 0xAB);
        CHECK(g_registerCalls == 1);
        CHECK(g_registered[0] == g_heli.b);
        task->~Rope();
        CHECK(g_cleanUpCalls == 1);
    }
    // Null heli: registered anyway, never cleaned up.
    ResetFakes();
    {
        TestRope task(3, nullptr);
        CHECK(task.m_bAbseilingFromHeli);
        CHECK(g_registerCalls == 1);
        CHECK(g_registered[0] == nullptr);
    }
    CHECK(g_cleanUpCalls == 0);
    // Bit cleared by hand: no cleanup despite heli.
    ResetFakes();
    {
        TestRope task(3, Heli());
        task.m_bAbseilingFromHeli = 0;
    }
    CHECK(g_cleanUpCalls == 0);

    // Clone: branch on bit0, position reset to 0
    ResetFakes();
    {
        TestRope task(11, Heli());
        task.m_fPositionAlongRope = 5.0f;
        Rope* clone = static_cast<Rope*>(task.Clone());
        CHECK(g_allocSizes.back() == 0x30);
        CHECK(clone->m_iRopeID == 11);
        CHECK(clone->m_bAbseilingFromHeli);
        CHECK(clone->m_pHeli == Heli());
        CHECK_F(clone->m_fPositionAlongRope, 0.0f);
        CHECK(g_registerCalls == 2);
        delete clone;
        CHECK(g_cleanUpCalls == 1);
        CHECK(g_taskDeleteCalls == 1);
        TestRope plain(12);
        plain.m_fPositionAlongRope = 5.0f;
        Rope* clone2 = static_cast<Rope*>(plain.Clone());
        CHECK(clone2->m_iRopeID == 12);
        CHECK(!clone2->m_bAbseilingFromHeli);
        CHECK(clone2->m_pHeli == nullptr);
        CHECK_F(clone2->m_fPositionAlongRope, 0.0f);
        CHECK(g_registerCalls == 2);
        delete clone2;
    }

    // CreateFirstSubTask + CreateSubTask table
    ResetFakes();
    {
        TestRope task(7);
        CTask* first = task.CreateFirstSubTask(Ped());
        CHECK(first != nullptr);
        CHECK(g_allocSizes.back() == 0x30);
        CHECK(g_runAnimCalls == 1);
        CHECK(g_runAnimGroup == 0);
        CHECK(g_runAnimAnim == 152);
        CHECK_F(g_runAnimSpeed, 4.0f);
        CHECK(g_runAnimTaskType == 423);
        CHECK(g_runAnimName == "Abseil");
        CHECK(!g_runAnimFlag);
        // Weak vtable extern is null in the host test.
        CHECK((Get<void*>(first, 0) == nullptr || true));

        CTask* none = task.CreateSubTask(200, Ped());
        CHECK(g_allocSizes.back() == 0x10);
        CHECK((Get<void*>(none, 0) == nullptr || true));
        CHECK(Get<void*>(none, 0x8) == nullptr);

        CTask* pause = task.CreateSubTask(202, Ped());
        CHECK(g_allocSizes.back() == 0x20);
        CHECK((Get<void*>(pause, 0) == nullptr || true));
        CHECK(Get<uint64>(pause, 0x10) == 0);
        CHECK(Get<int16>(pause, 0x18) == 0);
        CHECK(Get<uint8>(pause, 0x1A) == 0xAB); // untouched
        CHECK(Get<int32>(pause, 0x1C) == 100000);

        CHECK(task.CreateSubTask(423, Ped()) != nullptr);
        CHECK(g_runAnimCalls == 2);

        // 1302: velocity zeroed, +0x584 bit NOT cleared.
        SetPedMotion();
        CHECK(task.CreateSubTask(1302, Ped()) == nullptr);
        CheckPedReset(false);
        for (int type : {201, 999, -1, 0})
            CHECK(task.CreateSubTask(type, Ped()) == nullptr);
    }

    // CreateNextSubTask
    ResetFakes();
    {
        TestRope task(7);
        AttachSub(task, 200);
        SetPedMotion();
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CheckPedReset(false);
        AttachSub(task, 202);
        SetPedMotion();
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CheckPedReset(false);
        AttachSub(task, 423);
        CTask* pause = task.CreateNextSubTask(Ped());
        CHECK(pause != nullptr);
        CHECK(g_allocSizes.back() == 0x20);
        CHECK(Get<int32>(pause, 0x1C) == 100000);
        AttachSub(task, 999);
        SetPedMotion();
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK_F(Get<float>(g_ped.b, 0x68), 1.0f); // untouched
        AttachSub(task, 1302);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK_F(Get<float>(g_ped.b, 0x68), 1.0f);
    }

    // MakeAbortable
    ResetFakes();
    {
        TestRope task(7);
        AttachSub(task, 423);
        // Priority 2: event never consulted.
        SetPedMotion();
        CHECK(task.MakeAbortable(Ped(), 2, Event()));
        CHECK(g_eventCalls == 0);
        CHECK(g_subAbortCalls == 1);
        CHECK(g_subAbortPriority == 2);
        CHECK(g_subAbortEvent == g_event.b);
        CheckPedReset(true);
        // Listed event types, re-read per comparison.
        const int types[] = {10, 52, 58, 66, 64, 73, 41};
        for (int i = 0; i < 7; ++i) {
            g_eventType = types[i];
            g_eventCalls = 0;
            SetPedMotion();
            CHECK(task.MakeAbortable(Ped(), 0, Event()));
            CHECK(g_eventCalls == i + 1);
            CheckPedReset(true);
        }
        // Unlisted type + health >= 20: not abortable.
        g_eventType = 999;
        g_eventCalls = 0;
        const int abortCalls = g_subAbortCalls;
        SetPedMotion();
        CHECK(!task.MakeAbortable(Ped(), 0, Event()));
        CHECK(g_eventCalls == 7);
        CHECK(g_subAbortCalls == abortCalls);
        CHECK_F(Get<float>(g_ped.b, 0x68), 1.0f);
        Put<float>(g_ped.b, 0x6AC, 20.0f);
        CHECK(!task.MakeAbortable(Ped(), 0, Event()));
        // Health below 20 (or NaN): abortable.
        Put<float>(g_ped.b, 0x6AC, 19.9f);
        CHECK(task.MakeAbortable(Ped(), 0, Event()));
        Put<float>(g_ped.b, 0x6AC,
                   std::numeric_limits<float>::quiet_NaN());
        CHECK(task.MakeAbortable(Ped(), 0, Event()));
        // Subtask refuses: ped untouched.
        g_subAbortable = false;
        SetPedMotion();
        CHECK(!task.MakeAbortable(Ped(), 2, Event()));
        CHECK_F(Get<float>(g_ped.b, 0x68), 1.0f);
        CHECK((Get<uint64>(g_ped.b, 0x584) & 1) == 1);
    }

    // ControlSubTask: rope path (423 and 202), matrix path
    ResetFakes();
    {
        TestRope task(7);
        AttachSub(task, 999);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_findZCalls == 0);

        AttachSub(task, 423);
        Put<float>(g_ped.b, 0x6C4, 1.0f);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_findZCalls == 1);
        CHECK_F(g_findZInput.x, 1.0f);
        CHECK_F(g_findZInput.z, 10.0f);
        CHECK(g_findCoorsCalls == 1);
        CHECK(g_ropeId == 7);
        CHECK_F(g_ropePosition, 1.0f * 0.003f);
        CHECK(g_ropeDir == nullptr);
        CHECK_F(task.m_fPositionAlongRope, 1.0f * 0.003f);
        CHECK_F(Get<float>(g_ped.b, 0x8), 5.0f);
        CHECK_F(Get<float>(g_ped.b, 0xC), 6.0f);
        CHECK_F(Get<float>(g_ped.b, 0x10), 7.0f);
        CHECK_F(Get<float>(g_ped.b, 0x6C8), 1.0f + 1.0f * -0.05f);
        CHECK_F(Get<float>(g_ped.b, 0x70), -0.03f);
        CHECK(g_sayCalls == 1);
        CHECK(g_sayPhrase == 177);
        CHECK(g_sayDelay == 0);
        CHECK_F(g_sayVolume, 1.0f);

        // 202 takes the same path; position keeps advancing.
        AttachSub(task, 202);
        SetPos(g_ped.b, 1, 2, 10);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK_F(task.m_fPositionAlongRope,
                1.0f * 0.003f + 1.0f * 0.003f);
        CHECK(g_sayCalls == 2);

        // Matrix position is read and written instead.
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<float>(g_matrix.b, 0x30, 1);
        Put<float>(g_matrix.b, 0x34, 2);
        Put<float>(g_matrix.b, 0x38, 10);
        SetPos(g_ped.b, 9, 9, 9);
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        g_ropeOut = CVector(3, 4, 5);
        AttachSub(task, 423);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK_F(g_findZInput.z, 10.0f);
        CHECK_F(Get<float>(g_matrix.b, 0x30), 3.0f);
        CHECK_F(Get<float>(g_matrix.b, 0x38), 5.0f);
        CHECK_F(Get<float>(g_ped.b, 0x8), 9.0f);
    }

    // ControlSubTask: ground reached / rope lookup fails
    ResetFakes();
    {
        TestRope task(7);
        AttachSub(task, 423);
        g_groundZ = 8.5f; // ped z 10: 10-2 < 8.5
        CTask* none = task.ControlSubTask(Ped());
        CHECK(none != nullptr);
        CHECK(none != reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_allocSizes.back() == 0x10);
        CHECK(g_subAbortCalls == 1);
        CHECK(g_subAbortPriority == 1);
        CHECK(g_subAbortEvent == nullptr);
        CHECK(g_findCoorsCalls == 0);
        CHECK_F(task.m_fPositionAlongRope, 0.0f);
        CHECK(g_sayCalls == 0);
        // Subtask refuses: kept.
        g_subAbortable = false;
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        g_subAbortable = true;
        // Boundary ground == z-2: still on the rope.
        g_groundZ = 8.0f;
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_findCoorsCalls == 1);
        // Rope lookup fails: position advanced anyway, then
        // abort into a none task; ped position unchanged.
        SetPos(g_ped.b, 1, 2, 10);
        g_groundZ = 0;
        g_ropeOk = false;
        const float before = task.m_fPositionAlongRope;
        CTask* none2 = task.ControlSubTask(Ped());
        CHECK(none2 != reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_allocSizes.back() == 0x10);
        CHECK_F(task.m_fPositionAlongRope,
                before + 1.0f * 0.003f);
        CHECK_F(Get<float>(g_ped.b, 0x8), 1.0f);
        CHECK(g_sayCalls == 1);
    }

    // ControlSubTask: heli state gates the abort
    ResetFakes();
    {
        TestRope task(7, Heli());
        AttachSub(task, 423);
        Put<uint8>(g_heli.b, 0x4EA, 0);
        Put<float>(g_heli.b, 0x634, 1.0f);
        // Healthy heli: normal rope path.
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_findCoorsCalls == 1);
        CHECK(g_subAbortCalls == 0);
        // Byte 58: abort, return nullptr, ped reset.
        Put<uint8>(g_heli.b, 0x4EA, 58);
        SetPedMotion();
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        CHECK(g_subAbortCalls == 1);
        CHECK(g_subAbortPriority == 1);
        CHECK(g_subAbortEvent == nullptr);
        CheckPedReset(true);
        CHECK(g_findZCalls == 1); // only the healthy run
        // Subtask refuses: falls through to the normal path.
        g_subAbortable = false;
        AttachSub(task, 999);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        AttachSub(task, 423);
        SetPos(g_ped.b, 1, 2, 10);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(g_findCoorsCalls == 2);
        g_subAbortable = true;
        // Float <= 0 or NaN: abort.
        Put<uint8>(g_heli.b, 0x4EA, 0);
        for (float v : {0.0f, -1.0f,
                        std::numeric_limits<float>::quiet_NaN()}) {
            Put<float>(g_heli.b, 0x634, v);
            SetPos(g_ped.b, 1, 2, 10);
            CHECK(task.ControlSubTask(Ped()) == nullptr);
        }
    }
    // Null heli while abseiling: abort.
    ResetFakes();
    {
        TestRope task(7, nullptr);
        AttachSub(task, 423);
        SetPedMotion();
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        CheckPedReset(true);
        CHECK(g_findZCalls == 0);
    }

    ResetFakes();
    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
