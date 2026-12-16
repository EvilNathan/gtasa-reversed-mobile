#include "BuildingPotentialCollisionScanner.h"

// CBuildingPotentialCollisionScanner body; see
// BuildingPotentialCollisionScanner.h. The one ledger
// function is a bare `ret` in the locked build (TERAMATI,
// 0x5B7A88, 4 bytes): the scan does nothing at all, so the
// faithful reimplementation is an empty body. The statics
// below are the original .rodata definitions (TERAMATI);
// ms_fNormalZThreshold is still consumed by the
// building-collision event code even though the scan
// itself is compiled out.

const float CBuildingPotentialCollisionScanner::
    ms_fLookAheadDistanceWalking = 4.0f; // 0x75D778
const float CBuildingPotentialCollisionScanner::
    ms_fLookAheadDistanceRunning = 8.0f; // 0x75D77C
const float CBuildingPotentialCollisionScanner::
    ms_fNormalZThreshold = 0.707f; // 0x75D780
const int32 CBuildingPotentialCollisionScanner::ms_iPeriod =
    500; // 0x75D784

// 0x5B7A88
void CBuildingPotentialCollisionScanner::
    ScanForBuildingPotentialCollisionEvents(const CPed&) {
    // Empty in the original (bare ret, quirk TERAMATI):
    // m_timer is not consulted or restarted and the ped is
    // not inspected, so no building potential-collision
    // event can ever be queued from here.
}
