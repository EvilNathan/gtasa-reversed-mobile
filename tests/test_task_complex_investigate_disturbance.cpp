// Host tests for CTaskComplexInvestigateDisturbance
// (source/game/Task/TaskComplexInvestigateDisturbance.cpp).
// Fake peds are raw buffers with the fields the .cpp reads
// by offset (position +0x08, matrix +0x18, intelligence
// +0x538, anim group +0x630); fake subtasks/events carry
// hand-built vtables (GetTaskType slot 5, MakeAbortable
// slot 7, event type slot 2). Already-reversed externals
// are stubbed weak (the real definition wins when linked);
// unmapped/wrapper-known ones and the CTaskComplex base
// (weak inert stubs exist in tests/collision_stubs.cpp)
// are stubbed strong. No libc/libm/std:: stubs (rand/sqrt
// are the real ones; seeds are searched for the wanted
// rand fraction). Reversed != verified: these tests pin
// the behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>
#include <new>

#include "game/Task/TaskComplexInvestigateDisturbance.h"

namespace {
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

using Self = CTaskComplexInvestigateDisturbance;

alignas(8) char g_pedRaw[0x700];
alignas(8) char g_matrixRaw[0x40];
alignas(8) char g_intelRaw[0x100];
alignas(8) char g_entityRaw[0x40];

CPed* MakePed(float fx, float fy, float fz) {
    std::memset(g_pedRaw, 0, sizeof(g_pedRaw));
    std::memset(g_matrixRaw, 0, sizeof(g_matrixRaw));
    std::memset(g_intelRaw, 0, sizeof(g_intelRaw));
    Put<void*>(g_pedRaw, 0x18, g_matrixRaw);
    // Matrix position (0,0,0) at +0x30, forward at +0x10.
    Put<float>(g_matrixRaw, 0x10, fx);
    Put<float>(g_matrixRaw, 0x14, fy);
    Put<float>(g_matrixRaw, 0x18, fz);
    Put<void*>(g_pedRaw, 0x538, g_intelRaw);
    Put<int32>(g_pedRaw, 0x630, 77);
    return reinterpret_cast<CPed*>(g_pedRaw);
}
CEntity* MakeEntity() {
    std::memset(g_entityRaw, 0, sizeof(g_entityRaw));
    return reinterpret_cast<CEntity*>(g_entityRaw);
}

// Fake subtask/event vtables.
void* g_fakeVtable[16];
int g_typeCalls = 0;
int32 FakeType(const void* self) {
    ++g_typeCalls;
    return Get<int32>(self, 0x10);
}
int g_abortCalls = 0;
bool FakeAbortable(void*, void*, int32 priority, const void*) {
    ++g_abortCalls;
    return priority == 3;
}
CTask* MakeSubTask(int32 type) {
    void* p = std::malloc(0x38);
    std::memset(p, 0, 0x38);
    Put<void*>(p, 0, g_fakeVtable);
    Put<int32>(p, 0x10, type);
    return static_cast<CTask*>(p);
}
void* g_eventVtable[8];
int g_eventTypeCalls = 0;
int32 FakeEventType(const void* self) {
    ++g_eventTypeCalls;
    return Get<int32>(self, 0x10);
}
alignas(8) char g_eventRaw[0x20];
void* MakeEvent(int32 type) {
    std::memset(g_eventRaw, 0, sizeof(g_eventRaw));
    Put<void*>(g_eventRaw, 0, g_eventVtable);
    Put<int32>(g_eventRaw, 0x10, type);
    return g_eventRaw;
}

// Recorded stub activity.
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
bool g_prefillGoTo = false;
int g_sayCalls = 0;
int32 g_sayPhrase = -1;
float g_sayVolume = 0;
int g_runCalls = 0, g_runFullCalls = 0;
int32 g_runGroup = -1, g_runAnim = -1, g_runTime = -1;
float g_runSpeed = 0;
bool g_runFlag = true;
const char* g_runName = nullptr;
int g_lookCalls = 0;
const char* g_lookName = nullptr;
void* g_lookPed = nullptr;
void* g_lookEntity = reinterpret_cast<void*>(1);
void* g_lookPos = nullptr;
int32 g_lookTime = -1, g_lookPriority = -1;
float g_lookSpeed = 0;
int32 g_lookBlend = -1, g_lookFlags = -1, g_lookKeep = -1;
void* g_currentEvent = nullptr;
const void* g_historyArg = nullptr;
int g_duckCalls = 0;
void* g_duckIntel = nullptr;
int32 g_duckDuration = -1;

void ResetRecords() {
    g_registerCalls = g_cleanupCalls = 0;
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_prefillGoTo = false;
    g_sayCalls = 0;
    g_sayPhrase = -1;
    g_runCalls = g_runFullCalls = 0;
    g_lookCalls = 0;
    g_duckCalls = 0;
    g_typeCalls = 0;
    g_eventTypeCalls = 0;
    g_abortCalls = 0;
    g_currentEvent = nullptr;
}

// Find a seed whose first rand() fraction is on the wanted
// side of 0.2, then re-seed so the code under test draws it.
void SeedRand(bool below) {
    for (unsigned seed = 1;; ++seed) {
        std::srand(seed);
        const float frac = static_cast<float>(std::rand()) *
                           (1.0f / 2147483648.0f);
        if ((frac < 0.2f) == below) {
            std::srand(seed);
            return;
        }
    }
}
} // namespace

// --- data globals the .cpp reaches by asm label (strong) -------
extern "C" {
char g_ikChainMan[16] asm("g_ikChainMan");
char g_taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs: already reversed in the ledger ----------------
extern "C" __attribute__((weak)) void StubRegister(void* entity,
                                                   void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void StubRegister(void* entity,
                                                   void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
extern "C" __attribute__((weak)) void StubCleanUp(void* entity,
                                                  void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void StubCleanUp(void* entity,
                                                  void**) {
    ++g_cleanupCalls;
    assert(entity != nullptr);
}
extern "C" __attribute__((weak)) void StubNormalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
extern "C" __attribute__((weak)) void StubNormalise(void* self) {
    // Real semantics incl. zero-length quirk (x = 1).
    float* v = static_cast<float*>(self);
    const float magSq = v[0] * v[0] + v[1] * v[1] + v[2] * v[2];
    if (magSq <= 0.0f) {
        v[0] = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    v[0] *= inv;
    v[1] *= inv;
    v[2] *= inv;
}
extern "C" __attribute__((weak)) void StubSay(void* ped,
                                              uint16 phrase,
                                              uint32, float volume,
                                              uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
extern "C" __attribute__((weak)) void
StubSay(void*, uint16 phrase, uint32, float volume, uint8, uint8,
        uint8) {
    ++g_sayCalls;
    g_sayPhrase = phrase;
    g_sayVolume = volume;
}
extern "C" __attribute__((weak)) void
StubLookAt(void* ik, const char* name, void* ped, void* entity,
           int32 time, int32 priority, void* pos, uint8,
           float speed, int32 blend, int32 flags, uint8 keep)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityii"
        "P5RwV3dhfiih");
extern "C" __attribute__((weak)) void
StubLookAt(void* ik, const char* name, void* ped, void* entity,
           int32 time, int32 priority, void* pos, uint8,
           float speed, int32 blend, int32 flags, uint8 keep) {
    ++g_lookCalls;
    assert(ik == g_ikChainMan);
    g_lookName = name;
    g_lookPed = ped;
    g_lookEntity = entity;
    g_lookTime = time;
    g_lookPriority = priority;
    g_lookPos = pos;
    g_lookSpeed = speed;
    g_lookBlend = blend;
    g_lookFlags = flags;
    g_lookKeep = keep;
}
extern "C" __attribute__((weak)) void*
StubGetCurrentEvent(const void* history)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
extern "C" __attribute__((weak)) void*
StubGetCurrentEvent(const void* history) {
    g_historyArg = history;
    return g_currentEvent;
}
extern "C" __attribute__((weak)) void
StubDuck(void* intelligence, uint16 duration)
    asm("_ZN16CPedIntelligence20SetTaskDuckSecondaryEt");
extern "C" __attribute__((weak)) void
StubDuck(void* intelligence, uint16 duration) {
    ++g_duckCalls;
    g_duckIntel = intelligence;
    g_duckDuration = duration;
}
extern "C" __attribute__((weak)) void StubStopTimer(void*,
                                                    const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
extern "C" __attribute__((weak)) void StubStopTimer(void*,
                                                    const void*) {}
extern "C" __attribute__((weak)) void StubSerialize(void*)
    asm("_ZN5CTask9SerializeEv");
extern "C" __attribute__((weak)) void StubSerialize(void*) {}

// --- strong stubs (unmapped / wrapper-known / base) ------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
    if (g_prefillGoTo && size == 0x38) {
        // Pre-seed the inline 903 compare fields with the
        // target (10,20,30) and slow-down 2.0, radius 9.0.
        Put<float>(p, 0x1C, 10.0f);
        Put<float>(p, 0x20, 20.0f);
        Put<float>(p, 0x24, 30.0f);
        Put<float>(p, 0x28, 9.0f);
        Put<float>(p, 0x2C, 2.0f);
        Put<uint8>(p, 0x30, 0xFF);
    }
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDeleteCalls;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_baseCtorCalls;
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_baseDtorCalls; }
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
void StubRunAnimCtor(void* self, int32 group, int32 anim,
                     float speed, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void StubRunAnimCtor(void*, int32 group, int32 anim, float speed,
                     bool flag) {
    ++g_runCalls;
    g_runGroup = group;
    g_runAnim = anim;
    g_runSpeed = speed;
    g_runFlag = flag;
}
void StubRunAnimCtorFull(void* self, int32 group, int32 anim,
                         float speed, int32 time,
                         const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void StubRunAnimCtorFull(void*, int32 group, int32 anim,
                         float speed, int32 time,
                         const char* name, bool flag) {
    ++g_runFullCalls;
    g_runGroup = group;
    g_runAnim = anim;
    g_runSpeed = speed;
    g_runTime = time;
    g_runName = name;
    g_runFlag = flag;
}
} // extern "C"

int main() {
    for (void*& slot : g_fakeVtable)
        slot = nullptr;
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeType);
    g_fakeVtable[7] = reinterpret_cast<void*>(&FakeAbortable);
    for (void*& slot : g_eventVtable)
        slot = nullptr;
    g_eventVtable[2] = reinterpret_cast<void*>(&FakeEventType);

    CPed* ped = MakePed(1.0f, 0.0f, 0.0f);
    CEntity* entity = MakeEntity();
    const CVector target(10.0f, 20.0f, 30.0f);

    // Ctor/dtor/clone/type.
    ResetRecords();
    {
        Self task(target, entity);
        assert(g_baseCtorCalls == 1);
        assert(task.m_vTargetPos.x == 10.0f);
        assert(task.m_vTargetPos.y == 20.0f);
        assert(task.m_vTargetPos.z == 30.0f);
        assert(task.m_pSourceEntity == entity);
        assert(task.GetTaskType() == 935);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == entity);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task.m_pSourceEntity));
        // MakeAbortable with no subtask; ControlSubTask.
        assert(task.MakeAbortable(ped, 0, nullptr));
        assert(task.ControlSubTask(ped) == nullptr);
        CTask* sub = MakeSubTask(903);
        task.m_pSubTask = sub;
        assert(task.ControlSubTask(ped) == sub);
        assert(task.MakeAbortable(ped, 3, nullptr));
        assert(!task.MakeAbortable(ped, 1, nullptr));
        assert(g_abortCalls == 2);
        std::free(sub);
        task.m_pSubTask = nullptr;

        CTask* clone = task.Clone();
        assert(clone != nullptr);
        assert(g_lastAllocSize == 0x30);
        Self* cloned = static_cast<Self*>(clone);
        assert(cloned->m_vTargetPos.x == 10.0f);
        assert(cloned->m_pSourceEntity == entity);
        assert(cloned->GetTaskType() == 935);
        delete clone;
        assert(g_taskDeleteCalls == 1);
    }
    assert(g_cleanupCalls == 2); // clone + task
    assert(g_baseDtorCalls == 2);

    // Null entity: no register/cleanup.
    ResetRecords();
    {
        Self task(target, nullptr);
        assert(g_registerCalls == 0);
    }
    assert(g_cleanupCalls == 0);

    // CreateNextSubTask after 400: say 206 + ScratchHead.
    ResetRecords();
    {
        Self task(target, entity);
        task.m_pSubTask = MakeSubTask(400);
        CTask* next = task.CreateNextSubTask(ped);
        assert(next != nullptr);
        assert(g_lastAllocSize == 0x30);
        assert(g_sayCalls == 1 && g_sayPhrase == 206);
        assert(g_sayVolume == 1.0f);
        assert(g_runFullCalls == 1);
        assert(g_runGroup == 0 && g_runAnim == 135);
        assert(g_runSpeed == 4.0f && g_runTime == 421);
        assert(std::strcmp(g_runName, "ScratchHead") == 0);
        assert(!g_runFlag);
        std::free(next);
        std::free(task.m_pSubTask);
    }

    // After 903 and 907: run anim group from ped +0x630.
    for (int32 type : {903, 907}) {
        ResetRecords();
        Self task(target, entity);
        task.m_pSubTask = MakeSubTask(type);
        CTask* next = task.CreateNextSubTask(ped);
        assert(next != nullptr && g_lastAllocSize == 0x30);
        assert(g_runCalls == 1);
        assert(g_runGroup == 77 && g_runAnim == 4);
        assert(g_runSpeed == 4.0f && !g_runFlag);
        assert(g_sayCalls == 0);
        std::free(next);
        std::free(task.m_pSubTask);
    }

    // After 920 with entity: inline FixedPos seek (0x70).
    ResetRecords();
    {
        Self task(target, entity);
        task.m_pSubTask = MakeSubTask(920);
        CTask* next = task.CreateNextSubTask(ped);
        assert(next != nullptr && g_lastAllocSize == 0x70);
        assert(Get<void*>(next, 0x18) == entity);
        assert(Get<int32>(next, 0x20) == 50000);
        assert(Get<int32>(next, 0x24) == 1000);
        assert(Get<float>(next, 0x28) == 0.5f);
        assert(Get<float>(next, 0x2C) == 2.0f);
        assert(Get<float>(next, 0x30) == 0.0f);
        assert(Get<float>(next, 0x34) == 2.0f);
        assert(Get<uint64>(next, 0x38) == 0);
        assert(Get<uint16>(next, 0x40) == 0);
        assert(Get<uint64>(next, 0x44) == 0);
        assert(Get<uint16>(next, 0x4C) == 0);
        assert(Get<float>(next, 0x58) == 10.0f);
        assert(Get<float>(next, 0x5C) == 20.0f);
        assert(Get<float>(next, 0x60) == 30.0f);
        assert(Get<int32>(next, 0x68) == 6);
        // Flag low nibble 3, high nibble garbage kept.
        assert(Get<uint8>(next, 0x6C) == 0xA3);
        assert(g_registerCalls == 2); // ctor + seek
        assert(g_registerRef ==
               reinterpret_cast<void**>(
                   static_cast<char*>(static_cast<void*>(next)) +
                   0x18));
        std::free(next);
        std::free(task.m_pSubTask);
    }

    // After 920 without entity: inline 903, retarget path
    // (allocation garbage != target).
    ResetRecords();
    {
        Self task(target, nullptr);
        task.m_pSubTask = MakeSubTask(920);
        CTask* next = task.CreateNextSubTask(ped);
        assert(next != nullptr && g_lastAllocSize == 0x38);
        assert(Get<int32>(next, 0x18) == 4);
        assert(Get<float>(next, 0x1C) == 10.0f);
        assert(Get<float>(next, 0x20) == 20.0f);
        assert(Get<float>(next, 0x24) == 30.0f);
        assert(Get<float>(next, 0x28) == 0.5f);
        assert(Get<float>(next, 0x2C) == 2.0f);
        // 0xAB & 0xE4 = 0xA0, then bit2 set.
        assert(Get<uint8>(next, 0x30) == 0xA4);
        std::free(next);
        std::free(task.m_pSubTask);
    }

    // Inline 903 compare-equal path: radius/target/slow-down
    // untouched (quirk), flag bits 0,1,3,4 cleared only.
    ResetRecords();
    {
        Self task(target, nullptr);
        task.m_pSubTask = MakeSubTask(920);
        g_prefillGoTo = true;
        CTask* next = task.CreateNextSubTask(ped);
        assert(next != nullptr);
        assert(Get<float>(next, 0x28) == 9.0f); // not reset
        assert(Get<uint8>(next, 0x30) == 0xE4);
        std::free(next);
        std::free(task.m_pSubTask);
    }

    // Unknown subtask type finishes.
    ResetRecords();
    {
        Self task(target, entity);
        task.m_pSubTask = MakeSubTask(1234);
        assert(task.CreateNextSubTask(ped) == nullptr);
        std::free(task.m_pSubTask);
    }

    // CreateFirstSubTask, no event, facing away: LookAt +
    // entity-mode 920 (target vector uninitialised).
    ResetRecords();
    ped = MakePed(-1.0f, 0.0f, 0.0f);
    {
        Self task(CVector(10.0f, 0.0f, 0.0f), entity);
        CTask* first = task.CreateFirstSubTask(ped);
        assert(first != nullptr && g_lastAllocSize == 0x38);
        assert(g_historyArg ==
               static_cast<const void*>(g_intelRaw + 0x70));
        assert(g_sayCalls == 0 && g_duckCalls == 0);
        assert(g_lookCalls == 1);
        assert(std::strcmp(g_lookName, "TaskInvDisturb") == 0);
        assert(g_lookPed == ped);
        assert(g_lookEntity == nullptr);
        assert(g_lookTime == 5000 && g_lookPriority == -1);
        assert(g_lookPos == &task.m_vTargetPos);
        assert(g_lookSpeed == 0.25f);
        assert(g_lookBlend == 500 && g_lookFlags == 3);
        assert(g_lookKeep == 0);
        assert(Get<void*>(first, 0x18) == entity);
        assert(Get<uint8>(first, 0x20) == 1);
        assert(Get<uint8>(first, 0x24) == 0xAB); // quirk
        assert(Get<float>(first, 0x30) == 3.0f);
        assert(Get<float>(first, 0x34) == 0.2f);
        std::free(first);
    }

    // Facing the target: duck secondary + coord-mode 920.
    ResetRecords();
    ped = MakePed(1.0f, 0.0f, 0.0f);
    {
        Self task(CVector(10.0f, 0.0f, 0.0f), nullptr);
        CTask* first = task.CreateFirstSubTask(ped);
        assert(first != nullptr);
        assert(g_lookCalls == 0);
        assert(g_duckCalls == 1);
        assert(g_duckIntel == g_intelRaw);
        assert(g_duckDuration == 5000);
        assert(Get<void*>(first, 0x18) == nullptr);
        assert(Get<uint8>(first, 0x20) == 0);
        assert(Get<float>(first, 0x24) == 10.0f);
        assert(Get<float>(first, 0x28) == 0.0f);
        assert(Get<float>(first, 0x2C) == 0.0f);
        assert(Get<float>(first, 0x30) == 3.0f);
        assert(Get<float>(first, 0x34) == 0.2f);
        std::free(first);
    }

    // Event phrases: 62 -> 204/202, 63 -> 204/203 by rand
    // fraction vs 0.2; type getter called once for 62,
    // twice otherwise (quirk). Other types: no phrase.
    struct Case {
        int32 eventType;
        bool below;
        int32 phrase; // -1 = silent
        int typeCalls;
    };
    for (Case c : {Case{62, true, 204, 1}, Case{62, false, 202, 1},
                   Case{63, true, 204, 2}, Case{63, false, 203, 2},
                   Case{7, true, -1, 2}}) {
        ResetRecords();
        ped = MakePed(1.0f, 0.0f, 0.0f);
        g_currentEvent = MakeEvent(c.eventType);
        SeedRand(c.below);
        Self task(CVector(10.0f, 0.0f, 0.0f), nullptr);
        CTask* first = task.CreateFirstSubTask(ped);
        assert(first != nullptr);
        assert(g_eventTypeCalls == c.typeCalls);
        if (c.phrase >= 0) {
            assert(g_sayCalls == 1);
            assert(g_sayPhrase == c.phrase);
            assert(g_sayVolume == 1.0f);
        } else {
            assert(g_sayCalls == 0);
        }
        std::free(first);
    }

    std::printf("test_task_complex_investigate_disturbance: OK\n");
    return 0;
}
