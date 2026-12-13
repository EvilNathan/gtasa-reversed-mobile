#pragma once

#include "EventDamage.h" // CEvent, eWeaponType, AnimationId
#include "../Core/Vector.h"

// CEventKnockOffBike — Event/Events.cpp in the original (DWARF
// Event/Events.h:1655, byte_size 0x50, inherits CEvent directly).
// All 22 CEventKnockOffBike ledger symbols are reimplemented in
// EventKnockOffBike.cpp from the arm64 disassembly at
// 0x448600..0x449524 and 0x44DF74..0x44E0D8 (locked SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
//
// Layout/member names/vtable slots are DWARF (TERAMATI): slots
// 2/3/4/5/6/8/9/13 override GetEventType/GetEventPriority/
// GetLifeTime/Clone/AffectsPed/IsCriminalEvent/ReportCriminalEvent/
// GetLocalSoundLevel. The DWARF inline getters (GetVehicle,
// GetDownTime, GetDraggingPed, GetWasDriver, ForceKnockOffBike,
// GetWeaponUsed) have no ledger symbols and are not declared here.

class CVehicle;

// CEventKnockOffBike — DWARF Events.h:1655, size 0x50.
class CEventKnockOffBike : public CEvent {
public:
    CVector m_vecColSpeed;     // 0x10
    CVector m_vecColNormal;    // 0x1C
    float m_fCollisionImpulse; // 0x28
    float m_fPedDamage;        // 0x2C
    int32 m_nDownTime;         // 0x30
    CPed* m_pDraggingPed;      // 0x38
    int8 m_nDirn;              // 0x40
    // Bit order TERAMATI (DWARF bit_offset 7/6 at byte 0x41, and
    // the ctor masks): LSB first.
    uint8 m_bWasDriver : 1; // 0x41 bit 0
    uint8 m_bForce : 1;     // 0x41 bit 1
    int8 m_eWeaponUsed;     // 0x42 (int8 in DWARF, not the enum)
    int8 m_nExitDoor;       // 0x43
    CVehicle* m_pVehicle;   // 0x48

    CEventKnockOffBike(); // 0x448600
    // 0x448640. Param names INFERENSI from the members they set.
    CEventKnockOffBike(CVehicle* vehicle, const CVector& colSpeed,
                       const CVector& colNormal,
                       float collisionImpulse, float pedDamage,
                       eWeaponType weaponUsed, int8 dirn,
                       int32 downTime, CPed* draggingPed,
                       bool wasDriver, bool force);
    CEventKnockOffBike(const CEventKnockOffBike& other); // 0x448704
    ~CEventKnockOffBike() override; // 0x448944 / D0 0x448998

    CEventKnockOffBike& operator=(const CEventKnockOffBike& other);
    void From(const CEventKnockOffBike& other); // 0x4487D4

    int32 GetEventType() const override;     // 0x44DF74, 8
    int32 GetEventPriority() const override; // 0x44DF7C, 70
    int32 GetLifeTime() const override;      // 0x44DF84, 0
    CEvent* Clone() const override;          // 0x44DF8C
    bool AffectsPed(CPed* ped) const override; // 0x448A30
    bool IsCriminalEvent() const override;     // 0x44949C, true
    void ReportCriminalEvent(CPed* ped) const override; // 0x4494A4
    float GetLocalSoundLevel() const override; // 0x44E0CC, 60

    void SetPedOutCar(CPed* ped);               // 0x448AE8
    AnimationId CalcForcesAndAnims(CPed* ped);  // 0x448BAC
    bool SetPedSafePosition(CPed* ped);         // 0x449058
};

VALIDATE_SIZE(CEventKnockOffBike, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventKnockOffBike, m_vecColSpeed, 0x10);
VALIDATE_OFFSET(CEventKnockOffBike, m_vecColNormal, 0x1C);
VALIDATE_OFFSET(CEventKnockOffBike, m_fCollisionImpulse, 0x28);
VALIDATE_OFFSET(CEventKnockOffBike, m_fPedDamage, 0x2C);
VALIDATE_OFFSET(CEventKnockOffBike, m_nDownTime, 0x30);
VALIDATE_OFFSET(CEventKnockOffBike, m_pDraggingPed, 0x38);
VALIDATE_OFFSET(CEventKnockOffBike, m_nDirn, 0x40);
VALIDATE_OFFSET(CEventKnockOffBike, m_eWeaponUsed, 0x42);
VALIDATE_OFFSET(CEventKnockOffBike, m_nExitDoor, 0x43);
VALIDATE_OFFSET(CEventKnockOffBike, m_pVehicle, 0x48);
#pragma GCC diagnostic pop
