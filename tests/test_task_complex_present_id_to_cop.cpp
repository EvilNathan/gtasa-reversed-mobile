// Host tests for CTaskComplexPresentIDToCop
// (source/game/Task/TaskComplexPresentIDToCop.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in
// front, out-of-line), the rest are strong and live
// only here (they have weak-inert entries in
// collision_stubs.cpp). The AchieveHeading statics are
// strong data with sentinel values (originals 0.5f /
// 0.2f, not defined by their reversed TU). No
// libc/libm/std:: stubs, and the CTaskSimpleHandsUp
// vtable is a weak extern in the .cpp that stays null
// here, so that vtable pointer reads as 0x10. The
// base-class typeinfo is provided like the other task
// tests. Reversed != verified: these tests pin the
// behaviour read from the disassembly, not device
// behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "game/Task/TaskComplexPresentIDToCop.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

std::vector<std::size_t> g_allocSizes;
int g_complexCtorCalls = 0, g_complexDtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
void* g_cleanupEntity = nullptr;
void** g_cleanupRef = nullptr;
int g_sayCalls = 0;
void* g_sayPed = nullptr;
uint16 g_sayEvent = 0;
uint32 g_sayArg = 0;
float g_sayVolume = 0.0f;
uint8 g_sayA = 0, g_sayB = 0, g_sayC = 0;
int g_angleCalls = 0;
float g_angleArgs[4] = {};
float g_angleResult = 1.25f;
int g_limitCalls = 0;
float g_limitArg = 0.0f;
float g_limitResult = -2.5f;
int g_achieveCalls = 0;
float g_achieveArgs[3] = {};
int g_runTimedCalls = 0;
int32 g_runTimedGroup = -1, g_runTimedAnim = -1;
float g_runTimedBlend = 0.0f, g_runTimedEndBlend = 0.0f;
int32 g_runTimedDuration = -1, g_runTimedType = -1;
std::string g_runTimedName;
bool g_runTimedLoop = true;

// Fake subtask with a hand-built vtable (slot 5
// GetTaskType).
alignas(8) char g_sub[0x40];
void* g_subVtable[16] = {};
int32 g_subType = 902;
int g_subTypeCalls = 0;
int32 FakeGetTaskType(const void*) {
    ++g_subTypeCalls;
    return g_subType;
}

// Fake entities: matrix pointer at +0x18, position at
// matrix+0x30 or at entity+0x08 without a matrix.
alignas(8) char g_cop[0x40];
alignas(8) char g_copMatrix[0x40];
alignas(8) char g_ped[0x40];
alignas(8) char g_pedMatrix[0x40];

void SetPos(char* entity, char* matrix, float x, float y) {
    std::memset(entity, 0, 0x40);
    if (matrix) {
        std::memset(matrix, 0, 0x40);
        Put<void*>(entity, 0x18, matrix);
        Put<float>(matrix, 0x30, x);
        Put<float>(matrix, 0x34, y);
        // Decoy at entity+0x08 must not be read.
        Put<float>(entity, 0x8, -99.0f);
        Put<float>(entity, 0xC, -98.0f);
    } else {
        Put<void*>(entity, 0x18, nullptr);
        Put<float>(entity, 0x8, x);
        Put<float>(entity, 0xC, y);
    }
}

void ResetFakes() {
    g_allocSizes.clear();
    g_complexCtorCalls = g_complexDtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = g_cleanupEntity = nullptr;
    g_registerRef = g_cleanupRef = nullptr;
    g_sayCalls = 0;
    g_sayPed = nullptr;
    g_sayEvent = 0;
    g_sayArg = 0;
    g_sayVolume = 0.0f;
    g_sayA = g_sayB = g_sayC = 0;
    g_angleCalls = g_limitCalls = 0;
    g_angleResult = 1.25f;
    g_limitResult = -2.5f;
    g_achieveCalls = 0;
    g_runTimedCalls = 0;
    g_runTimedGroup = g_runTimedAnim = -1;
    g_runTimedDuration = g_runTimedType = -1;
    g_runTimedName.clear();
    g_runTimedLoop = true;
    g_subType = 902;
    g_subTypeCalls = 0;
    std::memset(g_sub, 0, sizeof(g_sub));
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] =
        reinterpret_cast<void*>(&FakeGetTaskType);
    Put<void*>(g_sub, 0, g_subVtable);
    SetPos(g_cop, g_copMatrix, 10.0f, 20.0f);
    SetPos(g_ped, g_pedMatrix, 30.0f, 40.0f);
}
using Task = CTaskComplexPresentIDToCop;
CPed* Cop() { return reinterpret_cast<CPed*>(g_cop); }
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub); }
void CheckAngleArgs(float x1, float y1, float x2, float y2) {
    assert(g_angleCalls == 1);
    assert(Near(g_angleArgs[0], x1));
    assert(Near(g_angleArgs[1], y1));
    assert(Near(g_angleArgs[2], x2));
    assert(Near(g_angleArgs[3], y2));
    assert(g_limitCalls == 1);
    assert(Near(g_limitArg, g_angleResult));
}
void CheckAchieve(CTask* sub) {
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x20);
    assert(g_achieveCalls == 1);
    assert(Near(g_achieveArgs[0], g_limitResult));
    assert(Near(g_achieveArgs[1], 1.25f)); // rate sentinel
    assert(Near(g_achieveArgs[2], 2.5f));  // tolerance sentinel
}
void CheckHandsUp(CTask* sub) {
    assert(sub != nullptr);
    assert(g_allocSizes.back() == 0x40);
    assert(g_runTimedCalls == 1);
    assert(g_runTimedGroup == 0);
    assert(g_runTimedAnim == 142);
    assert(Near(g_runTimedBlend, 4.0f));
    assert(Near(g_runTimedEndBlend, -4.0f));
    assert(g_runTimedDuration == 3000);
    assert(g_runTimedType == 413);
    assert(g_runTimedName == "HandsUp");
    assert(!g_runTimedLoop);
    // Weak HandsUp vtable is null here: vptr = 0x10.
    assert(Get<void*>(sub, 0) ==
           reinterpret_cast<void*>(std::size_t(0x10)));
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE") = 1.25f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading"
        "20ms_fHeadingToleranceE") = 2.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity,
                                        void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void* entity,
                                       void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void* entity,
                                       void** ref) {
    ++g_cleanupCalls;
    g_cleanupEntity = entity;
    g_cleanupRef = ref;
    *ref = nullptr;
}
__attribute__((weak)) int16 StubSay(void* ped, uint16 event,
                                    uint32 arg, float volume,
                                    uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) int16 StubSay(void* ped, uint16 event,
                                    uint32 arg, float volume,
                                    uint8 a, uint8 b,
                                    uint8 c) {
    ++g_sayCalls;
    g_sayPed = ped;
    g_sayEvent = event;
    g_sayArg = arg;
    g_sayVolume = volume;
    g_sayA = a;
    g_sayB = b;
    g_sayC = c;
    return 0;
}
__attribute__((weak)) float StubAngle(float x1, float y1,
                                      float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubAngle(float x1, float y1,
                                      float x2, float y2) {
    ++g_angleCalls;
    g_angleArgs[0] = x1;
    g_angleArgs[1] = y1;
    g_angleArgs[2] = x2;
    g_angleArgs[3] = y2;
    return g_angleResult;
}
__attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float angle) {
    ++g_limitCalls;
    g_limitArg = angle;
    return g_limitResult;
}
__attribute__((weak)) void StubAchieve(void* self,
                                       float heading,
                                       float rate,
                                       float tolerance)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
__attribute__((weak)) void StubAchieve(void* self,
                                       float heading,
                                       float rate,
                                       float tolerance) {
    ++g_achieveCalls;
    g_achieveArgs[0] = heading;
    g_achieveArgs[1] = rate;
    g_achieveArgs[2] = tolerance;
    Put<void*>(self, 0x8, nullptr);
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self)
    asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    ++g_complexCtorCalls;
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubTaskComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubTaskComplexDtor(void*) { ++g_complexDtorCalls; }
void StubRunTimedAnimCtor(void* self, int32 group,
                          int32 anim, float blend,
                          float endBlend, int32 duration,
                          int32 taskType, const char* name,
                          bool loop)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId"
        "11AnimationIdffiiPKcb");
void StubRunTimedAnimCtor(void* self, int32 group,
                          int32 anim, float blend,
                          float endBlend, int32 duration,
                          int32 taskType, const char* name,
                          bool loop) {
    ++g_runTimedCalls;
    g_runTimedGroup = group;
    g_runTimedAnim = anim;
    g_runTimedBlend = blend;
    g_runTimedEndBlend = endBlend;
    g_runTimedDuration = duration;
    g_runTimedType = taskType;
    g_runTimedName = name;
    g_runTimedLoop = loop;
    Put<void*>(self, 0, nullptr);
    Put<void*>(self, 0x8, nullptr);
}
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
bool StubMakeAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubMakeAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

int main() {
    // Ctor / Clone / GetTaskType / dtor: cop stored and
    // registered; clone registers the same cop again;
    // both clean the reference up on destruction.
    ResetFakes();
    {
        Task* task = new Task(Cop());
        assert(task->GetTaskType() == 106);
        assert(task->GetHassleCop() == Cop());
        assert(task->m_pSubTask == nullptr);
        assert(g_allocSizes.size() == 1 &&
               g_allocSizes[0] == 0x20);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == g_cop);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&task->m_pHassleCop));
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->GetHassleCop() == Cop());
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[1] == 0x20);
        assert(g_registerCalls == 2);
        assert(g_registerRef ==
               reinterpret_cast<void**>(&clone->m_pHassleCop));
        delete clone;
        assert(g_cleanupCalls == 1);
        assert(g_cleanupEntity == g_cop);
        delete task;
        assert(g_cleanupCalls == 2);
        assert(g_complexCtorCalls == 2);
        assert(g_complexDtorCalls == 2);
    }
    // Null cop: registration is still called (quirk),
    // destruction cleans nothing up.
    ResetFakes();
    {
        Task task(nullptr);
        assert(g_registerCalls == 1);
        assert(g_registerEntity == nullptr);
        assert(task.GetHassleCop() == nullptr);
    }
    assert(g_cleanupCalls == 0);

    // CreateFirstSubTask: AchieveHeading from cop pos
    // (matrix branch) toward ped pos (matrix branch).
    ResetFakes();
    {
        Task task(Cop());
        CTask* sub = task.CreateFirstSubTask(Ped());
        CheckAngleArgs(10.0f, 20.0f, 30.0f, 40.0f);
        CheckAchieve(sub);
        std::free(sub);
    }
    // CreateSubTask(902) with no matrices on either
    // entity: positions come from entity+0x08.
    ResetFakes();
    {
        SetPos(g_cop, nullptr, 1.0f, 2.0f);
        SetPos(g_ped, nullptr, 3.0f, 4.0f);
        Task task(Cop());
        CTask* sub = task.CreateSubTask(902, Ped());
        CheckAngleArgs(1.0f, 2.0f, 3.0f, 4.0f);
        CheckAchieve(sub);
        std::free(sub);
    }
    // ComputeTargetHeading: mixed branches, limited
    // angle returned.
    ResetFakes();
    {
        SetPos(g_ped, nullptr, 7.0f, 8.0f);
        Task task(Cop());
        const float heading = task.ComputeTargetHeading(*Ped());
        assert(Near(heading, g_limitResult));
        CheckAngleArgs(10.0f, 20.0f, 7.0f, 8.0f);
    }

    // CreateSubTask(413): inline HandsUp.
    ResetFakes();
    {
        Task task(Cop());
        CTask* sub = task.CreateSubTask(413, Ped());
        CheckHandsUp(sub);
        assert(g_angleCalls == 0);
        std::free(sub);
    }
    // Any other type (incl. 1302) finishes: nullptr,
    // no allocation.
    ResetFakes();
    {
        Task task(Cop());
        for (int32 type : {1302, 106, 0, -1, 902 + 1})
            assert(task.CreateSubTask(type, Ped()) ==
                   nullptr);
        assert(g_allocSizes.empty());
    }

    // CreateNextSubTask after 902: ped says event 69,
    // then the HandsUp subtask.
    ResetFakes();
    {
        Task task(Cop());
        task.m_pSubTask = Sub();
        g_subType = 902;
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(g_subTypeCalls == 1);
        assert(g_sayCalls == 1);
        assert(g_sayPed == g_ped);
        assert(g_sayEvent == 69);
        assert(g_sayArg == 0);
        assert(Near(g_sayVolume, 1.0f));
        assert(g_sayA == 0 && g_sayB == 0 && g_sayC == 0);
        CheckHandsUp(sub);
        std::free(sub);
    }
    // After 413: asks for 1302, gets nullptr, no Say.
    // Any other type also finishes.
    ResetFakes();
    {
        Task task(Cop());
        task.m_pSubTask = Sub();
        for (int32 type : {413, 106, 203, 0, -1}) {
            g_subType = type;
            assert(task.CreateNextSubTask(Ped()) == nullptr);
        }
        assert(g_sayCalls == 0);
        assert(g_allocSizes.empty());
    }

    // ControlSubTask: subtask kept while the cop
    // reference lives (even a null subtask), nullptr
    // once it is gone; ped unused.
    ResetFakes();
    {
        Task task(Cop());
        task.m_pSubTask = Sub();
        assert(task.ControlSubTask(nullptr) == Sub());
        task.m_pSubTask = nullptr;
        assert(task.ControlSubTask(Ped()) == nullptr);
        task.m_pSubTask = Sub();
        task.m_pHassleCop = nullptr;
        assert(task.ControlSubTask(Ped()) == nullptr);
    }

    std::printf("all tests passed\n");
    return 0;
}
