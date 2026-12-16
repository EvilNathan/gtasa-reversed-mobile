#pragma once

#include "Event.h" // canonical CEvent

// CEventCarUpsideDown — original Event/Events.h:2959 (DWARF,
// byte_size 0x18, inherits CEvent directly, NOT
// CEventEditableResponse), bodies in Event/Events.cpp plus
// inline virtuals at 0x44E9B4..0x44EA94. All 10 ledger
// CEventCarUpsideDown symbols are reimplemented in
// EventCarUpsideDown.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11,
// verified). Status: reversed, NOT yet verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Vtable _ZTV19CEventCarUpsideDown @ 0x82E490 (address point
// +0x10), 17 slots TERAMATI from relocations: 0 ~D1/D2, 1 ~D0,
// 2 GetEventType, 3 GetEventPriority, 4 GetLifeTime, 5 Clone,
// 6 AffectsPed, 7..16 inherited CEvent bodies (including
// HasEditableResponse false and GetSourceEntity nullptr; the
// stored vehicle is NOT reported as source entity). No new
// slots. Type 45 is EVENT_CAR_UPSIDE_DOWN (INFERENSI name).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): asm-labelled C1/D1 externals for
// this class in Task/TaskSimpleCarDrive.cpp (with a 0x40 stack
// pad, larger than the real 0x18) plus the stubs in
// tests/test_task_simple_car_drive.cpp and
// tests/collision_stubs.cpp must be dropped in favour of this
// header.

class CVehicle;

class CEventCarUpsideDown : public CEvent {
public:
    // DWARF Events.h:2982; public here so VALIDATE_OFFSET and
    // host tests can name it (original access BELUM TERBUKTI,
    // no DW_AT_accessibility on the member DIE). Access does
    // not affect ABI.
    CVehicle* m_pVehicle; // 0x10

    // 0x44B16C. Registers a reference on a non-null vehicle.
    CEventCarUpsideDown(CVehicle* vehicle);
    // D1/D2 0x44B1A0, D0 0x44B1C8. Quirk TERAMATI: the
    // destructor calls CEntity::RegisterReference again on a
    // non-null vehicle instead of CleanUpOldReference (same
    // PLT entry as the ctor, unlike sibling events).
    ~CEventCarUpsideDown() override;

    int32 GetEventType() const override;     // 0x44E9B4, 45
    int32 GetEventPriority() const override; // 0x44E9BC, 18
    int32 GetLifeTime() const override;      // 0x44E9C4, 0
    // 0x44E9CC. Plain re-construction with the same vehicle:
    // m_iAccumulatedTime and m_bIsPersistent reset instead of
    // being copied (quirk TERAMATI).
    CEvent* Clone() const override;
    // 0x44B250. Never reads this/m_pVehicle at all (quirk
    // TERAMATI); everything is decided from the ped: false
    // for a player ped, unless bInVehicle (flags word at
    // ped+0x584 bit 8) and bGetOutUpsideDownCar (word at
    // ped+0x590 bit 17) are both set. Then the ped's own
    // vehicle (m_pMyVehicle +0x708) decides by its
    // m_baseVehicleType (+0x734): types 2 and 9 are never
    // affected, type 5 is excluded only when CharCreatedBy
    // (ped+0x548) == 2 (mission-created, INFERENSI name), and
    // a null ped vehicle is only checked on that == 2 path —
    // otherwise it is dereferenced unchecked (quirks
    // TERAMATI). Survivors are affected iff IsAlive().
    bool AffectsPed(CPed* ped) const override;
};

VALIDATE_SIZE(CEventCarUpsideDown, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventCarUpsideDown, m_pVehicle, 0x10);
#pragma GCC diagnostic pop
