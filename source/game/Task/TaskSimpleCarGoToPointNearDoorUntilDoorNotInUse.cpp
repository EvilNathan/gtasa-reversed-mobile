#include "TaskSimpleCarGoToPointNearDoorUntilDoorNotInUse.h"

#include <cstddef>

#include "TaskCarUtils.h" // CCarEnterExit (already reversed)

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// vehicle+0x18 matrix pointer and vehicle+0x8 / matrix+0x30
// position (names INFERENSI, CPlaceable layout).

namespace {

extern "C" {
// Stack stand-still, direct calls as in the original
// (0x610800..0x610828); size 0x28 from its header.
void ExtStandStillCtor(void* self, int32 duration, bool forever,
                       bool tillStopped, float idleBlendDelta)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
bool ExtStandStillProcessPed(void* self, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void ExtStandStillDtor(void* self)
    asm("_ZN21CTaskSimpleStandStillD1Ev");
} // extern "C"

template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// vehPos + 2 * (doorPos - vehPos), fmadd in the original
// (0x610780..0x6107A0 / 0x6108B0..0x6108C4).
CVector ReflectedTarget(const void* vehicle, int32 door) {
    const CVector doorPos =
        CCarEnterExit::GetPositionToOpenCarDoor(
        *static_cast<const CVehicle*>(vehicle), door);
    const void* matrix = At<const void*>(vehicle, 0x18);
    const CVector& vehPos =
        matrix ? At<const CVector>(matrix, 0x30)
               : At<const CVector>(vehicle, 0x8);
    return CVector(vehPos.x + (doorPos.x - vehPos.x) * 2.0f,
                   vehPos.y + (doorPos.y - vehPos.y) * 2.0f,
                   vehPos.z + (doorPos.z - vehPos.z) * 2.0f);
}

using Self = CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse;

} // namespace

Self::CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse(
    CVehicle* vehicle, int32 door, const CVector& target,
    int32 moveState)
    : m_pTaskGoToPoint(new CTaskSimpleGoToPoint(
          moveState, target, CTaskSimpleGoTo::ms_fTargetRadius,
          false, false)),
      // Opposite door hard-wired to 0 (TERAMATI); the original
      // inlines this ctor.
      m_pTaskWaitForDoor(
          new CTaskSimpleCarWaitForDoorNotToBeInUse(vehicle, door,
                                                    0)) {}

Self::~CTaskSimpleCarGoToPointNearDoorUntilDoorNotInUse() {
    delete m_pTaskGoToPoint;
    delete m_pTaskWaitForDoor;
}

CTask* Self::Clone() const {
    // Both subtasks dereferenced unchecked (TERAMATI).
    return new Self(m_pTaskWaitForDoor->m_pTargetVehicle,
                    m_pTaskWaitForDoor->m_iTargetDoor,
                    m_pTaskGoToPoint->m_vecTarget,
                    m_pTaskGoToPoint->m_nMoveState);
}

int32 Self::GetTaskType() const { return 828; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    return true; // always, arguments unused (TERAMATI)
}

bool Self::ProcessPed(CPed* ped) {
    const CVector target = ReflectedTarget(
        m_pTaskWaitForDoor->m_pTargetVehicle,
        m_pTaskWaitForDoor->m_iTargetDoor);
    CTaskSimpleGoToPoint* goTo = m_pTaskGoToPoint;
    // Exact float compares; any mismatch (NaN included)
    // rewrites target/radius/flags (TERAMATI).
    if (goTo->m_vecTarget.x != target.x ||
        goTo->m_vecTarget.y != target.y ||
        goTo->m_vecTarget.z != target.z ||
        goTo->m_fRadius != CTaskSimpleGoTo::ms_fTargetRadius) {
        goTo->m_vecTarget = target;
        goTo->m_fRadius = CTaskSimpleGoTo::ms_fTargetRadius;
        goTo->m_nFlags = (goTo->m_nFlags & 0xD0) | 0x20;
    }
    if (goTo->ProcessPed(ped)) {
        alignas(8) char standStill[0x28];
        ExtStandStillCtor(standStill, -1, false, false, 8.0f);
        ExtStandStillProcessPed(standStill, ped);
        ExtStandStillDtor(standStill);
        return true;
    }
    return m_pTaskWaitForDoor->ProcessPed(ped);
}

void Self::ComputeTarget(CVector& target) const {
    target = ReflectedTarget(m_pTaskWaitForDoor->m_pTargetVehicle,
                             m_pTaskWaitForDoor->m_iTargetDoor);
}
