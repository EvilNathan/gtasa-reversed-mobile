// Host test for CEventSource::ComputeEventSourceType
// (reversed, not verified; the class's only ledger
// function).
#undef NDEBUG // CHECK below must stay live under -DNDEBUG too
#include "../source/game/Events/EventSource.h"

#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <initializer_list>

// Externals already reversed elsewhere (the CEvent base,
// CPedIntelligence::IsThreatenedBy/IsFriendlyWith,
// CPed::IsPlayer) get weak stubs, attribute in front of the
// out-of-line definition, so the real definitions win when
// linked together. The intelligence/player stubs return
// int32 so the bit-0-only tests of the original (tbz /
// and #1) can be exercised with non-bool values. The
// DWARF-declared CEventSource ctor has no symbol in the
// locked build (BELUM TERBUKTI), so it gets a strong inert
// test-only definition purely to instantiate the class; it
// is not asserted as original behaviour. No
// libc/libm/std::/global new/delete/vtable/typeinfo stubs,
// and no vptr asserts.

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

struct State {
    int32 threatenedVal = 0;
    int threatenedCalls = 0;
    const void* threatenedSelf = nullptr;
    const void* threatenedArg = nullptr;
    int32 friendlyVal = 0;
    int friendlyCalls = 0;
    const void* friendlySelf = nullptr;
    const void* friendlyArg = nullptr;
    int32 isPlayerVal = 0;
    int isPlayerCalls = 0;
    const void* isPlayerArg = nullptr;
    CEntity* source = nullptr;
    int getSourceCalls = 0;
};
static State S;

// ---- weak stubs: already reversed elsewhere ---------------------
extern "C" __attribute__((weak)) int32 stub_is_threatened_by(
    const void*, const void*)
    asm("_ZNK16CPedIntelligence14IsThreatenedByERK4CPed");
extern "C" __attribute__((weak)) int32 stub_is_threatened_by(
    const void* self, const void* ped) {
    ++S.threatenedCalls;
    S.threatenedSelf = self;
    S.threatenedArg = ped;
    return S.threatenedVal;
}
extern "C" __attribute__((weak)) int32 stub_is_friendly_with(
    const void*, const void*)
    asm("_ZNK16CPedIntelligence14IsFriendlyWithERK4CPed");
extern "C" __attribute__((weak)) int32 stub_is_friendly_with(
    const void* self, const void* ped) {
    ++S.friendlyCalls;
    S.friendlySelf = self;
    S.friendlyArg = ped;
    return S.friendlyVal;
}
extern "C" __attribute__((weak)) int32 stub_is_player(const void*)
    asm("_ZNK4CPed8IsPlayerEv");
extern "C" __attribute__((weak)) int32 stub_is_player(
    const void* ped) {
    ++S.isPlayerCalls;
    S.isPlayerArg = ped;
    return S.isPlayerVal;
}

// CEvent is reversed in Events/Event.cpp: weak definitions
// here so this test links standalone, real ones win when
// linked together. Field values mimic the reversed original.
__attribute__((weak)) CEvent::CEvent()
    : m_iAccumulatedTime(0), m_bIsPersistent(false) {}
__attribute__((weak)) CEvent::~CEvent() = default;
// Class-specific reversed operator delete (Events/Event.cpp),
// needed by the deleting destructors; not a global stub.
__attribute__((weak)) void CEvent::operator delete(void* ptr) {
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
__attribute__((weak)) bool CEvent::IsValid(CPed*) const { return true; }
__attribute__((weak)) bool CEvent::CanBeInterruptedBySameEvent() const {
    return false;
}

// ---- strong inert definition: NOT reversed, test-only -----------
CEventSource::CEventSource() = default;

namespace {

// Concrete event whose only job is handing back S.source
// through the virtual slot 11 dispatch.
class TestEvent : public CEvent {
public:
    int32 GetEventType() const override { return -1; }
    int32 GetEventPriority() const override { return 0; }
    int32 GetLifeTime() const override { return 0; }
    CEvent* Clone() const override { return nullptr; }
    CEntity* GetSourceEntity() const override {
        ++S.getSourceCalls;
        return S.source;
    }
};

} // namespace

int main() {
    // Layout: empty class, DWARF byte_size 1.
    CHECK(sizeof(CEventSource) == 1);
    CEventSource instance; // test-only ctor, see header note
    (void)instance;

    alignas(16) char pedStorage[0x600] = {};
    alignas(16) char sourceStorage[0x100] = {};
    alignas(16) char intelligenceStorage[0x10] = {};
    auto* ped = reinterpret_cast<CPed*>(pedStorage);
    auto* source = reinterpret_cast<CEntity*>(sourceStorage);
    void* intelligence = intelligenceStorage;
    std::memcpy(pedStorage + 0x538, &intelligence, sizeof intelligence);
    TestEvent event;

    auto run = [&](uint8 typeByte) {
        sourceStorage[0x5A] = static_cast<char>(typeByte);
        S.source = source;
        S.getSourceCalls = 0;
        return CEventSource::ComputeEventSourceType(event, *ped);
    };

    // Null source -> 0, nothing else is asked.
    {
        S = State();
        S.source = nullptr;
        S.threatenedVal = S.friendlyVal = S.isPlayerVal = 1;
        CHECK(CEventSource::ComputeEventSourceType(event, *ped) == 0);
        CHECK(S.getSourceCalls == 1);
        CHECK(S.threatenedCalls == 0 && S.friendlyCalls == 0 &&
              S.isPlayerCalls == 0);
    }

    // Non-ped source (type != 3) -> 0, ped never consulted.
    for (uint8 type : {uint8(0), uint8(1), uint8(2), uint8(4),
                       uint8(7), uint8(0xFA)}) {
        S = State();
        S.threatenedVal = S.friendlyVal = S.isPlayerVal = 1;
        CHECK(run(type) == 0);
        CHECK(S.threatenedCalls == 0 && S.friendlyCalls == 0 &&
              S.isPlayerCalls == 0);
    }

    // Threatened -> 3; friend/player not asked. Status bits
    // above the low 3 type bits are ignored (0xFB & 7 == 3).
    {
        S = State();
        S.threatenedVal = 1;
        S.friendlyVal = 1;
        S.isPlayerVal = 1;
        CHECK(run(0xFB) == 3);
        CHECK(S.threatenedCalls == 1);
        CHECK(S.threatenedSelf == intelligence);
        CHECK(S.threatenedArg == sourceStorage);
        CHECK(S.friendlyCalls == 0 && S.isPlayerCalls == 0);
    }

    // Friendly (not threatened) -> 2, even for a player
    // source; IsPlayer is not asked.
    {
        S = State();
        S.friendlyVal = 1;
        S.isPlayerVal = 1;
        CHECK(run(3) == 2);
        CHECK(S.threatenedCalls == 1 && S.friendlyCalls == 1);
        CHECK(S.friendlySelf == intelligence);
        CHECK(S.friendlyArg == sourceStorage);
        CHECK(S.isPlayerCalls == 0);
    }

    // Neither -> IsPlayer decides between 1 and 0.
    {
        S = State();
        S.isPlayerVal = 1;
        CHECK(run(3) == 1);
        CHECK(S.isPlayerCalls == 1);
        CHECK(S.isPlayerArg == sourceStorage);

        S = State();
        S.isPlayerVal = 0;
        CHECK(run(3) == 0);
        CHECK(S.isPlayerCalls == 1);
    }

    // Bit-0-only quirks: 2 reads as false at every gate,
    // odd values (3, -1) read as true, and the player
    // fall-through is masked to exactly 0/1.
    {
        S = State();
        S.threatenedVal = 2;
        S.friendlyVal = 2;
        S.isPlayerVal = 2;
        CHECK(run(3) == 0);
        CHECK(S.threatenedCalls == 1 && S.friendlyCalls == 1 &&
              S.isPlayerCalls == 1);

        S = State();
        S.threatenedVal = -1;
        CHECK(run(3) == 3);

        S = State();
        S.friendlyVal = 3;
        CHECK(run(3) == 2);

        S = State();
        S.isPlayerVal = 3;
        CHECK(run(3) == 1);

        S = State();
        S.isPlayerVal = -1;
        CHECK(run(3) == 1);
    }

    if (failures == 0)
        std::printf("test_event_source: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
