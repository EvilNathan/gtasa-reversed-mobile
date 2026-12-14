// Host test for CEventStuckInAir (reversed, not verified).
#include "../source/game/Events/EventStuckInAir.h"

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

// CEvent, CEntity::RegisterReference/CleanUpOldReference and
// CEventHandler::GetCurrentEventType are already reversed
// elsewhere (Events/Event.cpp, Core/Entity.cpp,
// Events/EventHandler.cpp): weak definitions here so this test
// links standalone, real ones win when linked together. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs for
// CEventStuckInAir itself.
static int eventNewCalls = 0, eventDeleteCalls = 0;
static int registerCalls = 0, cleanUpCalls = 0;
static void* lastRegisterThis = nullptr;
static void* lastRegisterRef = nullptr;
static void* lastCleanUpThis = nullptr;
static void* lastCleanUpRef = nullptr;
static int32 stubCurrentEventType = -1;
static int getCurrentCalls = 0;
static const void* lastHandlerThis = nullptr;

__attribute__((weak)) void* stub_RegisterReference(void* self,
                                                   void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
__attribute__((weak)) void* stub_RegisterReference(void* self,
                                                   void** ref) {
    ++registerCalls;
    lastRegisterThis = self;
    lastRegisterRef = ref;
    return self;
}
__attribute__((weak)) void* stub_CleanUpOldReference(void* self,
                                                     void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
__attribute__((weak)) void* stub_CleanUpOldReference(void* self,
                                                     void** ref) {
    ++cleanUpCalls;
    lastCleanUpThis = self;
    lastCleanUpRef = ref;
    return self;
}
__attribute__((weak)) int32 stub_GetCurrentEventType(const void* self)
    asm("_ZNK13CEventHandler19GetCurrentEventTypeEv");
__attribute__((weak)) int32 stub_GetCurrentEventType(
    const void* self) {
    ++getCurrentCalls;
    lastHandlerThis = self;
    return stubCurrentEventType;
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

// Fake CPed / CPedIntelligence storage at the DWARF offsets the
// implementation reads: ped+0x538 intelligence, ped+0x584
// ped flags, intelligence+0xD8 event-group count,
// intelligence+0x412 stuck checker's m_nStuck.
alignas(8) char pedStorage[0x600];
alignas(8) char intelStorage[0x440];

template <typename T>
T& at(char* base, int offset) {
    return *reinterpret_cast<T*>(base + offset);
}

CPed* fakePed() {
    std::memset(pedStorage, 0, sizeof(pedStorage));
    std::memset(intelStorage, 0, sizeof(intelStorage));
    at<char*>(pedStorage, 0x538) = intelStorage;
    return reinterpret_cast<CPed*>(pedStorage);
}

struct FakeEvent : CEvent {
    int32 type;
    int32 priority;
    mutable int typeCalls = 0;
    mutable int priorityCalls = 0;
    FakeEvent(int32 t, int32 p) : type(t), priority(p) {}
    int32 GetEventType() const override {
        ++typeCalls;
        return type;
    }
    int32 GetEventPriority() const override {
        ++priorityCalls;
        return priority;
    }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
};

} // namespace

int main() {
    CPed* ped = fakePed();

    // Null ped: no registration, no cleanup, priority 63 and
    // GetCurrentEventType is never consulted.
    {
        CEventStuckInAir e(nullptr);
        CHECK(e.m_pPed == nullptr);
        CHECK(e.m_iAccumulatedTime == 0);
        CHECK(!e.m_bIsPersistent);
        CHECK(registerCalls == 0);
        const int before = getCurrentCalls;
        CHECK(e.GetEventPriority() == 63);
        CHECK(getCurrentCalls == before);
    }
    CHECK(cleanUpCalls == 0);

    // Ctor registers &m_pPed on the ped; dtor cleans it up.
    {
        CEventStuckInAir e(ped);
        CHECK(e.m_pPed == ped);
        CHECK(registerCalls == 1);
        CHECK(lastRegisterThis == pedStorage);
        CHECK(lastRegisterRef == &e.m_pPed);

        // Inline virtuals + inherited behaviour.
        CHECK(e.GetEventType() == 93);
        CHECK(e.GetLifeTime() == 0);
        CHECK(e.CanBeInterruptedBySameEvent());
        CHECK(!e.HasEditableResponse());
        CHECK(!e.IsCriminalEvent());
        CHECK(e.GetSourceEntity() == nullptr);

        // AffectsPed reads the argument ped: standing (flag
        // bit 0) suppresses it even with a stuck count; only
        // bit 0 of the flags byte is tested.
        at<uint16>(intelStorage, 0x412) = 2; // m_nStuck
        at<uint8>(pedStorage, 0x584) = 1;    // bIsStanding
        CHECK(!e.AffectsPed(ped));
        at<uint8>(pedStorage, 0x584) = 0xFE; // bit 0 clear
        CHECK(e.AffectsPed(ped));
        at<uint16>(intelStorage, 0x412) = 0;
        CHECK(!e.AffectsPed(ped));
        at<uint16>(intelStorage, 0x412) = 0xFFFF;
        CHECK(e.AffectsPed(ped));

        // GetEventPriority: 75 only when the current event is
        // not type 93 and the event group holds > 1 events.
        // The handler receiver is intelligence+0x68.
        stubCurrentEventType = 93;
        at<int32>(intelStorage, 0xD8) = 5;
        CHECK(e.GetEventPriority() == 63);
        CHECK(lastHandlerThis == intelStorage + 0x68);
        stubCurrentEventType = 10;
        at<int32>(intelStorage, 0xD8) = 2;
        CHECK(e.GetEventPriority() == 75);
        at<int32>(intelStorage, 0xD8) = 1;
        CHECK(e.GetEventPriority() == 63);
        at<int32>(intelStorage, 0xD8) = 0;
        CHECK(e.GetEventPriority() == 63);
        at<int32>(intelStorage, 0xD8) = -3;
        CHECK(e.GetEventPriority() == 63);
        stubCurrentEventType = -1; // no current event
        at<int32>(intelStorage, 0xD8) = 2;
        CHECK(e.GetEventPriority() == 75);

        // Clone re-registers the same ped but resets
        // accumulated time and persistence (quirk).
        e.m_iAccumulatedTime = 999;
        e.m_bIsPersistent = true;
        const int newsBefore = eventNewCalls;
        const int regsBefore = registerCalls;
        CEvent* cloneBase = e.Clone();
        CHECK(cloneBase != nullptr);
        CHECK(eventNewCalls == newsBefore + 1);
        CHECK(registerCalls == regsBefore + 1);
        auto* clone = static_cast<CEventStuckInAir*>(cloneBase);
        CHECK(clone->m_pPed == ped);
        CHECK(lastRegisterRef == &clone->m_pPed);
        CHECK(clone->m_iAccumulatedTime == 0);
        CHECK(!clone->m_bIsPersistent);
        CHECK(clone->GetEventType() == 93);
        const int deletesBefore = eventDeleteCalls;
        const int cleanBefore = cleanUpCalls;
        delete cloneBase; // D0 -> cleanup + CEvent::operator delete
        CHECK(cleanUpCalls == cleanBefore + 1);
        CHECK(lastCleanUpThis == pedStorage);
        CHECK(eventDeleteCalls == deletesBefore + 1);
    }
    CHECK(cleanUpCalls == 2); // clone + e
    CHECK(lastCleanUpThis == pedStorage);

    // TakesPriorityOver with this priority 63 (null ped).
    {
        CEventStuckInAir e(nullptr);
        // Other priority <= 73 and type != 93: true outright,
        // no second priority call.
        FakeEvent low(10, 73);
        CHECK(e.TakesPriorityOver(low));
        CHECK(low.priorityCalls == 1);
        CHECK(low.typeCalls == 1);
        // Other priority > 73: compare path, priority asked
        // twice; type never asked.
        FakeEvent high(10, 74);
        CHECK(!e.TakesPriorityOver(high));
        CHECK(high.priorityCalls == 2);
        CHECK(high.typeCalls == 0);
        // Same type 93: compare path even at low priority.
        FakeEvent sameLow(93, 63);
        CHECK(e.TakesPriorityOver(sameLow)); // 63 >= 63
        CHECK(sameLow.priorityCalls == 2);
        CHECK(sameLow.typeCalls == 1);
        FakeEvent sameMid(93, 73);
        CHECK(!e.TakesPriorityOver(sameMid)); // 63 < 73
        FakeEvent sameHigh(93, 64);
        CHECK(!e.TakesPriorityOver(sameHigh));
    }

    // TakesPriorityOver with this priority 75.
    {
        CPed* p = fakePed();
        stubCurrentEventType = 10;
        at<int32>(intelStorage, 0xD8) = 2;
        CEventStuckInAir e(p);
        CHECK(e.GetEventPriority() == 75);
        FakeEvent high(10, 74);
        CHECK(e.TakesPriorityOver(high)); // 75 >= 74
        FakeEvent equal(93, 75);
        CHECK(e.TakesPriorityOver(equal)); // >=, not >
        FakeEvent higher(93, 76);
        CHECK(!e.TakesPriorityOver(higher));
    }

    std::printf("test_event_stuck_in_air OK\n");
    return 0;
}
