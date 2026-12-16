// Host tests for CSexyPedScanner (reversed, NOT verified on
// device). Stubs for already-reversed symbols are weak
// (front, out-of-line) so real definitions win when linked.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs, and no
// vptr is ever asserted.
#undef NDEBUG
#include "../source/game/Peds/SexyPedScanner.h"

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
static int interestingCalls = 0;
static int32 lastInterestingType = -1;
static void* lastInterestingEntity = nullptr;
static void* lastInterestingThis = nullptr;
static bool stubLos = true;
static float losBlockedEndX = 1.0e30f; // block LOS to this end.x
static int losCalls = 0;
static bool lastLosBools[7] = {};
static float lastLosStart[3] = {};
static float lastLosEnd[3] = {};
static int eventCtorCalls = 0;
static int eventDtorCalls = 0;
static void* lastEventPed = nullptr;
static int groupAddCalls = 0;
static void* lastGroupThis = nullptr;
static void* lastGroupEvent = nullptr;
static bool lastGroupPersistent = true;

// ---- weak globals: defined by reversed TUs ----
extern "C" __attribute__((weak)) uint32 stubTime
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
uint32 stubTime = 0;
extern "C" __attribute__((weak)) unsigned char
    stubInterestingEvents[0x178] asm("g_InterestingEvents");
unsigned char stubInterestingEvents[0x178] = {};

// ---- weak stubs: already-reversed symbols ----
extern "C" __attribute__((weak)) void stub_InterestingAdd(
    void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
extern "C" __attribute__((weak)) void stub_InterestingAdd(
    void* self, int32 type, void* entity) {
    interestingCalls++;
    lastInterestingThis = self;
    lastInterestingType = type;
    lastInterestingEntity = entity;
}
extern "C" __attribute__((weak)) bool stub_Los(
    const float* start, const float* end, bool b0, bool b1, bool b2,
    bool b3, bool b4, bool b5, bool b6)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
extern "C" __attribute__((weak)) bool stub_Los(
    const float* start, const float* end, bool b0, bool b1, bool b2,
    bool b3, bool b4, bool b5, bool b6) {
    losCalls++;
    std::memcpy(lastLosStart, start, sizeof(lastLosStart));
    std::memcpy(lastLosEnd, end, sizeof(lastLosEnd));
    lastLosBools[0] = b0;
    lastLosBools[1] = b1;
    lastLosBools[2] = b2;
    lastLosBools[3] = b3;
    lastLosBools[4] = b4;
    lastLosBools[5] = b5;
    lastLosBools[6] = b6;
    return stubLos && end[0] != losBlockedEndX;
}
extern "C" __attribute__((weak)) void stub_EventCtor(void*,
                                                      void* ped)
    asm("_ZN13CEventSexyPedC1EP4CPed");
extern "C" __attribute__((weak)) void stub_EventCtor(void*,
                                                      void* ped) {
    eventCtorCalls++;
    lastEventPed = ped;
}
extern "C" __attribute__((weak)) void stub_EventDtor(void*)
    asm("_ZN13CEventSexyPedD1Ev");
extern "C" __attribute__((weak)) void stub_EventDtor(void*) {
    eventDtorCalls++;
}
extern "C" __attribute__((weak)) void* stub_GroupAdd(void* self,
                                                       void* event,
                                                       bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
extern "C" __attribute__((weak)) void* stub_GroupAdd(
    void* self, void* event, bool persistent) {
    groupAddCalls++;
    lastGroupThis = self;
    lastGroupEvent = event;
    lastGroupPersistent = persistent;
    return nullptr;
}

// ---- fake ped ----
struct FakePed {
    alignas(16) unsigned char buf[0x800] = {};
    alignas(16) float matrix[16] = {};
    alignas(16) unsigned char stats[0x40] = {};
    alignas(16) unsigned char intelligence[0x200] = {};
    unsigned char playerData[8] = {};

    FakePed() {
        Put<void*>(0x18, matrix);
        Put<void*>(0x538, intelligence);
        Put<void*>(0x728, stats);
        // Forward = +X (matrix+0x10), position at matrix+0x30.
        matrix[4] = 1.0f;
        SetType(5); // PEDTYPE_CIVFEMALE
        SetSexiness(50);
    }
    template <typename T>
    void Put(std::size_t off, T v) {
        std::memcpy(buf + off, &v, sizeof(T));
    }
    void SetPos(float x, float y, float z) {
        matrix[12] = x;
        matrix[13] = y;
        matrix[14] = z;
        // Placement position deliberately different: matrix wins.
        float placement[3] = {x + 1000.0f, y, z};
        std::memcpy(buf + 0x8, placement, sizeof(placement));
    }
    void SetPlacementPos(float x, float y, float z) {
        Put<void*>(0x18, nullptr);
        float placement[3] = {x, y, z};
        std::memcpy(buf + 0x8, placement, sizeof(placement));
    }
    void SetCreatedBy(uint8 v) { buf[0x548] = v; }
    void SetInVehicle(bool v) { buf[0x585] = v ? 1 : 0; }
    void SetType(int32 v) { Put<int32>(0x720, v); }
    void SetSexiness(int8 v) { stats[0x27] = static_cast<uint8>(v); }
    void SetPlayer(bool v) {
        Put<void*>(0x540, v ? static_cast<void*>(playerData)
                             : nullptr);
    }
    CPed& Ped() { return *reinterpret_cast<CPed*>(buf); }
    CEntity* Entity() { return reinterpret_cast<CEntity*>(buf); }
};

static void ResetStubs() {
    interestingCalls = 0;
    lastInterestingType = -1;
    lastInterestingEntity = nullptr;
    lastInterestingThis = nullptr;
    stubLos = true;
    losBlockedEndX = 1.0e30f;
    losCalls = 0;
    eventCtorCalls = 0;
    eventDtorCalls = 0;
    lastEventPed = nullptr;
    groupAddCalls = 0;
    lastGroupThis = nullptr;
    lastGroupEvent = nullptr;
    lastGroupPersistent = true;
}

static CSexyPedScanner ExpiredScanner() {
    CSexyPedScanner s{};
    s.m_timer.m_iStartTime = 0;
    s.m_timer.m_iDuration = 500;
    s.m_timer.m_bIsActive = 1;
    s.m_timer.m_bIsStopped = 0;
    stubTime = 1000;
    return s;
}

int main() {
    // IsScanPermitted truth table.
    {
        CSexyPedScanner s{};
        FakePed ped;
        ped.SetCreatedBy(2);
        ped.SetInVehicle(true);
        CHECK(s.IsScanPermitted(ped.Ped())); // mission: always
        ped.SetCreatedBy(1);
        CHECK(!s.IsScanPermitted(ped.Ped())); // in vehicle
        ped.SetInVehicle(false);
        CHECK(s.IsScanPermitted(ped.Ped()));
        ped.SetCreatedBy(0);
        ped.SetInVehicle(true);
        CHECK(!s.IsScanPermitted(ped.Ped()));
    }

    // Inactive timer: starts with 500, no scan this call.
    {
        ResetStubs();
        stubTime = 7000;
        CSexyPedScanner s{};
        FakePed ped, other;
        ped.SetSexiness(10);
        other.SetPos(10, 0, 0);
        CEntity* ents[] = {other.Entity()};
        s.ScanForSexyPedEvents(ped.Ped(), ents, 1);
        CHECK(s.m_timer.m_bIsActive == 1);
        CHECK(s.m_timer.m_iStartTime == 7000);
        CHECK(s.m_timer.m_iDuration == 500);
        CHECK(eventCtorCalls == 0 && losCalls == 0);
    }

    // Active, not expired: untouched, no scan.
    {
        ResetStubs();
        stubTime = 1000;
        CSexyPedScanner s{};
        s.m_timer.m_iStartTime = 900;
        s.m_timer.m_iDuration = 500;
        s.m_timer.m_bIsActive = 1;
        FakePed ped, other;
        ped.SetSexiness(10);
        other.SetPos(10, 0, 0);
        CEntity* ents[] = {other.Entity()};
        s.ScanForSexyPedEvents(ped.Ped(), ents, 1);
        CHECK(s.m_timer.m_iStartTime == 900);
        CHECK(s.m_timer.m_iDuration == 500);
        CHECK(eventCtorCalls == 0);
    }

    // Stopped: start restarts, duration kept, scan skipped
    // until the (kept) duration passes.
    {
        ResetStubs();
        stubTime = 1000;
        CSexyPedScanner s{};
        s.m_timer.m_iStartTime = 0;
        s.m_timer.m_iDuration = 5000;
        s.m_timer.m_bIsActive = 1;
        s.m_timer.m_bIsStopped = 1;
        FakePed ped, other;
        ped.SetSexiness(10);
        other.SetPos(10, 0, 0);
        CEntity* ents[] = {other.Entity()};
        s.ScanForSexyPedEvents(ped.Ped(), ents, 1);
        CHECK(s.m_timer.m_bIsStopped == 0);
        CHECK(s.m_timer.m_iStartTime == 1000);
        CHECK(s.m_timer.m_iDuration == 5000);
        CHECK(eventCtorCalls == 0);
    }

    // Expired but not permitted / no entities: the 500 ms
    // restart is still consumed (quirk).
    {
        ResetStubs();
        FakePed ped;
        ped.SetCreatedBy(1);
        ped.SetInVehicle(true);
        CSexyPedScanner s = ExpiredScanner();
        s.ScanForSexyPedEvents(ped.Ped(), nullptr, 0);
        CHECK(s.m_timer.m_iStartTime == 1000);
        CHECK(s.m_timer.m_iDuration == 500);
        CHECK(eventCtorCalls == 0);

        ped.SetInVehicle(false);
        s = ExpiredScanner();
        s.ScanForSexyPedEvents(ped.Ped(), nullptr, -3);
        CHECK(s.m_timer.m_iDuration == 500);
        CHECK(eventCtorCalls == 0);
    }

    // Happy path: nearest wins, event queued on
    // intelligence+0xC8 non-persistent, latency 3000, LOS
    // bool order buildings+dummies, matrix position used.
    {
        ResetStubs();
        FakePed ped, far, near;
        ped.SetSexiness(10);
        ped.SetPos(0, 0, 0);
        far.SetPos(50, 0, 0);
        near.SetPos(10, 0, 0);
        CEntity* ents[] = {far.Entity(), near.Entity()};
        CSexyPedScanner s = ExpiredScanner();
        s.ScanForSexyPedEvents(ped.Ped(), ents, 2);
        CHECK(eventCtorCalls == 1 && eventDtorCalls == 1);
        CHECK(lastEventPed == near.buf);
        CHECK(groupAddCalls == 1);
        CHECK(lastGroupThis == ped.intelligence + 0xC8);
        CHECK(lastGroupEvent != nullptr);
        CHECK(!lastGroupPersistent);
        CHECK(s.m_timer.m_iStartTime == 1000);
        CHECK(s.m_timer.m_iDuration == 3000);
        CHECK(s.m_timer.m_bIsActive == 1);
        CHECK(interestingCalls == 0); // not a player ped
        CHECK(lastLosStart[0] == 0.0f); // matrix pos, not +1000
        CHECK(lastLosBools[0] && !lastLosBools[1] &&
              !lastLosBools[2] && !lastLosBools[3] &&
              lastLosBools[4] && !lastLosBools[5] &&
              !lastLosBools[6]);
    }

    // Equal distance does not replace the first best; a
    // farther candidate after the best is still fed to
    // interesting events for a player ped (quirk), as are
    // behind / LOS-blocked candidates inside the gate.
    {
        ResetStubs();
        FakePed ped, first, equal, farther, behind, blocked, side;
        ped.SetSexiness(10);
        ped.SetPlayer(true);
        ped.SetPos(0, 0, 0);
        first.SetPos(10, 0, 0);
        equal.SetPos(0, 10, 0); // same distSq: does not replace
        farther.SetPos(20, 0, 0);
        behind.SetPos(-5, 0, 0);
        blocked.SetPos(5, 0, 0);
        side.SetPos(0, 5, 0); // nearer, but dot == 0
        losBlockedEndX = 5.0f;
        CEntity* ents[] = {first.Entity(), equal.Entity(),
                           farther.Entity(), behind.Entity(),
                           blocked.Entity(), side.Entity()};
        CSexyPedScanner s = ExpiredScanner();
        s.ScanForSexyPedEvents(ped.Ped(), ents, 6);
        CHECK(lastEventPed == first.buf);
        CHECK(interestingCalls == 6);
        CHECK(lastInterestingType == 9); // ESexyPed
        CHECK(lastInterestingThis == stubInterestingEvents);
        CHECK(lastInterestingEntity == side.buf);
        CHECK(s.m_timer.m_iDuration == 3000);
    }

    // Filters: null, wrong type, sexiness not strictly
    // greater (signed), in vehicle, distSq >= 10000 exactly.
    // None reaches interesting events or LOS.
    {
        ResetStubs();
        FakePed ped, wrongType, equalSex, lessSex, inVeh, atGate;
        ped.SetSexiness(-10);
        ped.SetPlayer(true);
        ped.SetPos(0, 0, 0);
        wrongType.SetType(4); // PEDTYPE_CIVMALE
        wrongType.SetPos(10, 0, 0);
        equalSex.SetSexiness(-10);
        equalSex.SetPos(10, 0, 0);
        lessSex.SetSexiness(-20);
        lessSex.SetPos(10, 0, 0);
        inVeh.SetInVehicle(true);
        inVeh.SetPos(10, 0, 0);
        atGate.SetPos(100, 0, 0); // distSq == 10000
        CEntity* ents[] = {nullptr, wrongType.Entity(),
                           equalSex.Entity(), lessSex.Entity(),
                           inVeh.Entity(), atGate.Entity()};
        CSexyPedScanner s = ExpiredScanner();
        s.ScanForSexyPedEvents(ped.Ped(), ents, 6);
        CHECK(eventCtorCalls == 0 && groupAddCalls == 0);
        CHECK(interestingCalls == 0 && losCalls == 0);
        CHECK(s.m_timer.m_iDuration == 500); // no latency
    }

    // Signed sexiness: -5 beats -10; placement position used
    // when the candidate has no matrix; LOS failure alone
    // leaves the 500 ms period.
    {
        ResetStubs();
        FakePed ped, other;
        ped.SetSexiness(-10);
        ped.SetPos(0, 0, 0);
        other.SetSexiness(-5);
        other.SetPlacementPos(10, 0, 0);
        CEntity* ents[] = {other.Entity()};
        CSexyPedScanner s = ExpiredScanner();
        s.ScanForSexyPedEvents(ped.Ped(), ents, 1);
        CHECK(lastEventPed == other.buf);
        CHECK(lastLosEnd[0] == 10.0f);

        ResetStubs();
        stubLos = false;
        s = ExpiredScanner();
        s.ScanForSexyPedEvents(ped.Ped(), ents, 1);
        CHECK(eventCtorCalls == 0);
        CHECK(s.m_timer.m_iDuration == 500);
    }

    if (failures == 0)
        std::printf("test_sexy_ped_scanner: all checks passed\n");
    return failures ? 1 : 0;
}
