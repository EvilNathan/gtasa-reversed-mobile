// Host tests for CInterestingEvents (reversed, NOT verified
// on device). Stubs for already-reversed symbols are weak
// (front, out-of-line) so real definitions win when linked;
// FindPlayerPed is not reversed yet, strong here. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs; rand()
// is the real libc one, seeded deterministically.
#include "../source/game/Peds/InterestingEvents.h"

#include "../source/game/Core/Camera.h" // CCamera/TheCamera
#include "../source/game/Core/World.h"  // CWorld, sectors

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
static bool Near(float a, float b) { return std::fabs(a - b) < 1e-4f; }

// ---- controllable stub state ----
static void* stubPlayer = nullptr;
static bool stubLOS = true;
static float stubLOSBlockX = 1e30f; // end.x that is blocked
static bool lastLOSBools[7] = {};
static int registerCalls = 0, cleanUpCalls = 0;
static void* lastRegisterSelf = nullptr;
static void** lastRegisterRef = nullptr;
static int clearScanCodeCalls = 0;

// ---- weak globals: defined by reversed TUs ----
extern "C" __attribute__((weak)) uint32 stubTimeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;
extern "C" __attribute__((weak)) uint32 stubFrameCounter
    asm("_ZN6CTimer14m_FrameCounterE") = 0;
extern "C" __attribute__((weak)) alignas(8) char
    stubCameraStorage[sizeof(CCamera)] asm("TheCamera") = {};
static CCamera& Cam() {
    return *reinterpret_cast<CCamera*>(stubCameraStorage);
}
extern "C" __attribute__((weak)) CRepeatSector
    stubRepeatSectors[256] asm("_ZN6CWorld17ms_aRepeatSectorsE") = {};
extern "C" __attribute__((weak)) uint16 stubScanCode
    asm("_ZN6CWorld19ms_nCurrentScanCodeE") = 0;

// ---- weak stubs: already-reversed symbols ----
extern "C" __attribute__((weak)) bool stub_LOS(
    const CVector&, const CVector&, bool, bool, bool, bool, bool,
    bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
extern "C" __attribute__((weak)) bool stub_LOS(
    const CVector&, const CVector& end, bool b, bool v, bool p,
    bool o, bool d, bool see, bool shoot) {
    lastLOSBools[0] = b; lastLOSBools[1] = v; lastLOSBools[2] = p;
    lastLOSBools[3] = o; lastLOSBools[4] = d;
    lastLOSBools[5] = see; lastLOSBools[6] = shoot;
    return stubLOS && end.x != stubLOSBlockX;
}
extern "C" __attribute__((weak)) void stub_ClearScanCodes()
    asm("_ZN6CWorld14ClearScanCodesEv");
extern "C" __attribute__((weak)) void stub_ClearScanCodes() {
    clearScanCodeCalls++;
}
extern "C" __attribute__((weak)) void stub_Register(void*, void**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void stub_Register(void* self,
                                                    void** ref) {
    registerCalls++;
    lastRegisterSelf = self;
    lastRegisterRef = ref;
}
extern "C" __attribute__((weak)) void stub_CleanUp(void*, void**)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void stub_CleanUp(void*, void**) {
    cleanUpCalls++;
}
// Mirrors the reversed CVector::NormaliseAndMag, zero quirk
// included (x=1, returns 1).
__attribute__((weak)) float CVector::NormaliseAndMag() {
    const float magSq = y * y + x * x + z * z;
    if (magSq <= 0.0f) {
        x = 1.0f;
        return 1.0f;
    }
    const float invMag = 1.0f / std::sqrt(magSq);
    x *= invMag;
    y *= invMag;
    z *= invMag;
    return 1.0f / invMag;
}

// ---- strong stub: not reversed yet ----
CPed* FindPlayerPed(int32) {
    return reinterpret_cast<CPed*>(stubPlayer);
}

// ---- fake entities: raw storage, fields by offset ----
struct FakeEntity {
    alignas(8) uint8 bytes[0x800] = {};
    CEntity* Ent() { return reinterpret_cast<CEntity*>(bytes); }
    template <typename T> T& At(uintptr_t off) {
        return *reinterpret_cast<T*>(bytes + off);
    }
    void SetPos(float x, float y, float z) {
        At<CVector>(0x8) = CVector(x, y, z); // m_transform
        At<void*>(0x18) = nullptr;            // m_pMat
    }
};
static FakeEntity player, entA, entB, entC;

static void ResetWorld() {
    stubTimeMs = 100000;
    stubFrameCounter = 10;
    stubLOS = true;
    stubLOSBlockX = 1e30f;
    registerCalls = cleanUpCalls = clearScanCodeCalls = 0;
    std::memset(stubRepeatSectors, 0, sizeof(stubRepeatSectors));
    stubScanCode = 0;
    Cam().ActiveCam = 0;
    Cam().Cams[0].Source = CVector(0, 0, 0);
    player = FakeEntity{};
    player.SetPos(10, 0, 0);
    stubPlayer = player.Ent();
    entA = FakeEntity{}; entA.SetPos(40, 0, 0);
    entB = FakeEntity{}; entB.SetPos(40, 0, 0);
    entC = FakeEntity{}; entC.SetPos(40, 0, 0);
}
static void ResetGlobal() {
    g_InterestingEvents.~CInterestingEvents();
    new (&g_InterestingEvents) CInterestingEvents();
    registerCalls = cleanUpCalls = 0;
}
// Active instance whose frame is current, scan origin at the
// origin, view +X: Add gates then depend only on the entity.
static void ArmAdd(CInterestingEvents& ev) {
    ev.m_bIsActive = 1;
    ev.m_iCurrentFrameCounter = stubFrameCounter;
    ev.m_ScanOrigin = CVector(0, 0, 0);
    ev.m_ViewVec = CVector(1, 0, 0);
    ev.m_fEventRadius = 30.0f;
}

static void TestCtorDtor() {
    ResetWorld();
    alignas(8) uint8 storage[sizeof(CInterestingEvents)];
    std::memset(storage, 0xAA, sizeof(storage));
    storage[0x14C] = 0xF0;
    auto* ev = new (storage) CInterestingEvents();
    // Upper flag nibble preserved, bits 1..3 set, inactive.
    CHECK(storage[0x14C] == 0xFE);
    CHECK(ev->m_bIsActive == 0);
    CHECK(ev->m_bIgnoreEventsBehindPlayer == 1);
    CHECK(ev->m_bWaitForEventDurationToComplete == 1);
    CHECK(ev->m_bUseTimeDelayBeforeAddingSimilarEvent == 1);
    CHECK(ev->m_iLookingAtEvent == -1);
    CHECK(ev->m_iLastScanTime == 0);
    CHECK(Near(ev->m_fEventRadius, 30.0f));
    CHECK(ev->m_iCurrentFrameCounter == stubFrameCounter - 1);
    // ScanOrigin/ViewVec untouched by the ctor (0xAA fill).
    CHECK(reinterpret_cast<uint8*>(ev)[0x15C] == 0xAA);
    CHECK(reinterpret_cast<uint8*>(ev)[0x168] == 0xAA);
    static const uint8 kPrio[29] = {
        5, 1, 1, 1, 2, 2, 2, 2, 4, 4, 5, 6, 6, 6, 5,
        9, 9, 8, 7, 6, 7, 8, 9, 9, 9, 9, 9, 10, 10};
    static const uint16 kDur[29] = {
        2000, 5000, 5000, 5000, 3000, 3000, 3000, 3000, 3000,
        3000, 6000, 6000, 8000, 5000, 6000, 6000, 6000, 6000,
        6000, 5000, 6000, 8000, 5000, 6000, 6000, 6000, 8000,
        4000, 4000};
    CHECK(std::memcmp(ev->m_EventPriorities, kPrio, 29) == 0);
    CHECK(std::memcmp(ev->m_EventDurations, kDur,
                      sizeof(kDur)) == 0);
    for (int i = 0; i < 29; i++)
        CHECK(ev->m_NextTimeToAcceptEvents[i] == 0);
    for (auto& e : ev->m_Events)
        CHECK(e.m_eType == 0 && e.m_iStartTime == 0 &&
              e.m_pEntity == nullptr);
    CHECK(CInterestingEvents::ms_iScanFrequency == 500);

    ev->m_Events[0].m_pEntity = entA.Ent();
    ev->m_Events[7].m_pEntity = entB.Ent();
    ev->~CInterestingEvents();
    CHECK(cleanUpCalls == 2);
    CHECK(ev->m_Events[0].m_pEntity == nullptr);
    CHECK(ev->m_Events[7].m_pEntity == nullptr);
}

static void TestAddGates() {
    ResetWorld();
    CInterestingEvents ev;
    ev.Add(CInterestingEvents::ECopNearby, entA.Ent());
    CHECK(ev.m_Events[0].m_pEntity == nullptr); // inactive
    ev.m_bIsActive = 1;
    ev.Add(CInterestingEvents::ECopNearby, nullptr);
    CHECK(ev.m_Events[0].m_pEntity == nullptr);

    // Frame refresh: cam (0,0,0), player (10,0,0) -> view +X,
    // scan origin player + 30*view. Z is ignored by the
    // distance gate.
    entA.SetPos(40, 0, 100);
    ev.Add(CInterestingEvents::ECopNearby, entA.Ent());
    CHECK(Near(ev.m_ViewVec.x, 1) && Near(ev.m_ViewVec.y, 0));
    CHECK(Near(ev.m_ScanOrigin.x, 40) &&
          Near(ev.m_ScanOrigin.y, 0) &&
          Near(ev.m_ScanOrigin.z, 0));
    CHECK(ev.m_Events[0].m_pEntity == entA.Ent());
    CHECK(ev.m_Events[0].m_eType ==
          CInterestingEvents::ECopNearby);
    CHECK(ev.m_Events[0].m_iStartTime == stubTimeMs);
    CHECK(registerCalls == 1);
    CHECK(lastRegisterSelf == entA.Ent());
    CHECK(lastRegisterRef ==
          reinterpret_cast<void**>(&ev.m_Events[0].m_pEntity));
    // Next-accept = now + duration/2 (use-delay on).
    CHECK(ev.m_NextTimeToAcceptEvents[CInterestingEvents::
                                          ECopNearby] ==
          stubTimeMs + 1500);
    // LOS bools: buildings + seeThrough only.
    CHECK(lastLOSBools[0] && !lastLOSBools[1] &&
          !lastLOSBools[2] && !lastLOSBools[3] &&
          !lastLOSBools[4] && lastLOSBools[5] &&
          !lastLOSBools[6]);

    // Distance boundary + behind-player + LOS, frame current.
    ArmAdd(ev);
    entB.SetPos(31, 0, 0);
    ev.Add(CInterestingEvents::EGangMemberNearby, entB.Ent());
    CHECK(ev.m_Events[1].m_pEntity == nullptr); // too far
    entB.SetPos(-5, 0, 0);
    ev.Add(CInterestingEvents::EGangMemberNearby, entB.Ent());
    CHECK(ev.m_Events[1].m_pEntity == nullptr); // behind
    ev.m_bIgnoreEventsBehindPlayer = 0;
    stubLOS = false;
    ev.Add(CInterestingEvents::EGangMemberNearby, entB.Ent());
    CHECK(ev.m_Events[1].m_pEntity == nullptr); // no LOS
    stubLOS = true;
    // Protect slot 0 with a high priority so the new event
    // lands in the first empty slot instead of replacing it.
    ev.m_Events[0].m_eType = CInterestingEvents::EPedGotKilled;
    ev.Add(CInterestingEvents::EGangMemberNearby, entB.Ent());
    CHECK(ev.m_Events[1].m_pEntity == entB.Ent());
    // Use-delay off: next-accept is exactly now.
    ev.m_bUseTimeDelayBeforeAddingSimilarEvent = 0;
    entC.SetPos(30, 0, 0); // boundary: not > radius
    ev.Add(CInterestingEvents::EProzzyNearby, entC.Ent());
    // Equal priority (2) replaces the gang slot.
    CHECK(ev.m_Events[1].m_pEntity == entC.Ent());
    CHECK(ev.m_NextTimeToAcceptEvents[CInterestingEvents::
                                          EProzzyNearby] ==
          stubTimeMs);
}

static void TestAddZeroView() {
    ResetWorld();
    player.SetPos(0, 0, 5); // same XY as camera
    CInterestingEvents ev;
    ev.m_bIsActive = 1;
    entA.SetPos(30, 0, 5);
    ev.Add(CInterestingEvents::ECopNearby, entA.Ent());
    // NormaliseAndMag zero quirk: view becomes (1,0,0), the
    // matrix-up fallback never runs.
    CHECK(Near(ev.m_ViewVec.x, 1) && Near(ev.m_ViewVec.y, 0) &&
          Near(ev.m_ViewVec.z, 0));
    CHECK(Near(ev.m_ScanOrigin.x, 30) &&
          Near(ev.m_ScanOrigin.z, 5));
    CHECK(ev.m_Events[0].m_pEntity == entA.Ent());
}

static void FillSlots(CInterestingEvents& ev, uint32 type,
                      uint32 start) {
    for (auto& e : ev.m_Events) {
        e.m_eType = type;
        e.m_iStartTime = start;
        e.m_pEntity = entB.Ent();
    }
}

static void TestAddSlots() {
    ResetWorld();
    CInterestingEvents ev;
    ArmAdd(ev);
    entA.SetPos(10, 0, 0);
    // All slots active with higher priority, next-accept in
    // the past: a lower-priority event replaces nothing.
    FillSlots(ev, CInterestingEvents::EPedGotKilled, stubTimeMs);
    ev.m_iLookingAtEvent = -1;
    ev.Add(CInterestingEvents::EPedsChatting, entA.Ent());
    CHECK(cleanUpCalls == 0);
    for (auto& e : ev.m_Events)
        CHECK(e.m_pEntity == entB.Ent());
    // Equal priority replaces the first slot.
    ev.Add(CInterestingEvents::EPedGotKilled, entA.Ent());
    CHECK(ev.m_Events[0].m_pEntity == entA.Ent());
    CHECK(cleanUpCalls == 1);

    // Expired slot is replaced even by lower priority, but
    // not while now <= next-accept for the new type.
    FillSlots(ev, CInterestingEvents::EPedGotKilled,
              stubTimeMs - 100000);
    ev.m_NextTimeToAcceptEvents[CInterestingEvents::
                                    EPedsChatting] = stubTimeMs;
    ev.Add(CInterestingEvents::EPedsChatting, entA.Ent());
    CHECK(ev.m_Events[0].m_pEntity == entB.Ent());
    ev.m_NextTimeToAcceptEvents[CInterestingEvents::
                                    EPedsChatting] =
        stubTimeMs - 1;
    ev.Add(CInterestingEvents::EPedsChatting, entA.Ent());
    CHECK(ev.m_Events[0].m_pEntity == entA.Ent());

    // The looked-at slot is protected even when expired.
    FillSlots(ev, CInterestingEvents::EPedGotKilled, stubTimeMs);
    ev.m_Events[0].m_iStartTime = stubTimeMs - 100000;
    ev.m_iLookingAtEvent = 0;
    ev.m_NextTimeToAcceptEvents[CInterestingEvents::
                                    EPedsChatting] = 0;
    ev.Add(CInterestingEvents::EPedsChatting, entA.Ent());
    CHECK(ev.m_Events[0].m_pEntity == entB.Ent());

    // Empty and ENone slots fill regardless of next-accept.
    FillSlots(ev, CInterestingEvents::EPedGotKilled, stubTimeMs);
    ev.m_iLookingAtEvent = -1;
    ev.m_Events[3].m_pEntity = nullptr;
    ev.m_NextTimeToAcceptEvents[CInterestingEvents::
                                    EPedsChatting] =
        stubTimeMs + 100000;
    ev.Add(CInterestingEvents::EPedsChatting, entA.Ent());
    CHECK(ev.m_Events[3].m_pEntity == entA.Ent());
    FillSlots(ev, CInterestingEvents::EPedGotKilled, stubTimeMs);
    ev.m_Events[5].m_eType = CInterestingEvents::ENone;
    ev.Add(CInterestingEvents::EPedsChatting, entA.Ent());
    CHECK(ev.m_Events[5].m_pEntity == entA.Ent());
}

static unsigned FindSeed(bool rollSucceeds) {
    for (unsigned seed = 1; seed < 1000000; seed++) {
        std::srand(seed);
        if (((std::rand() & 0xFF80) <= 0x7F) == rollSucceeds)
            return seed;
    }
    return 0;
}

static void TestGet() {
    ResetWorld();
    CInterestingEvents ev;
    CHECK(ev.GetInterestingEvent() == nullptr);
    CHECK(ev.m_iLookingAtEvent == -1);

    ev.m_Events[1] = {CInterestingEvents::EPedsChatting,
                      stubTimeMs, entA.Ent()}; // prio 1
    ev.m_Events[4] = {CInterestingEvents::EPedGotKilled,
                      stubTimeMs, entB.Ent()}; // prio 10
    const TInterestingEvent* got = ev.GetInterestingEvent();
    CHECK(got == &ev.m_Events[4]);
    CHECK(ev.m_iLookingAtEvent == 4);
    // Wait-for-duration: current event wins over a new
    // higher-priority one while unexpired.
    ev.m_Events[0] = {CInterestingEvents::EExplosion,
                      stubTimeMs, entC.Ent()}; // prio 10
    ev.m_EventPriorities[CInterestingEvents::EExplosion] = 99;
    got = ev.GetInterestingEvent();
    CHECK(got == &ev.m_Events[4]);
    ev.m_bWaitForEventDurationToComplete = 0;
    got = ev.GetInterestingEvent();
    CHECK(got == &ev.m_Events[0]);
    // Expiry boundary: now == start + duration is expired.
    ev.m_bWaitForEventDurationToComplete = 1;
    ev.m_Events[0].m_iStartTime =
        stubTimeMs -
        ev.m_EventDurations[CInterestingEvents::EExplosion];
    ev.m_Events[4].m_iStartTime =
        stubTimeMs -
        ev.m_EventDurations[CInterestingEvents::EPedGotKilled];
    ev.m_Events[1].m_iStartTime =
        stubTimeMs -
        ev.m_EventDurations[CInterestingEvents::EPedsChatting] +
        1;
    got = ev.GetInterestingEvent();
    CHECK(got == &ev.m_Events[1]);

    // Rand tie-break: equal priority replaces only on a
    // successful roll; a successful roll even lets a lower
    // priority replace a higher one (quirk).
    CInterestingEvents ev2;
    ev2.m_bWaitForEventDurationToComplete = 0;
    ev2.m_Events[0] = {CInterestingEvents::EPedGotKilled,
                       stubTimeMs, entA.Ent()}; // prio 10
    ev2.m_Events[1] = {CInterestingEvents::EPedsChatting,
                       stubTimeMs, entB.Ent()}; // prio 1
    std::srand(FindSeed(false));
    CHECK(ev2.GetInterestingEvent() == &ev2.m_Events[0]);
    std::srand(FindSeed(true));
    CHECK(ev2.GetInterestingEvent() == &ev2.m_Events[1]);
    CHECK(ev2.m_iLookingAtEvent == 1);
}

static void TestInvalidate() {
    ResetWorld();
    CInterestingEvents ev;
    ev.m_Events[2] = {CInterestingEvents::ECopNearby, 12345,
                      entA.Ent()};
    ev.m_Events[3] = {CInterestingEvents::ECopNearby, 12345,
                      entB.Ent()};
    ev.m_iLookingAtEvent = 2;
    TInterestingEvent foreign{CInterestingEvents::ECopNearby, 1,
                              entC.Ent()};
    ev.InvalidateEvent(&foreign);
    CHECK(cleanUpCalls == 0);
    CHECK(ev.m_Events[2].m_pEntity == entA.Ent());
    ev.InvalidateEvent(&ev.m_Events[2]);
    CHECK(cleanUpCalls == 1);
    CHECK(ev.m_Events[2].m_pEntity == nullptr);
    CHECK(ev.m_Events[2].m_iStartTime == 0);
    // m_eType is not cleared (quirk).
    CHECK(ev.m_Events[2].m_eType ==
          CInterestingEvents::ECopNearby);
    CHECK(ev.m_iLookingAtEvent == -1);
    ev.m_iLookingAtEvent = 3;
    ev.InvalidateEvent(&ev.m_Events[2]); // already empty
    CHECK(ev.m_iLookingAtEvent == 3);

    // Non-visible: only the blocked entity is dropped.
    entA.SetPos(111, 0, 0);
    entB.SetPos(222, 0, 0);
    ev.m_Events[2] = {CInterestingEvents::ECopNearby, 999,
                      entA.Ent()};
    ev.m_Events[3] = {CInterestingEvents::ECopNearby, 999,
                      entB.Ent()};
    ev.m_iLookingAtEvent = 2;
    stubLOSBlockX = 111.0f;
    ev.InvalidateNonVisibleEvents();
    CHECK(ev.m_Events[2].m_pEntity == nullptr);
    CHECK(ev.m_Events[2].m_iStartTime == 0);
    CHECK(ev.m_Events[3].m_pEntity == entB.Ent());
    CHECK(ev.m_iLookingAtEvent == -1);
}

static void TestScan() {
    ResetWorld();
    ResetGlobal();
    CInterestingEvents ev; // `this`: timing/origin only
    // Inactive global: no scan even when `this` is active.
    ev.m_bIsActive = 1;
    ev.m_iLastScanTime = 0;
    ev.ScanForNearbyEntities();
    CHECK(ev.m_iLastScanTime == 0);
    // Timing gate: < 500 ms since last scan.
    g_InterestingEvents.m_bIsActive = 1;
    ev.m_iLastScanTime = stubTimeMs - 499;
    ev.ScanForNearbyEntities();
    CHECK(ev.m_iLastScanTime == stubTimeMs - 499);
    CHECK(stubScanCode == 0);

    // Player (10,0,0), cam origin: scan origin (40,0,0),
    // x sectors 60..61, y sectors 59..60; repeat indices
    // (x&15)|((y&15)<<4). Put everything in one sector.
    static FakeEntity cop, gang, dead, prozzy, criminal, other,
        inVeh, vehTarget, madVeh, noDriver, sub6, flagged;
    auto setupPed = [](FakeEntity& f, int32 pedType) {
        f = FakeEntity{};
        f.SetPos(40, 0, 0);
        f.At<int32>(0x720) = pedType;
    };
    setupPed(cop, 6);
    setupPed(gang, 10);
    setupPed(dead, 6);
    dead.At<int32>(0x54C) = 55;
    setupPed(prozzy, 22);
    setupPed(criminal, 20);
    setupPed(other, 3);
    setupPed(inVeh, 6);
    vehTarget = FakeEntity{};
    vehTarget.SetPos(40, 0, 0);
    inVeh.At<uint8>(0x585) = 1;
    inVeh.At<void*>(0x708) = vehTarget.Ent();
    auto setupVeh = [](FakeEntity& f, uint8 subtype,
                       bool driver) {
        f = FakeEntity{};
        f.SetPos(40, 0, 0);
        f.At<uint8>(0x4E9) = subtype;
        f.At<void*>(0x5A0) =
            driver ? static_cast<void*>(&f) : nullptr;
    };
    setupVeh(madVeh, 1, true);
    setupVeh(noDriver, 1, false);
    setupVeh(sub6, 6, true);
    setupVeh(flagged, 1, true);
    flagged.At<uint8>(0x67) = 0x20;

    CPtrNode pedNodes[7], vehNodes[4];
    FakeEntity* peds[7] = {&cop, &gang, &dead, &prozzy,
                           &criminal, &other, &inVeh};
    for (int i = 0; i < 7; i++) {
        pedNodes[i].m_pVoid = peds[i]->Ent();
        pedNodes[i].m_pNext = i < 6 ? &pedNodes[i + 1] : nullptr;
    }
    FakeEntity* vehs[4] = {&madVeh, &noDriver, &sub6, &flagged};
    for (int i = 0; i < 4; i++) {
        vehNodes[i].m_pVoid = vehs[i]->Ent();
        vehNodes[i].m_pNext = i < 3 ? &vehNodes[i + 1] : nullptr;
    }
    const int sectorIdx = (60 & 15) | ((59 & 15) << 4);
    stubRepeatSectors[sectorIdx].m_ptrListArray[1].m_pHead =
        &pedNodes[0];
    stubRepeatSectors[sectorIdx].m_ptrListArray[0].m_pHead =
        &vehNodes[0];
    // Same cop again in the next sector: scan code dedupes.
    CPtrNode dupNode{cop.Ent(), nullptr};
    stubRepeatSectors[(61 & 15) | ((59 & 15) << 4)]
        .m_ptrListArray[1]
        .m_pHead = &dupNode;

    stubScanCode = 0xFFFF; // wrap: ClearScanCodes + code 1
    ev.m_iLastScanTime = stubTimeMs - 500;
    ev.ScanForNearbyEntities();
    CHECK(clearScanCodeCalls == 1);
    CHECK(stubScanCode == 1);
    CHECK(player.At<uint16>(0x48) == 1);
    CHECK(ev.m_iLastScanTime == stubTimeMs);
    CHECK(Near(ev.m_ScanOrigin.x, 40));
    // Events landed on the global, not on `this`.
    for (auto& e : ev.m_Events)
        CHECK(e.m_pEntity == nullptr);
    auto& g = g_InterestingEvents;
    // All four ped types share priority 2, so each Add
    // replaces slot 0 (equal priority, next-accept still 0
    // for the new type); the in-vehicle cop is blocked from
    // slot 0 by the cop next-accept time and fills slot 1,
    // targeting its vehicle; the mad driver (priority 5)
    // then replaces slot 0. Dead/other/no-driver/subtype-6/
    // flagged entities never register: 6 registers, 4
    // cleanups.
    CHECK(registerCalls == 6);
    CHECK(cleanUpCalls == 4);
    CHECK(g.m_Events[0].m_eType ==
              CInterestingEvents::EMadDriver &&
          g.m_Events[0].m_pEntity == madVeh.Ent());
    CHECK(g.m_Events[1].m_eType ==
              CInterestingEvents::ECopNearby &&
          g.m_Events[1].m_pEntity == vehTarget.Ent());
    CHECK(g.m_Events[2].m_pEntity == nullptr);
    CHECK(cop.At<uint16>(0x48) == 1);
    CHECK(madVeh.At<uint16>(0x48) == 1);
    ResetGlobal();
}

int main() {
    TestCtorDtor();
    TestAddGates();
    TestAddZeroView();
    TestAddSlots();
    TestGet();
    TestInvalidate();
    TestScan();
    if (failures == 0)
        std::printf("test_interesting_events: OK\n");
    return failures ? 1 : 0;
}
