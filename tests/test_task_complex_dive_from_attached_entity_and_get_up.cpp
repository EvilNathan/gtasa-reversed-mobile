// Host tests for CTaskComplexDiveFromAttachedEntityAndGetUp
// (source/game/Task/
// TaskComplexDiveFromAttachedEntityAndGetUp.cpp). Fake
// peds/entities are raw buffers: ped +0x08 transform
// translate, +0x18 m_pMat (up at +0x10, pos at +0x30),
// +0x150 m_pAttachToEntity, +0x6C4/+0x6C8 headings, +0x95C
// m_fAttachHeadingLimit; entity +0x5A m_info, +0x68
// m_vecMoveSpeed. Stubs for already-reversed symbols (base
// CTaskComplexEvasiveDiveAndGetUp ctor/dtor/CreateSubTask/
// MakeAbortable, CTaskComplex vtable entries, CTask
// new/delete/StopTimer, CPed::DettachPedFromEntity,
// CGeneral::LimitRadianAngle, CPedGeometryAnalyser
// helpers, save work buffer) are weak, attribute in front
// of the out-of-line definition; the not-yet-reversed
// externals (AddDataFence, ClassSerializeError) are
// strong. No libc/libm/std::/global new/delete/vtable/
// typeinfo stubs for this class (the base-class typeinfo
// data is provided like the other task tests), and the
// vptr is never asserted. Reversed != verified: these
// tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>
#include <vector>

#include "game/Task/TaskComplexDiveFromAttachedEntityAndGetUp.h"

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

Raw g_ped, g_entity, g_entity2, g_matrix, g_sub, g_created,
    g_vehicle;
void* g_subVtable[16];
int g_subType = 503;
std::vector<int> g_subTypeSeq;
std::size_t g_subTypeSeqPos = 0;

int32 FakeSubType(const void*) {
    if (g_subTypeSeqPos < g_subTypeSeq.size())
        return g_subTypeSeq[g_subTypeSeqPos++];
    return g_subType;
}

std::vector<std::size_t> g_allocSizes;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
void* g_baseCtorVehicle = nullptr;
int32 g_baseCtorTime = -1;
CVector g_baseCtorDir;
bool g_baseCtorAchieve = false;
std::vector<int32> g_createSubTaskTypes;
int g_detachCalls = 0;
void* g_detachPed = nullptr;
int g_hitSideCalls = 0, g_dirsCalls = 0, g_planesCalls = 0;
void* g_hitSideEntity = nullptr;
void* g_dirsEntity = nullptr;
void* g_planesEntity = nullptr;
float g_planesZ = 0.0f;
int32 g_side = 1;
bool g_hitSideSwapsAttach = false;
bool g_planesClearsAttach = false;
CVector g_planeDirs[4];
float g_planes[4] = {};
int g_fenceCalls = 0, g_serializeErrors = 0;
int32 g_serializeErrorArgs[2] = {};
std::vector<char> g_save;

void ResetFakes() {
    g_subType = 503;
    g_subTypeSeq.clear();
    g_subTypeSeqPos = 0;
    g_allocSizes.clear();
    g_baseCtorCalls = g_baseDtorCalls = 0;
    g_baseCtorVehicle = nullptr;
    g_baseCtorTime = -1;
    g_baseCtorDir = CVector(9.0f, 9.0f, 9.0f);
    g_baseCtorAchieve = false;
    g_createSubTaskTypes.clear();
    g_detachCalls = 0;
    g_detachPed = nullptr;
    g_hitSideCalls = g_dirsCalls = g_planesCalls = 0;
    g_hitSideEntity = g_dirsEntity = g_planesEntity = nullptr;
    g_planesZ = 0.0f;
    g_side = 1;
    g_hitSideSwapsAttach = false;
    g_planesClearsAttach = false;
    for (CVector& dir : g_planeDirs)
        dir = CVector(0.0f, 0.0f, 0.0f);
    for (float& plane : g_planes)
        plane = 0.0f;
    g_fenceCalls = g_serializeErrors = 0;
    g_save.clear();
    std::memset(g_ped.b, 0, sizeof(g_ped.b));
    std::memset(g_entity.b, 0, sizeof(g_entity.b));
    std::memset(g_entity2.b, 0, sizeof(g_entity2.b));
    std::memset(g_matrix.b, 0, sizeof(g_matrix.b));
    std::memset(g_sub.b, 0, sizeof(g_sub.b));
    for (void*& slot : g_subVtable)
        slot = nullptr;
    g_subVtable[5] = reinterpret_cast<void*>(&FakeSubType);
    Put<void*>(g_sub.b, 0, g_subVtable);
    // Ped matrix: up (0.25,-0.5,0.75), pos (1,2,3).
    Put<void*>(g_ped.b, 0x18, g_matrix.b);
    Put<CVector>(g_matrix.b, 0x10, CVector(0.25f, -0.5f, 0.75f));
    Put<CVector>(g_matrix.b, 0x30, CVector(1.0f, 2.0f, 3.0f));
    // Transform translate fallback pos (4,5,6).
    Put<CVector>(g_ped.b, 0x08, CVector(4.0f, 5.0f, 6.0f));
    Put<float>(g_ped.b, 0x95C, -7.0f); // heading limit sentinel
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_ped.b); }
using Task = CTaskComplexDiveFromAttachedEntityAndGetUp;
void SetSub(Task* task) {
    task->m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
}
void Attach(void* entity, uint8 info, CVector moveSpeed) {
    Put<void*>(g_ped.b, 0x150, entity);
    Put<uint8>(entity, 0x5A, info);
    Put<CVector>(entity, 0x68, moveSpeed);
}
bool DirEq(const CVector& dir, float x, float y, float z) {
    return dir.x == x && dir.y == y && dir.z == z;
}
// Entity dirs the fake ComputeEntityDirs fills in.
bool IsEntityDir(const CVector& dir, int index) {
    const float n = static_cast<float>(index + 1);
    return DirEq(dir, n, -n, 10.0f * n);
}
} // namespace

// --- data globals the .cpp reaches by asm label -----------
extern "C" {
uint8 useDataFence asm("UseDataFence") = 0;
char g_baseTypeInfo[32]
    asm("_ZTI31CTaskComplexEvasiveDiveAndGetUp");
} // extern "C"

// --- weak stubs: already reversed in the ledger -----------
extern "C" __attribute__((weak)) void StubBaseCtor(
    void* self, void* vehicle, int32 time, const CVector& dir,
    bool achieve)
    asm("_ZN31CTaskComplexEvasiveDiveAndGetUpC2EP8CVehicleiRK7CVectorb");
extern "C" __attribute__((weak)) void StubBaseCtor(
    void* self, void* vehicle, int32 time, const CVector& dir,
    bool achieve) {
    ++g_baseCtorCalls;
    g_baseCtorVehicle = vehicle;
    g_baseCtorTime = time;
    g_baseCtorDir = dir;
    g_baseCtorAchieve = achieve;
    // Mirror the real base ctor's field writes.
    Put<void*>(self, 0x8, nullptr);  // m_pParent
    Put<void*>(self, 0x10, nullptr); // m_pSubTask
    Put<void*>(self, 0x18, vehicle);
    Put<int32>(self, 0x20, time);
    Put<CVector>(self, 0x24, dir);
    Put<uint8>(self, 0x30, achieve ? 1 : 0);
}
extern "C" __attribute__((weak)) void StubBaseDtor(void* self)
    asm("_ZN31CTaskComplexEvasiveDiveAndGetUpD2Ev");
extern "C" __attribute__((weak)) void StubBaseDtor(void*) {
    ++g_baseDtorCalls;
}
extern "C" __attribute__((weak)) void* StubCreateSubTask(
    const void* self, int32 type)
    asm("_ZNK31CTaskComplexEvasiveDiveAndGetUp13CreateSubTaskEi");
extern "C" __attribute__((weak)) void* StubCreateSubTask(
    const void*, int32 type) {
    g_createSubTaskTypes.push_back(type);
    // Mirror the real base: 1302 (finished) -> nullptr.
    return type == 1302 ? nullptr
                        : static_cast<void*>(g_created.b);
}
extern "C" __attribute__((weak)) bool StubMakeAbortable(
    void* self, void* ped, int32 priority, const void* event)
    asm("_ZN31CTaskComplexEvasiveDiveAndGetUp13MakeAbortableEP4CPediPK6CEvent");
extern "C" __attribute__((weak)) bool StubMakeAbortable(
    void*, void*, int32, const void*) {
    return false;
}
extern "C" __attribute__((weak)) void* StubGetSubTask(
    const void* self)
    asm("_ZNK12CTaskComplex10GetSubTaskEv");
extern "C" __attribute__((weak)) void* StubGetSubTask(
    const void* self) {
    return Get<void*>(self, 0x10);
}
extern "C" __attribute__((weak)) bool StubIsSimple(
    const void* self) asm("_ZNK12CTaskComplex12IsSimpleTaskEv");
extern "C" __attribute__((weak)) bool StubIsSimple(const void*) {
    return false;
}
extern "C" __attribute__((weak)) void StubSetSubTask(void* self,
                                                      void* sub)
    asm("_ZN12CTaskComplex10SetSubTaskEP5CTask");
extern "C" __attribute__((weak)) void StubSetSubTask(void* self,
                                                      void* sub) {
    Put<void*>(self, 0x10, sub);
}
extern "C" __attribute__((weak)) void StubStopTimer(
    void* self, const void* event)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
extern "C" __attribute__((weak)) void StubStopTimer(void*,
                                                     const void*) {}
extern "C" __attribute__((weak)) void* StubTaskNew(
    std::size_t size) asm("_ZN5CTasknwEm");
extern "C" __attribute__((weak)) void* StubTaskNew(
    std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // poison: untouched bytes visible
    return p;
}
extern "C" __attribute__((weak)) void StubTaskDelete(void* p)
    asm("_ZN5CTaskdlEPv");
extern "C" __attribute__((weak)) void StubTaskDelete(void* p) {
    std::free(p);
}
extern "C" __attribute__((weak)) void StubDetach(void* ped)
    asm("_ZN4CPed20DettachPedFromEntityEv");
extern "C" __attribute__((weak)) void StubDetach(void* ped) {
    ++g_detachCalls;
    g_detachPed = ped;
}
extern "C" __attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
extern "C" __attribute__((weak)) float StubLimit(float angle) {
    return angle + 10.0f; // visible in the result
}
extern "C" __attribute__((weak)) int32 StubHitSide(
    const void* ped, void* entity)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity");
extern "C" __attribute__((weak)) int32 StubHitSide(
    const void*, void* entity) {
    ++g_hitSideCalls;
    g_hitSideEntity = entity;
    if (g_hitSideSwapsAttach)
        Put<void*>(g_ped.b, 0x150, g_entity2.b);
    return g_side;
}
extern "C" __attribute__((weak)) void StubDirs(
    const void* entity, CVector* dirs)
    asm("_ZN20CPedGeometryAnalyser17ComputeEntityDirsERK7CEntityP7CVector");
extern "C" __attribute__((weak)) void StubDirs(
    const void* entity, CVector* dirs) {
    ++g_dirsCalls;
    g_dirsEntity = const_cast<void*>(entity);
    for (int i = 0; i < 4; ++i) {
        const float n = static_cast<float>(i + 1);
        dirs[i] = CVector(n, -n, 10.0f * n);
    }
}
extern "C" __attribute__((weak)) void StubPlanes(
    float z, void* entity, CVector* dirs, float* planes)
    asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanesEfR7CEntityP7CVectorPf");
extern "C" __attribute__((weak)) void StubPlanes(
    float z, void* entity, CVector* dirs, float* planes) {
    ++g_planesCalls;
    g_planesZ = z;
    g_planesEntity = entity;
    for (int i = 0; i < 4; ++i) {
        dirs[i] = g_planeDirs[i];
        planes[i] = g_planes[i];
    }
    if (g_planesClearsAttach)
        Put<void*>(g_ped.b, 0x150, nullptr);
}
extern "C" __attribute__((weak)) void StubSave(void* data,
                                                int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
extern "C" __attribute__((weak)) void StubSave(void* data,
                                                int32 size) {
    const char* p = static_cast<const char*>(data);
    g_save.insert(g_save.end(), p, p + size);
}

// --- strong stubs: not yet reversed -----------------------
extern "C" {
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
// Serialize error path: GetTaskType is dispatched
// virtually, so an override reporting another type trips
// the ClassSerializeError branch.
struct BadTask : Task {
    mutable int typeCalls = 0;
    explicit BadTask(int32 time) : Task(time) {}
    int32 GetTaskType() const override {
        ++typeCalls;
        return 999;
    }
};
} // namespace

int main() {
    // Ctor / Clone / GetTaskType / dtor.
    ResetFakes();
    {
        Task* task = new Task(900);
        assert(task->GetTaskType() == 513);
        assert(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x38);
        assert(g_baseCtorCalls == 1);
        assert(g_baseCtorVehicle == nullptr);
        assert(g_baseCtorTime == 900);
        assert(DirEq(g_baseCtorDir, 0.0f, 0.0f, 0.0f));
        assert(g_baseCtorAchieve);
        assert(task->m_pTargetVehicle == nullptr);
        assert(task->m_iUnconsciousTime == 900);
        assert(DirEq(task->m_vDiveDir, 0.0f, 0.0f, 0.0f));
        assert(task->m_bAchieveHeadingFirst);
        assert(task->m_pSubTask == nullptr &&
               task->m_pParent == nullptr);
        // Pad bytes untouched by the ctor chain (quirk).
        assert(Get<uint8>(task, 0x31) == 0xAB);
        assert(Get<uint8>(task, 0x37) == 0xAB);

        // Clone carries only the unconscious time (quirk).
        task->m_pTargetVehicle =
            reinterpret_cast<CVehicle*>(g_vehicle.b);
        task->m_vDiveDir = CVector(1.0f, 2.0f, 3.0f);
        task->m_bAchieveHeadingFirst = false;
        Task* clone = static_cast<Task*>(task->Clone());
        assert(clone->m_iUnconsciousTime == 900);
        assert(clone->m_pTargetVehicle == nullptr);
        assert(DirEq(clone->m_vDiveDir, 0.0f, 0.0f, 0.0f));
        assert(clone->m_bAchieveHeadingFirst);
        assert(g_baseCtorCalls == 2 && g_baseCtorTime == 900);
        delete clone;
        assert(g_baseDtorCalls == 1);
        delete task;
        assert(g_baseDtorCalls == 2);
    }

    // ControlSubTask + CreateNextSubTask chain.
    ResetFakes();
    {
        Task task(900);
        assert(task.ControlSubTask(Ped()) == nullptr);
        SetSub(&task);
        assert(task.ControlSubTask(Ped()) ==
               reinterpret_cast<CTask*>(g_sub.b));

        g_subType = 902; // AchieveHeading: detach, then dive
        CTask* sub = task.CreateNextSubTask(Ped());
        assert(sub == reinterpret_cast<CTask*>(g_created.b));
        assert(g_detachCalls == 1 && g_detachPed == g_ped.b);
        assert(g_createSubTaskTypes.back() == 503);

        g_subType = 503; // dive -> Pause, no detach
        task.CreateNextSubTask(Ped());
        assert(g_detachCalls == 1);
        assert(g_createSubTaskTypes.back() == 202);

        // Pause -> GetUp turns both headings by -pi/2 after
        // LimitRadianAngle (fake adds 10).
        Put<float>(g_ped.b, 0x6C4, 0.5f);
        Put<float>(g_ped.b, 0x6C8, -99.0f);
        g_subType = 202;
        task.CreateNextSubTask(Ped());
        assert(g_createSubTaskTypes.back() == 205);
        const float expected = 0.5f + 10.0f - 1.5707963705062866f;
        assert(Get<float>(g_ped.b, 0x6C4) == expected);
        assert(Get<float>(g_ped.b, 0x6C8) == expected);

        g_subType = 205; // GetUp -> finished marker
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        assert(g_createSubTaskTypes.back() == 1302);

        g_subType = 513; // unknown -> nullptr, no CreateSubTask
        const std::size_t calls = g_createSubTaskTypes.size();
        assert(task.CreateNextSubTask(Ped()) == nullptr);
        assert(g_createSubTaskTypes.size() == calls);

        // GetTaskType is asked twice (quirk): the second
        // answer decides the chain.
        g_subTypeSeq = {902, 202};
        g_subTypeSeqPos = 0;
        task.CreateNextSubTask(Ped());
        assert(g_detachCalls == 2);
        assert(g_createSubTaskTypes.back() == 205);
        g_subTypeSeq = {503, 902};
        g_subTypeSeqPos = 0;
        task.CreateNextSubTask(Ped());
        assert(g_detachCalls == 2); // first answer was not 902
        assert(g_createSubTaskTypes.back() == 503);
    }

    // CreateFirstSubTask without an attached entity: dive
    // dir is the ped matrix up vector, heading limit and
    // geometry helpers untouched.
    ResetFakes();
    {
        Task task(900);
        CTask* sub = task.CreateFirstSubTask(Ped());
        assert(sub == reinterpret_cast<CTask*>(g_created.b));
        assert(g_createSubTaskTypes.back() == 902);
        assert(DirEq(task.m_vDiveDir, 0.25f, -0.5f, 0.75f));
        assert(Get<float>(g_ped.b, 0x95C) == -7.0f);
        assert(g_hitSideCalls == 0 && g_dirsCalls == 0 &&
               g_planesCalls == 0);
        // Mutated heading flag: dive directly.
        task.m_bAchieveHeadingFirst = false;
        task.CreateFirstSubTask(Ped());
        assert(g_createSubTaskTypes.back() == 503);
    }

    // Attached, odd hit sides: entity dir wins, no plane
    // test even for a moving type-2 entity; heading limit
    // becomes 2*pi.
    for (int32 side : {1, 3}) {
        ResetFakes();
        Attach(g_entity.b, 2, CVector(100.0f, 0.0f, 0.0f));
        g_side = side;
        Task task(900);
        task.CreateFirstSubTask(Ped());
        assert(g_hitSideEntity == g_entity.b);
        assert(g_dirsEntity == g_entity.b);
        assert(IsEntityDir(task.m_vDiveDir, side));
        assert(g_planesCalls == 0);
        assert(Get<float>(g_ped.b, 0x95C) ==
               6.2831854820251465f);
        assert(g_createSubTaskTypes.back() == 902);
    }

    // Attached, side 0/2 but the plane test is skipped:
    // non-vehicle type, and vehicle not moving along the
    // dive dir (dot < 0 and dot == 0).
    ResetFakes();
    {
        // nType 1 with status bits set (0xE1 & 7 == 1).
        Attach(g_entity.b, 0xE1, CVector(100.0f, 0.0f, 0.0f));
        g_side = 0;
        Task task(900);
        task.CreateFirstSubTask(Ped());
        assert(IsEntityDir(task.m_vDiveDir, 0));
        assert(g_planesCalls == 0);
    }
    for (float moveX : {-1.0f, 0.0f}) {
        ResetFakes();
        Attach(g_entity.b, 2, CVector(moveX, 0.0f, 0.0f));
        g_side = 2; // dir (3,-3,30); dot = 3*moveX <= 0
        Task task(900);
        task.CreateFirstSubTask(Ped());
        assert(IsEntityDir(task.m_vDiveDir, 2));
        assert(g_planesCalls == 0);
    }

    // Attached vehicle, side 0, moving along the dir: the
    // nearer bounding-box plane (1 vs 3) picks dir 1 or 3.
    ResetFakes();
    {
        Attach(g_entity.b, 2, CVector(1.0f, 0.0f, 0.0f));
        g_side = 0; // dir (1,-1,10), dot = 1 > 0
        // Matrix pos (1,2,3): dist1 = 1, dist3 = 2+10.
        g_planeDirs[1] = CVector(1.0f, 0.0f, 0.0f);
        g_planeDirs[3] = CVector(0.0f, 1.0f, 0.0f);
        g_planes[3] = 10.0f;
        Task task(900);
        task.CreateFirstSubTask(Ped());
        assert(g_planesCalls == 1 && g_planesZ == 3.0f);
        assert(g_planesEntity == g_entity.b);
        assert(IsEntityDir(task.m_vDiveDir, 1));
        assert(Get<float>(g_ped.b, 0x95C) ==
               6.2831854820251465f);
    }
    ResetFakes();
    {
        Attach(g_entity.b, 2, CVector(1.0f, 0.0f, 0.0f));
        g_side = 0;
        // dist1 = 1+10, dist3 = 2: dir 3 wins.
        g_planeDirs[1] = CVector(1.0f, 0.0f, 0.0f);
        g_planes[1] = 10.0f;
        g_planeDirs[3] = CVector(0.0f, 1.0f, 0.0f);
        Task task(900);
        task.CreateFirstSubTask(Ped());
        assert(IsEntityDir(task.m_vDiveDir, 3));
    }
    ResetFakes();
    {
        // Equal |dist| picks dir 3 (>= branch, quirk);
        // no matrix: pos falls back to the transform
        // translate (4,5,6), so z = 6.
        Attach(g_entity.b, 2, CVector(1.0f, 0.0f, 0.0f));
        Put<void*>(g_ped.b, 0x18, nullptr);
        g_side = 0;
        g_planeDirs[1] = CVector(1.0f, 0.0f, 0.0f); // dist1 = 4
        g_planeDirs[3] = CVector(0.0f, -1.0f, 0.0f);
        g_planes[3] = 9.0f; // dist3 = -5+9 = 4
        Task task(900);
        task.CreateFirstSubTask(Ped());
        assert(g_planesZ == 6.0f);
        assert(IsEntityDir(task.m_vDiveDir, 3));
    }
    ResetFakes();
    {
        // NaN dot still takes the plane path and a NaN
        // dist1 picks dir 1 (quirks, TERAMATI).
        Attach(g_entity.b, 2, CVector(NAN, 0.0f, 0.0f));
        g_side = 0;
        g_planes[1] = NAN;
        Task task(900);
        task.CreateFirstSubTask(Ped());
        assert(g_planesCalls == 1);
        assert(IsEntityDir(task.m_vDiveDir, 1));
    }
    ResetFakes();
    {
        // Detached during the plane call: the heading
        // limit is re-read and left alone.
        Attach(g_entity.b, 2, CVector(1.0f, 0.0f, 0.0f));
        g_side = 0;
        g_planesClearsAttach = true;
        Task task(900);
        task.CreateFirstSubTask(Ped());
        assert(g_planesCalls == 1);
        assert(Get<float>(g_ped.b, 0x95C) == -7.0f);
    }
    ResetFakes();
    {
        // The attached entity is reloaded after
        // ComputeEntityHitSide (quirk): dirs come from the
        // swapped-in entity.
        Attach(g_entity.b, 2, CVector(0.0f, 0.0f, 0.0f));
        g_side = 1;
        g_hitSideSwapsAttach = true;
        Task task(900);
        task.CreateFirstSubTask(Ped());
        assert(g_hitSideEntity == g_entity.b);
        assert(g_dirsEntity == g_entity2.b);
        assert(IsEntityDir(task.m_vDiveDir, 1));
    }

    // Serialize: type + unconscious time only.
    ResetFakes();
    {
        Task task(900);
        useDataFence = 1;
        task.Serialize();
        assert(g_fenceCalls == 2);
        assert(g_save.size() == 8);
        int32 type, time;
        std::memcpy(&type, g_save.data(), 4);
        std::memcpy(&time, g_save.data() + 4, 4);
        assert(type == 513 && time == 900);
        useDataFence = 0;
        g_save.clear();
        Task task2(5);
        task2.Serialize();
        assert(g_fenceCalls == 2);
        std::memcpy(&time, g_save.data() + 4, 4);
        assert(time == 5);
        assert(g_serializeErrors == 0);
    }
    ResetFakes();
    {
        BadTask task(900);
        task.Serialize();
        assert(g_save.size() == 4); // only the (wrong) type
        int32 type;
        std::memcpy(&type, g_save.data(), 4);
        assert(type == 999);
        assert(g_serializeErrors == 1);
        assert(g_serializeErrorArgs[0] == 513);
        assert(g_serializeErrorArgs[1] == 999);
        assert(task.typeCalls == 3);
    }

    std::printf("all tests passed\n");
    return 0;
}
