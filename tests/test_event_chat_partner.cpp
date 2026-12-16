// Host test for CEventChatPartner (reversed, not verified).
#include "../source/game/Events/EventChatPartner.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>

// Every external used by EventChatPartner.cpp is already
// reversed elsewhere (CEntity reference bookkeeping,
// CPed::IsAlive, CEvent), so all stubs here are weak
// (attribute in front of the out-of-line definition) and the
// real definitions win when linked together; no
// not-yet-reversed externals, so no strong stubs. No
// libc/libm/std::/global new/delete stubs, and no
// vtable/typeinfo stubs for CEventChatPartner itself: the
// base vtable comes from defining the base member functions
// below.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& at(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

struct State {
    int registerRef = 0, cleanUpRef = 0;
    void* lastRegisterThis = nullptr;
    void* lastRegisterSlot = nullptr;
    void* lastCleanUpThis = nullptr;
    void* lastCleanUpSlot = nullptr;
    int isAliveCalls = 0;
    const void* lastIsAlivePed = nullptr;
    int eventNewCalls = 0, eventDeleteCalls = 0;
    std::size_t lastNewSize = 0;
};
static State S;

static void* asBool(int v) {
    return reinterpret_cast<void*>(static_cast<uintptr_t>(v));
}

// ---- weak stubs: already reversed elsewhere ----------------------
extern "C" __attribute__((weak)) void* stub_register_ref(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_register_ref(void* self,
                                                          void* slot) {
    ++S.registerRef;
    S.lastRegisterThis = self;
    S.lastRegisterSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
extern "C" __attribute__((weak)) void* stub_cleanup_ref(void* self,
                                                         void* slot) {
    ++S.cleanUpRef;
    S.lastCleanUpThis = self;
    S.lastCleanUpSlot = slot;
    return nullptr;
}
extern "C" __attribute__((weak)) void* stub_is_alive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
extern "C" __attribute__((weak)) void* stub_is_alive(const void* ped) {
    ++S.isAliveCalls;
    S.lastIsAlivePed = ped;
    // Raw IsAlive result stored at +0x600 in the fake ped.
    return asBool(at<int>(const_cast<void*>(ped), 0x600));
}

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone, real ones win when
// linked together. GetSourceEntity/HasEditableResponse keep
// the base behaviour (nullptr/false), which is exactly what
// CEventChatPartner inherits in the target (quirk).
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
__attribute__((weak)) void* CEvent::operator new(std::size_t size) noexcept {
    ++S.eventNewCalls;
    S.lastNewSize = size;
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

// ---- fake objects -------------------------------------------------
static char* fakePed(int aliveRaw) {
    char* p = static_cast<char*>(std::calloc(1, 0x1000));
    at<int>(p, 0x600) = aliveRaw;
    return p;
}

int main() {
    char* ped = fakePed(1);
    char* other = fakePed(1);
    CPed* pedPtr = reinterpret_cast<CPed*>(ped);
    CPed* otherPtr = reinterpret_cast<CPed*>(other);

    // ---- ctor / dtor / accessors (leader) ----
    {
        CEventChatPartner ev(true, otherPtr);
        CHECK(S.registerRef == 1);
        CHECK(S.lastRegisterThis == other);
        CHECK(S.lastRegisterSlot == &ev.m_pOtherPed);
        CHECK(ev.m_bIsLeader && ev.IsLeader());
        CHECK(ev.m_pOtherPed == otherPtr);
        CHECK(ev.GetOtherPed() == otherPtr);
        CHECK(ev.m_iAccumulatedTime == 0 && !ev.m_bIsPersistent);
        CHECK(ev.GetEventType() == 19);
        CHECK(ev.GetEventPriority() == 5);
        CHECK(ev.GetLifeTime() == 0);
        // Inherited slots, not overridden (quirk).
        CHECK(!ev.HasEditableResponse());
        CHECK(ev.GetSourceEntity() == nullptr);
        // Virtual dispatch through the base.
        CEvent* base = &ev;
        CHECK(base->GetEventType() == 19);
        CHECK(base->GetEventPriority() == 5);
        CHECK(base->AffectsPed(pedPtr));
    }
    CHECK(S.cleanUpRef == 1);
    CHECK(S.lastCleanUpThis == other);

    // ---- follower + null partner: no reference bookkeeping ----
    {
        CEventChatPartner ev(false, nullptr);
        CHECK(S.registerRef == 1); // unchanged
        CHECK(!ev.m_bIsLeader && !ev.IsLeader());
        CHECK(ev.GetOtherPed() == nullptr);
    }
    CHECK(S.cleanUpRef == 1); // unchanged

    // ---- AffectsPed gates ----
    {
        CEventChatPartner ev(true, otherPtr);
        at<int>(ped, 0x600) = 1;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.lastIsAlivePed == ped);
        // Other ped dead: still affects (quirk, never asked).
        at<int>(other, 0x600) = 0;
        const int aliveBefore = S.isAliveCalls;
        CHECK(ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == aliveBefore + 1); // only ped asked
        // ped == other ped: no special case (quirk).
        at<int>(other, 0x600) = 1;
        CHECK(ev.AffectsPed(otherPtr));
        // Dead ped: false, bit 0 only (2 = dead, 3 = alive).
        at<int>(ped, 0x600) = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 2;
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 3;
        CHECK(ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 1;
    }
    {
        // Null partner never affects, even a live ped; IsAlive
        // is still asked first.
        CEventChatPartner ev(false, nullptr);
        const int aliveBefore = S.isAliveCalls;
        CHECK(!ev.AffectsPed(pedPtr));
        CHECK(S.isAliveCalls == aliveBefore + 1);
        at<int>(ped, 0x600) = 0;
        CHECK(!ev.AffectsPed(pedPtr));
        at<int>(ped, 0x600) = 1;
    }
    {
        // Leader flag does not gate AffectsPed (quirk).
        CEventChatPartner leader(true, otherPtr);
        CEventChatPartner follower(false, otherPtr);
        CHECK(leader.AffectsPed(pedPtr) ==
              follower.AffectsPed(pedPtr));
    }

    // ---- Clone: fields carry, base state resets (quirk) ----
    {
        CEventChatPartner ev(false, otherPtr);
        ev.m_iAccumulatedTime = 99;
        ev.m_bIsPersistent = true;
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.eventNewCalls == 1);
        CHECK(S.lastNewSize == sizeof(CEventChatPartner));
        CHECK(S.registerRef == refsBefore + 1); // fresh reference
        CEventChatPartner* c =
            static_cast<CEventChatPartner*>(clone);
        CHECK(c != &ev);
        CHECK(!c->m_bIsLeader && !c->IsLeader());
        CHECK(c->m_pOtherPed == otherPtr);
        CHECK(c->m_iAccumulatedTime == 0 && !c->m_bIsPersistent);
        CHECK(c->GetEventType() == 19);
        CHECK(c->AffectsPed(pedPtr));
        const int cleanBefore = S.cleanUpRef;
        delete clone; // D0 -> CEvent::operator delete
        CHECK(S.cleanUpRef == cleanBefore + 1);
        CHECK(S.eventDeleteCalls == 1);
    }
    {
        // Clone of a leader/null-partner event.
        CEventChatPartner ev(true, nullptr);
        const int refsBefore = S.registerRef;
        CEvent* clone = ev.Clone();
        CHECK(clone != nullptr);
        CHECK(S.registerRef == refsBefore); // null: no register
        CEventChatPartner* c =
            static_cast<CEventChatPartner*>(clone);
        CHECK(c->IsLeader() && c->GetOtherPed() == nullptr);
        CHECK(!c->AffectsPed(pedPtr));
        const int cleanBefore = S.cleanUpRef;
        delete clone;
        CHECK(S.cleanUpRef == cleanBefore); // null: no cleanup
    }

    if (failures == 0)
        std::printf("test_event_chat_partner: OK\n");
    return failures ? 1 : 0;
}
