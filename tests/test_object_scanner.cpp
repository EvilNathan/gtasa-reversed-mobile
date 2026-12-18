// Host tests for CObjectScanner (reversed, NOT verified on
// device). Stubs for already-reversed symbols
// (CEntityScanner::ScanForEntitiesInRange, CPed::IsAlive) are
// weak (front, out-of-line) so real definitions win when
// linked. The scanner is raw zeroed storage, not a
// constructed object: both methods are non-virtual and never
// read the vptr (TERAMATI), and constructing it would emit
// this class's vtable/typeinfo referencing the base
// typeinfo, which must not be stubbed. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and the
// vptr is never asserted.
#undef NDEBUG
#include "../source/game/Peds/ObjectScanner.h"

#include <cstdint>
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

// ---- controllable stub state ----
static uint8 stubAlive = 1;
static int aliveCalls = 0;
static const void* lastAlivePed = nullptr;
static int scanCalls = 0;
static void* lastScanThis = nullptr;
static int32 lastScanType = -1;
static const void* lastScanPed = nullptr;

// ---- weak stubs: already-reversed symbols ----
extern "C" /* strong recording shadow, batch12 */ void
stub_ScanForEntitiesInRange(void*, int32, const void*)
    asm("_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed");
extern "C" /* strong recording shadow, batch12 */ void
stub_ScanForEntitiesInRange(void* self, int32 scanType,
                            const void* ped) {
    scanCalls++;
    lastScanThis = self;
    lastScanType = scanType;
    lastScanPed = ped;
}
// CPed::IsAlive (Ped.cpp); uint8 return so the bit-0-only
// test in the original can be exercised (see ObjectScanner.cpp).
extern "C" __attribute__((weak)) uint8 stub_IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) uint8
stub_IsAlive(const void* ped) {
    aliveCalls++;
    lastAlivePed = ped;
    return stubAlive;
}

namespace {

// Fake ped storage: flag byte +0x585 (bInVehicle bit 0),
// m_pMyVehicle +0x708.
struct FakePed {
    alignas(8) uint8 bytes[0x718] = {};
    void SetInVehicleByte(uint8 value) { bytes[0x585] = value; }
    void SetVehicle(const void* vehicle) {
        std::memcpy(bytes + 0x708, &vehicle, sizeof(vehicle));
    }
    CPed& AsPed() {
        return *reinterpret_cast<CPed*>(bytes);
    }
};

struct ScannerStorage {
    alignas(8) uint8 bytes[sizeof(CObjectScanner)] = {};
    CObjectScanner& Get() {
        return *reinterpret_cast<CObjectScanner*>(bytes);
    }
};

void ResetStubs() {
    stubAlive = 1;
    aliveCalls = 0;
    lastAlivePed = nullptr;
    scanCalls = 0;
    lastScanThis = nullptr;
    lastScanType = -1;
    lastScanPed = nullptr;
}

} // namespace

int main() {
    // Layout is pinned by VALIDATE_* in the header; the
    // inherited closest slot starts null and is returned
    // verbatim (as CObject*).
    CHECK(sizeof(CObjectScanner) == 0x98);
    CHECK(sizeof(CObjectScanner) == sizeof(CEntityScanner));
    {
        ScannerStorage storage;
        CObjectScanner& scanner = storage.Get();
        const uint8* base =
            reinterpret_cast<const uint8*>(&scanner);
        CHECK(reinterpret_cast<const uint8*>(&scanner.m_timer) -
                  base ==
              0x8);
        CHECK(reinterpret_cast<const uint8*>(scanner.m_entities) -
                  base ==
              0x10);
        CHECK(reinterpret_cast<const uint8*>(
                  &scanner.m_pClosestEntity) -
                  base ==
              0x90);
        CHECK(scanner.GetClosestObjectInRange() == nullptr);
        alignas(8) uint8 objectBytes[8] = {};
        scanner.m_pClosestEntity =
            reinterpret_cast<CEntity*>(objectBytes);
        CHECK(scanner.GetClosestObjectInRange() ==
              reinterpret_cast<CObject*>(objectBytes));
        scanner.m_pClosestEntity = nullptr;
        CHECK(scanner.GetClosestObjectInRange() == nullptr);
    }

    alignas(8) uint8 vehicleBytes[8] = {};

    // On foot (no vehicle), alive: scans with OBJECT_SCAN.
    ResetStubs();
    {
        FakePed ped;
        ScannerStorage storage;
        CObjectScanner& scanner = storage.Get();
        scanner.ScanForObjectsInRange(ped.AsPed());
        CHECK(aliveCalls == 1);
        CHECK(lastAlivePed == ped.bytes);
        CHECK(scanCalls == 1);
        CHECK(lastScanThis == &scanner);
        CHECK(lastScanType == CEntityScanner::OBJECT_SCAN);
        CHECK(lastScanType == 2);
        CHECK(lastScanPed == ped.bytes);
    }

    // In-vehicle flag set but no vehicle pointer: the flag
    // alone does not skip (quirk TERAMATI).
    ResetStubs();
    {
        FakePed ped;
        ped.SetInVehicleByte(1);
        ScannerStorage storage;
        CObjectScanner& scanner = storage.Get();
        scanner.ScanForObjectsInRange(ped.AsPed());
        CHECK(aliveCalls == 1);
        CHECK(scanCalls == 1);
    }

    // Vehicle pointer set but bInVehicle bit clear (other
    // flag bits set): does not skip (quirk TERAMATI).
    ResetStubs();
    {
        FakePed ped;
        ped.SetVehicle(vehicleBytes);
        ped.SetInVehicleByte(0xFE);
        ScannerStorage storage;
        CObjectScanner& scanner = storage.Get();
        scanner.ScanForObjectsInRange(ped.AsPed());
        CHECK(aliveCalls == 1);
        CHECK(scanCalls == 1);
    }

    // Vehicle + bInVehicle: skipped before IsAlive is even
    // consulted (short-circuit TERAMATI).
    ResetStubs();
    {
        FakePed ped;
        ped.SetVehicle(vehicleBytes);
        ped.SetInVehicleByte(0xFF);
        ScannerStorage storage;
        CObjectScanner& scanner = storage.Get();
        scanner.ScanForObjectsInRange(ped.AsPed());
        CHECK(aliveCalls == 0);
        CHECK(scanCalls == 0);
    }

    // Dead ped: IsAlive bit 0 clear skips, including a
    // nonzero return with bit 0 clear (tbz quirk TERAMATI);
    // bit 0 set scans even with other bits set.
    ResetStubs();
    {
        FakePed ped;
        ScannerStorage storage;
        CObjectScanner& scanner = storage.Get();
        stubAlive = 0;
        scanner.ScanForObjectsInRange(ped.AsPed());
        CHECK(aliveCalls == 1);
        CHECK(scanCalls == 0);
        stubAlive = 2;
        scanner.ScanForObjectsInRange(ped.AsPed());
        CHECK(aliveCalls == 2);
        CHECK(scanCalls == 0);
        stubAlive = 3;
        scanner.ScanForObjectsInRange(ped.AsPed());
        CHECK(aliveCalls == 3);
        CHECK(scanCalls == 1);
        CHECK(lastScanType == 2);
    }

    if (failures == 0)
        std::printf("test_object_scanner: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
