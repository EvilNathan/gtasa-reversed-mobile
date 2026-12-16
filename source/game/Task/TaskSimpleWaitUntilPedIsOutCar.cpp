#include "TaskSimpleWaitUntilPedIsOutCar.h"

#include <cstddef>

#include "TaskSimpleStandStill.h" // temporary in ProcessPed

// See header. All offsets/addresses/constants TERAMATI
// from the arm64 disassembly unless marked otherwise. Raw
// field offsets used here:
// - CPed +0x585 flag byte (bit 0 = bInVehicle, INFERENSI
//   from siblings), +0x6C8 desired-heading float (name
//   INFERENSI from siblings).
// The target ped is dereferenced without a null check on
// every ProcessPed call once set, and the ped argument on
// the first call, as in the original.

namespace {

extern "C" {
// CEntity reference bookkeeping: (entity, &m_pTargetPed),
// TERAMATI from the ctor/dtor register use.
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 off);
}

using Self = CTaskSimpleWaitUntilPedIsOutCar;

} // namespace

Self::CTaskSimpleWaitUntilPedIsOutCar(CPed* targetPed,
                                     const CVector& vDir)
    : m_pTargetPed(targetPed), m_bFirstTime(true),
      m_vDir(vDir) {
    if (m_pTargetPed)
        ExtRegisterReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

Self::~CTaskSimpleWaitUntilPedIsOutCar() {
    if (m_pTargetPed)
        ExtCleanUpOldReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

CTask* Self::Clone() const {
    // Ctor re-run in the original: m_bFirstTime reset to
    // true, target reference registered again (quirks,
    // TERAMATI).
    return new Self(m_pTargetPed, m_vDir);
}

int32 Self::GetTaskType() const { return 829; }

bool Self::MakeAbortable(CPed*, int32, const CEvent*) {
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (!m_pTargetPed)
        return true;
    if (m_bFirstTime) {
        // Cleared before the calls below (TERAMATI).
        m_bFirstTime = false;
        // Temporary StandStill run on the ped; its result
        // is discarded (quirk, TERAMATI).
        CTaskSimpleStandStill standStill(0, false, false,
                                         8.0f);
        standStill.ProcessPed(ped);
        At<float>(ped, 0x6C8) = ExtLimitRadianAngle(
            ExtGetRadianAngleBetweenPoints(m_vDir.x, m_vDir.y,
                                           0.0f, 0.0f));
    }
    // Finished once the target is out of a vehicle.
    return (At<uint8>(m_pTargetPed, 0x585) & 1) == 0;
}
