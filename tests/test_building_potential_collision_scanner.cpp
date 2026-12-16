// Host tests for CBuildingPotentialCollisionScanner
// (reversed, NOT verified on device). The single ledger
// function is an empty body in the locked build and the
// statics are defined in the .cpp, so no stubs are needed
// at all: no libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and no vptr is asserted (the class has none).
#undef NDEBUG
#include "../source/game/Peds/BuildingPotentialCollisionScanner.h"

#include <cstdio>
#include <cstring>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

int main() {
    // Layout (also pinned by VALIDATE_SIZE/OFFSET in the
    // header): size 0xC, sole member m_timer at +0x00.
    CHECK(sizeof(CBuildingPotentialCollisionScanner) == 0xC);
    CHECK(sizeof(CTaskTimer) == 0xC);

    // Statics: original .rodata values (TERAMATI).
    CHECK(CBuildingPotentialCollisionScanner::
              ms_fLookAheadDistanceWalking == 4.0f);
    CHECK(CBuildingPotentialCollisionScanner::
              ms_fLookAheadDistanceRunning == 8.0f);
    CHECK(CBuildingPotentialCollisionScanner::
              ms_fNormalZThreshold == 0.707f);
    CHECK(CBuildingPotentialCollisionScanner::ms_iPeriod == 500);

    // The scan is a bare ret in the original: sentinel-fill
    // both the scanner (m_timer included) and a fake ped,
    // call repeatedly, and require every byte to survive.
    CBuildingPotentialCollisionScanner scanner;
    std::memset(&scanner, 0xA5, sizeof(scanner));
    alignas(8) uint8 pedBytes[0x600];
    std::memset(pedBytes, 0x5A, sizeof(pedBytes));
    const CPed& ped = *reinterpret_cast<const CPed*>(pedBytes);

    for (int i = 0; i < 3; i++)
        scanner.ScanForBuildingPotentialCollisionEvents(ped);

    const uint8* scannerBytes =
        reinterpret_cast<const uint8*>(&scanner);
    for (std::size_t i = 0; i < sizeof(scanner); i++)
        CHECK(scannerBytes[i] == 0xA5);
    for (std::size_t i = 0; i < sizeof(pedBytes); i++)
        CHECK(pedBytes[i] == 0x5A);

    // A zeroed scanner behaves identically (no timer gate:
    // an inactive/expired timer changes nothing).
    CBuildingPotentialCollisionScanner zeroed;
    std::memset(&zeroed, 0, sizeof(zeroed));
    zeroed.ScanForBuildingPotentialCollisionEvents(ped);
    const uint8* zeroedBytes =
        reinterpret_cast<const uint8*>(&zeroed);
    for (std::size_t i = 0; i < sizeof(zeroed); i++)
        CHECK(zeroedBytes[i] == 0);

    if (failures == 0)
        std::printf("test_building_potential_collision_scanner: "
                    "all checks passed\n");
    return failures == 0 ? 0 : 1;
}
