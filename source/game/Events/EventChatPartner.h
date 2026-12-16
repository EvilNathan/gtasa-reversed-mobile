#pragma once

#include "Event.h" // canonical CEvent

// CEventChatPartner — original Event/Events.h:1116 (DWARF,
// byte_size 0x18), bodies in Event/Events.cpp plus inline
// virtuals at 0x44D83C..0x44D924. All 10 ledger
// CEventChatPartner symbols are reimplemented in
// EventChatPartner.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Direct CEvent subclass (DWARF inheritance), NOT
// CEventEditableResponse: no editable-response fields, Clone is
// its own slot-5 body and HasEditableResponse stays the
// inherited CEvent false.
//
// Vtable _ZTV17CEventChatPartner @ 0x82D730 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0,
// 2 GetEventType (19), 3 GetEventPriority (5), 4 GetLifeTime
// (0), 5 Clone, 6 AffectsPed, 7..16 inherited CEvent bodies
// (AffectsPedGroup, IsCriminalEvent, ReportCriminalEvent,
// HasEditableResponse, GetSourceEntity, TakesPriorityOver,
// GetLocalSoundLevel, DoInformVehicleOccupants, IsValid,
// CanBeInterruptedBySameEvent). No new slots. Note
// GetSourceEntity is NOT overridden, so it stays the base
// body despite m_pOtherPed (quirk TERAMATI).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled ctor/dtor externals in
// Task/TaskComplexWanderStandard.cpp, the weak inert C1/D1
// stubs in tests/collision_stubs.cpp and the fake ctor/dtor in
// tests/test_task_complex_wander_standard.cpp must be dropped
// in favour of this header. EventHandler.cpp reads the partner
// at event+0x10 and the leader flag at event+0x0D directly;
// those offsets match m_pOtherPed/m_bIsLeader below.

class CEventChatPartner : public CEvent {
public:
    bool m_bIsLeader;   // 0x0D (DWARF Events.h:1141)
    CPed* m_pOtherPed;  // 0x10 (DWARF Events.h:1142)
    // 0x0E..0x0F padding between the two members

    // 0x4474B8. Registers a reference on pOtherPed when
    // non-null. Param types TERAMATI (DWARF: const bool,
    // CPed*); param names INFERENSI from the members (DWARF
    // leaves them unnamed).
    CEventChatPartner(const bool bIsLeader, CPed* pOtherPed);
    ~CEventChatPartner() override; // D1/D2 0x4474F4, D0 0x44751C

    int32 GetEventType() const override;     // 0x44D83C, 19
    int32 GetEventPriority() const override; // 0x44D844, 5
    int32 GetLifeTime() const override;      // 0x44D84C, 0
    // 0x44D854. Through the plain ctor, so m_iAccumulatedTime
    // and m_bIsPersistent reset instead of being copied
    // (quirk TERAMATI); m_bIsLeader/m_pOtherPed carry over and
    // a fresh reference is registered on the partner.
    CEvent* Clone() const override;
    // 0x4475A4. True iff ped is alive (IsAlive bit 0) and
    // m_pOtherPed is non-null. The other ped's aliveness,
    // ped == m_pOtherPed and m_bIsLeader are never consulted
    // (quirks TERAMATI); ped itself is never null-checked.
    bool AffectsPed(CPed* ped) const override;

    // Inline getters declared in the original header
    // (IsLeader Events.h:1132, GetOtherPed :1133, DWARF); no
    // ledger symbols. DWARF types IsLeader's return const
    // bool; the qualifier is dropped here (same mangling, no
    // ignored-qualifier warning).
    bool IsLeader() const { return m_bIsLeader; }
    CPed* GetOtherPed() const { return m_pOtherPed; }
};

VALIDATE_SIZE(CEventChatPartner, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventChatPartner, m_bIsLeader, 0xD);
VALIDATE_OFFSET(CEventChatPartner, m_pOtherPed, 0x10);
#pragma GCC diagnostic pop
