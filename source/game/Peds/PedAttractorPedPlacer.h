#pragma once

#include "../../core/Types.h"
#include "PedAttractor.h" // C2dEffect (+ CPedQueueAttr), CEntity, CPed fwd

// CPedAttractorPedPlacer -- original decl Peds/PedAttractor.h:577,
// body Peds/PedAttractor.cpp:1896 (DWARF, size 0x04). The single
// ledger row is reimplemented in PedAttractorPedPlacer.cpp from
// the arm64 disassembly at 0x5A4C44 of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed, NOT
// yet verified on device. Claims TERAMATI (DWARF/disassembly)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here):
// - Peds/Population.cpp carries a placeholder declaration of this
//   class (static PlacePedAtEffect only, no m_dist); replace it
//   with this header at dedupe.
// - tests/collision_stubs.cpp and tests/test_population.cpp
//   weak-stub PlacePedAtEffect; the strong definition here wins.
//
// The ctor/dtor (PedAttractor.h:581-582) have no symbol in the
// binary (inlined in the original, INFERENSI); defaulted here.
// m_dist is never read by PlacePedAtEffect (TERAMATI); the float
// parameter name is INFERENSI from the member name, other
// parameter names are BELUM TERBUKTI.
class CPedAttractorPedPlacer {
public:
    float m_dist; // 0x00

    CPedAttractorPedPlacer() = default;
    ~CPedAttractorPedPlacer() = default;

    // 0x5A4C44. Places ped at the effect position transformed by
    // the entity matrix (identity when entity is null), pushed
    // along the transformed forward dir by dist, ground-snapped
    // via CPedPlacement::FindZCoorForPed, facing the transformed
    // use dir. Quirks kept (TERAMATI): the queue dir is also
    // transformed and the result discarded, and the heading is
    // computed and stored to the ped twice (only the first
    // computation reaches the ped matrix / simple transform).
    static void PlacePedAtEffect(const C2dEffect& effect,
                                 CEntity* entity, CPed* ped,
                                 float dist);
};

VALIDATE_SIZE(CPedAttractorPedPlacer, 0x4);
VALIDATE_OFFSET(CPedAttractorPedPlacer, m_dist, 0x0);
