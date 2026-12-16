// Host tests for CVehicleThreatScanner (reversed, NOT
// verified on device). The scan has no external dependencies
// and the class has no base, so no weak reversed stubs and
// no strong weak-inert base stub are needed. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and no
// vptr is asserted (the class has none).
#undef NDEBUG
#include "../source/game/Peds/VehicleThreatScanner.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <limits>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

int main() {
    // Empty class (DWARF byte_size 0x01); distinct array
    // elements still get distinct addresses.
    CHECK(sizeof(CVehicleThreatScanner) == 0x1);
    CVehicleThreatScanner scanners[3];
    CHECK(&scanners[0] != &scanners[1]);
    CHECK(&scanners[1] != &scanners[2]);

    const CVehicleThreatScanner scanner;

    // Sentinels standing in for ped / threats / entities /
    // event group: the bare-`ret` scan must not touch any of
    // them, whatever the count (quirk TERAMATI).
    alignas(8) unsigned char pedBuf[0x40];
    alignas(8) unsigned char threatsBuf[0x10]; // DWARF size
    alignas(8) unsigned char groupBuf[0x40];
    std::memset(pedBuf, 0xA5, sizeof(pedBuf));
    std::memset(threatsBuf, 0x5A, sizeof(threatsBuf));
    std::memset(groupBuf, 0xC3, sizeof(groupBuf));
    CEntity* entities[4];
    for (int i = 0; i < 4; i++)
        entities[i] = reinterpret_cast<CEntity*>(
            static_cast<std::uintptr_t>(0x1000 + i));

    const CPed& ped = *reinterpret_cast<const CPed*>(pedBuf);
    const CVehicleThreats& threats =
        *reinterpret_cast<const CVehicleThreats*>(threatsBuf);
    CEventGroup* group =
        reinterpret_cast<CEventGroup*>(groupBuf);

    const int counts[] = {0,
                          1,
                          4,
                          -1,
                          std::numeric_limits<int>::min(),
                          std::numeric_limits<int>::max()};
    for (int count : counts)
        scanner.ScanForVehicleThreatEvents(ped, threats, entities,
                                           count, group);

    for (unsigned char b : pedBuf)
        CHECK(b == 0xA5);
    for (unsigned char b : threatsBuf)
        CHECK(b == 0x5A);
    for (unsigned char b : groupBuf)
        CHECK(b == 0xC3);
    for (int i = 0; i < 4; i++)
        CHECK(entities[i] == reinterpret_cast<CEntity*>(
                                 static_cast<std::uintptr_t>(
                                     0x1000 + i)));

    // Null entity array / event group are harmless too: the
    // arguments are never dereferenced. (References cannot
    // portably be null, so ped/threats keep the sentinels.)
    scanner.ScanForVehicleThreatEvents(ped, threats, nullptr, 0,
                                       nullptr);
    scanner.ScanForVehicleThreatEvents(ped, threats, nullptr, -7,
                                       nullptr);

    // Repeat calls stay inert (no hidden state in the empty
    // object: its single byte is never written either).
    alignas(8) unsigned char objBuf[sizeof(CVehicleThreatScanner)];
    std::memset(objBuf, 0x7E, sizeof(objBuf));
    const CVehicleThreatScanner& placed =
        *reinterpret_cast<const CVehicleThreatScanner*>(objBuf);
    for (int i = 0; i < 100; i++)
        placed.ScanForVehicleThreatEvents(ped, threats, entities, 4,
                                          group);
    CHECK(objBuf[0] == 0x7E);

    if (failures == 0)
        std::printf("test_vehicle_threat_scanner: all checks "
                    "passed\n");
    return failures ? 1 : 0;
}
