// Host test for CEventGunShot (reversed, not verified).
#include "../source/game/Events/EventGunShot.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Symbols already reversed elsewhere get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions win
// when linked together; not-yet-reversed externals get strong
// test-only stubs. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs for CEventGunShot itself: base vtables
// come from defining the base member functions below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    int registerRef = 0, cleanUpRef = 0;
    void* playerPed = nullptr; // IsPlayer true only for this
    int isAlive = 1;
    int sameGroup = 0;
    int isPassenger = 0;
    int inPursuit = 0, canJoinPursuit = 0;
    int losClear = 0;
    int losCalls = 0;
    bool losFlags[7] = {};
    char wantedBuf[0x40] = {};
    int findWantedCalls = 0;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

struct Vec3 {
    float x, y, z;
};

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*) {
    ++S.registerRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_player(void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(void* p) {
    return asBool(p == S.playerPed);
}
extern "C" __attribute__((weak)) void* stub_is_alive(void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) {
    return asBool(S.isAlive);
}
extern "C" __attribute__((weak)) void* stub_is_passenger(void*, void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed");
extern "C" __attribute__((weak)) void* stub_is_passenger(void*, void*) {
    return asBool(S.isPassenger);
}
extern "C" __attribute__((weak)) void* stub_in_pursuit(void*, void*)
    asm("_ZN7CWanted11IsInPursuitEP7CCopPed");
extern "C" __attribute__((weak)) void* stub_in_pursuit(void*, void*) {
    return asBool(S.inPursuit);
}
extern "C" __attribute__((weak)) void* stub_can_join(void*, void*)
    asm("_ZNK7CWanted17CanCopJoinPursuitEP7CCopPed");
extern "C" __attribute__((weak)) void* stub_can_join(void*, void*) {
    return asBool(S.canJoinPursuit);
}
extern "C" __attribute__((weak)) void* stub_los(const Vec3*, const Vec3*,
                                                bool, bool, bool, bool,
                                                bool, bool, bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
extern "C" __attribute__((weak)) void* stub_los(const Vec3*, const Vec3*,
                                                bool a, bool b, bool c,
                                                bool d, bool e, bool f,
                                                bool g) {
    ++S.losCalls;
    S.losFlags[0] = a; S.losFlags[1] = b; S.losFlags[2] = c;
    S.losFlags[3] = d; S.losFlags[4] = e; S.losFlags[5] = f;
    S.losFlags[6] = g;
    return asBool(S.losClear);
}

// CEvent is reversed in Events/Event.cpp: weak definitions here so
// this test links standalone, real ones win when linked together.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const { return 0; }
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const { return false; }
__attribute__((weak)) void CEvent::ReportCriminalEvent(CPed*) const {}
__attribute__((weak)) bool CEvent::HasEditableResponse() const {
    return false;
}
__attribute__((weak)) CEntity* CEvent::GetSourceEntity() const {
    return nullptr;
}
__attribute__((weak)) bool CEvent::TakesPriorityOver(
    const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}
__attribute__((weak)) float CEvent::GetLocalSoundLevel() const {
    return 0.0f;
}
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

// ---- strong stubs: not yet reversed ------------------------------
extern "C" void* stub_same_group(void*, void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_");
extern "C" void* stub_same_group(void*, void*) {
    return asBool(S.sameGroup);
}
extern "C" void* stub_find_wanted(int) asm("_Z16FindPlayerWantedi");
extern "C" void* stub_find_wanted(int) {
    ++S.findWantedCalls;
    return S.wantedBuf;
}
extern "C" void* stub_find_player_ped(int) asm("_Z13FindPlayerPedi");
extern "C" void* stub_find_player_ped(int) { return S.playerPed; }

// CEventEditableResponse is not reversed yet: strong test-only
// definitions; ctor field values mimic the original base ctor as
// inlined in CEventGunShot's constructor (TERAMATI).
CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
CEventEditableResponse::~CEventEditableResponse() = default;
CEvent* CEventEditableResponse::Clone() const { return CloneEditable(); }
bool CEventEditableResponse::HasEditableResponse() const { return true; }
CEvent* CEventEditableResponse::CloneEditable() const { return nullptr; }

// ---- fake objects -------------------------------------------------
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
// Entity/ped with simple-transform position, type byte at +0x5A.
static char* fakeEntity(int type, float x, float y, float z) {
    char* e = fakeObj();
    at<uint8>(e, 0x5A) = static_cast<uint8>(type);
    at<float>(e, 0x08) = x;
    at<float>(e, 0x0C) = y;
    at<float>(e, 0x10) = z;
    return e;
}

struct GunShotProbe : CEventGunShot {
    using CEventGunShot::CEventGunShot;
    CEntity* firing() const { return m_pFiringEntity; }
    const CVector& origin() const { return m_vShotOrigin; }
    const CVector& target() const { return m_vShotTarget; }
    bool silent() const { return m_bSilent; }
};

// Different-type event for TakesPriorityOver.
struct FakeEvent : CEventEditableResponse {
    int32 type, priority;
    FakeEvent(int32 t, int32 p) : type(t), priority(p) {}
    int32 GetEventType() const override { return type; }
    int32 GetEventPriority() const override { return priority; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* CloneEditable() const override { return nullptr; }
};

int main() {
    char* shooter = fakeEntity(3, 0, 0, 0); // ped at origin
    char* ped = fakeEntity(3, 10, 0, 0);    // ped 10m away
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);

    // ---- ctor / dtor / accessors ----
    {
        GunShotProbe ev(reinterpret_cast<CEntity*>(shooter),
                        CVector(1, 2, 3), CVector(4, 5, 6), false);
        CHECK(S.registerRef == 1);
        CHECK(ev.firing() == reinterpret_cast<CEntity*>(shooter));
        CHECK(ev.origin().x == 1 && ev.origin().y == 2 &&
              ev.origin().z == 3);
        CHECK(ev.target().x == 4 && ev.target().y == 5 &&
              ev.target().z == 6);
        CHECK(!ev.silent());
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 15);
        CHECK(ev.GetEventPriority() == 35);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(shooter));
        CHECK(ev.GetLocalSoundLevel() == 160.0f);
        CHECK(ev.CanBeInterruptedBySameEvent());
        ev.ReportCriminalEvent(pedPtr); // empty override, no crash
    }
    CHECK(S.cleanUpRef == 1);
    {
        GunShotProbe ev(nullptr, CVector(), CVector(), true);
        CHECK(S.registerRef == 1); // no register for null firing
        CHECK(ev.silent());
        CHECK(ev.GetLocalSoundLevel() == 0.0f);
        CHECK(ev.GetSourceEntity() == nullptr);
        CHECK(!ev.IsCriminalEvent());
        CHECK(!ev.AffectsPed(pedPtr)); // no firing entity
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null firing

    // ---- IsCriminalEvent ----
    {
        GunShotProbe ev(reinterpret_cast<CEntity*>(shooter),
                        CVector(), CVector(), false);
        S.playerPed = nullptr;
        CHECK(!ev.IsCriminalEvent()); // ped, but not player
        S.playerPed = shooter;
        CHECK(ev.IsCriminalEvent());
        at<uint8>(shooter, 0x5A) = 2; // not a ped any more
        CHECK(!ev.IsCriminalEvent());
        at<uint8>(shooter, 0x5A) = 3;
        S.playerPed = nullptr;
    }

    // ---- TakesPriorityOver ----
    {
        GunShotProbe ev(reinterpret_cast<CEntity*>(shooter),
                        CVector(), CVector(), false);
        FakeEvent lower(9, 34), equal(9, 35), higher(9, 36);
        CHECK(ev.TakesPriorityOver(lower));
        CHECK(ev.TakesPriorityOver(equal)); // >= quirk
        CHECK(!ev.TakesPriorityOver(higher));
        char* otherShooter = fakeEntity(3, 0, 0, 0);
        GunShotProbe other(reinterpret_cast<CEntity*>(otherShooter),
                           CVector(), CVector(), false);
        S.playerPed = nullptr;
        CHECK(!ev.TakesPriorityOver(other)); // neither is player
        S.playerPed = shooter;
        CHECK(ev.TakesPriorityOver(other)); // only this is player
        S.playerPed = otherShooter;
        CHECK(!ev.TakesPriorityOver(other)); // only other is player
        GunShotProbe noFiring(nullptr, CVector(), CVector(), false);
        S.playerPed = shooter;
        CHECK(ev.TakesPriorityOver(noFiring)); // other has no firing
        S.playerPed = nullptr;
        std::free(otherShooter);
    }

    // ---- CloneEditable resets editable fields (quirk) ----
    {
        GunShotProbe ev(reinterpret_cast<CEntity*>(shooter),
                        CVector(1, 2, 3), CVector(4, 5, 6), true);
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        GunShotProbe* c = static_cast<GunShotProbe*>(clone);
        CHECK(c->firing() == ev.firing());
        CHECK(c->origin().x == 1 && c->target().z == 6 && c->silent());
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand && c->m_iAccumulatedTime == 0);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- AffectsPed ----
    {
        GunShotProbe ev(reinterpret_cast<CEntity*>(shooter),
                        CVector(0, 0, 0), CVector(10, 0, 0), false);
        S.playerPed = nullptr;
        CHECK(ev.AffectsPed(pedPtr)); // 10m, inside 45m range
        S.sameGroup = 1;
        CHECK(!ev.AffectsPed(pedPtr));
        S.sameGroup = 0;
        at<uint8>(shooter, 0x5A) = 2; // group check needs ped firing
        S.sameGroup = 1;
        CHECK(ev.AffectsPed(pedPtr));
        S.sameGroup = 0;
        at<uint8>(shooter, 0x5A) = 3;
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        S.isAlive = 1;
        CHECK(!ev.AffectsPed(reinterpret_cast<CPed*>(shooter)));
        S.playerPed = ped;
        CHECK(!ev.AffectsPed(pedPtr)); // player ped never affected
        S.playerPed = nullptr;
        at<float>(ped, 0x08) = 100.0f; // out of 45m range
        CHECK(!ev.AffectsPed(pedPtr));
        at<float>(ped, 0x08) = 45.0f; // boundary: distSq == rangeSq
        CHECK(ev.AffectsPed(pedPtr));
        at<float>(ped, 0x08) = 10.0f;

        // Passenger with a driver present is not affected.
        char* vehicle = fakeObj();
        at<void*>(vehicle, 0x5A0) = shooter; // driver (INFERENSI)
        at<void*>(ped, 0x708) = vehicle;
        at<uint8>(ped, 0x585) = 1;
        S.isPassenger = 1;
        CHECK(!ev.AffectsPed(pedPtr));
        at<void*>(vehicle, 0x5A0) = nullptr; // no driver
        CHECK(ev.AffectsPed(pedPtr));
        at<void*>(vehicle, 0x5A0) = shooter;
        S.isPassenger = 0;
        CHECK(ev.AffectsPed(pedPtr));
        at<uint8>(ped, 0x585) = 0;
        at<void*>(ped, 0x708) = nullptr;
        std::free(vehicle);

        // Cop ped, wanted level >= 1, in pursuit, shooter not player.
        at<int32>(ped, 0x720) = 6;
        at<int32>(S.wantedBuf, 0x2C) = 1;
        S.inPursuit = 1;
        S.findWantedCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.findWantedCalls == 2); // re-fetched per use (quirk)
        S.playerPed = shooter; // shooter is the player ped
        CHECK(ev.AffectsPed(pedPtr));
        S.playerPed = nullptr;
        S.inPursuit = 0;
        S.canJoinPursuit = 1;
        CHECK(!ev.AffectsPed(pedPtr));
        S.canJoinPursuit = 0;
        CHECK(ev.AffectsPed(pedPtr));
        at<int32>(S.wantedBuf, 0x2C) = 0;
        S.inPursuit = 1;
        CHECK(ev.AffectsPed(pedPtr)); // wanted level too low
        S.inPursuit = 0;
        at<int32>(ped, 0x720) = 0;

        // Riot sense range override (only for byte +0x548 == 2).
        at<float>(ped, 0x08) = 100.0f;
        CEventGunShot::ms_fGunShotSenseRangeForRiot2 = 150.0f;
        CHECK(!ev.AffectsPed(pedPtr)); // byte != 2 keeps 45m
        at<uint8>(ped, 0x548) = 2;
        CHECK(ev.AffectsPed(pedPtr));
        CEventGunShot::ms_fGunShotSenseRangeForRiot2 = -1.0f;
        // Stats range fallback: max of the two sense ranges.
        char* stats = fakeObj(0x200);
        at<float>(stats, 0x168) = 30.0f;
        at<float>(stats, 0x16C) = 120.0f;
        at<void*>(ped, 0x538) = stats;
        CHECK(ev.AffectsPed(pedPtr)); // 100m < 120m
        at<float>(stats, 0x16C) = 90.0f;
        CHECK(!ev.AffectsPed(pedPtr)); // 100m > max(30, 90)
        at<uint8>(ped, 0x548) = 0;
        at<void*>(ped, 0x538) = nullptr;
        at<float>(ped, 0x08) = 10.0f;
        std::free(stats);
    }

    // ---- AffectsPed, silent shot tail ----
    {
        // Ped with matrix: pos (10,0,0), up row (0,0,1).
        char* matrix = fakeObj(0x100);
        at<float>(matrix, 0x18) = 1.0f; // up.z at +0x10 row
        at<float>(matrix, 0x30) = 10.0f;
        at<void*>(ped, 0x18) = matrix;
        GunShotProbe above(reinterpret_cast<CEntity*>(shooter),
                           CVector(10, 0, 5), CVector(), true);
        S.losClear = 1;
        S.losCalls = 0;
        CHECK(!above.AffectsPed(pedPtr)); // clear LOS: not affected
        CHECK(S.losCalls == 1);
        CHECK(S.losFlags[0] && S.losFlags[1] && S.losFlags[2] &&
              S.losFlags[3] && S.losFlags[4] && !S.losFlags[5] &&
              !S.losFlags[6]);
        S.losClear = 0;
        CHECK(above.AffectsPed(pedPtr)); // blocked LOS: affected
        GunShotProbe below(reinterpret_cast<CEntity*>(shooter),
                           CVector(10, 0, -5), CVector(), true);
        S.losCalls = 0;
        CHECK(!below.AffectsPed(pedPtr)); // dot <= 0
        CHECK(S.losCalls == 0);
        at<void*>(ped, 0x18) = nullptr;
        std::free(matrix);
    }

    std::free(shooter);
    std::free(ped);
    if (failures == 0)
        std::printf("test_event_gun_shot: all checks passed\n");
    return failures ? 1 : 0;
}
