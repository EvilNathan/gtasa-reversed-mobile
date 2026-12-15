// Host test for CEventGunShotWhizzedBy (reversed, not verified).
#include "../source/game/Events/EventGunShotWhizzedBy.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

// Symbols already reversed elsewhere get weak stubs (attribute in
// front of the out-of-line definition) so the real definitions win
// when linked together; there are no not-yet-reversed externals
// here, so no strong stubs. No libc/libm/std::/global new/delete
// stubs, and no vtable/typeinfo stubs for CEventGunShotWhizzedBy
// itself: base vtables come from defining the base member
// functions below.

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
    int isPlayer = 0, isAlive = 1;
    int isPlayerCalls = 0, isAliveCalls = 0;
    int normaliseCalls = 0;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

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
extern "C" __attribute__((weak)) void* stub_is_player(void*) {
    ++S.isPlayerCalls;
    return asBool(S.isPlayer);
}
extern "C" __attribute__((weak)) void* stub_is_alive(void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) {
    ++S.isAliveCalls;
    return asBool(S.isAlive);
}
// CVector::Normalise (Core/Vector.cpp): zero-length quirk kept,
// x = 1 and y/z untouched when the squared magnitude is <= 0.
__attribute__((weak)) void CVector::Normalise() {
    ++S.normaliseCalls;
    const float magSq = x * x + y * y + z * z;
    if (magSq <= 0.0f) {
        x = 1.0f;
        return;
    }
    const float inv = 1.0f / std::sqrt(magSq);
    x *= inv;
    y *= inv;
    z *= inv;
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

// CEventEditableResponse is reversed in
// Events/EventEditableResponse.cpp (canonical header); the
// declaration used here is the EventGunShot.h copy, same mangled
// names, so weak definitions here link standalone.
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::~CEventEditableResponse() =
    default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    return CloneEditable();
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}
__attribute__((weak)) CEvent*
CEventEditableResponse::CloneEditable() const {
    return nullptr;
}

// CEventGunShot is reversed in Events/EventGunShot.cpp: weak
// definitions mimicking its ctor/dtor/accessors so this test
// links standalone, real ones win when linked together.
__attribute__((weak)) CEventGunShot::CEventGunShot(
    CEntity* firingEntity, CVector shotOrigin, CVector shotTarget,
    bool silent)
    : m_pFiringEntity(firingEntity), m_vShotOrigin(shotOrigin),
      m_vShotTarget(shotTarget), m_bSilent(silent) {
    if (m_pFiringEntity)
        stub_register_ref(m_pFiringEntity, &m_pFiringEntity);
}
__attribute__((weak)) CEventGunShot::~CEventGunShot() {
    if (m_pFiringEntity)
        stub_cleanup_ref(m_pFiringEntity, &m_pFiringEntity);
}
__attribute__((weak)) int32 CEventGunShot::GetEventType() const {
    return 15;
}
__attribute__((weak)) int32 CEventGunShot::GetEventPriority() const {
    return 35;
}
__attribute__((weak)) int32 CEventGunShot::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEventGunShot::CloneEditable() const {
    return nullptr;
}
__attribute__((weak)) bool CEventGunShot::AffectsPed(CPed*) const {
    return false;
}
__attribute__((weak)) bool CEventGunShot::IsCriminalEvent() const {
    return false;
}
__attribute__((weak)) void CEventGunShot::ReportCriminalEvent(CPed*) const {}
__attribute__((weak)) CEntity* CEventGunShot::GetSourceEntity() const {
    return m_pFiringEntity;
}
__attribute__((weak)) bool CEventGunShot::TakesPriorityOver(
    const CEvent& other) const {
    return GetEventPriority() >= other.GetEventPriority();
}
__attribute__((weak)) float CEventGunShot::GetLocalSoundLevel() const {
    return m_bSilent ? 0.0f : 160.0f;
}
__attribute__((weak)) bool
CEventGunShot::CanBeInterruptedBySameEvent() const {
    return true;
}

// ---- fake objects -------------------------------------------------
template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}
// Ped with simple-transform position at +0x08, no matrix.
static char* fakePed(float x, float y, float z) {
    char* p = fakeObj();
    at<float>(p, 0x08) = x;
    at<float>(p, 0x0C) = y;
    at<float>(p, 0x10) = z;
    return p;
}
static void movePed(char* p, float x, float y, float z) {
    at<float>(p, 0x08) = x;
    at<float>(p, 0x0C) = y;
    at<float>(p, 0x10) = z;
}

int main() {
    char* shooter = fakeObj();
    char* ped = fakePed(5, 1, 0);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    const CVector origin(0, 0, 0), target(10, 0, 0);

    CHECK(CEventGunShotWhizzedBy::ms_fThresholdDist == 2.0f);

    // ---- ctor / dtor / accessors ----
    {
        CEventGunShotWhizzedBy ev(
            reinterpret_cast<CEntity*>(shooter), CVector(1, 2, 3),
            CVector(4, 5, 6), false);
        CHECK(S.registerRef == 1);
        CHECK(ev.m_pFiringEntity ==
              reinterpret_cast<CEntity*>(shooter));
        CHECK(ev.m_vShotOrigin.x == 1 && ev.m_vShotOrigin.y == 2 &&
              ev.m_vShotOrigin.z == 3);
        CHECK(ev.m_vShotTarget.x == 4 && ev.m_vShotTarget.y == 5 &&
              ev.m_vShotTarget.z == 6);
        CHECK(!ev.m_bSilent);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 49);
        CHECK(ev.GetEventPriority() == 36);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.CanBeInterruptedBySameEvent());
        // Inherited CEventGunShot slots (weak stub bodies here).
        CHECK(ev.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(shooter));
        CHECK(ev.GetLocalSoundLevel() == 160.0f);
    }
    CHECK(S.cleanUpRef == 1);
    {
        CEventGunShotWhizzedBy ev(nullptr, origin, target, true);
        CHECK(S.registerRef == 1); // no register for null firing
        CHECK(ev.m_bSilent);
        CHECK(ev.GetLocalSoundLevel() == 0.0f);
    }
    CHECK(S.cleanUpRef == 1); // no cleanup for null firing

    // ---- CloneEditable resets editable fields (quirk) ----
    {
        CEventGunShotWhizzedBy ev(
            reinterpret_cast<CEntity*>(shooter), CVector(1, 2, 3),
            CVector(4, 5, 6), true);
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == refsBefore + 1);
        CEventGunShotWhizzedBy* c =
            static_cast<CEventGunShotWhizzedBy*>(clone);
        CHECK(c->GetEventType() == 49);
        CHECK(c->m_pFiringEntity == ev.m_pFiringEntity);
        CHECK(c->m_vShotOrigin.x == 1 && c->m_vShotTarget.z == 6 &&
              c->m_bSilent);
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand &&
              c->m_iAccumulatedTime == 0);
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }

    // ---- AffectsPed: player / alive gates ----
    {
        CEventGunShotWhizzedBy ev(
            reinterpret_cast<CEntity*>(shooter), origin, target,
            false);
        movePed(ped, 5, 1, 0);
        S.isPlayer = 0;
        S.isAlive = 1;
        CHECK(ev.AffectsPed(pedPtr));
        S.isPlayer = 1;
        const int aliveBefore = S.isAliveCalls;
        CHECK(!ev.AffectsPed(pedPtr)); // player: not affected
        CHECK(S.isAliveCalls == aliveBefore); // IsAlive not reached
        S.isPlayer = 0;
        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // dead: not affected
        S.isAlive = 1;
        // Bit-0-only tests (tbnz/tbz quirk): 2 reads as false.
        S.isPlayer = 2;
        CHECK(ev.AffectsPed(pedPtr));
        S.isPlayer = 0;
        S.isAlive = 2;
        CHECK(!ev.AffectsPed(pedPtr));
        S.isAlive = 1;
    }

    // ---- AffectsPed: geometry ----
    {
        // Null firing entity + silent still affect (quirk).
        CEventGunShotWhizzedBy ev(nullptr, origin, target, true);
        movePed(ped, 5, 1, 100); // z ignored: 2D distance (quirk)
        CHECK(ev.AffectsPed(pedPtr));
        movePed(ped, 5, 2, 0); // exactly at threshold: not <
        CHECK(!ev.AffectsPed(pedPtr));
        movePed(ped, 5, 1.9f, 0);
        CHECK(ev.AffectsPed(pedPtr));
        movePed(ped, 5, 3, 0);
        CHECK(!ev.AffectsPed(pedPtr));
        movePed(ped, -1, 0.5f, 0); // behind the origin: t < 0
        CHECK(!ev.AffectsPed(pedPtr));
        movePed(ped, 0, 0.5f, 0); // at the origin plane: t == 0
        CHECK(!ev.AffectsPed(pedPtr));
        movePed(ped, 20, 0.5f, 0); // past target, beside line
        CHECK(ev.AffectsPed(pedPtr)); // no upper bound (quirk)
        movePed(ped, 20, 3, 0);
        CHECK(!ev.AffectsPed(pedPtr));
    }
    {
        // Diagonal shot.
        CEventGunShotWhizzedBy ev(nullptr, origin, CVector(10, 10, 0),
                                  false);
        movePed(ped, 5, 6, 0); // distSq 0.5
        CHECK(ev.AffectsPed(pedPtr));
        movePed(ped, 5, 8, 0); // distSq 4.5
        CHECK(!ev.AffectsPed(pedPtr));
    }
    {
        // Zero-length shot: Normalise quirk makes dir (1, 0, 0).
        CEventGunShotWhizzedBy ev(nullptr, origin, origin, false);
        movePed(ped, 5, 1, 0);
        CHECK(ev.AffectsPed(pedPtr));
        movePed(ped, -5, 1, 0);
        CHECK(!ev.AffectsPed(pedPtr));
    }
    {
        // Matrix position wins over the simple transform.
        CEventGunShotWhizzedBy ev(nullptr, origin, target, false);
        char* matrix = fakeObj();
        at<float>(matrix, 0x30) = 5;
        at<float>(matrix, 0x34) = 1;
        at<float>(matrix, 0x38) = 0;
        movePed(ped, 5, 100, 0); // would be far without matrix
        at<void*>(ped, 0x18) = matrix;
        CHECK(ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x18) = nullptr;
        CHECK(!ev.AffectsPed(pedPtr));
        std::free(matrix);
    }
    {
        // Threshold is the static, read on every call.
        CEventGunShotWhizzedBy ev(nullptr, origin, target, false);
        movePed(ped, 5, 1, 0);
        CEventGunShotWhizzedBy::ms_fThresholdDist = 0.5f;
        CHECK(!ev.AffectsPed(pedPtr));
        CEventGunShotWhizzedBy::ms_fThresholdDist = 2.0f;
        CHECK(ev.AffectsPed(pedPtr));
    }
    {
        // NaN conditions match fcmp/b.le + fcmp/cset lt (quirk).
        const float nan = std::numeric_limits<float>::quiet_NaN();
        CEventGunShotWhizzedBy evNan(nullptr, CVector(nan, 0, 0),
                                     target, false);
        movePed(ped, 5, 1, 0);
        CHECK(!evNan.AffectsPed(pedPtr)); // NaN t: false
        CEventGunShotWhizzedBy ev(nullptr, origin, target, false);
        CEventGunShotWhizzedBy::ms_fThresholdDist = nan;
        CHECK(ev.AffectsPed(pedPtr)); // NaN threshold: true
        CEventGunShotWhizzedBy::ms_fThresholdDist = 2.0f;
    }

    std::free(shooter);
    std::free(ped);
    if (failures == 0)
        std::printf("test_event_gun_shot_whizzed_by: OK\n");
    return failures ? 1 : 0;
}
