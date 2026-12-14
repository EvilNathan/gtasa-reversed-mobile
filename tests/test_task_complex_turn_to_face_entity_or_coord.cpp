// Host tests for CTaskComplexTurnToFaceEntityOrCoord
// (source/game/Task/TaskComplexTurnToFaceEntityOrCoord.cpp).
// Recording fakes for every external; stubs for already-
// reversed symbols are weak (attribute in front), the rest
// are strong and live only here. No libc/libm/std:: stubs;
// the subtask vtable is a weak extern in the .cpp and stays
// null here, so that vtable pointer reads as 0x10. The
// base-class typeinfo is provided like the other task tests.
// Reversed != verified: these tests pin the behaviour read
// from the disassembly, not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexTurnToFaceEntityOrCoord.h"

namespace {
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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }
bool VecNear(const CVector& v, float x, float y, float z) {
    return Near(v.x, x) && Near(v.y, y) && Near(v.z, z);
}

Raw g_ped, g_matrix, g_entity, g_entityMatrix, g_sub;
std::vector<std::size_t> g_allocSizes;
int g_taskSimpleCtorCalls = 0;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
float g_radianArgs[4] = {};
int g_radianCalls = 0;
void* g_getVehicleResult = nullptr;
void* g_getPedResult = nullptr;
int32 g_getVehicleRefArg = -99, g_getPedRefArg = -99;
int32 g_vehicleRef = 7, g_pedRef = 9;
int g_fenceCalls = 0;
int g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<uint8> g_save, g_load;
std::size_t g_loadPos = 0;

void ResetFakes() {
    g_allocSizes.clear();
    g_taskSimpleCtorCalls = 0;
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_radianCalls = 0;
    g_getVehicleResult = g_getPedResult = nullptr;
    g_getVehicleRefArg = g_getPedRefArg = -99;
    g_vehicleRef = 7;
    g_pedRef = 9;
    g_fenceCalls = 0;
    g_serializeErrors = 0;
    g_save.clear();
    g_load.clear();
    g_loadPos = 0;
    for (Raw* r :
         {&g_ped, &g_matrix, &g_entity, &g_entityMatrix, &g_sub})
        std::memset(r->b, 0, sizeof(r->b));
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x30, CVector(0, 0, 0));
    Put<float>(g_ped.b, 0x6C4, 1.25f); // current heading
    Put<void*>(g_entity.b, 0x18, g_entityMatrix.b);
    Put<CVector>(g_entityMatrix.b, 0x30, CVector(3, 4, 0));
    Put<uint8>(g_entity.b, 0x5A, 2); // vehicle type
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
CEntity* Entity() { return reinterpret_cast<CEntity*>(g_entity.b); }
using Task = CTaskComplexTurnToFaceEntityOrCoord;
template <typename T>
void PushLoad(T value) {
    const uint8* p = reinterpret_cast<const uint8*>(&value);
    g_load.insert(g_load.end(), p, p + sizeof(T));
}
template <typename T>
T ReadSave(std::size_t& pos) {
    T value;
    std::memcpy(&value, g_save.data() + pos, sizeof(T));
    pos += sizeof(T);
    return value;
}
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
uint8 useDataFence asm("UseDataFence") = 0;
float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE") = 0.25f;
float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
        0.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
__attribute__((weak)) void StubNormalise(void* self)
    asm("_ZN7CVector9NormaliseEv");
__attribute__((weak)) void StubNormalise(void* self) {
    CVector& v = *static_cast<CVector*>(self);
    const float magSq = v.y * v.y + v.x * v.x + v.z * v.z;
    if (magSq <= 0.0f) {
        v.x = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    v.x *= inv;
    v.y *= inv;
    v.z *= inv;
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
    return x1 * 10 + y1;
}
__attribute__((weak)) void StubRegister(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void StubRegister(void* entity, void** ref) {
    ++g_registerCalls;
    g_registerEntity = entity;
    g_registerRef = ref;
}
__attribute__((weak)) void StubCleanup(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void StubCleanup(void*, void**) {
    ++g_cleanupCalls;
}
__attribute__((weak)) void* StubGetVehicle(int32 ref)
    asm("_ZN6CPools10GetVehicleEi");
__attribute__((weak)) void* StubGetVehicle(int32 ref) {
    g_getVehicleRefArg = ref;
    return g_getVehicleResult;
}
__attribute__((weak)) void* StubGetPed(int32 ref)
    asm("_ZN6CPools6GetPedEi");
__attribute__((weak)) void* StubGetPed(int32 ref) {
    g_getPedRefArg = ref;
    return g_getPedResult;
}
__attribute__((weak)) void StubSave(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
__attribute__((weak)) void StubSave(void* data, int32 size) {
    const uint8* p = static_cast<const uint8*>(data);
    g_save.insert(g_save.end(), p, p + size);
}
__attribute__((weak)) void StubLoad(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
__attribute__((weak)) void StubLoad(void* data, int32 size) {
    assert(g_loadPos + static_cast<std::size_t>(size) <=
           g_load.size());
    std::memcpy(data, g_load.data() + g_loadPos, size);
    g_loadPos += size;
}
} // extern "C"

// --- strong stubs (not yet reversed) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes stay visible
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubTaskComplexCtor(void* self) {
    Put<void*>(self, 0, nullptr);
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
bool StubIsSimple(const void*) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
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
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubTaskSimpleCtor(void* self) {
    ++g_taskSimpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
int32 StubGetVehicleRef(void*) asm("_Z18GettPoolVehicleRefP8CVehicle");
int32 StubGetVehicleRef(void*) { return g_vehicleRef; }
int32 StubGetPedRef(void*) asm("_Z14GettPoolPedRefP4CPed");
int32 StubGetPedRef(void*) { return g_pedRef; }
void StubAddFence() asm("_Z12AddDataFencev");
void StubAddFence() {
    ++g_fenceCalls;
    g_save.push_back(0x34);
    g_save.push_back(0x12);
}
void StubSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void StubSerializeError(int32 expected, int32 actual) {
    ++g_serializeErrors;
    g_serializeErrorArgs[0] = expected;
    g_serializeErrorArgs[1] = actual;
}
} // extern "C"

int main() {
    // Entity ctor / dtor / Clone / GetTaskType.
    ResetFakes();
    {
        Task* task = new Task(Entity(), 0.3f, 0.1f);
        assert(task->GetTaskType() == 920);
        assert(task->m_pEntity == Entity());
        assert(task->m_bFacingEntity);
        assert(Near(task->m_fHeadingChangeRateFrac, 0.3f));
        assert(Near(task->m_fHeadingTolerance, 0.1f));
        // Untouched by the ctor (poisoned allocation).
        assert(Get<uint8>(task, 0x21) == 0xAB);
        assert(Get<uint8>(task, 0x24) == 0xAB); // m_vTarget
        assert(g_registerCalls == 1 &&
               g_registerEntity == g_entity.b &&
               g_registerRef ==
                   reinterpret_cast<void**>(&task->m_pEntity));
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_pEntity == Entity());
        assert(clone->m_bFacingEntity);
        assert(Near(clone->m_fHeadingChangeRateFrac, 0.3f));
        assert(Near(clone->m_fHeadingTolerance, 0.1f));
        assert(g_registerCalls == 2);
        delete clone;
        delete task;
        assert(g_cleanupCalls == 2);
    }
    // Null entity: facing flag still set, no register/cleanup.
    ResetFakes();
    {
        Task* task = new Task(nullptr, 0.3f, 0.1f);
        assert(task->m_bFacingEntity);
        assert(g_registerCalls == 0);
        assert(task->CreateFirstSubTask(Ped()) == nullptr);
        delete task;
        assert(g_cleanupCalls == 0);
    }
    // Coord ctor / Clone.
    ResetFakes();
    {
        Task* task = new Task(CVector(1, 2, 3), 0.4f, 0.2f);
        assert(task->m_pEntity == nullptr);
        assert(!task->m_bFacingEntity);
        assert(VecNear(task->m_vTarget, 1, 2, 3));
        assert(g_registerCalls == 0);
        Task* clone = static_cast<Task*>(task->Clone());
        assert(!clone->m_bFacingEntity);
        assert(VecNear(clone->m_vTarget, 1, 2, 3));
        assert(Near(clone->m_fHeadingChangeRateFrac, 0.4f));
        delete clone;
        delete task;
        assert(g_cleanupCalls == 0);
    }

    // ComputeTargetHeading: normalised diff, x/y only.
    ResetFakes();
    {
        Task* task = new Task(Entity(), 0.3f, 0.1f);
        const float heading = task->ComputeTargetHeading(Ped());
        // diff (3,4,0) normalised to (0.6,0.8,0); fake radian
        // returns x*10+y.
        assert(Near(heading, 6.8f));
        assert(g_radianCalls == 1);
        assert(Near(g_radianArgs[0], 0.6f));
        assert(Near(g_radianArgs[1], 0.8f));
        assert(g_radianArgs[2] == 0.0f && g_radianArgs[3] == 0.0f);
        delete task;
    }
    ResetFakes();
    {
        // No matrix: position read from entity+0x8 / ped+0x8.
        Put<void*>(g_entity.b, 0x18, nullptr);
        Put<CVector>(g_entity.b, 0x8, CVector(0, 5, 9));
        Put<void*>(g_ped.b, 0x18, nullptr);
        Put<CVector>(g_ped.b, 0x8, CVector(0, 0, 9));
        Task* task = new Task(Entity(), 0.3f, 0.1f);
        assert(Near(task->ComputeTargetHeading(Ped()), 1.0f));
        delete task;
        Task* coord = new Task(CVector(5, 0, 0), 0.3f, 0.1f);
        Put<CVector>(g_ped.b, 0x8, CVector(0, 0, 0));
        assert(Near(coord->ComputeTargetHeading(Ped()), 10.0f));
        delete coord;
    }

    // CreateFirstSubTask: inline AchieveHeading subtask.
    ResetFakes();
    {
        Task* task = new Task(Entity(), 0.3f, 0.1f);
        CTask* sub = task->CreateFirstSubTask(Ped());
        assert(sub != nullptr);
        assert(g_allocSizes.size() == 2 &&
               g_allocSizes[1] == 0x20);
        assert(g_taskSimpleCtorCalls == 1);
        assert(Get<void*>(sub, 0) ==
               reinterpret_cast<void*>(0x10)); // weak vtable null
        assert(Near(Get<float>(sub, 0x10), 6.8f));
        assert(Near(Get<float>(sub, 0x14), 0.3f));
        assert(Near(Get<float>(sub, 0x18), 0.1f));
        assert(Get<uint8>(sub, 0x1C) == 0xAA); // 0xAB & ~1
        std::free(sub);
        assert(task->CreateNextSubTask(Ped()) == nullptr);
        delete task;
    }

    // ControlSubTask coord mode: keep subtask, never update.
    ResetFakes();
    {
        Task* task = new Task(CVector(3, 4, 0), 0.3f, 0.1f);
        task->m_pSubTask =
            reinterpret_cast<CTask*>(g_sub.b);
        Put<float>(g_sub.b, 0x10, 99.0f);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Near(Get<float>(g_sub.b, 0x10), 99.0f));
        assert(g_radianCalls == 0);
        delete task;
    }
    // ControlSubTask entity mode: update on change, keep on
    // exact match.
    ResetFakes();
    {
        Task* task = new Task(Entity(), 0.3f, 0.1f);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        Put<float>(g_sub.b, 0x10, 0.0f);
        Put<float>(g_sub.b, 0x14, 0.0f);
        Put<float>(g_sub.b, 0x18, 0.0f);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Near(Get<float>(g_sub.b, 0x10), 6.8f));
        assert(Near(Get<float>(g_sub.b, 0x14), 0.3f));
        assert(Near(Get<float>(g_sub.b, 0x18), 0.1f));
        // Now identical: values stay.
        Put<float>(g_sub.b, 0x10, 6.8f);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Near(Get<float>(g_sub.b, 0x10), 6.8f));
        // NaN never compares equal, so it is rewritten.
        Put<float>(g_sub.b, 0x10, NAN);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Near(Get<float>(g_sub.b, 0x10), 6.8f));
        delete task;
    }
    // ControlSubTask entity gone: current ped heading.
    ResetFakes();
    {
        Task* task = new Task(nullptr, 0.3f, 0.1f);
        task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        assert(task->ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));
        assert(Near(Get<float>(g_sub.b, 0x10), 1.25f));
        assert(Near(Get<float>(g_sub.b, 0x14), 0.3f));
        assert(Near(Get<float>(g_sub.b, 0x18), 0.1f));
        assert(g_radianCalls == 0);
        delete task;
    }

    // Serialize: vehicle entity. Rate/tolerance not stored;
    // m_vTarget stored even in entity mode.
    ResetFakes();
    {
        Task* task = new Task(Entity(), 0.3f, 0.1f);
        task->m_vTarget = CVector(7, 8, 9);
        task->Serialize();
        std::size_t pos = 0;
        assert(ReadSave<int32>(pos) == 920);
        assert(ReadSave<int32>(pos) == 2);
        assert(ReadSave<int32>(pos) == 7); // vehicle ref
        assert(ReadSave<uint8>(pos) == 1); // facing entity
        assert(VecNear(ReadSave<CVector>(pos), 7, 8, 9));
        assert(pos == g_save.size());
        assert(g_serializeErrors == 0);
        delete task;
    }
    // Serialize: ped entity, other type (no ref), no entity.
    ResetFakes();
    {
        Put<uint8>(g_entity.b, 0x5A, 0xFB); // low bits 3, rest set
        Task* task = new Task(Entity(), 0.3f, 0.1f);
        task->m_vTarget = CVector(1, 1, 1);
        task->Serialize();
        std::size_t pos = 0;
        assert(ReadSave<int32>(pos) == 920);
        assert(ReadSave<int32>(pos) == 3);
        assert(ReadSave<int32>(pos) == 9); // ped ref
        assert(ReadSave<uint8>(pos) == 1);
        assert(VecNear(ReadSave<CVector>(pos), 1, 1, 1));
        assert(pos == g_save.size());
        delete task;
    }
    ResetFakes();
    {
        Put<uint8>(g_entity.b, 0x5A, 4); // object: ref dropped
        Task* task = new Task(Entity(), 0.3f, 0.1f);
        task->m_vTarget = CVector(2, 2, 2);
        task->Serialize();
        std::size_t pos = 0;
        assert(ReadSave<int32>(pos) == 920);
        assert(ReadSave<int32>(pos) == 4);
        assert(ReadSave<uint8>(pos) == 1);
        assert(VecNear(ReadSave<CVector>(pos), 2, 2, 2));
        assert(pos == g_save.size());
        delete task;
    }
    ResetFakes();
    {
        Task* task = new Task(CVector(5, 6, 7), 0.3f, 0.1f);
        task->Serialize();
        std::size_t pos = 0;
        assert(ReadSave<int32>(pos) == 920);
        assert(ReadSave<int32>(pos) == 0);
        assert(ReadSave<uint8>(pos) == 0);
        assert(VecNear(ReadSave<CVector>(pos), 5, 6, 7));
        assert(pos == g_save.size());
        delete task;
    }
    // Serialize with data fence: fence before every value.
    ResetFakes();
    {
        useDataFence = 1;
        Task* task = new Task(CVector(5, 6, 7), 0.3f, 0.1f);
        task->Serialize();
        useDataFence = 0;
        assert(g_fenceCalls == 4);
        delete task;
    }

    // Serialize error path: a derived GetTaskType != 920 is
    // saved, then reported and nothing else is written.
    ResetFakes();
    {
        struct WrongType : Task {
            WrongType() : Task(CVector(0, 0, 0), 0.3f, 0.1f) {}
            int32 GetTaskType() const override { return 921; }
        };
        WrongType task;
        task.Serialize();
        std::size_t pos = 0;
        assert(ReadSave<int32>(pos) == 921);
        assert(pos == g_save.size());
        assert(g_serializeErrors == 1);
        assert(g_serializeErrorArgs[0] == 920 &&
               g_serializeErrorArgs[1] == 921);
    }

    // CreateTask: vehicle / ped / coord / dead ref / other.
    // Rate/tolerance come from the AchieveHeading statics.
    ResetFakes();
    {
        g_getVehicleResult = g_entity.b;
        PushLoad<int32>(2);
        PushLoad<int32>(42);
        PushLoad<uint8>(1);
        PushLoad<CVector>(CVector(7, 8, 9));
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(g_getVehicleRefArg == 42);
        assert(task->m_pEntity == Entity());
        assert(task->m_bFacingEntity);
        assert(Near(task->m_fHeadingChangeRateFrac, 0.25f));
        assert(Near(task->m_fHeadingTolerance, 0.5f));
        assert(g_loadPos == g_load.size());
        delete task;
    }
    ResetFakes();
    {
        g_getPedResult = g_entity.b;
        PushLoad<int32>(3);
        PushLoad<int32>(43);
        PushLoad<uint8>(1);
        PushLoad<CVector>(CVector(7, 8, 9));
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(g_getPedRefArg == 43);
        assert(task->m_pEntity == Entity());
        assert(task->m_bFacingEntity);
        delete task;
    }
    ResetFakes();
    {
        // Bool byte says facing entity but is discarded: with
        // no entity this degrades to the coord ctor (quirk).
        PushLoad<int32>(2);
        PushLoad<int32>(-1);
        PushLoad<uint8>(1);
        PushLoad<CVector>(CVector(7, 8, 9));
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(g_getVehicleRefArg == -99); // ref -1: no lookup
        assert(task->m_pEntity == nullptr);
        assert(!task->m_bFacingEntity);
        assert(VecNear(task->m_vTarget, 7, 8, 9));
        delete task;
    }
    ResetFakes();
    {
        PushLoad<int32>(4); // other type: no ref in stream
        PushLoad<uint8>(1);
        PushLoad<CVector>(CVector(1, 2, 3));
        Task* task = static_cast<Task*>(Task::CreateTask());
        assert(!task->m_bFacingEntity);
        assert(VecNear(task->m_vTarget, 1, 2, 3));
        assert(g_loadPos == g_load.size());
        delete task;
    }
    ResetFakes();
    {
        // Fence words are consumed before every loaded value.
        useDataFence = 1;
        PushLoad<uint16>(0x1234);
        PushLoad<int32>(0);
        PushLoad<uint16>(0x1234);
        PushLoad<uint8>(0);
        PushLoad<uint16>(0x1234);
        PushLoad<CVector>(CVector(1, 2, 3));
        Task* task = static_cast<Task*>(Task::CreateTask());
        useDataFence = 0;
        assert(VecNear(task->m_vTarget, 1, 2, 3));
        assert(g_loadPos == g_load.size());
        delete task;
    }

    std::printf("test_task_complex_turn_to_face_entity_or_coord: "
                "all passed\n");
    return 0;
}
