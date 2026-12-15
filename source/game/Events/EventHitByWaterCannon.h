#pragma once

#include "Event.h" // canonical CEvent
#include "../Core/Vector.h"

// CEventHitByWaterCannon — original Event/Events.h:2164 (DWARF,
// byte_size 0x28), bodies in Event/Events.cpp plus inline
// virtuals at 0x44E460..0x44E544. All 11 ledger
// CEventHitByWaterCannon symbols are reimplemented in
// EventHitByWaterCannon.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Direct CEvent subclass (DWARF inheritance), NOT
// CEventEditableResponse: no editable-response fields, Clone is
// its own slot-5 body and HasEditableResponse stays the
// inherited CEvent false.
//
// Vtable _ZTV22CEventHitByWaterCannon @ 0x82E050 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2 (folded
// with CEvent's empty D2 at 0x44C380), 1 ~D0 (0x44A634),
// 2 GetEventType (64), 3 GetEventPriority (64), 4 GetLifeTime
// (0), 5 Clone, 6 AffectsPed, 7..12 inherited CEvent bodies,
// 13 GetLocalSoundLevel (55.0f), 14..16 inherited. No new
// slots. Type 64 is EVENT_HIT_BY_WATER_CANNON (INFERENSI name;
// CEventHandler dispatches case 64 to its water-cannon
// response, TERAMATI in EventHandler.cpp).
//
// No integration conflicts found: nothing else in source/ or
// tests/ declares or stubs CEventHitByWaterCannon; the
// CEventHandler water-cannon response reads m_vVel by raw
// offset +0x1C and can switch to this header when integrating.

class CEventHitByWaterCannon : public CEvent {
public:
    // Member names/offsets TERAMATI from DWARF (Events.h:2187-
    // 2188, no accessibility attribute = private in the
    // original); public here so VALIDATE_OFFSET and host tests
    // can name them. Access does not affect ABI.
    CVector m_vPos; // 0x10
    CVector m_vVel; // 0x1C

    // 0x44A5F8. Parameter names not in DWARF; pos/vel order is
    // TERAMATI from the stores (first arg -> m_vPos, second ->
    // m_vVel).
    CEventHitByWaterCannon(const CVector& pos, const CVector& vel);
    ~CEventHitByWaterCannon() override; // D1/D2 0x44C380, D0 0x44A634

    int32 GetEventType() const override;     // 0x44E460, 64
    int32 GetEventPriority() const override; // 0x44E468, 64
    int32 GetLifeTime() const override;      // 0x44E470, 0
    // 0x44E478. Through the ctor, so m_iAccumulatedTime and
    // m_bIsPersistent reset instead of being copied (quirk
    // TERAMATI).
    CEvent* Clone() const override;
    // 0x44A684. False when the ped is not alive, or when its
    // active task's type is 208 (CTaskComplexFallAndGetUp,
    // INFERENSI name from Task/TaskComplexFallAndGetUp.h);
    // true otherwise, including when there is no active task
    // (TERAMATI).
    bool AffectsPed(CPed* ped) const override;
    float GetLocalSoundLevel() const override; // 0x44E538, 55.0f
};

VALIDATE_SIZE(CEventHitByWaterCannon, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventHitByWaterCannon, m_vPos, 0x10);
VALIDATE_OFFSET(CEventHitByWaterCannon, m_vVel, 0x1C);
#pragma GCC diagnostic pop
