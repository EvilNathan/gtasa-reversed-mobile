// Host test for CEventPotentialWalkIntoFire (reversed, not
// verified).
#include "../source/game/Events/EventPotentialWalkIntoFire.h"
#include "../source/game/Collision/ColPrimitives.h"

#include <cmath>
#include <limits>
#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external below is already reversed elsewhere, so all
// stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventPotentialWalkIntoFire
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
    void* simplestTask = nullptr;
    int simplestCalls = 0;
    const void* simplestManager = nullptr;
    std::uintptr_t isAlive = 1;
    int isAliveCalls = 0;
    std::uintptr_t isGoTo = 1;
    int isGoToCalls = 0;
    const void* isGoToTask = nullptr;
    int sphereSetCalls = 0;
    float sphereRadius = 0.0f;
    CVector sphereCentre;
    int sphereSurface = -1, spherePiece = -1, sphereLighting = -1;
    int intersectCalls = 0;
    const CVector* intersectStart = nullptr;
    const CVector* intersectEnd = nullptr;
    bool intersectResult = true;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static char* fakeObj(std::size_t size = 0x1000) {
    return static_cast<char*>(std::calloc(1, size));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) std::uintptr_t stub_is_alive(
    const void*) asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) std::uintptr_t stub_is_alive(
    const void*) {
    ++S.isAliveCalls;
    return S.isAlive;
}
extern "C" __attribute__((weak)) void* stub_simplest_task(
    const void*) asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
extern "C" __attribute__((weak)) void* stub_simplest_task(
    const void* taskManager) {
    ++S.simplestCalls;
    S.simplestManager = taskManager;
    return S.simplestTask;
}
extern "C" __attribute__((weak)) std::uintptr_t stub_is_go_to(
    const void*) asm("_ZN5CTask10IsGoToTaskEPKS_");
extern "C" __attribute__((weak)) std::uintptr_t stub_is_go_to(
    const void* task) {
    ++S.isGoToCalls;
    S.isGoToTask = task;
    return S.isGoTo;
}
// CColSphere is reversed in Collision/ColPrimitives.cpp.
__attribute__((weak)) void CColSphere::Set(float radius,
                                           const CVector& centre,
                                           uint8 surfaceType,
                                           uint8 pieceType,
                                           uint8 lighting) {
    ++S.sphereSetCalls;
    S.sphereRadius = radius;
    S.sphereCentre = centre;
    S.sphereSurface = surfaceType;
    S.spherePiece = pieceType;
    S.sphereLighting = lighting;
    m_vecCentre = centre;
    m_fRadius = radius;
}
__attribute__((weak)) bool CColSphere::IntersectEdge(
    const CVector& start, const CVector& end, CVector&,
    CVector&) const {
    ++S.intersectCalls;
    S.intersectStart = &start;
    S.intersectEnd = &end;
    return S.intersectResult;
}

// CEvent / CEventEditableResponse are reversed in
// Events/Event.cpp and Events/EventEditableResponse.cpp: weak
// definitions here so this test links standalone.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++S.eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++S.eventDeleteCalls;
    std::free(ptr);
}
__attribute__((weak)) int32 CEvent::GetEventType() const { return -1; }
__attribute__((weak)) int32 CEvent::GetEventPriority() const {
    return 0;
}
__attribute__((weak)) int32 CEvent::GetLifeTime() const { return 0; }
__attribute__((weak)) CEvent* CEvent::Clone() const { return nullptr; }
__attribute__((weak)) bool CEvent::AffectsPed(CPed*) const {
    return true;
}
__attribute__((weak)) bool CEvent::AffectsPedGroup(CPedGroup*) const {
    return true;
}
__attribute__((weak)) bool CEvent::IsCriminalEvent() const {
    return false;
}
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
__attribute__((weak)) bool CEvent::DoInformVehicleOccupants(
    CPed*) const {
    return false;
}
__attribute__((weak)) bool CEvent::IsValid(CPed*) const {
    return m_bIsPersistent || m_iAccumulatedTime <= GetLifeTime();
}
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}
__attribute__((weak)) CEventEditableResponse::CEventEditableResponse()
    : m_bWitnessedFirstHand(true), m_iTaskType(200),
      m_iFacialTaskType(-1) {}
__attribute__((weak)) CEventEditableResponse::
    ~CEventEditableResponse() = default;
__attribute__((weak)) CEvent* CEventEditableResponse::Clone() const {
    CEventEditableResponse* clone =
        static_cast<CEventEditableResponse*>(CloneEditable());
    clone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    clone->m_iTaskType = m_iTaskType;
    clone->m_iFacialTaskType = m_iFacialTaskType;
    return clone;
}
__attribute__((weak)) bool
CEventEditableResponse::HasEditableResponse() const {
    return true;
}

int main() {
    char* ped = fakeObj();
    char* intelligence = fakeObj(0x100);
    char* matrix = fakeObj(0x100);
    char* task = fakeObj(0x100);
    at<void*>(ped, 0x538) = intelligence;
    at<void*>(ped, 0x18) = matrix;
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);

    // ---- ctor / radius buckets / layout ----
    {
        CEventPotentialWalkIntoFire ev(CVector(1.5f, -2.5f, 3.5f),
                                       0.5f, 7);
        CHECK(ev.m_vFirePos.x == 1.5f && ev.m_vFirePos.y == -2.5f &&
              ev.m_vFirePos.z == 3.5f);
        // m_vFirePos reuses the base tail padding at 0x14.
        CHECK(reinterpret_cast<char*>(&ev.m_vFirePos) -
                  reinterpret_cast<char*>(&ev) ==
              0x14);
        CHECK(sizeof(CEventPotentialWalkIntoFire) == 0x30);
        CHECK(ev.m_fStrength == 0.5f && ev.m_fFireRadius == 1.05f);
        CHECK(ev.m_iMoveState == 7);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 46);
        CHECK(ev.GetEventPriority() == 31);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.HasEditableResponse()); // inherited
    }
    // Bucket boundaries, incl. the NaN quirk (both < fail).
    {
        const struct {
            float strength, radius;
        } cases[] = {{-5.0f, 1.05f}, {0.999f, 1.05f},
                     {1.0f, 1.35f},  {1.999f, 1.35f},
                     {2.0f, 1.85f},  {100.0f, 1.85f}};
        for (const auto& c : cases) {
            CEventPotentialWalkIntoFire ev(CVector(), c.strength, 0);
            CHECK(ev.m_fFireRadius == c.radius);
        }
        CEventPotentialWalkIntoFire nanEv(CVector(),
                                          std::nanf(""), 0);
        CHECK(nanEv.m_fFireRadius == 1.85f);
        CEventPotentialWalkIntoFire infEv(
            CVector(), std::numeric_limits<float>::infinity(), 0);
        CHECK(infEv.m_fFireRadius == 1.85f);
    }

    // ---- AffectsPed gates, in original order ----
    {
        CEventPotentialWalkIntoFire ev(CVector(10.0f, 20.0f, 30.0f),
                                       1.5f, 0); // radius 1.35
        S.simplestTask = task;
        S.isAlive = 1;
        S.isGoTo = 1;
        S.intersectResult = true;
        S.isAliveCalls = S.simplestCalls = S.isGoToCalls = 0;
        S.sphereSetCalls = S.intersectCalls = 0;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == 1 && S.simplestCalls == 1 &&
              S.isGoToCalls == 1);
        CHECK(S.simplestManager == intelligence + 0x08);
        CHECK(S.isGoToTask == task);
        CHECK(S.sphereSetCalls == 1 && S.sphereRadius == 1.35f);
        CHECK(S.sphereCentre.x == 10.0f &&
              S.sphereCentre.y == 20.0f &&
              S.sphereCentre.z == 30.0f);
        CHECK(S.sphereSurface == 0 && S.spherePiece == 0 &&
              S.sphereLighting == 0xFF);
        CHECK(S.intersectCalls == 1);
        // Ped position from matrix+0x30, target from task+0x14.
        CHECK(S.intersectStart ==
              reinterpret_cast<const CVector*>(matrix + 0x30));
        CHECK(S.intersectEnd ==
              reinterpret_cast<const CVector*>(task + 0x14));
        // Intersect result passes through.
        S.intersectResult = false;
        CHECK(!ev.AffectsPed(pedPtr));
        S.intersectResult = true;
        // No matrix: ped position falls back to ped+0x08.
        at<void*>(ped, 0x18) = nullptr;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.intersectStart ==
              reinterpret_cast<const CVector*>(ped + 0x08));
        at<void*>(ped, 0x18) = matrix;
        // IsAlive is bit 0 only: 2 rejects, 3 passes the gate.
        S.isAlive = 2;
        S.simplestCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.simplestCalls == 0); // dead: nothing else runs
        S.isAlive = 3;
        CHECK(ev.AffectsPed(pedPtr));
        S.isAlive = 1;
        // No simplest task: unaffected (quirk), IsGoTo not run.
        S.simplestTask = nullptr;
        S.isGoToCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isGoToCalls == 0);
        S.simplestTask = task;
        // IsGoToTask is low byte only: 0x100 rejects, 0x101 ok.
        S.isGoTo = 0x100;
        S.intersectCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.intersectCalls == 0);
        S.isGoTo = 0x101;
        CHECK(ev.AffectsPed(pedPtr));
        S.isGoTo = 1;
    }
    // moveState == 1 rejects before the task lookup.
    {
        CEventPotentialWalkIntoFire ev(CVector(), 0.5f, 1);
        S.simplestCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.simplestCalls == 0);
        // ...but only after IsAlive.
        S.isAlive = 0;
        S.isAliveCalls = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == 1);
        S.isAlive = 1;
    }

    // ---- CloneEditable resets + recomputes radius (quirk) ----
    {
        CEventPotentialWalkIntoFire ev(CVector(4.0f, 5.0f, 6.0f),
                                       0.5f, 9);
        ev.m_fFireRadius = 99.0f; // tampered; clone recomputes
        ev.m_iTaskType = 7;
        ev.m_iFacialTaskType = 8;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        CEvent* clone = ev.CloneEditable();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CEventPotentialWalkIntoFire* c =
            static_cast<CEventPotentialWalkIntoFire*>(clone);
        CHECK(c->m_vFirePos.x == 4.0f && c->m_vFirePos.y == 5.0f &&
              c->m_vFirePos.z == 6.0f);
        CHECK(c->m_fStrength == 0.5f && c->m_fFireRadius == 1.05f);
        CHECK(c->m_iMoveState == 9);
        CHECK(c->m_iTaskType == 200 && c->m_iFacialTaskType == -1);
        CHECK(c->m_bWitnessedFirstHand &&
              c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        CHECK(c->GetEventType() == 46);
        delete clone; // virtual dtor + pool delete
        CHECK(S.eventDeleteCalls == 1);
    }

    std::free(ped);
    std::free(intelligence);
    std::free(matrix);
    std::free(task);
    if (failures == 0)
        std::printf("all checks passed\n");
    return failures ? 1 : 0;
}
