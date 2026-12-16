// Host test for CEventPlayerCollisionWithPed (reversed, not
// verified).
#undef NDEBUG
#include "../source/game/Events/EventPlayerCollisionWithPed.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external used by EventPlayerCollisionWithPed.cpp is
// already reversed elsewhere (CEvent,
// CEventPedCollisionWithPed), so all stubs here are weak
// (attribute in front of the out-of-line definition) and the
// real definitions win when linked together; no
// not-yet-reversed externals, so no strong stubs. No
// libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for the class under test: the base
// vtables come from defining the base member functions
// below. The vptr is never asserted.
//
// The base ctor/dtor stubs record their arguments and keep
// the real observable field behaviour (move states truncated
// to int16); the reference registration the real base does
// is not simulated, only the ctor call itself is pinned.
// Base AffectsPed/TakesPriorityOver are controllable so this
// test pins that they are inherited unchanged (their real
// logic is covered by test_event_ped_collision_with_ped.cpp).

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    int baseCtorCalls = 0, baseDtorCalls = 0;
    uint16 baseCtorPiece = 0;
    float baseCtorImpulse = 0.0f;
    const void* baseCtorOther = nullptr;
    CVector baseCtorNormal{}, baseCtorPos{};
    int32 baseCtorMove = 0, baseCtorOtherMove = 0;
    void* baseDtorOther = nullptr;
    int baseAffectsCalls = 0, basePriorityOverCalls = 0;
    bool baseAffectsResult = true, basePriorityOverResult = true;
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t eventNewSize = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ----------------------
// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone, real ones win when
// linked together.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
    S.eventNewSize = size;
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

// CEventPedCollisionWithPed is reversed in
// Events/EventPedCollisionWithPed.cpp: weak definitions
// with its real observable defaults (type 2, priority 60,
// life time 0, int16-truncated move states), except
// AffectsPed/TakesPriorityOver which are controllable.
__attribute__((weak)) CEventPedCollisionWithPed::
    CEventPedCollisionWithPed(uint16 pieceType,
                              float impulseMagnitude,
                              const CPed* otherPed,
                              const CVector& normal,
                              const CVector& pos, int32 pedMoveState,
                              int32 otherPedMoveState)
    : m_iPieceType(pieceType),
      m_fImpulseMagnitude(impulseMagnitude),
      m_pOtherPed(const_cast<CPed*>(otherPed)), m_vNormal(normal),
      m_vPos(pos),
      m_iPedMoveState(static_cast<int16>(pedMoveState)),
      m_iOtherPedMoveState(static_cast<int16>(otherPedMoveState)) {
    ++S.baseCtorCalls;
    S.baseCtorPiece = pieceType;
    S.baseCtorImpulse = impulseMagnitude;
    S.baseCtorOther = otherPed;
    S.baseCtorNormal = normal;
    S.baseCtorPos = pos;
    S.baseCtorMove = pedMoveState;
    S.baseCtorOtherMove = otherPedMoveState;
}
__attribute__((weak)) CEventPedCollisionWithPed::
    ~CEventPedCollisionWithPed() {
    ++S.baseDtorCalls;
    S.baseDtorOther = m_pOtherPed;
}
__attribute__((weak)) const float
    CEventPedCollisionWithPed::ms_fPedBrushKnockdown = 1.5f;
__attribute__((weak)) int32 CEventPedCollisionWithPed::GetEventType()
    const {
    return 2;
}
__attribute__((weak)) int32
CEventPedCollisionWithPed::GetEventPriority() const {
    return 60;
}
__attribute__((weak)) int32 CEventPedCollisionWithPed::GetLifeTime()
    const {
    return 0;
}
__attribute__((weak)) CEvent* CEventPedCollisionWithPed::Clone() const {
    return new CEventPedCollisionWithPed(
        m_iPieceType, m_fImpulseMagnitude, m_pOtherPed, m_vNormal,
        m_vPos, m_iPedMoveState, m_iOtherPedMoveState);
}
__attribute__((weak)) bool CEventPedCollisionWithPed::AffectsPed(
    CPed*) const {
    ++S.baseAffectsCalls;
    return S.baseAffectsResult;
}
__attribute__((weak)) bool CEventPedCollisionWithPed::TakesPriorityOver(
    const CEvent&) const {
    ++S.basePriorityOverCalls;
    return S.basePriorityOverResult;
}

int main() {
    char pedBuf[0x40] = {};
    auto* ped = reinterpret_cast<CPed*>(pedBuf);
    const CVector normal(0.25f, -0.5f, 0.75f);
    const CVector pos(1.0f, 2.0f, 3.0f);

    // Ctor forwards all seven arguments to the base; own
    // type 4 overrides base 2, priority/life time inherited.
    {
        S = State{};
        {
            // Move states overflow int16: forwarded raw,
            // truncated by the base (quirk).
            CEventPlayerCollisionWithPed e(7, 2.5f, ped, normal, pos,
                                           0x10002, -0x10003);
            CHECK(S.baseCtorCalls == 1);
            CHECK(S.baseCtorPiece == 7 && S.baseCtorImpulse == 2.5f);
            CHECK(S.baseCtorOther == pedBuf);
            CHECK(S.baseCtorNormal.x == 0.25f &&
                  S.baseCtorNormal.y == -0.5f &&
                  S.baseCtorNormal.z == 0.75f);
            CHECK(S.baseCtorPos.x == 1.0f && S.baseCtorPos.y == 2.0f &&
                  S.baseCtorPos.z == 3.0f);
            CHECK(S.baseCtorMove == 0x10002 &&
                  S.baseCtorOtherMove == -0x10003);
            CHECK(e.m_iPieceType == 7 && e.m_fImpulseMagnitude == 2.5f);
            CHECK(e.m_pOtherPed == ped);
            CHECK(e.m_vNormal.z == 0.75f && e.m_vPos.y == 2.0f);
            CHECK(e.m_iPedMoveState == 2 &&
                  e.m_iOtherPedMoveState == -3);
            CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
            CHECK(e.GetEventType() == 4);
            CHECK(e.GetEventPriority() == 60);
            CHECK(e.GetLifeTime() == 0);
            CHECK(!e.IsCriminalEvent() && !e.HasEditableResponse());
            CHECK(!e.GetSourceEntity());

            // AffectsPed / TakesPriorityOver are the base's,
            // unchanged: result passes through either way.
            S.baseAffectsResult = true;
            CHECK(e.AffectsPed(ped));
            S.baseAffectsResult = false;
            CHECK(!e.AffectsPed(ped));
            CHECK(S.baseAffectsCalls == 2);
            S.basePriorityOverResult = false;
            CHECK(!e.TakesPriorityOver(e));
            CHECK(S.basePriorityOverCalls == 1);
            // Also through the CEvent interface.
            const CEvent& asEvent = e;
            CHECK(asEvent.GetEventType() == 4);
            CHECK(asEvent.GetEventPriority() == 60);
        }
        CHECK(S.baseDtorCalls == 1 && S.baseDtorOther == pedBuf);
    }

    // Null other ped is forwarded as-is.
    {
        S = State{};
        CEventPlayerCollisionWithPed e(0, 0.0f, nullptr, normal, pos,
                                       0, 0);
        CHECK(!e.m_pOtherPed && S.baseCtorOther == nullptr);
        CHECK(e.GetEventType() == 4);
    }

    // Clone: fresh 0x40 object re-constructed from stored
    // fields (move states sign-extended from int16),
    // accumulated/persistent reset (quirk), type stays 4.
    {
        S = State{};
        CEventPlayerCollisionWithPed e(9, -1.25f, ped, normal, pos,
                                       -5, 6);
        e.m_iAccumulatedTime = 1234;
        e.m_bIsPersistent = true;
        CEvent* clone = e.Clone();
        auto* pc =
            static_cast<CEventPlayerCollisionWithPed*>(clone);
        CHECK(pc && pc != &e);
        CHECK(S.eventNewCalls == 1 && S.eventNewSize == 0x40);
        CHECK(S.baseCtorCalls == 2);
        CHECK(S.baseCtorPiece == 9 && S.baseCtorImpulse == -1.25f);
        CHECK(S.baseCtorOther == pedBuf);
        CHECK(S.baseCtorNormal.x == 0.25f && S.baseCtorPos.z == 3.0f);
        CHECK(S.baseCtorMove == -5 && S.baseCtorOtherMove == 6);
        CHECK(pc->m_iPieceType == 9 &&
              pc->m_fImpulseMagnitude == -1.25f);
        CHECK(pc->m_pOtherPed == ped);
        CHECK(pc->m_vNormal.y == -0.5f && pc->m_vPos.x == 1.0f);
        CHECK(pc->m_iPedMoveState == -5 &&
              pc->m_iOtherPedMoveState == 6);
        CHECK(pc->m_iAccumulatedTime == 0 && !pc->m_bIsPersistent);
        CHECK(pc->GetEventType() == 4);
        CHECK(pc->GetEventPriority() == 60);
        delete clone; // D0: base dtor + operator delete
        CHECK(S.baseDtorCalls == 1 && S.baseDtorOther == pedBuf);
        CHECK(S.eventDeleteCalls == 1);
    }

    // Clone with null other ped.
    {
        S = State{};
        CEventPlayerCollisionWithPed e(3, 0.5f, nullptr, normal, pos,
                                       1, 2);
        CEvent* clone = e.Clone();
        auto* pc =
            static_cast<CEventPlayerCollisionWithPed*>(clone);
        CHECK(pc && !pc->m_pOtherPed && pc->GetEventType() == 4);
        delete clone;
        CHECK(S.baseDtorCalls == 1 && !S.baseDtorOther);
        CHECK(S.eventDeleteCalls == 1);
    }

    if (failures == 0)
        std::printf("test_event_player_collision_with_ped: OK\n");
    return failures ? 1 : 0;
}
