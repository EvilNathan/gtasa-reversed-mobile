// Host test for CEventSoundQuiet (reversed, not verified).
#include "../source/game/Events/EventSoundQuiet.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <limits>

// Every external below is already reversed elsewhere, so all
// stubs are weak (attribute in front of the out-of-line
// definition) and the real definitions win when linked
// together. No libc/libm/std::/global new/delete stubs, and
// no vtable/typeinfo stubs for CEventSoundQuiet itself: base
// vtables come from defining the base member functions below.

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
    const void* registerRefThis = nullptr;
    const void* registerRefAddr = nullptr;
    const void* cleanUpRefThis = nullptr;
    const void* cleanUpRefAddr = nullptr;
    int isPlayer = 0, isPlayerCalls = 0;
    int isAlive = 1, isAliveCalls = 0;
    const void* currentEvent = nullptr;
    int getCurrentCalls = 0;
    const void* getCurrentThis = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void* ref) {
    ++S.registerRef;
    S.registerRefThis = self;
    S.registerRefAddr = ref;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void* ref) {
    ++S.cleanUpRef;
    S.cleanUpRefThis = self;
    S.cleanUpRefAddr = ref;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_player(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) void* stub_is_player(const void*) {
    ++S.isPlayerCalls;
    return asBool(S.isPlayer);
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void*) {
    ++S.isAliveCalls;
    return asBool(S.isAlive);
}
extern "C" __attribute__((weak)) void*
stub_get_current_event(const void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
extern "C" __attribute__((weak)) void*
stub_get_current_event(const void* self) {
    ++S.getCurrentCalls;
    S.getCurrentThis = self;
    return const_cast<void*>(S.currentEvent);
}
__attribute__((weak)) uint32 stub_timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");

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
// Faithful to the reversed CEvent::GetSoundLevel (0x441438)
// for the paths this test reaches: entity is always nullptr,
// and type 62 measures from the position at this+0x28.
__attribute__((weak)) float
CEvent::GetSoundLevel(const CEntity* entity,
                      const CVector& pos) const {
    if (entity && GetSourceEntity() == entity)
        return 0.0f;
    if (GetLocalSoundLevel() == 0.0f)
        return 0.0f;
    float dist;
    if (GetEventType() == 62) {
        const CVector& eventPos = *reinterpret_cast<const CVector*>(
            reinterpret_cast<const char*>(this) + 0x28);
        const float dx = pos.x - eventPos.x;
        const float dy = pos.y - eventPos.y;
        const float dz = pos.z - eventPos.z;
        dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    } else {
        dist = 1000.0f;
    }
    dist = std::fmax(dist, 1.0f);
    return GetLocalSoundLevel() - 10.0f * std::log10(dist * dist) +
           dist / -100.0f;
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

// A current event of a different type, for AffectsPed.
struct FakeEvent : CEventEditableResponse {
    int32 GetEventType() const override { return 15; }
    int32 GetEventPriority() const override { return 0; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* CloneEditable() const override { return nullptr; }
};

template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

int main() {
    char* entity = static_cast<char*>(std::calloc(1, 0x100));
    char* entity2 = static_cast<char*>(std::calloc(1, 0x100));
    char* matrix = static_cast<char*>(std::calloc(1, 0x100));
    char* ped = static_cast<char*>(std::calloc(1, 0x600));
    char* intelligence = static_cast<char*>(std::calloc(1, 0x100));
    CEntity* entityPtr = reinterpret_cast<CEntity*>(entity);
    CEntity* entity2Ptr = reinterpret_cast<CEntity*>(entity2);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    // Ped at origin (no matrix), intelligence at +0x538.
    at<void*>(ped, 0x538) = intelligence;
    stub_timerMs = 777000;

    // ---- ctor with explicit time / dtor / accessors ----
    {
        CEventSoundQuiet ev(entityPtr, 60.0f, 1234,
                            CVector(1.0f, 2.0f, 3.0f));
        CHECK(S.registerRef == 1);
        CHECK(S.registerRefThis == entity);
        CHECK(S.registerRefAddr == &ev.m_pEntityMakingSound);
        CHECK(ev.m_pEntityMakingSound == entityPtr);
        CHECK(ev.m_Volume == 60.0f && ev.GetVolume() == 60.0f);
        CHECK(ev.m_iTimeHeard == 1234 && ev.GetTimeHeard() == 1234);
        CHECK(ev.m_vTargetPosAtHeardTime.x == 1.0f &&
              ev.GetTargetPosAtHeardTime().y == 2.0f &&
              ev.m_vTargetPosAtHeardTime.z == 3.0f);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.m_bWitnessedFirstHand && ev.m_iTaskType == 200 &&
              ev.m_iFacialTaskType == -1);
        CHECK(ev.GetEventType() == 62);
        CHECK(ev.GetEventPriority() == 8);
        CHECK(ev.GetLifeTime() == 0);
        CHECK(ev.HasEditableResponse()); // inherited
        CHECK(ev.GetSourceEntity() == entityPtr);
        CHECK(ev.GetLocalSoundLevel() == 60.0f);
        CHECK(ev.CanBeInterruptedBySameEvent());
    }
    CHECK(S.cleanUpRef == 1);
    CHECK(S.cleanUpRefThis == entity);

    // ---- ctor time -1: timer stamp + entity position ----
    // No matrix: position from entity+0x08.
    at<CVector>(entity, 0x08) = CVector(4.0f, 5.0f, 6.0f);
    {
        CEventSoundQuiet ev(entityPtr, 55.0f, -1,
                            CVector(9.0f, 9.0f, 9.0f));
        CHECK(ev.m_iTimeHeard == 777000);
        CHECK(ev.m_vTargetPosAtHeardTime.x == 4.0f &&
              ev.m_vTargetPosAtHeardTime.y == 5.0f &&
              ev.m_vTargetPosAtHeardTime.z == 6.0f);
    }
    // With matrix: translation at matrix+0x30 wins.
    at<void*>(entity, 0x18) = matrix;
    at<CVector>(matrix, 0x30) = CVector(7.0f, 8.0f, 9.0f);
    {
        CEventSoundQuiet ev(entityPtr, 55.0f, -1,
                            CVector(0.0f, 0.0f, 0.0f));
        CHECK(ev.m_vTargetPosAtHeardTime.x == 7.0f &&
              ev.m_vTargetPosAtHeardTime.z == 9.0f);
    }
    at<void*>(entity, 0x18) = nullptr;

    // ---- null entity, explicit time: no register/cleanup ----
    {
        const int reg = S.registerRef, clean = S.cleanUpRef;
        CEventSoundQuiet ev(nullptr, 0.0f, 42,
                            CVector(0.0f, 0.0f, 0.0f));
        CHECK(S.registerRef == reg);
        CHECK(S.cleanUpRef == clean);
        CHECK(ev.GetSourceEntity() == nullptr);
        // Quirk: null source affects a live non-player ped
        // even at volume 0, without asking the history.
        const int cur = S.getCurrentCalls;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.getCurrentCalls == cur);
    }
    CHECK(S.cleanUpRef == 3); // only the two entity events above

    // ---- CloneEditable ----
    {
        CEventSoundQuiet ev(entityPtr, 60.0f, 1234,
                            CVector(1.0f, 2.0f, 3.0f));
        ev.m_iTaskType = 5;
        ev.m_iFacialTaskType = 6;
        ev.m_bWitnessedFirstHand = false;
        ev.m_iAccumulatedTime = 99;
        const int reg = S.registerRef;
        CEvent* cloneBase = ev.CloneEditable();
        CHECK(cloneBase != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.registerRef == reg + 1); // re-registered
        CEventSoundQuiet* clone =
            static_cast<CEventSoundQuiet*>(cloneBase);
        CHECK(clone->m_pEntityMakingSound == entityPtr);
        CHECK(clone->m_Volume == 60.0f);
        CHECK(clone->m_iTimeHeard == 1234);
        CHECK(clone->m_vTargetPosAtHeardTime.x == 1.0f);
        // Editable fields reset by the plain ctor (quirk).
        CHECK(clone->m_iTaskType == 200 &&
              clone->m_iFacialTaskType == -1 &&
              clone->m_bWitnessedFirstHand &&
              clone->m_iAccumulatedTime == 0);
        // Stored -1 time is re-stamped and position re-read.
        clone->m_iTimeHeard = -1;
        clone->m_vTargetPosAtHeardTime = CVector(9.0f, 9.0f, 9.0f);
        CEvent* clone2Base = clone->CloneEditable();
        CEventSoundQuiet* clone2 =
            static_cast<CEventSoundQuiet*>(clone2Base);
        CHECK(clone2->m_iTimeHeard == 777000);
        CHECK(clone2->m_vTargetPosAtHeardTime.x == 4.0f);
        delete clone2Base;
        delete cloneBase;
        CHECK(S.eventDeleteCalls == 2);
    }

    // ---- AffectsPed gates ----
    {
        CEventSoundQuiet ev(entityPtr, 60.0f, 5000,
                            CVector(0.0f, 0.0f, 0.0f));
        S.currentEvent = nullptr;
        CHECK(ev.AffectsPed(pedPtr)); // loud, no current event
        CHECK(S.getCurrentThis == intelligence + 0x70);

        S.isPlayer = 1;
        const int aliveCalls = S.isAliveCalls;
        CHECK(!ev.AffectsPed(pedPtr)); // player: never affected
        CHECK(S.isAliveCalls == aliveCalls); // IsAlive not asked
        S.isPlayer = 0;

        S.isAlive = 0;
        CHECK(!ev.AffectsPed(pedPtr)); // dead ped
        S.isAlive = 1;

        // Too quiet at the ped: history is not consulted.
        CEventSoundQuiet quiet(entityPtr, 20.0f, 5000,
                               CVector(0.0f, 0.0f, 0.0f));
        const int cur = S.getCurrentCalls;
        CHECK(!quiet.AffectsPed(pedPtr));
        CHECK(S.getCurrentCalls == cur);

        // NaN volume fails the >= 30 gate.
        CEventSoundQuiet nanEv(
            entityPtr, std::numeric_limits<float>::quiet_NaN(),
            5000, CVector(0.0f, 0.0f, 0.0f));
        CHECK(!nanEv.AffectsPed(pedPtr));

        // Ped matrix position is used when a matrix exists:
        // 100 units away drops 60 to about 19, below 30.
        char* pedMatrix = static_cast<char*>(std::calloc(1, 0x100));
        at<void*>(ped, 0x18) = pedMatrix;
        at<CVector>(pedMatrix, 0x30) = CVector(100.0f, 0.0f, 0.0f);
        CHECK(!ev.AffectsPed(pedPtr));
        at<void*>(ped, 0x18) = nullptr;
        std::free(pedMatrix);
    }

    // ---- AffectsPed vs a current event ----
    {
        CEventSoundQuiet ev(entityPtr, 60.0f, 5000,
                            CVector(0.0f, 0.0f, 0.0f));

        FakeEvent fake;
        S.currentEvent = &fake;
        CHECK(ev.AffectsPed(pedPtr)); // different type

        // Same source, 1000 ms later, barely louder: suppressed.
        CEventSoundQuiet curClose(entityPtr, 59.0f, 4000,
                                  CVector(0.0f, 0.0f, 0.0f));
        S.currentEvent = &curClose;
        CHECK(!ev.AffectsPed(pedPtr));
        // At least 3 louder: affects.
        CEventSoundQuiet curQuiet(entityPtr, 56.9f, 4000,
                                  CVector(0.0f, 0.0f, 0.0f));
        S.currentEvent = &curQuiet;
        CHECK(ev.AffectsPed(pedPtr));
        CEventSoundQuiet curAlmost(entityPtr, 57.1f, 4000,
                                   CVector(0.0f, 0.0f, 0.0f));
        S.currentEvent = &curAlmost;
        CHECK(!ev.AffectsPed(pedPtr));

        // Different source: no suppression.
        CEventSoundQuiet curOther(entity2Ptr, 59.0f, 4000,
                                  CVector(0.0f, 0.0f, 0.0f));
        S.currentEvent = &curOther;
        CHECK(ev.AffectsPed(pedPtr));

        // >= 2000 ms later and positions >= 1 apart: escape,
        // loudness is not compared.
        CEventSoundQuiet curFar(entityPtr, 59.0f, 1000,
                                CVector(10.0f, 0.0f, 0.0f));
        S.currentEvent = &curFar;
        CHECK(ev.AffectsPed(pedPtr));
        // >= 2000 ms later but positions < 1 apart: compared.
        CEventSoundQuiet curNear(entityPtr, 59.0f, 1000,
                                 CVector(0.5f, 0.0f, 0.0f));
        S.currentEvent = &curNear;
        CHECK(!ev.AffectsPed(pedPtr));
        // Exactly 2000 ms and exactly 1.0 apart: escape (>=).
        CEventSoundQuiet curEdge(entityPtr, 59.0f, 3000,
                                 CVector(1.0f, 0.0f, 0.0f));
        S.currentEvent = &curEdge;
        CHECK(ev.AffectsPed(pedPtr));

        // Negative time difference (< 2000): compared.
        CEventSoundQuiet evOld(entityPtr, 60.0f, 1000,
                               CVector(0.0f, 0.0f, 0.0f));
        S.currentEvent = &curClose; // heard at 4000
        CHECK(!evOld.AffectsPed(pedPtr));

        // int32 wraparound: INT_MIN - 1 wraps to a large
        // positive difference, so the distance escape applies.
        CEventSoundQuiet evWrap(
            entityPtr, 60.0f,
            std::numeric_limits<int32>::min(),
            CVector(0.0f, 0.0f, 0.0f));
        CEventSoundQuiet curWrap(entityPtr, 59.0f, 1,
                                 CVector(10.0f, 0.0f, 0.0f));
        S.currentEvent = &curWrap;
        CHECK(evWrap.AffectsPed(pedPtr));

        S.currentEvent = nullptr;
    }

    std::free(entity);
    std::free(entity2);
    std::free(matrix);
    std::free(ped);
    std::free(intelligence);
    if (failures) {
        std::printf("%d failures\n", failures);
        return 1;
    }
    std::printf("all checks passed\n");
    return 0;
}
