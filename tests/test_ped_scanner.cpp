// Host tests for CPedScanner (reversed, NOT verified on
// device). Stubs for already-reversed symbols
// (CEntityScanner::ScanForEntitiesInRange, CPed::IsAlive)
// are weak (front, out-of-line) so the real definitions
// win when linked. The scanner is raw zeroed storage, not
// a constructed object: both methods are non-virtual and
// never read the vptr (TERAMATI in the disassembly), and
// constructing it would emit this class's vtable/typeinfo
// referencing the base typeinfo, which must not be
// stubbed. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs, and the vptr is never asserted.
#undef NDEBUG
#include "../source/game/Peds/PedScanner.h"

#include <cstddef>
#include <cstdint>
#include <cstdio>

// ---- controllable stub state ----
static bool stubAlive = true;
static int isAliveCalls = 0;
static const void* isAlivePed = nullptr;
static int scanCalls = 0;
static void* scanThis = nullptr;
static int32 scanType = -1;
static const void* scanPed = nullptr;

// ---- weak stubs: already-reversed symbols ----
extern "C" __attribute__((weak)) bool stub_IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) bool stub_IsAlive(const void* ped) {
    isAliveCalls++;
    isAlivePed = ped;
    return stubAlive;
}

extern "C" /* strong recording shadow, batch12 */ void
stub_ScanForEntitiesInRange(void*, int32, const void*)
    asm("_ZN14CEntityScanner22ScanForEntitiesInRangeEiRK4CPed");
extern "C" /* strong recording shadow, batch12 */ void
stub_ScanForEntitiesInRange(void* self, int32 type,
                           const void* ped) {
    scanCalls++;
    scanThis = self;
    scanType = type;
    scanPed = ped;
}

static int failures = 0;
#define CHECK(cond)                                                  \
    do {                                                             \
        if (!(cond)) {                                               \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,       \
                        #cond);                                      \
            failures++;                                              \
        }                                                            \
    } while (0)

int main() {
    // Layout (also VALIDATE_* in the header).
    CHECK(sizeof(CPedScanner) == 0x98);
    CHECK(sizeof(CPedScanner) == sizeof(CEntityScanner));

    alignas(8) static uint8 fakePedBytes[0x10] = {};
    alignas(8) static uint8 fakeClosestBytes[0x10] = {};
    CPed* ped = reinterpret_cast<CPed*>(fakePedBytes);
    CPed* closest = reinterpret_cast<CPed*>(fakeClosestBytes);

    {
        alignas(CPedScanner) static uint8 scannerBytes[sizeof(CPedScanner)] = {};
        CPedScanner& scanner =
            *reinterpret_cast<CPedScanner*>(scannerBytes);
        // Member offsets, by address (vptr never asserted).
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

        // GetClosestPedInRange: plain +0x90 load, null and
        // non-null, through a const view.
        scanner.m_pClosestEntity = nullptr;
        const CPedScanner& constScanner = scanner;
        CHECK(constScanner.GetClosestPedInRange() == nullptr);
        scanner.m_pClosestEntity =
            reinterpret_cast<CEntity*>(closest);
        CHECK(constScanner.GetClosestPedInRange() == closest);
        scanner.m_pClosestEntity = nullptr;

        // Alive ped: exactly one base scan, PED_SCAN (1),
        // same this/ped.
        stubAlive = true;
        isAliveCalls = 0;
        scanCalls = 0;
        scanner.ScanForPedsInRange(*ped);
        CHECK(isAliveCalls == 1);
        CHECK(isAlivePed == ped);
        CHECK(scanCalls == 1);
        CHECK(scanThis == &scanner);
        CHECK(scanType == CEntityScanner::PED_SCAN);
        CHECK(scanType == 1);
        CHECK(scanPed == ped);

        // Dead ped: IsAlive still consulted, no scan.
        stubAlive = false;
        isAliveCalls = 0;
        scanCalls = 0;
        scanner.ScanForPedsInRange(*ped);
        CHECK(isAliveCalls == 1);
        CHECK(isAlivePed == ped);
        CHECK(scanCalls == 0);

        // Alive again after dead: scans resume (no state
        // latched by the dead call).
        stubAlive = true;
        scanCalls = 0;
        scanner.ScanForPedsInRange(*ped);
        CHECK(scanCalls == 1);
        CHECK(scanType == 1);
    }

    if (failures == 0)
        std::printf("test_ped_scanner: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
