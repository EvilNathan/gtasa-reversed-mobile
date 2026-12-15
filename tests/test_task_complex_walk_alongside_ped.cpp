// Host tests for CTaskComplexWalkAlongsidePed
// (source/game/Task/TaskComplexWalkAlongsidePed.cpp).
// Recording fakes for every external; stubs for
// already-reversed symbols are weak (attribute in front of
// the definition), the not-yet-reversed ones are strong and
// live only here. No libc/libm/std::/global new/delete or
// vtable stubs for this class (the inline-constructed seek
// subtask vtables are weak externs in the .cpp and stay null
// here, so those vtable pointers read as 0x10); the base
// typeinfo is provided like the other task tests. Reversed
// != verified: these tests pin the behaviour read from the
// disassembly, not the device.
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <vector>

#include "game/Task/TaskComplexWalkAlongsidePed.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
#define CHECK_F(a, b) \
    Check(std::fabs((a) - (b)) < 1e-5f, #a, __LINE__)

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

Raw g_ped, g_target, g_pedIntel, g_targetIntel, g_pedMatrix,
    g_targetMatrix, g_sub, g_goTo, g_pedAssoc, g_targetAssoc;
void* g_subVtable[16];
int32 g_subType = 907;
bool g_abortResult = true;
int g_abortCalls = 0;
void* g_abortPed = nullptr;
int32 g_abortPriority = -1;
const void* g_abortEvent = nullptr;
int32 FakeSubGetTaskType(const void*) { return g_subType; }
bool FakeSubMakeAbortable(void* self, void* ped, int32 priority,
                          const void* event) {
    (void)self;
    ++g_abortCalls;
    g_abortPed = ped;
    g_abortPriority = priority;
    g_abortEvent = event;
    return g_abortResult;
}

std::vector<std::size_t> g_allocSizes;
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_registerEntity = nullptr;
void** g_registerRef = nullptr;
int g_leaveCarCalls = 0;
void* g_leaveCarVehicle = nullptr;
int32 g_leaveCarA = -1, g_leaveCarB = -1;
bool g_leaveCarC = false, g_leaveCarD = true;
int g_standStillCalls = 0;
int32 g_standStillTime = -1;
bool g_standStillA = true, g_standStillB = true;
float g_standStillRadius = 0;
bool g_pedAssocPresent = true, g_targetAssocPresent = true;
int32 g_moveState = 4;
void* g_task906 = nullptr;
void* g_task900 = nullptr;
int g_setSpeedCalls = 0;
float g_setSpeedPedValue = 1.0f, g_setSpeedTargetValue = 1.0f;

void Reset() {
    for (Raw* r : {&g_ped, &g_target, &g_pedIntel, &g_targetIntel,
                   &g_pedMatrix, &g_targetMatrix, &g_sub, &g_goTo,
                   &g_pedAssoc, &g_targetAssoc}) {
        std::memset(r->b, 0, sizeof(r->b));
    }
    std::memset(g_subVtable, 0, sizeof(g_subVtable));
    g_subVtable[5] =
        reinterpret_cast<void*>(&FakeSubGetTaskType);
    g_subVtable[7] =
        reinterpret_cast<void*>(&FakeSubMakeAbortable);
    Put<void*>(g_sub.b, 0, g_subVtable);
    Put<void*>(g_ped.b, 0x20, g_ped.b + 0x800);    // clump
    Put<void*>(g_target.b, 0x20, g_target.b + 0x800);
    Put<void*>(g_ped.b, 0x538, g_pedIntel.b);
    Put<void*>(g_target.b, 0x538, g_targetIntel.b);
    g_allocSizes.clear();
    g_registerCalls = g_cleanupCalls = 0;
    g_registerEntity = nullptr;
    g_registerRef = nullptr;
    g_leaveCarCalls = g_standStillCalls = 0;
    g_subType = 907;
    g_abortResult = true;
    g_abortCalls = 0;
    g_pedAssocPresent = g_targetAssocPresent = true;
    g_moveState = 4;
    g_task906 = nullptr;
    g_task900 = nullptr;
    g_setSpeedCalls = 0;
}

// Identity basis, forward row (0,1,0), position (x,y,z).
void SetTargetMatrix(float x, float y, float z) {
    std::memset(g_targetMatrix.b, 0, sizeof(g_targetMatrix.b));
    Put<float>(g_targetMatrix.b, 0x00, 1.0f);
    Put<float>(g_targetMatrix.b, 0x14, 1.0f);
    Put<float>(g_targetMatrix.b, 0x28, 1.0f);
    Put<float>(g_targetMatrix.b, 0x30, x);
    Put<float>(g_targetMatrix.b, 0x34, y);
    Put<float>(g_targetMatrix.b, 0x38, z);
    Put<void*>(g_target.b, 0x18, g_targetMatrix.b);
}

struct Testable : CTaskComplexWalkAlongsidePed {
    using CTaskComplexWalkAlongsidePed::CTaskComplexWalkAlongsidePed;
    using CTaskComplexWalkAlongsidePed::CreateSubTask;
};
} // namespace

// --- globals ----------------------------------------------------
extern "C" {
char taskComplexTypeInfo[32] asm("_ZTI12CTaskComplex");
float goToTargetRadius asm("_ZN15CTaskSimpleGoTo16ms_fTargetRadiusE") =
    0.5f;
} // extern "C"

// --- weak stubs (already reversed) ------------------------------
extern "C" {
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
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 a, int32 b, bool c,
                                        bool d)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
__attribute__((weak)) void StubLeaveCar(void*, void* vehicle,
                                        int32 a, int32 b, bool c,
                                        bool d) {
    ++g_leaveCarCalls;
    g_leaveCarVehicle = vehicle;
    g_leaveCarA = a;
    g_leaveCarB = b;
    g_leaveCarC = c;
    g_leaveCarD = d;
}
__attribute__((weak)) void* StubGetAssoc(void* clump, uint32 id)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
__attribute__((weak)) void* StubGetAssoc(void* clump, uint32 id) {
    CHECK(id == 0);
    if (clump == g_ped.b + 0x800) {
        return g_pedAssocPresent ? g_pedAssoc.b : nullptr;
    }
    return g_targetAssocPresent ? g_targetAssoc.b : nullptr;
}
__attribute__((weak)) int32 StubMoveState(const void*)
    asm("_ZNK16CPedIntelligence24GetMoveStateFromGoToTaskEv");
__attribute__((weak)) int32 StubMoveState(const void*) {
    return g_moveState;
}
__attribute__((weak)) void* StubFindActive(const void*, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
__attribute__((weak)) void* StubFindActive(const void*, int32 type) {
    if (type == 906) return g_task906;
    if (type == 900) return g_task900;
    return nullptr;
}
__attribute__((weak)) void StubSetMoveSpeed(void* ped, void* assoc)
    asm("_ZN4CPed16SetMoveAnimSpeedEP21CAnimBlendAssociation");
__attribute__((weak)) void StubSetMoveSpeed(void* ped, void* assoc) {
    ++g_setSpeedCalls;
    Put<float>(assoc, 0x3C,
               ped == g_ped.b ? g_setSpeedPedValue
                              : g_setSpeedTargetValue);
}
} // extern "C"
extern "C++" {
__attribute__((weak)) CVector StubMatrixVec(const CMatrix& matrix,
                                            const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
__attribute__((weak)) CVector StubMatrixVec(const CMatrix& matrix,
                                            const CVector& vec) {
    const float* m = reinterpret_cast<const float*>(&matrix);
    return CVector(m[0] * vec.x + m[1] * vec.y + m[2] * vec.z +
                       m[12],
                   m[4] * vec.x + m[5] * vec.y + m[6] * vec.z +
                       m[13],
                   m[8] * vec.x + m[9] * vec.y + m[10] * vec.z +
                       m[14]);
}
} // extern "C++"

// --- strong stubs (not reversed yet) ----------------------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    g_allocSizes.push_back(size);
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size);
    return p;
}
void StubTaskDelete(void* p) asm("_ZN5CTaskdlEPv");
void StubTaskDelete(void* p) { std::free(p); }
void StubComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void StubComplexCtor(void* self) {
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) {}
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
void StubStopTimer(void*, const void*) asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
void StubStandStill(void*, int32 time, bool a, bool b, float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b, float radius) {
    ++g_standStillCalls;
    g_standStillTime = time;
    g_standStillA = a;
    g_standStillB = b;
    g_standStillRadius = radius;
}
} // extern "C"

int main() {
    // ctor / dtor / type
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 10.0f);
        CHECK(task.m_pTargetPed ==
              reinterpret_cast<CPed*>(g_target.b));
        CHECK_F(task.m_giveUpDist, 10.0f);
        CHECK_F(task.m_Offset.x, 0.0f);
        CHECK_F(task.m_Offset.y, 0.0f);
        CHECK_F(task.m_Offset.z, 0.0f);
        CHECK(g_registerCalls == 1);
        CHECK(g_registerEntity == g_target.b);
        CHECK(g_registerRef ==
              reinterpret_cast<void**>(&task.m_pTargetPed));
        CHECK(task.GetTaskType() == 1208);
    }
    CHECK(g_cleanupCalls == 1);
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(nullptr, 3.0f);
        CHECK(g_registerCalls == 1); // unconditional (quirk)
        CHECK(g_registerEntity == nullptr);
    }
    CHECK(g_cleanupCalls == 0); // null target: no cleanup

    // Clone: offset resets, not copied
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 7.5f);
        task.m_Offset = CVector(1.0f, 2.0f, 3.0f);
        g_registerCalls = 0;
        CTask* clone = task.Clone();
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x30);
        auto* c =
            static_cast<CTaskComplexWalkAlongsidePed*>(clone);
        CHECK(c->m_pTargetPed == task.m_pTargetPed);
        CHECK_F(c->m_giveUpDist, 7.5f);
        CHECK_F(c->m_Offset.x, 0.0f);
        CHECK_F(c->m_Offset.y, 0.0f);
        CHECK(g_registerCalls == 1);
        delete c;
    }

    // MakeAbortable forwards to subtask
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 10.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_abortResult = false;
        CHECK(!task.MakeAbortable(
            reinterpret_cast<CPed*>(g_ped.b), 5,
            reinterpret_cast<const CEvent*>(g_goTo.b)));
        CHECK(g_abortCalls == 1 && g_abortPed == g_ped.b &&
              g_abortPriority == 5 && g_abortEvent == g_goTo.b);
    }

    // CreateFirstSubTask / CreateSubTask
    Reset();
    {
        Testable task(reinterpret_cast<CPed*>(g_target.b), 10.0f);
        task.m_Offset = CVector(0.5f, -1.0f, 2.0f);
        g_registerCalls = 0;
        CTask* sub =
            task.CreateFirstSubTask(reinterpret_cast<CPed*>(g_ped.b));
        CHECK(sub != nullptr);
        CHECK(g_allocSizes.size() == 1 && g_allocSizes[0] == 0x70);
        CHECK(Get<void*>(sub, 0) ==
              reinterpret_cast<void*>(0x10)); // weak vtable null
        CHECK(Get<void*>(sub, 0x18) == g_target.b);
        CHECK(Get<uint32>(sub, 0x20) == 50000);
        CHECK(Get<uint32>(sub, 0x24) == 1000);
        CHECK_F(Get<float>(sub, 0x28), 0.5f);
        CHECK_F(Get<float>(sub, 0x2C), 5.0f);
        CHECK_F(Get<float>(sub, 0x30), 0.0f);
        CHECK_F(Get<float>(sub, 0x34), 2.0f);
        CHECK(Get<uint64>(sub, 0x38) == 0);
        CHECK(Get<uint16>(sub, 0x40) == 0);
        CHECK(Get<uint64>(sub, 0x44) == 0);
        CHECK(Get<uint16>(sub, 0x4C) == 0);
        CHECK(Get<void*>(sub, 0x50) ==
              reinterpret_cast<void*>(0x10));
        CHECK_F(Get<float>(sub, 0x58), 0.5f);
        CHECK_F(Get<float>(sub, 0x5C), -1.0f);
        CHECK_F(Get<float>(sub, 0x60), 2.0f);
        CHECK(Get<uint32>(sub, 0x68) == 7);
        CHECK(Get<uint8>(sub, 0x6C) == 0xA8); // 0xAB & F0 | 8
        CHECK(g_registerCalls == 1);
        std::free(sub);

        // in-vehicle flag set but no vehicle -> leave car
        Put<uint8>(g_ped.b, 0x585, 1);
        sub = task.CreateFirstSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(g_leaveCarCalls == 1);
        CHECK(g_allocSizes.back() == 0x50);
        CHECK(g_leaveCarVehicle == nullptr && g_leaveCarA == 0 &&
              g_leaveCarB == 0 && g_leaveCarC && !g_leaveCarD);
        std::free(sub);
        // flag set and vehicle present -> seek again (quirk)
        Put<void*>(g_ped.b, 0x708, g_goTo.b);
        sub = task.CreateFirstSubTask(
            reinterpret_cast<CPed*>(g_ped.b));
        CHECK(g_allocSizes.back() == 0x70);
        std::free(sub);

        // stand still + unknown type
        sub = task.CreateSubTask(203,
                                 reinterpret_cast<CPed*>(g_ped.b));
        CHECK(g_allocSizes.back() == 0x28);
        CHECK(g_standStillCalls == 1 && g_standStillTime == 10 &&
              !g_standStillA && !g_standStillB);
        CHECK_F(g_standStillRadius, 8.0f);
        std::free(sub);
        const std::size_t allocs = g_allocSizes.size();
        CHECK(task.CreateSubTask(999, reinterpret_cast<CPed*>(
                                         g_ped.b)) == nullptr);
        CHECK(g_allocSizes.size() == allocs);
    }
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(nullptr, 10.0f);
        CHECK(task.CreateFirstSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) == nullptr);
        CHECK(task.CreateNextSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) == nullptr);
    }

    // CreateNextSubTask transitions
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 10.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        for (auto [from, alloc] :
             {std::pair{203, 0x70}, {704, 0x70}, {907, 0x28}}) {
            g_subType = from;
            CTask* sub = task.CreateNextSubTask(
                reinterpret_cast<CPed*>(g_ped.b));
            CHECK(sub != nullptr);
            CHECK(g_allocSizes.back() ==
                  static_cast<std::size_t>(alloc));
            std::free(sub);
        }
        g_subType = 555;
        CHECK(task.CreateNextSubTask(
                  reinterpret_cast<CPed*>(g_ped.b)) == nullptr);
    }

    // ControlSubTask: no target
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(nullptr, 10.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_abortResult = true;
        CHECK(task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b)) ==
              nullptr);
        CHECK(g_abortPriority == 1 && g_abortEvent == nullptr);
        g_abortResult = false;
        CHECK(task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
    }

    // ControlSubTask: give up past giveUpDist (2D), flags kept
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 2.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        SetTargetMatrix(3.0f, 0.0f, 100.0f); // z ignored
        Put<uint64>(g_ped.b, 0x58C, uint64(1) << 48);
        CHECK(task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b)) ==
              nullptr);
        CHECK(Get<uint64>(g_ped.b, 0x58C) == (uint64(1) << 48));
    }

    // ControlSubTask: subtask not 907 -> flags cleared, keep sub
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 10.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        g_subType = 203;
        SetTargetMatrix(1.0f, 0.0f, 0.0f);
        Put<uint64>(g_ped.b, 0x58C, ~uint64(0));
        Put<uint64>(g_target.b, 0x58C, ~uint64(0));
        CHECK(task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK(Get<uint64>(g_ped.b, 0x58C) ==
              (~uint64(0) & ~(uint64(1) << 48)));
        CHECK(Get<uint64>(g_target.b, 0x58C) ==
              (~uint64(0) & ~(uint64(1) << 48)));
    }

    // ControlSubTask: 907 + follow task 906 present skips go-to
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 10.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_Offset = CVector(1.0f, 2.0f, 3.0f);
        SetTargetMatrix(3.0f, 0.0f, 0.0f); // distSq 9, no standstill
        g_task906 = g_goTo.b;
        g_task900 = g_goTo.b;
        Put<float>(g_goTo.b, 0x14, 9.0f);
        CHECK(task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK_F(Get<float>(g_sub.b, 0x58), 1.0f);
        CHECK_F(Get<float>(g_sub.b, 0x60), 3.0f);
        CHECK_F(Get<float>(g_sub.b, 0x30), 3.0f);
        CHECK_F(Get<float>(g_goTo.b, 0x14), 9.0f); // untouched
        CHECK(Get<uint64>(g_ped.b, 0x58C) == 0);
    }

    // ControlSubTask: fast path (d > 0.0625) + go-to update
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 10.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_Offset = CVector(0.0f, 0.1f, 0.0f);
        SetTargetMatrix(1.0f, 0.0f, 0.0f);
        g_task900 = g_goTo.b;
        Put<float>(g_pedAssoc.b, 0x3C, 1.24f);
        Put<float>(g_targetAssoc.b, 0x3C, 0.86f);
        Put<uint8>(g_goTo.b, 0x24, 0xFF);
        CHECK(task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        // world (1,0.1,0) pushed +2*fwd -> (1,2.1,0)
        CHECK_F(Get<float>(g_goTo.b, 0x14), 1.0f);
        CHECK_F(Get<float>(g_goTo.b, 0x18), 2.1f);
        CHECK_F(Get<float>(g_goTo.b, 0x1C), 0.0f);
        CHECK_F(Get<float>(g_goTo.b, 0x20), 0.5f);
        CHECK(Get<uint8>(g_goTo.b, 0x24) == 0xF0);
        CHECK_F(Get<float>(g_pedAssoc.b, 0x3C), 1.25f); // capped
        CHECK_F(Get<float>(g_targetAssoc.b, 0x3C), 0.85f); // floored
        CHECK(Get<uint64>(g_ped.b, 0x58C) == (uint64(1) << 48));
        CHECK(Get<uint64>(g_target.b, 0x58C) == (uint64(1) << 48));
    }

    // ControlSubTask: slow path (d < 0.0625)
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 10.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_Offset = CVector(0.0f, 0.1f, 0.0f);
        SetTargetMatrix(0.1f, 0.0f, 0.0f);
        g_task900 = g_goTo.b;
        Put<float>(g_pedAssoc.b, 0x3C, 0.86f);
        Put<float>(g_targetAssoc.b, 0x3C, 1.24f);
        task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b));
        CHECK_F(Get<float>(g_pedAssoc.b, 0x3C), 0.85f);
        CHECK_F(Get<float>(g_targetAssoc.b, 0x3C), 1.25f);
    }

    // ControlSubTask: d == 0.0625 exactly -> SetMoveAnimSpeed step
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 10.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        SetTargetMatrix(0.0f, 0.25f, 0.0f); // world = target pos
        g_task900 = g_goTo.b;
        Put<float>(g_pedAssoc.b, 0x3C, 1.0f);
        Put<float>(g_targetAssoc.b, 0x3C, 1.0f);
        g_setSpeedPedValue = 1.02f;    // moved >= 0.013: step up
        g_setSpeedTargetValue = 0.99f; // moved < 0.013: keep old
        task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b));
        CHECK(g_setSpeedCalls == 2);
        CHECK_F(Get<float>(g_pedAssoc.b, 0x3C), 1.0125f);
        CHECK_F(Get<float>(g_targetAssoc.b, 0x3C), 1.0f);
        CHECK_F(Get<float>(g_goTo.b, 0x18), 2.25f); // +2*fwd
    }

    // ControlSubTask: move state outside {4,6,7}: no speed nudge
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 10.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        task.m_Offset = CVector(0.0f, 0.1f, 0.0f);
        SetTargetMatrix(1.0f, 0.0f, 0.0f);
        g_task900 = g_goTo.b;
        g_moveState = 5;
        Put<float>(g_pedAssoc.b, 0x3C, 1.0f);
        // go-to already at world offset: byte untouched
        Put<float>(g_goTo.b, 0x14, 1.0f);
        Put<float>(g_goTo.b, 0x18, 0.1f);
        Put<float>(g_goTo.b, 0x20, 0.5f);
        Put<uint8>(g_goTo.b, 0x24, 0xAB);
        task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b));
        CHECK_F(Get<float>(g_pedAssoc.b, 0x3C), 1.0f);
        CHECK(Get<uint8>(g_goTo.b, 0x24) == 0xAB);
        CHECK(Get<uint64>(g_ped.b, 0x58C) == 0);
    }

    // ControlSubTask: close + static counter -> stand still,
    // offset becomes target-minus-ped delta, flags untouched
    Reset();
    {
        CTaskComplexWalkAlongsidePed task(
            reinterpret_cast<CPed*>(g_target.b), 10.0f);
        task.m_pSubTask = reinterpret_cast<CTask*>(g_sub.b);
        SetTargetMatrix(1.0f, 0.5f, 0.0f);
        Put<int32>(g_pedIntel.b, 0x414, 9);
        Put<uint64>(g_ped.b, 0x58C, uint64(1) << 48);
        g_abortResult = true;
        CTask* sub =
            task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b));
        CHECK(sub != nullptr);
        CHECK(g_allocSizes.back() == 0x28);
        CHECK(g_standStillCalls == 1);
        CHECK_F(task.m_Offset.x, 1.0f);
        CHECK_F(task.m_Offset.y, 0.5f);
        CHECK_F(task.m_Offset.z, 0.0f);
        CHECK(Get<uint64>(g_ped.b, 0x58C) == (uint64(1) << 48));
        std::free(sub);
        // abort refused -> keep subtask, offset unchanged
        task.m_Offset = CVector(9.0f, 9.0f, 9.0f);
        g_abortResult = false;
        CHECK(task.ControlSubTask(reinterpret_cast<CPed*>(g_ped.b)) ==
              reinterpret_cast<CTask*>(g_sub.b));
        CHECK_F(task.m_Offset.x, 9.0f);
    }

    if (g_failures == 0) {
        std::printf("all tests passed\n");
    }
    return g_failures ? 1 : 0;
}
