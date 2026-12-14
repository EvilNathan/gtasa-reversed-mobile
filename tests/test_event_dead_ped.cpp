// Host test for CEventDeadPed (reversed, not verified).
#undef NDEBUG
#include "../source/game/Events/EventDeadPed.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// All externals are already reversed elsewhere, so every stub is
// weak (attribute in front of the out-of-line definition) and the
// real definitions win when linked together. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs: base
// vtables come from defining the base members below.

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
    void* registerSelf = nullptr;
    void** registerSlot = nullptr;
    int isAlive = 1, isAliveCalls = 0;
    uintptr_t isLooking = 0; // raw return, low byte is what counts
    int isLookingCalls = 0, getLookAtCalls = 0;
    void* lookAtEntity = nullptr;
    const void* ikSelf = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
};
static State S;

static void* asBool(uintptr_t v) {
    return reinterpret_cast<void*>(v);
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void* slot) {
    ++S.registerRef;
    S.registerSelf = self;
    S.registerSlot = static_cast<void**>(slot);
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*) {
    ++S.cleanUpRef;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(void*) {
    ++S.isAliveCalls;
    return asBool(static_cast<uintptr_t>(S.isAlive));
}
extern "C" __attribute__((weak)) void* stub_is_looking(void*, void*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
extern "C" __attribute__((weak)) void* stub_is_looking(void* self,
                                                        void*) {
    ++S.isLookingCalls;
    S.ikSelf = self;
    return asBool(S.isLooking);
}
extern "C" __attribute__((weak)) void* stub_get_look_at(void*, void*)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
extern "C" __attribute__((weak)) void* stub_get_look_at(void* self,
                                                        void*) {
    ++S.getLookAtCalls;
    S.ikSelf = self;
    return S.lookAtEntity;
}
__attribute__((weak)) char g_ikChainMan[16];

// CEvent / CEventEditableResponse are reversed in Events/Event.cpp
// and Events/EventEditableResponse.cpp: weak definitions here so
// this test links standalone, real ones win when linked together.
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
    auto* clone =
        static_cast<CEventEditableResponse*>(CloneEditable());
    clone->m_iTaskType = m_iTaskType;
    clone->m_iFacialTaskType = m_iFacialTaskType;
    clone->m_bWitnessedFirstHand = m_bWitnessedFirstHand;
    return clone;
}
__attribute__((weak)) bool CEventEditableResponse::
    HasEditableResponse() const {
    return true;
}

// Fake CPed: only the offsets AffectsPed reads.
struct FakePed {
    alignas(8) char buf[0x600];
    alignas(8) char matrix[0x40];
    FakePed() { std::memset(buf, 0, sizeof(buf)); resetMatrix(); }
    void resetMatrix() {
        std::memset(matrix, 0, sizeof(matrix));
        *reinterpret_cast<char**>(buf + 0x18) = matrix;
        setForward(1.0f, 0.0f, 0.0f);
    }
    CPed* ped() { return reinterpret_cast<CPed*>(buf); }
    void setSimplePos(float x, float y, float z) {
        float* p = reinterpret_cast<float*>(buf + 0x8);
        p[0] = x; p[1] = y; p[2] = z;
    }
    void setMatrixPos(float x, float y, float z) {
        float* p = reinterpret_cast<float*>(matrix + 0x30);
        p[0] = x; p[1] = y; p[2] = z;
    }
    void setForward(float x, float y, float z) {
        float* p = reinterpret_cast<float*>(matrix + 0x10);
        p[0] = x; p[1] = y; p[2] = z;
    }
    void setNoMatrix() { *reinterpret_cast<char**>(buf + 0x18) = nullptr; }
    void setInWater(bool v) { buf[0x65] = v ? 1 : 0; }
    void setKilledByStealth(bool v) { buf[0x58D] = v ? 1 : 0; }
};

int main() {
    FakePed dead, ped, other;
    ped.setMatrixPos(0, 0, 0);
    dead.setMatrixPos(10, 0, 0);

    // Ctor / getters / dtor.
    {
        S = State{};
        CEventDeadPed e(dead.ped(), true, 12345);
        CHECK(e.m_pDeadPed == dead.ped());
        CHECK(e.m_bHasDrowned && e.m_iTimeOfDeath == 12345);
        CHECK(e.GetDeadPed() == dead.ped());
        CHECK(e.HasDrowned() && e.GetTimeOfDeath() == 12345);
        CHECK(e.m_iAccumulatedTime == 0 && !e.m_bIsPersistent);
        CHECK(e.m_bWitnessedFirstHand && e.m_iTaskType == 200);
        CHECK(e.m_iFacialTaskType == -1);
        CHECK(S.registerRef == 1 && S.registerSelf == dead.buf);
        CHECK(S.registerSlot ==
              reinterpret_cast<void**>(&e.m_pDeadPed));
        CHECK(e.GetEventType() == 11);
        CHECK(e.GetEventPriority() == 15);
        CHECK(e.GetLifeTime() == 0);
        CHECK(std::fabs(e.GetLocalSoundLevel() - 60.0f) < 1e-5f);
        CHECK(e.GetSourceEntity() ==
              reinterpret_cast<CEntity*>(dead.buf));
        CHECK(e.HasEditableResponse());
        CHECK(!e.IsCriminalEvent()); // inherited CEvent body
        CHECK(CEventDeadPed::ms_fNoticeDeadPedRange == 20.0f);
        CHECK(CEventDeadPed::ms_fNoticeStealthDeadPedRange == 8.0f);
    }
    CHECK(S.cleanUpRef == 1);

    // Null dead ped: no registration/cleanup, never affects.
    {
        S = State{};
        CEventDeadPed e(nullptr, false, 0);
        CHECK(S.registerRef == 0);
        CHECK(e.GetSourceEntity() == nullptr);
        CHECK(!e.AffectsPed(ped.ped()));
        CHECK(S.isAliveCalls == 0); // short-circuits first
    }
    CHECK(S.cleanUpRef == 0);

    // AffectsPed gates.
    {
        S = State{};
        CEventDeadPed e(dead.ped(), false, 0);
        CHECK(!e.AffectsPed(dead.ped())); // self
        CHECK(S.isAliveCalls == 0);
        S.isAlive = 0;
        CHECK(!e.AffectsPed(ped.ped()));
        S.isAlive = 1;
        CHECK(e.AffectsPed(ped.ped())); // 10 < 20, not looking
        CHECK(S.ikSelf == g_ikChainMan);
        CHECK(S.getLookAtCalls == 0);

        // IsLooking low byte only: 0x100 counts as not looking.
        S.isLooking = 0x100;
        S.lookAtEntity = dead.buf;
        CHECK(e.AffectsPed(ped.ped()));
        CHECK(S.getLookAtCalls == 0);
        // Looking at the dead ped already: no new event.
        S.isLooking = 1;
        CHECK(!e.AffectsPed(ped.ped()));
        CHECK(S.getLookAtCalls == 1);
        // Looking elsewhere: still affected.
        S.lookAtEntity = other.buf;
        CHECK(e.AffectsPed(ped.ped()));

        // Dead ped in water gates, even though m_bHasDrowned is
        // false here; and m_bHasDrowned=true alone does not gate.
        S.isLooking = 0;
        dead.setInWater(true);
        CHECK(!e.AffectsPed(ped.ped()));
        dead.setInWater(false);
        CEventDeadPed drowned(dead.ped(), true, 999);
        CHECK(drowned.AffectsPed(ped.ped()));
    }

    // Distance: strict < 20, matrix position wins over simple.
    {
        S = State{};
        CEventDeadPed e(dead.ped(), false, 0);
        dead.setMatrixPos(19.9f, 0, 0);
        CHECK(e.AffectsPed(ped.ped()));
        dead.setMatrixPos(20, 0, 0); // distSq == 400, strict
        CHECK(!e.AffectsPed(ped.ped()));
        dead.setMatrixPos(0, 0, 21);
        CHECK(!e.AffectsPed(ped.ped()));
        dead.setSimplePos(1, 0, 0); // ignored while matrix present
        CHECK(!e.AffectsPed(ped.ped()));
        dead.setNoMatrix(); // simple position used
        CHECK(e.AffectsPed(ped.ped()));
        dead.resetMatrix();
        dead.setMatrixPos(10, 0, 0);
        // NaN distance ends false.
        dead.setMatrixPos(std::nanf(""), 0, 0);
        CHECK(!e.AffectsPed(ped.ped()));
        dead.setMatrixPos(10, 0, 0);
    }

    // Stealth-killed: range 8 (inclusive via > gate) + facing.
    {
        S = State{};
        CEventDeadPed e(dead.ped(), false, 0);
        dead.setKilledByStealth(true);
        dead.setMatrixPos(7, 0, 0);
        ped.setForward(1, 0, 0); // facing the dead ped
        CHECK(e.AffectsPed(ped.ped()));
        ped.setForward(-1, 0, 0); // facing away
        CHECK(!e.AffectsPed(ped.ped()));
        ped.setForward(0, 1, 0); // dot == 0 passes
        CHECK(e.AffectsPed(ped.ped()));
        ped.setForward(1, 0, 0);
        dead.setMatrixPos(8, 0, 0); // distSq == 64, not > 64
        CHECK(e.AffectsPed(ped.ped()));
        dead.setMatrixPos(9, 0, 0); // inside 20, outside stealth 8
        CHECK(!e.AffectsPed(ped.ped()));
        dead.setKilledByStealth(false);
        ped.setForward(-1, 0, 0); // facing irrelevant normally
        CHECK(e.AffectsPed(ped.ped()));
        dead.setMatrixPos(10, 0, 0);
        ped.setForward(1, 0, 0);
    }

    // CloneEditable resets editable fields; inherited Clone()
    // copies them over the clone afterwards.
    {
        S = State{};
        CEventDeadPed e(dead.ped(), true, 777);
        e.m_iAccumulatedTime = 99;
        e.m_iTaskType = 42;
        e.m_iFacialTaskType = 7;
        e.m_bWitnessedFirstHand = false;

        CEvent* raw = e.CloneEditable();
        CHECK(raw && S.eventNewCalls == 1);
        auto* rawClone = static_cast<CEventDeadPed*>(raw);
        CHECK(rawClone->m_pDeadPed == dead.ped());
        CHECK(rawClone->m_bHasDrowned);
        CHECK(rawClone->m_iTimeOfDeath == 777);
        CHECK(rawClone->m_iAccumulatedTime == 0);
        CHECK(rawClone->m_iTaskType == 200);
        CHECK(rawClone->m_iFacialTaskType == -1);
        CHECK(rawClone->m_bWitnessedFirstHand);
        delete raw;
        CHECK(S.eventDeleteCalls == 1);

        CEvent* cloned = e.Clone();
        auto* clone = static_cast<CEventDeadPed*>(cloned);
        CHECK(clone->m_iTaskType == 42);
        CHECK(clone->m_iFacialTaskType == 7);
        CHECK(!clone->m_bWitnessedFirstHand);
        CHECK(clone->m_iAccumulatedTime == 0); // not copied
        delete cloned;
        CHECK(S.eventDeleteCalls == 2);
        // Each clone registered the reference again.
        CHECK(S.registerRef == 1 + 1 + 1);
        CHECK(S.cleanUpRef == 2);
    }

    if (failures == 0)
        std::printf("test_event_dead_ped: all checks passed\n");
    return failures ? 1 : 0;
}
