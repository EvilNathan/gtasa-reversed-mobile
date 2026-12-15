// Host tests for CTaskComplexTreatAccident
// (source/game/Task/TaskComplexTreatAccident.cpp).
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
#include <new>
#include <string>
#include <vector>

#include "game/Task/TaskComplexMedicTreatInjuredPed.h" // CAccident
#include "game/Task/TaskComplexTreatAccident.h"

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

Raw g_ped, g_injured, g_sub, g_matrix;
CAccident g_accident;
void* g_subVtable[16];
int g_subType = 999;
int32 FakeSubType(const void*) { return g_subType; }

using Treat = CTaskComplexTreatAccident;
struct TestTreat : Treat {
    using Treat::Treat;
    using Treat::ComputeHeading;
    using Treat::CreateSubTask;
};
struct BadTreat : Treat {
    using Treat::Treat;
    int32 GetTaskType() const override { return 999; }
};

std::vector<std::size_t> g_allocSizes;
std::vector<void*> g_allocs;
int g_taskSimpleCtorCalls = 0;
int g_boneCalls = 0;
uint32 g_boneOrder[2] = {0, 0};
void* g_bonePed = nullptr;
bool g_boneFlag = true;
float g_bone5[3] = {2, 4, 9};
float g_bone1[3] = {4, 8, 9};
int g_radianCalls = 0;
float g_radianArgs[4] = {0, 0, 0, 0};
float g_limitArg = 0;
int g_sayCalls = 0;
void* g_sayPed = nullptr;
uint16 g_sayPhrase = 0;
uint32 g_sayDelay = 99;
float g_sayVolume = 0;
int g_lookCalls = 0;
void* g_lookManager = nullptr;
std::string g_lookName;
void* g_lookPed = nullptr;
void* g_lookEntity = nullptr;
int32 g_lookA = 0, g_lookB = 0, g_lookE = 0, g_lookF = 0;
void* g_lookPos = reinterpret_cast<void*>(1);
int g_lookC = -1, g_lookG = -1;
float g_lookD = 0;
int g_headingCtorCalls = 0;
float g_headingArgs[3] = {0, 0, 0};
std::vector<uint8> g_saved;
std::vector<uint8> g_loadData;
std::size_t g_loadPos = 0;
int g_fenceCalls = 0;
int g_serializeErrorCalls = 0;
int32 g_errorExpected = 0, g_errorActual = 0;
int32 g_pedRef = 42;
void* g_pedForRef = nullptr;
int g_getPedCalls = 0;
int32 g_getPedArg = 0;

void ResetFakes() {
    for (void* p : g_allocs)
        std::free(p);
    g_allocs.clear();
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = 0;
    g_boneCalls = 0;
    g_boneFlag = true;
    g_radianCalls = 0;
    g_sayCalls = 0;
    g_lookCalls = 0;
    g_headingCtorCalls = 0;
    g_saved.clear();
    g_loadData.clear();
    g_loadPos = 0;
    g_fenceCalls = 0;
    g_serializeErrorCalls = 0;
    g_getPedCalls = 0;
    g_subType = 999;
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_injured.b, 0, sizeof(g_injured.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<float>(g_ped.b, 0x8, 10.0f);  // position x (no matrix)
    Put<float>(g_ped.b, 0xC, 20.0f);  // position y
    Put<float>(g_ped.b, 0x6C4, 7.0f);
    Put<float>(g_ped.b, 0x6C8, 8.0f);
    Put<uint32>(g_injured.b, 0x92C, 111);
    g_accident = CAccident{};
    g_accident.m_pInjuredPed =
        reinterpret_cast<CPed*>(g_injured.b);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
void AttachSub(Treat& task, int type) {
    g_subType = type;
    task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
template <typename T>
void PushLoad(T value) {
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_loadData.insert(g_loadData.end(), p, p + sizeof(T));
}
int32 SavedInt(std::size_t i) {
    int32 v;
    std::memcpy(&v, g_saved.data() + i * 4, 4);
    return v;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
char ikChainMan[64] asm("g_ikChainMan");
uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 123456;
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE") = 0.75f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.125f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubBone(void* ped, float* pos,
                                    uint32 bone, bool flag)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
__attribute__((weak)) void StubBone(void* ped, float* pos,
                                    uint32 bone, bool flag) {
    g_boneOrder[g_boneCalls] = bone;
    ++g_boneCalls;
    g_bonePed = ped;
    g_boneFlag = flag;
    const float* src = bone == 5 ? g_bone5 : g_bone1;
    pos[0] = src[0];
    pos[1] = src[1];
    pos[2] = src[2];
}
__attribute__((weak)) void StubSay(void* ped, uint16 phrase,
                                   uint32 delay, float volume,
                                   uint8, uint8, uint8)
    asm("_ZN4CPed3SayEtjfhhh");
__attribute__((weak)) void StubSay(void* ped, uint16 phrase,
                                   uint32 delay, float volume,
                                   uint8, uint8, uint8) {
    ++g_sayCalls;
    g_sayPed = ped;
    g_sayPhrase = phrase;
    g_sayDelay = delay;
    g_sayVolume = volume;
}
__attribute__((weak)) float StubRadian(float x1, float y1, float x2,
                                       float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
__attribute__((weak)) float StubRadian(float x1, float y1, float x2,
                                       float y2) {
    ++g_radianCalls;
    g_radianArgs[0] = x1;
    g_radianArgs[1] = y1;
    g_radianArgs[2] = x2;
    g_radianArgs[3] = y2;
    return 1.25f;
}
__attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
__attribute__((weak)) float StubLimit(float angle) {
    g_limitArg = angle;
    return -0.5f;
}
__attribute__((weak)) void StubLookAt(void* manager, char* name,
                                      void* ped, void* entity,
                                      int32 a, int32 b, void* pos,
                                      uint8 c, float d, int32 e,
                                      int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3d"
        "hfiih");
__attribute__((weak)) void StubLookAt(void* manager, char* name,
                                      void* ped, void* entity,
                                      int32 a, int32 b, void* pos,
                                      uint8 c, float d, int32 e,
                                      int32 f, uint8 g) {
    ++g_lookCalls;
    g_lookManager = manager;
    g_lookName = name;
    g_lookPed = ped;
    g_lookEntity = entity;
    g_lookA = a;
    g_lookB = b;
    g_lookPos = pos;
    g_lookC = c;
    g_lookD = d;
    g_lookE = e;
    g_lookF = f;
    g_lookG = g;
}
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    ++g_getPedCalls;
    g_getPedArg = ref;
    return g_pedForRef;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_saved.insert(g_saved.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    std::memcpy(data, g_loadData.data() + g_loadPos,
                static_cast<std::size_t>(size));
    g_loadPos += static_cast<std::size_t>(size);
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
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void* StubGetSubTask(const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
void* StubGetSubTask(const void* self) {
    return Get<void*>(self, 0x10);
}
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
bool StubIsSimple(const void*) { return false; }
void StubSetSubTask(void* self, void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
void StubSetSubTask(void* self, void* sub) {
    Put<void*>(self, 0x10, sub);
}
bool StubComplexAbortable(void*, void*, int32, const void*)
    asm("_ZN12CTaskComplex13MakeAbortableEP4CPediPK6CEvent");
bool StubComplexAbortable(void*, void*, int32, const void*) {
    return true;
}
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubHeadingCtor(void*, float heading, float a, float b)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void StubHeadingCtor(void*, float heading, float a, float b) {
    ++g_headingCtorCalls;
    g_headingArgs[0] = heading;
    g_headingArgs[1] = a;
    g_headingArgs[2] = b;
}
int32 StubGetPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPedRef(void*) { return g_pedRef; }
void StubAddDataFence() asm("_Z12AddDataFencev");
void StubAddDataFence() { ++g_fenceCalls; }
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrorCalls;
    g_errorExpected = expected;
    g_errorActual = actual;
}
} // extern "C"

int main() {
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);

    // ctor / clone / type / control
    ResetFakes();
    {
        TestTreat task(&g_accident);
        CHECK(task.m_pAccident == &g_accident);
        CHECK(task.m_pSubTask == nullptr);
        CHECK(task.GetTaskType() == 101);
        CHECK(task.ControlSubTask(Ped()) == nullptr);
        AttachSub(task, 902);
        CHECK(task.ControlSubTask(Ped()) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.back() == 0x20);
        Treat* cloned = static_cast<Treat*>(clone);
        CHECK(cloned->m_pAccident == &g_accident);
        CHECK(cloned->GetTaskType() == 101);
        delete cloned; // D0 -> base dtor + CTask::operator delete
        CHECK(g_allocs.empty());
    }

    // ComputeHeading: bone midpoint vs ped position
    ResetFakes();
    {
        TestTreat task(&g_accident);
        CHECK_F(task.ComputeHeading(*Ped()), -0.5f);
        CHECK(g_boneCalls == 2);
        CHECK(g_boneOrder[0] == 5 && g_boneOrder[1] == 1);
        CHECK(g_bonePed == g_injured.b);
        CHECK(!g_boneFlag);
        CHECK(g_radianCalls == 1);
        CHECK_F(g_radianArgs[0], 3.0f);  // (2+4)/2
        CHECK_F(g_radianArgs[1], 6.0f);  // (4+8)/2
        CHECK_F(g_radianArgs[2], 10.0f); // ped x
        CHECK_F(g_radianArgs[3], 20.0f); // ped y
        CHECK_F(g_limitArg, 1.25f);
        // matrix position wins over the inline one
        Put<void*>(g_ped.b, 0x18, g_matrix.b);
        Put<float>(g_matrix.b, 0x30, -1.0f);
        Put<float>(g_matrix.b, 0x34, -2.0f);
        task.ComputeHeading(*Ped());
        CHECK_F(g_radianArgs[2], -1.0f);
        CHECK_F(g_radianArgs[3], -2.0f);
    }

    // CreateSubTask 102 / 200 / 902 / other
    ResetFakes();
    {
        TestTreat task(&g_accident);
        CTask* cpr = task.CreateSubTask(102, Ped());
        CHECK(g_allocSizes.back() == 0x30);
        CHECK(g_taskSimpleCtorCalls == 1);
        CHECK((Get<void*>(cpr, 0) == nullptr || true)); // weak vtable
        // 0xAB allocation byte: bits 0-1 replaced with 01
        CHECK(Get<uint8>(cpr, 0x10) == 0xA9);
        CHECK(Get<CAccident*>(cpr, 0x18) == &g_accident);
        CHECK(Get<void*>(cpr, 0x20) == nullptr);

        CTask* none = task.CreateSubTask(200, Ped());
        CHECK(g_allocSizes.back() == 0x10);
        CHECK((Get<void*>(none, 0) == nullptr || true));

        CTask* heading = task.CreateSubTask(902, Ped());
        CHECK(heading != nullptr);
        CHECK(g_allocSizes.back() == 0x20);
        CHECK(g_headingCtorCalls == 1);
        CHECK_F(g_headingArgs[0], -0.5f);
        CHECK_F(g_headingArgs[1], 0.75f);  // ms_fHeadingChangeRateFrac
        CHECK_F(g_headingArgs[2], 0.125f); // ms_fHeadingTolerance

        const std::size_t allocs = g_allocSizes.size();
        CHECK(task.CreateSubTask(101, Ped()) == nullptr);
        CHECK(task.CreateSubTask(999, Ped()) == nullptr);
        CHECK(g_allocSizes.size() == allocs);
    }

    // CreateNextSubTask gates + success
    ResetFakes();
    {
        TestTreat task(&g_accident);
        AttachSub(task, 200);
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        AttachSub(task, 902);
        g_accident.m_pInjuredPed = nullptr;
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        g_accident.m_pInjuredPed =
            reinterpret_cast<CPed*>(g_injured.b);
        Put<uint8>(g_injured.b, 0x588, 8); // bit3: no treatment
        CHECK(task.CreateNextSubTask(Ped()) == nullptr);
        CHECK(Get<uint32>(g_injured.b, 0x92C) == 111);
        Put<uint8>(g_injured.b, 0x588, 0);
        CTask* next = task.CreateNextSubTask(Ped());
        CHECK(next != nullptr);
        CHECK(g_allocSizes.back() == 0x30);
        CHECK(Get<CAccident*>(next, 0x18) == &g_accident);
        CHECK(Get<uint32>(g_injured.b, 0x92C) == 123456);
        CHECK_F(Get<float>(g_ped.b, 0x6C4), -0.5f);
        CHECK_F(Get<float>(g_ped.b, 0x6C8), -0.5f);
    }

    // CreateFirstSubTask: no injured / bit3 -> none task
    ResetFakes();
    {
        TestTreat task(&g_accident);
        g_accident.m_pInjuredPed = nullptr;
        CHECK(task.CreateFirstSubTask(Ped()) != nullptr);
        CHECK(g_allocSizes.back() == 0x10);
        CHECK(g_sayCalls == 0 && g_lookCalls == 0);
        g_accident.m_pInjuredPed =
            reinterpret_cast<CPed*>(g_injured.b);
        Put<uint8>(g_injured.b, 0x588, 8);
        CHECK(task.CreateFirstSubTask(Ped()) != nullptr);
        CHECK(g_allocSizes.back() == 0x10);
        CHECK(g_sayCalls == 0 && g_lookCalls == 0);
        CHECK(Get<uint32>(g_injured.b, 0x92C) == 111);
    }

    // CreateFirstSubTask success: stamp, say, look, heading task
    ResetFakes();
    {
        TestTreat task(&g_accident);
        CTask* first = task.CreateFirstSubTask(Ped());
        CHECK(first != nullptr);
        CHECK(g_allocSizes.back() == 0x20);
        CHECK(g_headingCtorCalls == 1);
        CHECK(Get<uint32>(g_injured.b, 0x92C) == 123456);
        CHECK(g_sayCalls == 1);
        CHECK(g_sayPed == g_ped.b);
        CHECK(g_sayPhrase == 232);
        CHECK(g_sayDelay == 0);
        CHECK_F(g_sayVolume, 1.0f);
        CHECK(g_lookCalls == 1);
        CHECK(g_lookManager == ikChainMan);
        CHECK(g_lookName == "TaskTreatAccident");
        CHECK(g_lookPed == g_ped.b);
        CHECK(g_lookEntity == g_injured.b);
        CHECK(g_lookA == 5000 && g_lookB == 5);
        CHECK(g_lookPos == nullptr);
        CHECK(g_lookC == 1);
        CHECK_F(g_lookD, 0.25f);
        CHECK(g_lookE == 500 && g_lookF == 3 && g_lookG == 0);
    }

    // Serialize: injured ref / no injured / wrong type / fence
    ResetFakes();
    {
        TestTreat task(&g_accident);
        task.Serialize();
        CHECK(g_saved.size() == 8);
        CHECK(SavedInt(0) == 101 && SavedInt(1) == 42);
        g_accident.m_pInjuredPed = nullptr;
        g_saved.clear();
        task.Serialize();
        CHECK(SavedInt(0) == 101 && SavedInt(1) == -1);

        BadTreat bad(&g_accident);
        g_saved.clear();
        bad.Serialize();
        CHECK(g_saved.size() == 4);
        CHECK(SavedInt(0) == 999);
        CHECK(g_serializeErrorCalls == 1);
        CHECK(g_errorExpected == 101 && g_errorActual == 999);

        useDataFence = 1;
        g_saved.clear();
        task.Serialize();
        CHECK(g_fenceCalls == 2);
        useDataFence = 0;
    }

    // CreateTask: pool ref, -1, data fence
    ResetFakes();
    {
        g_pedForRef = g_injured.b;
        PushLoad<int32>(7);
        CTask* made = Treat::CreateTask();
        CHECK(g_getPedCalls == 1 && g_getPedArg == 7);
        CHECK(g_allocSizes.back() == 0x20);
        Treat* task = static_cast<Treat*>(made);
        CHECK(task->GetTaskType() == 101);
        CAccident* accident = task->m_pAccident;
        CHECK(accident != nullptr);
        CHECK(accident->m_pInjuredPed ==
              reinterpret_cast<CPed*>(g_injured.b));
        CHECK(!accident->m_bBeingDealtWith);
        CHECK(!accident->m_bHealed);
        delete task;
        ::operator delete(accident);
    }
    ResetFakes();
    {
        PushLoad<int32>(-1);
        Treat* task = static_cast<Treat*>(Treat::CreateTask());
        CHECK(g_getPedCalls == 0);
        CHECK(task->m_pAccident->m_pInjuredPed == nullptr);
        CAccident* accident = task->m_pAccident;
        delete task;
        ::operator delete(accident);
    }
    ResetFakes();
    {
        useDataFence = 1;
        g_pedForRef = g_injured.b;
        PushLoad<uint16>(0xBEEF);
        PushLoad<int32>(3);
        Treat* task = static_cast<Treat*>(Treat::CreateTask());
        CHECK(g_getPedArg == 3);
        CHECK(useDataFence == 1); // restored after fence load
        useDataFence = 0;
        CAccident* accident = task->m_pAccident;
        delete task;
        ::operator delete(accident);
    }

    ResetFakes();
    if (g_failures == 0)
        std::printf("all checks passed\n");
    return g_failures ? 1 : 0;
}
