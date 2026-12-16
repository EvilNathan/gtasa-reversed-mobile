// Host tests for CCranes (source/game/Vehicles/Cranes.cpp).
// No externals, no stubs at all: the locked build's CCranes is
// six empty/false stubs, so the tests pin exactly that quirk —
// queries always false (even for a non-null vehicle), Save
// touches neither the buffer nor *size. Reversed != verified:
// these tests pin the behaviour read from the disassembly, not
// device behaviour.
#undef NDEBUG // CHECK must stay live in Release/-DNDEBUG builds
#include <cassert>
#include <cstdio>
#include <cstring>

#include "game/Vehicles/Cranes.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

int main() {
    // Layout: DWARF byte_size 0x01, no instance members.
    CHECK(sizeof(CCranes) == 0x1);

    // A non-null vehicle stand-in: the stubs never dereference
    // it, so any address proves the point.
    alignas(8) static unsigned char fakeVehicle[64];
    std::memset(fakeVehicle, 0xAA, sizeof(fakeVehicle));
    auto* vehicle = reinterpret_cast<CVehicle*>(fakeVehicle);

    // No-ops: callable repeatedly, in any order, no state.
    CCranes::InitCranes();
    CCranes::UpdateCranes();
    CCranes::InitCranes();
    CCranes::UpdateCranes();

    // Queries: always false — null and non-null vehicle, any
    // coordinates (including extremes the PC logic would treat
    // specially).
    CHECK(!CCranes::IsThisCarPickedUp(0.0f, 0.0f, nullptr));
    CHECK(!CCranes::IsThisCarPickedUp(0.0f, 0.0f, vehicle));
    CHECK(!CCranes::IsThisCarPickedUp(-1.0e30f, 1.0e30f, vehicle));
    CHECK(!CCranes::IsThisCarBeingCarriedByAnyCrane(nullptr));
    CHECK(!CCranes::IsThisCarBeingCarriedByAnyCrane(vehicle));
    CHECK(!CCranes::IsThisCarBeingTargettedByAnyCrane(nullptr));
    CHECK(!CCranes::IsThisCarBeingTargettedByAnyCrane(vehicle));

    // Save: buffer and *size left byte-for-byte untouched, even
    // with a poison size; null arguments are equally safe.
    unsigned char buffer[32];
    std::memset(buffer, 0x5A, sizeof(buffer));
    uint32 size = 0xDEADBEEFu;
    CCranes::Save(buffer, &size);
    CHECK(size == 0xDEADBEEFu);
    for (unsigned char byte : buffer)
        CHECK(byte == 0x5A);
    CCranes::Save(nullptr, nullptr);
    CCranes::Save(buffer, nullptr);
    CCranes::Save(nullptr, &size);
    CHECK(size == 0xDEADBEEFu);

    // The fake vehicle was never written through either.
    for (unsigned char byte : fakeVehicle)
        CHECK(byte == 0xAA);

    if (failures == 0)
        std::printf("test_cranes: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
