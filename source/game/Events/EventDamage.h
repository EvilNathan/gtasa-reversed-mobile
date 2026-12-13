#pragma once

#include "../../core/Types.h"

#include <cstddef>

// CEventDamage — Event/Events.cpp in the original (DWARF
// Event/Events.h:658, byte_size 0x50). All 28 CEventDamage ledger
// symbols are reimplemented in EventDamage.cpp from the arm64
// disassembly at 0x444628..0x44632C and 0x44CDBC..0x44CDE8
// (locked SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device.
//
// Layouts/member names are DWARF (TERAMATI). CEvent and
// CEventEditableResponse are declared here only as far as the
// CEventDamage vtable/layout needs them (slot order TERAMATI from
// DWARF vtable_elem_location); their bodies are NOT reversed in
// this batch and stay external. Other TUs that define local
// CEvent/CPedDamageResponse stand-ins must drop them when they
// start including this header (dedupe).

class CPed;
class CEntity;
class CPedGroup;
enum eWeaponType : int32;    // full enum in Weapons/Weapon.h
enum ePedPieceTypes : int32; // full enum not yet reversed
enum AssocGroupId : int32;   // full enum in Animation/AnimManager.h
enum AnimationId : int32;    // full enum in Animation/AnimManager.h

// CEvent — DWARF Events.h:63, size 0x10. Virtual slots 2..16 in
// declaration order below (0/1 = destructor pair).
class CEvent {
public:
    int32 m_iAccumulatedTime; // 0x08
    bool m_bIsPersistent;     // 0x0C

    CEvent(); // 0x441304, external (not reversed here)
    virtual ~CEvent();

    static void* operator new(std::size_t size); // 0x441324, external
    static void operator delete(void* ptr);      // 0x4413A8, external

    virtual int32 GetEventType() const;     // slot 2
    virtual int32 GetEventPriority() const; // slot 3
    virtual int32 GetLifeTime() const;      // slot 4
    virtual CEvent* Clone() const;          // slot 5
    virtual bool AffectsPed(CPed* ped) const;            // slot 6
    virtual bool AffectsPedGroup(CPedGroup* group) const; // slot 7
    virtual bool IsCriminalEvent() const;                // slot 8
    virtual void ReportCriminalEvent(CPed* ped) const;   // slot 9
    virtual bool HasEditableResponse() const;            // slot 10
    virtual CEntity* GetSourceEntity() const;            // slot 11
    virtual bool TakesPriorityOver(const CEvent& other) const; // 12
    virtual float GetLocalSoundLevel() const;            // slot 13
    virtual bool DoInformVehicleOccupants(CPed* ped) const; // 14
    virtual bool IsValid(CPed* ped) const;               // slot 15
    virtual bool CanBeInterruptedBySameEvent() const;    // slot 16
};

VALIDATE_SIZE(CEvent, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEvent, m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEvent, m_bIsPersistent, 0xC);
#pragma GCC diagnostic pop

// CEventEditableResponse — DWARF Events.h:218, size 0x18. Adds
// CloneEditable at slot 17; overrides Clone/HasEditableResponse.
class CEventEditableResponse : public CEvent {
public:
    bool m_bWitnessedFirstHand; // 0x0D
    int16 m_iTaskType;          // 0x0E (200 = no response)
    int16 m_iFacialTaskType;    // 0x10

    CEventEditableResponse(); // 0x442208, external (not reversed here)
    ~CEventEditableResponse() override;

    CEvent* Clone() const override;           // slot 5, external
    bool HasEditableResponse() const override; // slot 10, external
    virtual CEvent* CloneEditable() const;     // slot 17, external
};

VALIDATE_SIZE(CEventEditableResponse, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventEditableResponse, m_bWitnessedFirstHand, 0xD);
VALIDATE_OFFSET(CEventEditableResponse, m_iTaskType, 0xE);
VALIDATE_OFFSET(CEventEditableResponse, m_iFacialTaskType, 0x10);
#pragma GCC diagnostic pop

// CPedDamageResponse — DWARF Events.h:613, size 0x0C.
class CPedDamageResponse {
public:
    float m_fHealthLost;      // 0x00
    float m_fArmourLost;      // 0x04
    bool m_bKilled;           // 0x08
    bool m_bInstantKill;      // 0x09
    bool m_bDamageCalculated; // 0x0A
    bool m_bAffectsPed;       // 0x0B
};

VALIDATE_SIZE(CPedDamageResponse, 0xC);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPedDamageResponse, m_fArmourLost, 0x4);
VALIDATE_OFFSET(CPedDamageResponse, m_bKilled, 0x8);
VALIDATE_OFFSET(CPedDamageResponse, m_bInstantKill, 0x9);
VALIDATE_OFFSET(CPedDamageResponse, m_bDamageCalculated, 0xA);
VALIDATE_OFFSET(CPedDamageResponse, m_bAffectsPed, 0xB);
#pragma GCC diagnostic pop

// CEventDamage — DWARF Events.h:658, size 0x50.
class CEventDamage : public CEventEditableResponse {
public:
    CEntity* m_pInflictor;       // 0x18
    uint32 m_nDamageTime;        // 0x20
    eWeaponType m_eWeaponUsed;   // 0x24
    ePedPieceTypes m_eHitZone;   // 0x28
    uint8 m_iPedHitDir;          // 0x2C
    // Bit order TERAMATI (DWARF bit_offset 7..3 at byte 0x2D, and
    // the ctor/From masks): LSB first.
    uint8 m_bJumpedOutOfMovingCar : 1; // 0x2D bit 0
    uint8 m_bFallDown : 1;             // 0x2D bit 1
    uint8 m_bAnimAdded : 1;            // 0x2D bit 2
    uint8 m_bWitnessedInVehicle : 1;   // 0x2D bit 3
    uint8 m_bStealthMode : 1;          // 0x2D bit 4
    AssocGroupId m_nAnimGroup;         // 0x30
    AnimationId m_nAnimId;             // 0x34
    float m_fAnimBlendSpeed;           // 0x38
    float m_fAnimPlaySpeed;            // 0x3C
    CPedDamageResponse m_pedDamageResponse; // 0x40

    // 0x444628. Param names INFERENSI from the bitfields they set.
    CEventDamage(CEntity* inflictor, uint32 damageTime,
                 eWeaponType weaponUsed, ePedPieceTypes hitZone,
                 uint8 pedHitDir, bool jumpedOutOfMovingCar,
                 bool witnessedInVehicle);
    CEventDamage(const CEventDamage& other); // 0x444778
    ~CEventDamage() override;                // 0x4446C8 / D0 0x4446F0

    CEventDamage& operator=(const CEventDamage& other); // 0x44497C
    void From(const CEventDamage& other);               // 0x4447A4

    int32 GetEventType() const override;     // 0x44CDBC, 9
    int32 GetEventPriority() const override; // 0x44CDC4, 65
    int32 GetLifeTime() const override;      // 0x44CDCC, 0
    CEvent* CloneEditable() const override;  // 0x444884
    bool AffectsPed(CPed* ped) const override;            // 0x444BAC
    bool AffectsPedGroup(CPedGroup* group) const override; // 0x444F60
    bool IsCriminalEvent() const override;                // 0x4449C8
    void ReportCriminalEvent(CPed* ped) const override;   // 0x444A38
    CEntity* GetSourceEntity() const override;            // 0x4449A0
    bool TakesPriorityOver(const CEvent& other) const override; // 0x4450DC
    float GetLocalSoundLevel() const override;            // 0x44CDD4, 55
    bool DoInformVehicleOccupants(CPed* ped) const override; // 0x444B74
    bool CanBeInterruptedBySameEvent() const override;    // 0x44CDE0

    bool IsSameEventForAI(CEventDamage* other);        // 0x44525C
    void ProcessDamage(CPed* ped) const;               // 0x44528C
    void ComputeBodyPartToRemove(int32& bodyPart) const; // 0x445384
    void ComputeHeadShot(bool& headShot) const;        // 0x445494
    void ComputeDeathAnim(CPed* ped, bool abortActiveTask);  // 0x445504
    void ComputeDamageAnim(CPed* ped, bool abortActiveTask); // 0x4459C4
};

VALIDATE_SIZE(CEventDamage, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventDamage, m_pInflictor, 0x18);
VALIDATE_OFFSET(CEventDamage, m_nDamageTime, 0x20);
VALIDATE_OFFSET(CEventDamage, m_eWeaponUsed, 0x24);
VALIDATE_OFFSET(CEventDamage, m_eHitZone, 0x28);
VALIDATE_OFFSET(CEventDamage, m_iPedHitDir, 0x2C);
VALIDATE_OFFSET(CEventDamage, m_nAnimGroup, 0x30);
VALIDATE_OFFSET(CEventDamage, m_nAnimId, 0x34);
VALIDATE_OFFSET(CEventDamage, m_fAnimBlendSpeed, 0x38);
VALIDATE_OFFSET(CEventDamage, m_fAnimPlaySpeed, 0x3C);
VALIDATE_OFFSET(CEventDamage, m_pedDamageResponse, 0x40);
#pragma GCC diagnostic pop
