// Host test for CEventEscalator (reversed, not verified).
#include "../source/game/Events/EventEscalator.h"

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            std::abort();                                               \
        }                                                               \
    } while (0)

// CEvent, CPed::IsAlive / IsPlayer and the MI_ESCALATORSTEP*
// globals are already reversed/defined elsewhere in this
// repo (Events/Event.cpp, Peds/Ped.cpp): weak definitions
// here so this test links standalone, real ones win when
// linked together. No libc/libm/std::/global new/delete/
// vtable/typeinfo stubs for CEventEscalator itself.
static int eventNewCalls = 0, eventDeleteCalls = 0;
static int isAliveCalls = 0, isPlayerCalls = 0;
static const void* lastIsAliveThis = nullptr;
static const void* lastIsPlayerThis = nullptr;
// Returned as raw words: the implementation tests bit 0
// only, so values like 2 (bit 0 clear) and 3 (bit 0 set)
// pin that down.
static void* stubIsAlive = reinterpret_cast<void*>(uintptr_t{1});
static void* stubIsPlayer = reinterpret_cast<void*>(uintptr_t{0});

__attribute__((weak)) uint16 MI_ESCALATORSTEP = 1655;
__attribute__((weak)) uint16 MI_ESCALATORSTEP8 = 1663;

__attribute__((weak)) void* stub_IsAlive(const void* self)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) void* stub_IsAlive(const void* self) {
    ++isAliveCalls;
    lastIsAliveThis = self;
    return stubIsAlive;
}
__attribute__((weak)) void* stub_IsPlayer(const void* self)
    asm("_ZNK4CPed8IsPlayerEv");
__attribute__((weak)) void* stub_IsPlayer(const void* self) {
    ++isPlayerCalls;
    lastIsPlayerThis = self;
    return stubIsPlayer;
}

__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(
    std::size_t size) noexcept {
    ++eventNewCalls;
    return std::calloc(1, size);
}
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
    ++eventDeleteCalls;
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

namespace {

// Fake CPed / CEntity storage at the DWARF offsets the
// implementation reads: ped+0x6F8 m_pEntityStandingOn,
// entity+0x32 m_nModelIndex (int16).
alignas(8) char pedStorage[0x710];
alignas(8) char entityStorage[0x40];

template <typename T>
T& at(char* base, int offset) {
    return *reinterpret_cast<T*>(base + offset);
}

CPed* fakePed(int16 modelIndex) {
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(entityStorage, 0, sizeof(entityStorage));
    at<char*>(pedStorage, 0x6F8) = entityStorage;
    at<int16>(entityStorage, 0x32) = modelIndex;
    return reinterpret_cast<CPed*>(pedStorage);
}

struct FakeEvent : CEvent {
    int32 type;
    int32 priority;
    mutable int typeCalls = 0;
    FakeEvent(int32 t, int32 p) : type(t), priority(p) {}
    int32 GetEventType() const override {
        ++typeCalls;
        return type;
    }
    int32 GetEventPriority() const override { return priority; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

void* word(uintptr_t v) { return reinterpret_cast<void*>(v); }

} // namespace

int main() {
    // Ctor clears the base fields; inline virtuals and
    // inherited behaviour (no editable response).
    {
        CEventEscalator e;
        CHECK(e.m_iAccumulatedTime == 0);
        CHECK(!e.m_bIsPersistent);
        CHECK(e.GetEventType() == 74);
        CHECK(e.GetEventPriority() == 56);
        CHECK(e.GetLifeTime() == 0);
        CHECK(!e.HasEditableResponse());
        CHECK(!e.CanBeInterruptedBySameEvent());
        CHECK(!e.IsCriminalEvent());
        CHECK(e.GetSourceEntity() == nullptr);
    }

    // TakesPriorityOver compares TYPES, not priorities
    // (quirk): wins over any different type even with a
    // far higher priority, loses to same type even with a
    // far lower priority. Other is asked exactly once.
    {
        CEventEscalator e;
        FakeEvent otherType(73, 100000);
        CHECK(e.TakesPriorityOver(otherType));
        CHECK(otherType.typeCalls == 1);
        FakeEvent sameType(74, -100000);
        CHECK(!e.TakesPriorityOver(sameType));
        CHECK(sameType.typeCalls == 1);
        CEventEscalator same;
        CHECK(!e.TakesPriorityOver(same));
    }

    // AffectsPed happy path: alive, non-player, standing
    // on either escalator-step model.
    {
        CEventEscalator e;
        stubIsAlive = word(1);
        stubIsPlayer = word(0);
        CPed* ped = fakePed(static_cast<int16>(MI_ESCALATORSTEP));
        CHECK(e.AffectsPed(ped));
        CHECK(lastIsAliveThis == pedStorage);
        CHECK(lastIsPlayerThis == pedStorage);
        ped = fakePed(static_cast<int16>(MI_ESCALATORSTEP8));
        CHECK(e.AffectsPed(ped));
        // Any other model does not count.
        ped = fakePed(1656);
        CHECK(!e.AffectsPed(ped));
        ped = fakePed(0);
        CHECK(!e.AffectsPed(ped));
    }

    // Sign/zero-extension quirk: the model index is read
    // sign-extended, the MI_* globals zero-extended, so a
    // global with bit 15 set can never match the same bit
    // pattern stored in the entity.
    {
        CEventEscalator e;
        const uint16 saved = MI_ESCALATORSTEP;
        MI_ESCALATORSTEP = 0x8001;
        CPed* ped = fakePed(static_cast<int16>(0x8001));
        CHECK(!e.AffectsPed(ped));
        MI_ESCALATORSTEP = saved;
        ped = fakePed(static_cast<int16>(saved));
        CHECK(e.AffectsPed(ped));
    }

    // Dead ped: rejected before IsPlayer is even asked.
    // Only bit 0 of IsAlive counts.
    {
        CEventEscalator e;
        CPed* ped = fakePed(static_cast<int16>(MI_ESCALATORSTEP));
        const int playerBefore = isPlayerCalls;
        stubIsAlive = word(0);
        CHECK(!e.AffectsPed(ped));
        stubIsAlive = word(2); // bit 0 clear
        CHECK(!e.AffectsPed(ped));
        CHECK(isPlayerCalls == playerBefore);
        stubIsAlive = word(3); // bit 0 set
        CHECK(e.AffectsPed(ped));
        stubIsAlive = word(1);
    }

    // Player ped: rejected even on an escalator step.
    // Only bit 0 of IsPlayer counts.
    {
        CEventEscalator e;
        CPed* ped = fakePed(static_cast<int16>(MI_ESCALATORSTEP));
        stubIsPlayer = word(1);
        CHECK(!e.AffectsPed(ped));
        stubIsPlayer = word(3); // bit 0 set
        CHECK(!e.AffectsPed(ped));
        stubIsPlayer = word(2); // bit 0 clear
        CHECK(e.AffectsPed(ped));
        stubIsPlayer = word(0);
    }

    // Standing on nothing: rejected.
    {
        CEventEscalator e;
        CPed* ped = fakePed(static_cast<int16>(MI_ESCALATORSTEP));
        at<char*>(pedStorage, 0x6F8) = nullptr;
        CHECK(!e.AffectsPed(ped));
    }

    // Clone resets accumulated time and persistence
    // (quirk). Delete runs D0.
    {
        CEventEscalator e;
        e.m_iAccumulatedTime = 999;
        e.m_bIsPersistent = true;
        const int newsBefore = eventNewCalls;
        CEvent* cloneBase = e.Clone();
        CHECK(cloneBase != nullptr);
        CHECK(eventNewCalls == newsBefore + 1);
        auto* clone = static_cast<CEventEscalator*>(cloneBase);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(clone->GetEventType() == 74);
        CHECK(clone->GetEventPriority() == 56);
        const int deletesBefore = eventDeleteCalls;
        delete cloneBase;
        CHECK(eventDeleteCalls == deletesBefore + 1);
    }

    std::printf("test_event_escalator OK\n");
    return 0;
}
