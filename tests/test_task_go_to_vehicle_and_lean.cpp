// Host tests for CTaskGoToVehicleAndLean
// (source/game/Task/TaskGoToVehicleAndLean.cpp). Fake
// ped/vehicle/subtask are raw buffers with hand-built vtables
// (GetTaskType slot 5, MakeAbortable slot 7).
// Stub strength: already-reversed externals are weak (real
// definitions win when linked); the unreversed CTask/
// CTaskComplex/CTaskSimple base and CTaskSimpleStandStill are
// strong (weak inert stubs exist in tests/collision_stubs.cpp
// for the base). Data globals are strong storage with the
// binary's values. No libc/libm/std::/vtable/typeinfo stubs
// (only the base typeinfo storage the vtable references).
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

#include "game/Task/TaskGoToVehicleAndLean.h"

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
bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

using Lean = CTaskGoToVehicleAndLean;
constexpr uint64 kClaim = uint64{1} << 48;

// Recorded stub activity.
int g_registerCalls = 0, g_cleanupCalls = 0;
void* g_lastRefEntity = nullptr;
void** g_lastRefSlot = nullptr;
int g_baseCtorCalls = 0, g_baseDtorCalls = 0;
int g_simpleCtorCalls = 0;
int g_taskNewCalls = 0, g_taskDeleteCalls = 0;
std::size_t g_lastAllocSize = 0;
int g_blockIndexCalls = 0, g_addRefCalls = 0, g_removeRefCalls = 0;
int32 g_blockIndex = 2, g_lastRefIndex = -1;
const char* g_lastBlockName = nullptr;
int g_standStillCalls = 0;
int32 g_ssTime = -1;
bool g_ssA = true, g_ssB = true;
float g_ssRadius = -1;
int g_achieveCalls = 0;
float g_achieveHeading = -1, g_achieveRate = -1,
      g_achieveTol = -1;
int g_goToCalls = 0;
int32 g_goToMove = -1;
CVector g_goToTarget{};
float g_goToRadius = -1, g_goToSlow = -1;
bool g_goToOver = true, g_goToExact = false;
float g_angleResult = 0.75f, g_angleX = 0, g_angleY = 0;
int g_limitCalls = 0;
int g_requestCalls = 0;
int32 g_requestModel = -1, g_requestFlags = -1;
bool g_veryBusy = false;
int g_veryBusyCalls = 0;
CVector g_speedResult{};
int g_speedCalls = 0;
CVector g_speedPoint{};
int g_matrixMulCalls = 0;

// Fake subtask: vtable 0x00, type 0x10.
void* g_fakeVtable[16];
int g_typeCalls = 0, g_abortCalls = 0;
int32 g_lastAbortPriority = -1;
const void* g_lastAbortEvent = nullptr;
bool g_abortResult = true;
int32 FakeType(const void* self) {
    ++g_typeCalls;
    return Get<int32>(self, 0x10);
}
bool FakeAbort(void*, void*, int32 priority,
               const void* event) {
    ++g_abortCalls;
    g_lastAbortPriority = priority;
    g_lastAbortEvent = event;
    return g_abortResult;
}
alignas(8) char g_subRaw[0x20];
CTask* MakeSubTask(int32 type) {
    std::memset(g_subRaw, 0, sizeof(g_subRaw));
    Put<void*>(g_subRaw, 0, g_fakeVtable);
    Put<int32>(g_subRaw, 0x10, type);
    return reinterpret_cast<CTask*>(g_subRaw);
}

// Fake vehicle/ped/matrix/intelligence/player buffers.
alignas(8) char g_vehicleRaw[0x800];
alignas(8) char g_pedRaw[0x800];
alignas(8) char g_matrixRaw[0x40];
alignas(8) char g_intelRaw[0x500];
alignas(8) char g_playerPedRaw[0x800];
alignas(8) char g_playerVehRaw[0x100];
alignas(8) char g_modelInfoRaw[0x40];
alignas(8) char g_colRaw[0x20];

void ResetWorld() {
    for (void*& slot : g_fakeVtable)
        slot = nullptr;
    g_fakeVtable[5] = reinterpret_cast<void*>(&FakeType);
    g_fakeVtable[7] = reinterpret_cast<void*>(&FakeAbort);
    g_registerCalls = g_cleanupCalls = 0;
    g_lastRefEntity = nullptr;
    g_lastRefSlot = nullptr;
    g_baseCtorCalls = g_baseDtorCalls = g_simpleCtorCalls = 0;
    g_taskNewCalls = g_taskDeleteCalls = 0;
    g_lastAllocSize = 0;
    g_blockIndexCalls = g_addRefCalls = g_removeRefCalls = 0;
    g_blockIndex = 2;
    g_lastRefIndex = -1;
    g_standStillCalls = g_achieveCalls = g_goToCalls = 0;
    g_limitCalls = g_requestCalls = g_veryBusyCalls = 0;
    g_speedCalls = g_matrixMulCalls = 0;
    g_typeCalls = g_abortCalls = 0;
    g_abortResult = true;
    g_veryBusy = false;
    g_speedResult = CVector{};
    g_angleResult = 0.75f;

    std::memset(g_vehicleRaw, 0, sizeof(g_vehicleRaw));
    std::memset(g_pedRaw, 0, sizeof(g_pedRaw));
    std::memset(g_matrixRaw, 0, sizeof(g_matrixRaw));
    std::memset(g_intelRaw, 0, sizeof(g_intelRaw));
    std::memset(g_playerPedRaw, 0, sizeof(g_playerPedRaw));
    std::memset(g_playerVehRaw, 0, sizeof(g_playerVehRaw));
    // Vehicle at origin, matrix right = +x, model index 3,
    // col bounds min.x -1, max.x 2.
    Put<void*>(g_vehicleRaw, 0x18, g_matrixRaw);
    Put<float>(g_matrixRaw, 0x00, 1.0f);
    Put<int16>(g_vehicleRaw, 0x32, 3);
    Put<void*>(g_modelInfoRaw, 0x30, g_colRaw);
    Put<float>(g_colRaw, 0x00, -1.0f);
    Put<float>(g_colRaw, 0x0C, 2.0f);
    // Ped at (5,0,0) via plain position, intelligence wired.
    Put<float>(g_pedRaw, 0x08, 5.0f);
    Put<void*>(g_pedRaw, 0x538, g_intelRaw);
}
CVehicle* Vehicle() {
    return reinterpret_cast<CVehicle*>(g_vehicleRaw);
}
CPed* Ped() { return reinterpret_cast<CPed*>(g_pedRaw); }
uint64 VehicleFlags() { return Get<uint64>(g_vehicleRaw, 0x568); }
} // namespace

// --- data globals (strong storage, binary values) -------------
extern "C" {
float g_headingRate asm(
    "_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE") =
    0.5f;
float g_headingTol asm(
    "_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE") =
    0.2f;
int32 g_stuckCount asm(
    "_ZN16CPedIntelligence27ms_iStaticCounterStuckCountE") = 100;
alignas(8) uint8 g_players[2 * 0x1D8] asm("_ZN6CWorld7PlayersE");
uint8 g_playerInFocus asm("_ZN6CWorld13PlayerInFocusE") = 0;
void* g_modelInfoPtrs[8] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
alignas(8) uint8 g_animBlocks[8 * 0x20] asm(
    "_ZN12CAnimManager14ms_aAnimBlocksE");
char g_complexTypeInfo[32] asm("_ZTI12CTaskComplex");
} // extern "C"

// --- weak stubs: already-reversed externals -------------------
extern "C" __attribute__((weak)) void StubRegister(
    void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void StubRegister(
    void* entity, void** ref) {
    ++g_registerCalls;
    g_lastRefEntity = entity;
    g_lastRefSlot = ref;
}
extern "C" __attribute__((weak)) void StubCleanup(
    void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void StubCleanup(
    void* entity, void** ref) {
    ++g_cleanupCalls;
    g_lastRefEntity = entity;
    g_lastRefSlot = ref;
}
extern "C" __attribute__((weak)) int32 StubBlockIndex(
    const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
extern "C" __attribute__((weak)) int32 StubBlockIndex(
    const char* name) {
    ++g_blockIndexCalls;
    g_lastBlockName = name;
    return g_blockIndex;
}
extern "C" __attribute__((weak)) void StubAddRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
extern "C" __attribute__((weak)) void StubAddRef(int32 index) {
    ++g_addRefCalls;
    g_lastRefIndex = index;
}
extern "C" __attribute__((weak)) void StubRemoveRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
extern "C" __attribute__((weak)) void StubRemoveRef(
    int32 index) {
    ++g_removeRefCalls;
    g_lastRefIndex = index;
}
extern "C" __attribute__((weak)) void StubAchieveCtor(
    void*, float heading, float rate, float tol)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
extern "C" __attribute__((weak)) void StubAchieveCtor(
    void*, float heading, float rate, float tol) {
    ++g_achieveCalls;
    g_achieveHeading = heading;
    g_achieveRate = rate;
    g_achieveTol = tol;
}
extern "C" __attribute__((weak)) void StubGoToCtor(
    void*, int32 move, const CVector& target, float radius,
    float slow, bool over, bool exact)
    asm("_ZN34CTaskComplexGoToPointAndStandStillC1EiRK7CVector"
        "ffbb");
extern "C" __attribute__((weak)) void StubGoToCtor(
    void*, int32 move, const CVector& target, float radius,
    float slow, bool over, bool exact) {
    ++g_goToCalls;
    g_goToMove = move;
    g_goToTarget = target;
    g_goToRadius = radius;
    g_goToSlow = slow;
    g_goToOver = over;
    g_goToExact = exact;
}
extern "C" __attribute__((weak)) float StubAngle(
    float x1, float y1, float, float)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
extern "C" __attribute__((weak)) float StubAngle(
    float x1, float y1, float, float) {
    g_angleX = x1;
    g_angleY = y1;
    return g_angleResult;
}
extern "C" __attribute__((weak)) float StubLimit(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
extern "C" __attribute__((weak)) float StubLimit(float angle) {
    ++g_limitCalls;
    return angle;
}
extern "C" __attribute__((weak)) void StubRequest(
    int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
extern "C" __attribute__((weak)) void StubRequest(
    int32 model, int32 flags) {
    ++g_requestCalls;
    g_requestModel = model;
    g_requestFlags = flags;
}
extern "C" __attribute__((weak)) bool StubVeryBusy()
    asm("_ZN10CStreaming10IsVeryBusyEv");
extern "C" __attribute__((weak)) bool StubVeryBusy() {
    ++g_veryBusyCalls;
    return g_veryBusy;
}
extern "C" __attribute__((weak)) CVector StubGetSpeed(
    void*, CVector point) asm("_ZN9CPhysical8GetSpeedE7CVector");
extern "C" __attribute__((weak)) CVector StubGetSpeed(
    void*, CVector point) {
    ++g_speedCalls;
    g_speedPoint = point;
    return g_speedResult;
}
extern "C" __attribute__((weak)) CVector StubMatrixMul(
    const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
extern "C" __attribute__((weak)) CVector StubMatrixMul(
    const void* matrix, const CVector& vec) {
    ++g_matrixMulCalls;
    if (!matrix)
        return vec;
    const CVector pos = Get<CVector>(matrix, 0x30);
    return CVector{vec.x + pos.x, vec.y + pos.y, vec.z + pos.z};
}

// --- strong stubs: unreversed base + stand-still --------------
extern "C" {
void* StubTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* StubTaskNew(std::size_t size) {
    ++g_taskNewCalls;
    g_lastAllocSize = size;
    void* p = std::malloc(size);
    std::memset(p, 0xAB, size); // expose uninitialised fields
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
    Put<void*>(self, 0x8, nullptr);
    Put<void*>(self, 0x10, nullptr);
}
void StubComplexDtor(void*) asm("_ZN12CTaskComplexD2Ev");
void StubComplexDtor(void*) { ++g_baseDtorCalls; }
void StubSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void StubSimpleCtor(void* self) {
    ++g_simpleCtorCalls;
    Put<void*>(self, 0x8, nullptr);
}
void StubStandStill(void*, int32 time, bool a, bool b,
                    float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void StubStandStill(void*, int32 time, bool a, bool b,
                    float radius) {
    ++g_standStillCalls;
    g_ssTime = time;
    g_ssA = a;
    g_ssB = b;
    g_ssRadius = radius;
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
void StubStopTimer(void*, const void*)
    asm("_ZN5CTask9StopTimerEPK6CEvent");
void StubStopTimer(void*, const void*) {}
void StubSerialize(void*) asm("_ZN5CTask9SerializeEv");
void StubSerialize(void*) {}
} // extern "C"

int main() {
    std::memset(g_players, 0, sizeof(g_players));
    std::memset(g_animBlocks, 0, sizeof(g_animBlocks));
    Put<void*>(g_players, 0, g_playerPedRaw);
    g_modelInfoPtrs[3] = g_modelInfoRaw;

    // Ctor/dtor/clone/type.
    ResetWorld();
    alignas(8) char raw[0x38];
    std::memset(raw, 0xAB, sizeof(raw));
    Lean* lean = ::new (raw) Lean(Vehicle(), 1234);
    assert(g_baseCtorCalls == 1 && g_registerCalls == 1);
    assert(g_lastRefEntity == g_vehicleRaw);
    assert(g_lastRefSlot ==
           reinterpret_cast<void**>(raw + 0x18));
    assert(lean->m_pVehicle == Vehicle() && lean->m_time == 1234);
    assert(!lean->m_animsReferenced);
    assert(Get<uint8>(raw, 0x25) == 0xAB); // m_onRHS untouched
    assert(lean->GetTaskType() == 1216);
    lean->m_animsReferenced = true;
    lean->m_onRHS = true;
    CTask* clone = lean->Clone();
    assert(g_lastAllocSize == 0x38 && g_registerCalls == 2);
    auto* cloneLean = static_cast<Lean*>(clone);
    assert(cloneLean->m_pVehicle == Vehicle());
    assert(cloneLean->m_time == 1234);
    assert(!cloneLean->m_animsReferenced); // dropped (quirk)
    delete clone;
    assert(g_taskDeleteCalls == 1);
    lean->~Lean();
    assert(g_removeRefCalls == 1 && g_lastRefIndex == 2);
    assert(std::strcmp(g_lastBlockName, "gangs") == 0);
    assert(g_cleanupCalls == 2 && g_baseDtorCalls >= 1);
    assert(!lean->m_animsReferenced);

    // Null vehicle: no register/cleanup.
    ResetWorld();
    Lean nullLean(nullptr, 7);
    assert(g_registerCalls == 0);
    nullLean.~Lean();
    assert(g_cleanupCalls == 0 && g_removeRefCalls == 0);

    // CalcTargetPos: RHS (ped +x of vehicle) and LHS.
    ResetWorld();
    Lean calc(Vehicle(), 1);
    CVector pos = calc.CalcTargetPos(Ped());
    assert(calc.m_onRHS && Near(pos.x, 2.5f) && Near(pos.y, 0));
    Put<float>(g_pedRaw, 0x08, -5.0f);
    pos = calc.CalcTargetPos(Ped());
    assert(!calc.m_onRHS && Near(pos.x, -1.5f));
    // Heading fallback (no matrix): heading 0 => side = diff.x;
    // matrix still passed (null) to the transform (quirk).
    Put<void*>(g_vehicleRaw, 0x18, nullptr);
    Put<float>(g_vehicleRaw, 0x14, 0.0f);
    Put<float>(g_pedRaw, 0x08, 5.0f);
    pos = calc.CalcTargetPos(Ped());
    assert(calc.m_onRHS && Near(pos.x, 2.5f));

    // CreateFirstSubTask: far ped creates 903 with exact args.
    ResetWorld();
    Lean first(Vehicle(), 9);
    CTask* sub = first.CreateFirstSubTask(Ped());
    assert(sub && g_goToCalls == 1 && g_lastAllocSize == 0x38);
    assert(g_goToMove == 4 && Near(g_goToTarget.x, 2.5f));
    assert(Near(g_goToRadius, 0.05f) && Near(g_goToSlow, 2.0f));
    assert(!g_goToOver && g_goToExact);
    assert(VehicleFlags() & kClaim);
    assert(first.m_onRHS && Near(first.m_targetPos.x, 2.5f));
    std::free(sub);
    // Already claimed: flag cleared, subtask aborted, nullptr.
    first.m_pSubTask = MakeSubTask(903);
    assert(first.CreateFirstSubTask(Ped()) == nullptr);
    assert(!(VehicleFlags() & kClaim));
    assert(g_abortCalls == 1 && g_lastAbortPriority == 2);
    assert(g_lastAbortEvent == nullptr);
    // Near ped: nullptr, claim flag left set (quirk), no abort.
    ResetWorld();
    Lean nearLean(Vehicle(), 9);
    Put<float>(g_pedRaw, 0x08, 2.5f); // exactly at target
    assert(nearLean.CreateFirstSubTask(Ped()) == nullptr);
    assert(VehicleFlags() & kClaim && g_abortCalls == 0);
    // Null vehicle: abort subtask, nullptr.
    Lean noVeh(nullptr, 9);
    noVeh.m_pSubTask = MakeSubTask(203);
    assert(noVeh.CreateFirstSubTask(Ped()) == nullptr);
    assert(g_abortCalls == 1);

    // MakeAbortable: refusal at priority 1, success, and
    // priority 2 overriding refusal (quirk).
    ResetWorld();
    Lean abortLean(Vehicle(), 3);
    abortLean.m_pSubTask = MakeSubTask(203);
    Put<uint64>(g_vehicleRaw, 0x568, kClaim | 0x10);
    g_abortResult = false;
    assert(!abortLean.MakeAbortable(Ped(), 1, nullptr));
    assert(g_abortCalls == 1 && (VehicleFlags() & kClaim));
    assert(abortLean.MakeAbortable(Ped(), 2, nullptr));
    assert(g_abortCalls == 3); // forward + priority-2 retry
    assert(g_lastAbortPriority == 2);
    assert(!(VehicleFlags() & kClaim));
    assert(VehicleFlags() & 0x10); // other bits preserved
    g_abortResult = true;
    assert(abortLean.MakeAbortable(Ped(), 1, nullptr));
    assert(g_abortCalls == 5);
    // DoTidyUp clears claim + aborts; null subtask tolerated.
    Put<uint64>(g_vehicleRaw, 0x568, kClaim);
    abortLean.DoTidyUp(Ped());
    assert(!(VehicleFlags() & kClaim) && g_abortCalls == 6);
    abortLean.m_pSubTask = nullptr;
    abortLean.DoTidyUp(Ped());
    assert(g_abortCalls == 6);

    // CreateNextSubTask after 903: achieve heading, sign by side.
    ResetWorld();
    Lean next(Vehicle(), 44);
    next.m_pSubTask = MakeSubTask(903);
    next.m_onRHS = true;
    sub = next.CreateNextSubTask(Ped());
    assert(sub && g_achieveCalls == 1 && g_lastAllocSize == 0x20);
    assert(Near(g_angleX, 1.0f) && Near(g_angleY, 0.0f));
    assert(Near(g_achieveHeading, 0.75f) && g_limitCalls == 1);
    assert(Near(g_achieveRate, 0.5f) && Near(g_achieveTol, 0.2f));
    assert(g_typeCalls == 1);
    std::free(sub);
    next.m_onRHS = false;
    sub = next.CreateNextSubTask(Ped());
    assert(Near(g_angleX, -1.0f));
    std::free(sub);
    // After 902/203 without anims: stand still 500/false/false/8.
    next.m_pSubTask = MakeSubTask(902);
    sub = next.CreateNextSubTask(Ped());
    assert(sub && g_standStillCalls == 1);
    assert(g_lastAllocSize == 0x28 && g_ssTime == 500);
    assert(!g_ssA && !g_ssB && Near(g_ssRadius, 8.0f));
    std::free(sub);
    next.m_pSubTask = MakeSubTask(203);
    sub = next.CreateNextSubTask(Ped());
    assert(g_standStillCalls == 2);
    std::free(sub);
    // With anims: inline CTaskLeanOnVehicle fields.
    next.m_animsReferenced = true;
    next.m_pSubTask = MakeSubTask(203);
    sub = next.CreateNextSubTask(Ped());
    assert(sub && g_lastAllocSize == 0x40);
    assert(g_simpleCtorCalls == 1);
    assert(Get<void*>(sub, 0x10) == g_vehicleRaw);
    assert(Get<int32>(sub, 0x18) == 44);
    assert(Get<uint8>(sub, 0x1C) == 0);
    assert(Get<void*>(sub, 0x20) == nullptr);
    assert(Get<int32>(sub, 0x28) == -1);
    assert(Get<uint64>(sub, 0x2C) == 0);
    assert(Get<uint16>(sub, 0x34) == 0);
    assert(Get<uint16>(sub, 0x38) == 0);
    assert(Get<uint8>(sub, 0x3A) == 0);
    assert(Get<uint8>(sub, 0x3B) == 0xAB); // pad untouched
    assert(g_registerCalls >= 1);
    std::free(sub);
    // Unknown type: claim cleared, subtask aborted, nullptr;
    // GetTaskType queried three times.
    Put<uint64>(g_vehicleRaw, 0x568, kClaim);
    next.m_pSubTask = MakeSubTask(999);
    g_typeCalls = 0;
    assert(next.CreateNextSubTask(Ped()) == nullptr);
    assert(g_typeCalls == 3 && !(VehicleFlags() & kClaim));
    assert(g_lastAbortPriority == 2);
    // Null vehicle: abort + nullptr, no type query.
    Lean nextNoVeh(nullptr, 1);
    nextNoVeh.m_pSubTask = MakeSubTask(903);
    g_typeCalls = 0;
    assert(nextNoVeh.CreateNextSubTask(Ped()) == nullptr);
    assert(g_typeCalls == 0 && g_abortCalls >= 1);

    // ControlSubTask: null vehicle gives up.
    ResetWorld();
    Lean ctrl(nullptr, 5);
    ctrl.m_pSubTask = MakeSubTask(903);
    assert(ctrl.ControlSubTask(Ped()) == nullptr);
    assert(g_abortCalls == 1 && g_lastAbortPriority == 2);
    // Stuck counter over the static: give up, claim cleared.
    ResetWorld();
    Lean ctrl2(Vehicle(), 5);
    ctrl2.m_pSubTask = MakeSubTask(903);
    Put<uint64>(g_vehicleRaw, 0x568, kClaim);
    Put<int32>(g_intelRaw, 0x414, 101);
    assert(ctrl2.ControlSubTask(Ped()) == nullptr);
    assert(!(VehicleFlags() & kClaim) && g_speedCalls == 0);
    // Driver present + abort succeeds: give up.
    ResetWorld();
    Lean ctrl3(Vehicle(), 5);
    ctrl3.m_pSubTask = MakeSubTask(903);
    ctrl3.m_targetPos = CVector{2.5f, 0, 0};
    Put<void*>(g_vehicleRaw, 0x5A0, g_pedRaw); // driver
    Put<uint64>(g_vehicleRaw, 0x568, kClaim);
    assert(ctrl3.ControlSubTask(Ped()) == nullptr);
    assert(g_speedCalls == 1); // GetSpeed still called first
    assert(Near(g_speedPoint.x, 5.0f));
    assert(g_abortCalls == 2); // priority 1, then 2
    assert(!(VehicleFlags() & kClaim));
    // Moving vehicle + abort refused: falls through to anim
    // streaming; block loaded => ref added, subtask returned.
    ResetWorld();
    Lean ctrl4(Vehicle(), 5);
    ctrl4.m_pSubTask = MakeSubTask(903);
    ctrl4.m_targetPos = CVector{2.5f, 0, 0};
    g_speedResult = CVector{1.0f, 0, 0};
    g_abortResult = false;
    g_animBlocks[2 * 0x20 + 0x10] = 1; // loaded
    assert(ctrl4.ControlSubTask(Ped()) == ctrl4.m_pSubTask);
    assert(g_abortCalls == 1 && g_lastAbortPriority == 1);
    assert(g_addRefCalls == 1 && g_lastRefIndex == 2);
    assert(ctrl4.m_animsReferenced);
    // Block not loaded: request model index + 0x63E7, flags 8.
    ResetWorld();
    Lean ctrl5(Vehicle(), 5);
    ctrl5.m_pSubTask = MakeSubTask(903);
    ctrl5.m_targetPos = CVector{2.5f, 0, 0};
    g_animBlocks[2 * 0x20 + 0x10] = 0;
    assert(ctrl5.ControlSubTask(Ped()) == ctrl5.m_pSubTask);
    assert(g_requestCalls == 1);
    assert(g_requestModel == 2 + 0x63E7 && g_requestFlags == 8);
    assert(!ctrl5.m_animsReferenced);
    // Very busy: nothing streamed.
    g_veryBusy = true;
    assert(ctrl5.ControlSubTask(Ped()) == ctrl5.m_pSubTask);
    assert(g_requestCalls == 1);
    // Anims held + not busy: ref dropped. Held + busy: kept.
    ctrl5.m_animsReferenced = true;
    assert(ctrl5.ControlSubTask(Ped()) == ctrl5.m_pSubTask);
    assert(g_removeRefCalls == 0 && ctrl5.m_animsReferenced);
    g_veryBusy = false;
    assert(ctrl5.ControlSubTask(Ped()) == ctrl5.m_pSubTask);
    assert(g_removeRefCalls == 1 && !ctrl5.m_animsReferenced);
    // Target moved (m_targetPos stale) + abort succeeds: give up.
    ResetWorld();
    Lean ctrl6(Vehicle(), 5);
    ctrl6.m_pSubTask = MakeSubTask(903);
    ctrl6.m_targetPos = CVector{0, 0, 0}; // Calc gives 2.5
    Put<uint64>(g_vehicleRaw, 0x568, kClaim);
    assert(ctrl6.ControlSubTask(Ped()) == nullptr);
    assert(g_abortCalls == 2 && !(VehicleFlags() & kClaim));
    assert(Near(ctrl6.m_targetPos.x, 0.0f)); // never updated
    // Player vehicle moving fast: busy without IsVeryBusy.
    ResetWorld();
    Lean ctrl7(Vehicle(), 5);
    ctrl7.m_pSubTask = MakeSubTask(903);
    ctrl7.m_targetPos = CVector{2.5f, 0, 0};
    Put<void*>(g_playerPedRaw, 0x708, g_playerVehRaw);
    Put<uint64>(g_playerPedRaw, 0x584, 0x100);
    Put<float>(g_playerVehRaw, 0x68, 1.0f); // speedSq 1 > 0.04
    g_animBlocks[2 * 0x20 + 0x10] = 1;
    assert(ctrl7.ControlSubTask(Ped()) == ctrl7.m_pSubTask);
    assert(g_veryBusyCalls == 0 && g_addRefCalls == 0);
    // Player vehicle slow: falls back to IsVeryBusy.
    Put<float>(g_playerVehRaw, 0x68, 0.1f); // speedSq 0.01
    assert(ctrl7.ControlSubTask(Ped()) == ctrl7.m_pSubTask);
    assert(g_veryBusyCalls == 1 && g_addRefCalls == 1);

    std::printf("test_task_go_to_vehicle_and_lean: OK\n");
    return 0;
}
