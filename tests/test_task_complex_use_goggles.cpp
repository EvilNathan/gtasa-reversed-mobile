// Host tests for CTaskComplexUseGoggles
// (source/game/Task/TaskComplexUseGoggles.cpp). Recording
// fakes for every external; stubs for already-reversed
// symbols are weak (attribute in front, out-of-line), the
// rest are strong and live only here. No libc/libm/std::/
// global new/delete or this class's vtable/typeinfo stubs.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#include <cmath>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>
#include <string>
#include <vector>

#include "game/Task/TaskComplexUseGoggles.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(x) Check((x), #x, __LINE__)

struct Raw {
    alignas(8) char b[0x800];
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

Raw g_ped, g_playerData, g_intel, g_sub, g_onFoot;
void* g_subVtable[16];
int g_subType = 1605;
bool g_subAbort = true;
int g_subAbortCalls = 0;
void* g_abortPed = nullptr;
int32 g_abortPriority = 0;
const void* g_abortEvent = nullptr;

int g_putOn = 0, g_takeOff = 0, g_audio = 0;
void* g_audioThis = nullptr;
int32 g_audioEvent = 0;
int g_runAnim = 0;
void* g_runAnimThis = nullptr;
int32 g_runAnimGroup = 0, g_runAnimAnim = 0, g_runAnimType = 0;
float g_runAnimBlend = 0.0f;
std::string g_runAnimName;
bool g_runAnimFlag = true;
std::size_t g_lastNewSize = 0;
int g_taskNew = 0, g_taskDelete = 0, g_complexCtor = 0,
    g_complexDtor = 0;
int g_findTask = 0;
const void* g_findThis = nullptr;
int32 g_findType = -1;
void* g_findResult = nullptr;
int g_zelda = 0;
void* g_zeldaThis = nullptr;
void* g_zeldaPed = nullptr;
bool g_zeldaFlag = false;
uint8 g_a0DuringZelda = 0;
int g_fence = 0, g_serializeError = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
std::vector<uint8> g_saveBytes;

int32 FakeSubType(const void*) { return g_subType; }
bool FakeSubAbort(const void*, void* ped, int32 priority,
                  const void* event) {
    ++g_subAbortCalls;
    g_abortPed = ped;
    g_abortPriority = priority;
    g_abortEvent = event;
    return g_subAbort;
}

void ResetFakes() {
    g_subType = 1605;
    g_subAbort = true;
    g_subAbortCalls = 0;
    g_putOn = g_takeOff = g_audio = g_runAnim = 0;
    g_taskNew = g_taskDelete = g_complexCtor = g_complexDtor = 0;
    g_findTask = g_zelda = g_fence = g_serializeError = 0;
    g_findResult = nullptr;
    g_saveBytes.clear();
    for (Raw* r : {&g_ped, &g_playerData, &g_intel, &g_sub,
                   &g_onFoot})
        std::memset(r->b, 0, sizeof(r->b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    g_subVtable[7] = reinterpret_cast<void*>(&FakeSubAbort);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x538, g_intel.b);
    Put<void*>(g_ped.b, 0x540, g_playerData.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CTask* Sub() { return reinterpret_cast<CTask*>(g_sub.b); }
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs (already reversed elsewhere) --------------------
extern "C" {
__attribute__((weak)) void StubPutOn(void* ped)
    asm("_ZN4CPed12PutOnGogglesEv");
__attribute__((weak)) void StubPutOn(void* ped) {
    ++g_putOn;
    CHECK(ped == g_ped.b);
}
__attribute__((weak)) void StubTakeOff(void* ped)
    asm("_ZN4CPed14TakeOffGogglesEv");
__attribute__((weak)) void StubTakeOff(void* ped) {
    ++g_takeOff;
    CHECK(ped == g_ped.b);
}
__attribute__((weak)) void StubZelda(void* task, void* ped,
                                     bool flag)
    asm("_ZN23CTaskSimplePlayerOnFoot18PlayerControlZeldaEP10"
        "CPlayerPedb");
__attribute__((weak)) void StubZelda(void* task, void* ped,
                                     bool flag) {
    ++g_zelda;
    g_zeldaThis = task;
    g_zeldaPed = ped;
    g_zeldaFlag = flag;
    g_a0DuringZelda = Get<uint8>(g_playerData.b, 0xA0);
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saveBytes.insert(g_saveBytes.end(), p, p + size);
}
} // extern "C"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_taskNew;
    g_lastNewSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) {
    ++g_taskDelete;
    std::free(p);
}
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    ++g_complexCtor;
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_complexDtor; }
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
void StubRunAnim(void* self, int32 group, int32 anim, float blend,
                 int32 type, const char* name, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationId"
        "fiPKcb");
void StubRunAnim(void* self, int32 group, int32 anim, float blend,
                 int32 type, const char* name, bool flag) {
    ++g_runAnim;
    g_runAnimThis = self;
    g_runAnimGroup = group;
    g_runAnimAnim = anim;
    g_runAnimBlend = blend;
    g_runAnimType = type;
    g_runAnimName = name;
    g_runAnimFlag = flag;
}
void StubAudio(void* entity, int32 event)
    asm("_ZN23CAEPedWeaponAudioEntity13AddAudioEventEi");
void StubAudio(void* entity, int32 event) {
    ++g_audio;
    g_audioThis = entity;
    g_audioEvent = event;
}
void* StubFindTask(const void* intel, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void* StubFindTask(const void* intel, int32 type) {
    ++g_findTask;
    g_findThis = intel;
    g_findType = type;
    return g_findResult;
}
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() { ++g_fence; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeError;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

namespace {
// Serialize error path needs a GetTaskType that disagrees.
struct LyingTask : CTaskComplexUseGoggles {
    mutable int calls = 0;
    int32 GetTaskType() const override {
        ++calls;
        return 999;
    }
};
} // namespace

int main() {
    CHECK(sizeof(CTaskComplexUseGoggles) == 0x18);

    // Ctor / GetTaskType / Clone / D0 delete.
    ResetFakes();
    {
        CTaskComplexUseGoggles task;
        CHECK(g_complexCtor == 1);
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.GetTaskType() == 1604);
        CTask* clone = task.Clone();
        CHECK(clone != nullptr);
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x18);
        CHECK(clone->GetTaskType() == 1604);
        delete clone;
        CHECK(g_complexDtor == 1 && g_taskDelete == 1);
    }
    CHECK(g_complexDtor == 2);

    // MakeAbortable forwards to the subtask (slot 7).
    ResetFakes();
    {
        CTaskComplexUseGoggles task;
        task.m_pSubTask = Sub();
        const CEvent* event =
            reinterpret_cast<const CEvent*>(g_intel.b);
        CHECK(task.MakeAbortable(Ped(), 3, event));
        CHECK(g_subAbortCalls == 1 && g_abortPed == g_ped.b &&
              g_abortPriority == 3 && g_abortEvent == g_intel.b);
        g_subAbort = false;
        CHECK(!task.MakeAbortable(Ped(), 0, nullptr));
    }

    // CreateNextSubTask: 1605 put on + audio, 1606 take off,
    // anything else nothing; always nullptr.
    ResetFakes();
    {
        CTaskComplexUseGoggles task;
        task.m_pSubTask = Sub();
        g_subType = 1605;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_putOn == 1 && g_takeOff == 0 && g_audio == 1);
        CHECK(g_audioThis == g_ped.b + 0x470 &&
              g_audioEvent == 145);
        g_subType = 1606;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_putOn == 1 && g_takeOff == 1 && g_audio == 1);
        g_subType = 200;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(g_putOn == 1 && g_takeOff == 1 && g_audio == 1);
    }

    // CreateFirstSubTask: no goggles clump -> GogglesOn/1605.
    ResetFakes();
    {
        CTaskComplexUseGoggles task;
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(Get<uint8>(g_playerData.b, 0xA1) == 1);
        CHECK(g_taskNew == 1 && g_lastNewSize == 0x30);
        CHECK(sub == g_runAnimThis);
        CHECK(g_runAnim == 1 && g_runAnimGroup == 32 &&
              g_runAnimAnim == 224 && g_runAnimBlend == 4.0f &&
              g_runAnimType == 1605 &&
              g_runAnimName == "GogglesOn" && !g_runAnimFlag);
        std::free(sub);
    }
    // With goggles clump -> GogglesOff/1606.
    ResetFakes();
    {
        Put<void*>(g_ped.b, 0x660, g_onFoot.b);
        CTaskComplexUseGoggles task;
        CTask* sub = task.CreateFirstSubTask(Ped());
        CHECK(g_runAnimType == 1606 &&
              g_runAnimName == "GogglesOff");
        std::free(sub);
    }

    // ControlSubTask: flags, sprint clamp, Zelda control.
    ResetFakes();
    {
        Put<float>(g_playerData.b, 0x24, -2.5f);
        g_findResult = g_onFoot.b;
        CTaskComplexUseGoggles task;
        task.m_pSubTask = Sub();
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(Get<uint8>(g_playerData.b, 0xA1) == 1);
        CHECK(Get<uint8>(g_playerData.b, 0xA0) == 0);
        CHECK(g_a0DuringZelda == 1);
        CHECK(Get<float>(g_playerData.b, 0x24) == 0.0f);
        CHECK(g_findTask == 1 && g_findThis == g_intel.b &&
              g_findType == 0);
        CHECK(g_zelda == 1 && g_zeldaThis == g_onFoot.b &&
              g_zeldaPed == g_ped.b && g_zeldaFlag);
    }
    // Positive sprint energy kept; no on-foot task, no Zelda.
    ResetFakes();
    {
        Put<float>(g_playerData.b, 0x24, 7.0f);
        CTaskComplexUseGoggles task;
        task.m_pSubTask = Sub();
        CHECK(task.ControlSubTask(Ped()) == Sub());
        CHECK(Get<float>(g_playerData.b, 0x24) == 7.0f);
        CHECK(g_zelda == 0);
        CHECK(Get<uint8>(g_playerData.b, 0xA0) == 0);
    }
    // NaN sprint energy is zeroed (fcmp/b.ge quirk).
    ResetFakes();
    {
        Put<float>(g_playerData.b, 0x24,
                   std::numeric_limits<float>::quiet_NaN());
        CTaskComplexUseGoggles task;
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        CHECK(Get<float>(g_playerData.b, 0x24) == 0.0f);
    }

    // Serialize: saves 1604, fence only when UseDataFence set.
    ResetFakes();
    {
        useDataFence = 0;
        CTaskComplexUseGoggles task;
        task.Serialize();
        CHECK(g_fence == 0 && g_serializeError == 0);
        CHECK(g_saveBytes.size() == 4 &&
              Get<int32>(g_saveBytes.data(), 0) == 1604);
        useDataFence = 1;
        task.Serialize();
        CHECK(g_fence == 1);
        useDataFence = 0;
    }
    // Serialize error path: type saved first, then error with
    // a third virtual GetTaskType call.
    ResetFakes();
    {
        LyingTask task;
        task.Serialize();
        CHECK(g_saveBytes.size() == 4 &&
              Get<int32>(g_saveBytes.data(), 0) == 999);
        CHECK(g_serializeError == 1 && g_errorExpected == 1604 &&
              g_errorActual == 999);
        CHECK(task.calls == 3);
    }

    if (g_failures == 0)
        std::printf("all tests passed\n");
    return g_failures == 0 ? 0 : 1;
}
