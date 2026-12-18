// Host tests for CVehicleScanner (reversed, NOT verified on
// device). Stubs for already-reversed symbols (CPed::IsAlive,
// CEntityScanner::ScanForEntitiesInRange, CEntity reference
// methods) are weak, at the front and out-of-line, so the real
// definitions win when linked into the full test suite. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs, and the
// vptr is never asserted (the scanner is raw storage; neither
// body reads the vptr in the original).
#undef NDEBUG
#include "../source/game/Peds/VehicleScanner.h"

#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)

// ---- controllable stub state ----
static std::vector<std::string> events;
static bool stubAlive = true;
static void* stubScanSetsClosest = nullptr; // scanner+0x90 write
static bool stubScanClearsVehicle = false;
static const void* lastScanPed = nullptr;
static int32 lastScanType = -1;

// ---- weak stubs: already-reversed symbols ----
extern "C" __attribute__((weak)) bool stub_IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) bool stub_IsAlive(const void*) {
    events.emplace_back("alive");
    return stubAlive;
}
extern "C" /* strong recording shadow, batch12 */ void
stub_ScanForEntities(void*, int32, const void*)
    asm("_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed");
extern "C" /* strong recording shadow, batch12 */ void
stub_ScanForEntities(void* self, int32 scanType, const void* ped) {
    events.emplace_back("scan");
    lastScanType = scanType;
    lastScanPed = ped;
    if (stubScanSetsClosest)
        std::memcpy(static_cast<uint8*>(self) + 0x90,
                    &stubScanSetsClosest, sizeof(void*));
    if (stubScanClearsVehicle) {
        void* null = nullptr;
        std::memcpy(const_cast<uint8*>(
                        static_cast<const uint8*>(ped)) +
                        0x708,
                    &null, sizeof(void*));
    }
}
extern "C" __attribute__((weak)) void
stub_CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void
stub_CleanUpOldReference(void* self, void* slot) {
    events.emplace_back("cleanup");
    CHECK(slot != nullptr);
    CHECK(*static_cast<void**>(slot) == self);
}
extern "C" __attribute__((weak)) void
stub_RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void
stub_RegisterReference(void* self, void* slot) {
    events.emplace_back("register");
    CHECK(slot != nullptr);
    CHECK(*static_cast<void**>(slot) == self);
}

namespace {

// Raw scanner storage: m_pClosestEntity at +0x90.
struct FakeScanner {
    alignas(8) uint8 bytes[0x98] = {};
    CVehicleScanner* Get() {
        return reinterpret_cast<CVehicleScanner*>(bytes);
    }
    void SetClosest(void* entity) {
        std::memcpy(bytes + 0x90, &entity, sizeof(entity));
    }
    void* Closest() const {
        void* entity;
        std::memcpy(&entity, bytes + 0x90, sizeof(entity));
        return entity;
    }
};

// Fake ped storage: CharCreatedBy +0x548, flags byte +0x585,
// m_pMyVehicle +0x708.
struct FakePed {
    alignas(8) uint8 bytes[0x720] = {};
    CPed& Get() { return *reinterpret_cast<CPed*>(bytes); }
    void SetVehicle(void* vehicle) {
        std::memcpy(bytes + 0x708, &vehicle, sizeof(vehicle));
    }
    void SetInVehicle(bool inVehicle) {
        bytes[0x585] = inVehicle ? 1 : 0;
    }
    void SetCharCreatedBy(uint8 value) { bytes[0x548] = value; }
};

alignas(8) uint8 vehicleStorage[8] = {};
alignas(8) uint8 otherStorage[8] = {};
void* const kVehicle = vehicleStorage;
void* const kOther = otherStorage;

void Reset() {
    events.clear();
    stubAlive = true;
    stubScanSetsClosest = nullptr;
    stubScanClearsVehicle = false;
    lastScanPed = nullptr;
    lastScanType = -1;
}

bool EventsAre(std::vector<std::string> expected) {
    return events == expected;
}

} // namespace

int main() {
    // Dead ped: immediate return, stale closest kept.
    {
        Reset();
        stubAlive = false;
        FakeScanner scanner;
        scanner.SetClosest(kOther);
        FakePed ped;
        ped.SetVehicle(kVehicle);
        ped.SetInVehicle(true);
        scanner.Get()->ScanForVehiclesInRange(ped.Get());
        CHECK(EventsAre({"alive"}));
        CHECK(scanner.Closest() == kOther);
    }

    // Alive, no vehicle: plain VEHICLE_SCAN tail call.
    {
        Reset();
        FakeScanner scanner;
        FakePed ped;
        scanner.Get()->ScanForVehiclesInRange(ped.Get());
        CHECK(EventsAre({"alive", "scan"}));
        CHECK(lastScanType == CEntityScanner::VEHICLE_SCAN);
        CHECK(lastScanPed == ped.bytes);
    }

    // Vehicle set but in-vehicle flag clear: plain scan.
    {
        Reset();
        FakeScanner scanner;
        FakePed ped;
        ped.SetVehicle(kVehicle);
        scanner.Get()->ScanForVehiclesInRange(ped.Get());
        CHECK(EventsAre({"alive", "scan"}));
    }

    // In-vehicle flag set but vehicle null: plain scan.
    {
        Reset();
        FakeScanner scanner;
        FakePed ped;
        ped.SetInVehicle(true);
        scanner.Get()->ScanForVehiclesInRange(ped.Get());
        CHECK(EventsAre({"alive", "scan"}));
    }

    // In vehicle, CharCreatedBy != 2: no scan; closest is
    // forcibly replaced with the ped's own vehicle.
    {
        Reset();
        FakeScanner scanner;
        scanner.SetClosest(kOther);
        FakePed ped;
        ped.SetVehicle(kVehicle);
        ped.SetInVehicle(true);
        ped.SetCharCreatedBy(1);
        scanner.Get()->ScanForVehiclesInRange(ped.Get());
        CHECK(EventsAre({"alive", "cleanup", "register"}));
        CHECK(scanner.Closest() == kVehicle);
    }

    // In vehicle, no previous closest: no cleanup call.
    {
        Reset();
        FakeScanner scanner;
        FakePed ped;
        ped.SetVehicle(kVehicle);
        ped.SetInVehicle(true);
        scanner.Get()->ScanForVehiclesInRange(ped.Get());
        CHECK(EventsAre({"alive", "register"}));
        CHECK(scanner.Closest() == kVehicle);
    }

    // In vehicle, CharCreatedBy == 2: scan runs first, then
    // its closest is cleaned up and overwritten by the ped's
    // own vehicle anyway (quirk).
    {
        Reset();
        stubScanSetsClosest = kOther;
        FakeScanner scanner;
        FakePed ped;
        ped.SetVehicle(kVehicle);
        ped.SetInVehicle(true);
        ped.SetCharCreatedBy(2);
        scanner.Get()->ScanForVehiclesInRange(ped.Get());
        CHECK(EventsAre(
            {"alive", "scan", "cleanup", "register"}));
        CHECK(lastScanType == CEntityScanner::VEHICLE_SCAN);
        CHECK(scanner.Closest() == kVehicle);
    }

    // Vehicle cleared during the CharCreatedBy == 2 scan:
    // m_pMyVehicle is re-read, so closest becomes null and
    // nothing is registered.
    {
        Reset();
        stubScanClearsVehicle = true;
        FakeScanner scanner;
        scanner.SetClosest(kOther);
        FakePed ped;
        ped.SetVehicle(kVehicle);
        ped.SetInVehicle(true);
        ped.SetCharCreatedBy(2);
        scanner.Get()->ScanForVehiclesInRange(ped.Get());
        CHECK(EventsAre({"alive", "scan", "cleanup"}));
        CHECK(scanner.Closest() == nullptr);
    }

    // GetClosestVehicleInRange: raw m_pClosestEntity load.
    {
        FakeScanner scanner;
        CHECK(scanner.Get()->GetClosestVehicleInRange() ==
              nullptr);
        scanner.SetClosest(kVehicle);
        const CVehicleScanner* constScanner = scanner.Get();
        CHECK(constScanner->GetClosestVehicleInRange() ==
              reinterpret_cast<CVehicle*>(kVehicle));
    }

    if (failures == 0)
        std::printf("test_vehicle_scanner: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
