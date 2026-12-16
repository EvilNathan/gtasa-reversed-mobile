#include "SexyPedScanner.h"

#include <cstddef>

#include "../Events/EventGroup.h"   // CEventGroup::Add
#include "../Events/EventSexyPed.h" // CEventSexyPed ctor/dtor
#include "InterestingEvents.h"      // g_InterestingEvents, CVector

// CSexyPedScanner bodies; see SexyPedScanner.h. CPed fields are
// reached by raw offset because Ped.h cannot be included here
// (stand-in conflicts, see header):
//   +0x08 placement position, +0x18 matrix pointer (position
//   at matrix+0x30, forward vector at matrix+0x10, name
//   INFERENSI), +0x538 m_pPedIntelligence (event group at
//   intelligence+0xC8), +0x540 m_pPlayerData, +0x548
//   CharCreatedBy, +0x585 ped flags byte (bit0 = bInVehicle,
//   INFERENSI from Ped.h flag order), +0x720 m_nPedType,
//   +0x728 m_pPedStats (m_nSexiness int8 at stats+0x27).

// ---- external variables (original mangled names) ----
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");

// ---- external functions (original mangled names) ----
// CWorld::GetIsLineOfSightClear(const CVector&, const
// CVector&, bool x7); bool args mangle as b (TERAMATI).
bool WorldGetIsLineOfSightClear(const CVector& start,
                                const CVector& end, bool buildings,
                                bool vehicles, bool peds,
                                bool objects, bool dummies,
                                bool seeThrough, bool shootThrough)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");

namespace {

template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

const uint8* Bytes(const void* base, std::size_t off) {
    return static_cast<const uint8*>(base) + off;
}

// CPlaceable::GetPosition inlined (TERAMATI): matrix position
// when a matrix exists, placement position otherwise.
CVector PedPosition(const void* ped) {
    const void* matrix = At<void* const>(ped, 0x18);
    const float* pos = reinterpret_cast<const float*>(
        matrix ? Bytes(matrix, 0x30) : Bytes(ped, 0x8));
    return CVector(pos[0], pos[1], pos[2]);
}

bool PedInVehicle(const void* ped) {
    return (At<uint8>(ped, 0x585) & 1) != 0;
}

int8 SexinessOf(const void* ped) {
    return At<int8>(At<void* const>(ped, 0x728), 0x27);
}

} // namespace

// 0x5B8C4C
bool CSexyPedScanner::IsScanPermitted(const CPed& ped) const {
    if (At<uint8>(&ped, 0x548) == 2)
        return true;
    return !PedInVehicle(&ped);
}

// 0x5B8C70
void CSexyPedScanner::ScanForSexyPedEvents(const CPed& ped,
                                           CEntity** entities,
                                           int32 maxEntities) {
    // Timer gate, same inlined CTaskTimer pattern as the
    // sibling scanners (TERAMATI): an inactive timer starts
    // with the 500 ms period, a stopped timer restarts its
    // start time only (duration untouched, quirk TERAMATI),
    // and the scan runs only once start+duration has passed
    // (unsigned comparison, TERAMATI). The period/latency are
    // inlined literals in this build, not statics (TERAMATI:
    // no GOT load for them).
    if (!m_timer.m_bIsActive) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime =
            static_cast<int32>(timeInMilliseconds);
        m_timer.m_iDuration = 500;
    }
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        m_timer.m_iStartTime =
            static_cast<int32>(timeInMilliseconds);
    }
    if (static_cast<uint32>(m_timer.m_iStartTime +
                            m_timer.m_iDuration) >
        timeInMilliseconds)
        return;
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = static_cast<int32>(timeInMilliseconds);
    m_timer.m_iDuration = 500;

    // IsScanPermitted inlined (TERAMATI).
    if (!IsScanPermitted(ped))
        return;
    const CVector pedPos = PedPosition(&ped);
    if (maxEntities < 1)
        return;

    // Best squared distance starts at 1e10 (.rodata 0x75D444,
    // TERAMATI), far above the 10000 (.rodata 0x73E798, i.e.
    // 100^2) candidate gate, so the first LOS-clear candidate
    // always wins the slot (quirk TERAMATI).
    float bestDistSq = 1.0e10f;
    CPed* bestPed = nullptr;
    for (int32 i = 0; i < maxEntities; ++i) {
        CPed* other = reinterpret_cast<CPed*>(entities[i]);
        if (!other)
            continue;
        // PEDTYPE_CIVFEMALE (PedType.h value 5, TERAMATI).
        if (At<int32>(other, 0x720) != 5)
            continue;
        // Signed comparison (TERAMATI): strictly sexier only.
        // Both m_pPedStats pointers are dereferenced unchecked
        // (quirk TERAMATI).
        if (SexinessOf(other) <= SexinessOf(&ped))
            continue;
        if (PedInVehicle(other))
            continue;
        const CVector otherPos = PedPosition(other);
        const float dx = otherPos.x - pedPos.x;
        const float dy = otherPos.y - pedPos.y;
        const float dz = otherPos.z - pedPos.z;
        const float distSq = dx * dx + dy * dy + dz * dz;
        if (distSq >= 10000.0f)
            continue;
        // Quirk TERAMATI: for a player ped (m_pPlayerData
        // non-null) every candidate inside the gate is fed to
        // the interesting-events system, even one that then
        // loses the nearest/front/LOS checks below.
        if (At<void* const>(&ped, 0x540))
            g_InterestingEvents.Add(
                CInterestingEvents::ESexyPed,
                reinterpret_cast<CEntity*>(other));
        if (distSq >= bestDistSq)
            continue;
        // In front of the scanning ped: dot with its matrix
        // forward vector; the matrix is dereferenced unchecked
        // here even though PedPosition tolerates a null one
        // (quirk TERAMATI).
        const float* forward = reinterpret_cast<const float*>(
            Bytes(At<void* const>(&ped, 0x18), 0x10));
        const float dot =
            dx * forward[0] + dy * forward[1] + dz * forward[2];
        if (dot <= 0.0f)
            continue;
        // Bool order TERAMATI: buildings and dummies only.
        if (!WorldGetIsLineOfSightClear(pedPos, otherPos, true,
                                        false, false, false, true,
                                        false, false))
            continue;
        bestDistSq = distSq;
        bestPed = other;
    }
    if (!bestPed)
        return;

    CEventSexyPed event(bestPed);
    void* intelligence = At<void* const>(&ped, 0x538);
    reinterpret_cast<CEventGroup*>(
        const_cast<uint8*>(Bytes(intelligence, 0xC8)))
        ->Add(event, false);
    // Latency restart (3000 ms) happens before the stack
    // event is destroyed (TERAMATI order); m_bIsStopped is
    // not touched here (quirk TERAMATI, though the gate above
    // already cleared it).
    m_timer.m_iStartTime = static_cast<int32>(timeInMilliseconds);
    m_timer.m_iDuration = 3000;
    m_timer.m_bIsActive = 1;
}
