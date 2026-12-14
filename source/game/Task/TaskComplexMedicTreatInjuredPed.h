#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexMedicTreatInjuredPed — original in
// Task/TaskEmergencyServices.cpp (DWARF decl
// Task/TaskEmergencyServices.h:123, size 0x48). All 17 ledger
// symbols reimplemented in TaskComplexMedicTreatInjuredPed.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 100. Subtask types created/handled here: 101 treat
// accident (inline-constructed), 203 stand still, 700 enter
// car as passenger, 701 enter car as driver, 704 leave car,
// 709 car drive, 710 drive to point, 711 car drive wander,
// 903 go to point and stand still, 912 wander medic
// (inline-constructed from CTaskComplexWander). CreateSubTask
// returns nullptr for 702/703/705-708 and any other type.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU).
// - CAccident is defined minimally below (DWARF Core/Accident.h
//   layout); Vehicles/CarCtrl.cpp carries a local stand-in and
//   Peds/Ped.h a forward declaration — do not include a second
//   definition in one TU.
// - CPed/CVehicle are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed subtasks (101/912) get their vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing them.

class CPed;
class CVehicle;

// CAccident (DWARF Core/Accident.h:17, size 0x10).
class CAccident {
public:
    CPed* m_pInjuredPed;   // 0x00
    bool m_bBeingDealtWith; // 0x08
    bool m_bHealed;         // 0x09
    uint8 m_pad0A[6];       // 0x0A
};
VALIDATE_SIZE(CAccident, 0x10);
VALIDATE_OFFSET(CAccident, m_pInjuredPed, 0x0);
VALIDATE_OFFSET(CAccident, m_bBeingDealtWith, 0x8);
VALIDATE_OFFSET(CAccident, m_bHealed, 0x9);

class CTaskComplexMedicTreatInjuredPed : public CTaskComplex {
public:
    static const float ms_fDriveDist;              // 0x760680, 10
    static const float ms_fInjuredPedTargetRadius; // 0x760684, 0.125
    static const float ms_fMaxTreatmentRadius;     // 0x760688, 1

    // m_vTarget and the padding bytes are left as whatever the
    // allocation contained (quirk, TERAMATI); ambulance and
    // colleague are reference-registered when non-null.
    CTaskComplexMedicTreatInjuredPed(CVehicle* ambulance,
                                     CPed* colleague,
                                     bool isDriver); // 0x6226A4
    // Clears the accident's being-dealt-with flag when it has
    // an injured ped that is not healed, then unregisters the
    // ambulance/colleague references (TERAMATI).
    ~CTaskComplexMedicTreatInjuredPed() override; // 0x62273C / D0 0x6227A8

    CTask* Clone() const override;        // 0x624AC0
    int32 GetTaskType() const override;   // 0x624B54, returns 100
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x62281C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6230D8
    CTask* ControlSubTask(CPed* ped) override;     // 0x623148
    void Serialize() override;                     // 0x624B5C

    static CTask* CreateTask(); // 0x5847EC

public: // protected in the original (DWARF)
    CVehicle* m_pAmbulance; // 0x18
    CPed* m_pColleague;     // 0x20
    bool m_bIsDriver;       // 0x28
    uint8 m_pad29[7];       // 0x29
    CAccident* m_pAccident; // 0x30
    // Union so the ctor leaves it untouched (CVector has
    // default member initialisers); see quirk note above.
    union {
        CVector m_vTarget; // 0x38
    };
    bool m_bLeftAmbulance; // 0x44
    uint8 m_pad45[3];      // 0x45

protected:
    CTask* CreateSubTask(int32 type); // 0x622C9C
    // Both clear m_pAccident first, then store the nearest
    // free accident (manager flag argument true, TERAMATI).
    void GetNearestAccident(const CVector& pos); // 0x622EB0
    void GetNearestAccidentExceptThisOne(
        const CVector& pos, CAccident* accident); // 0x623100
    // Retargets an existing 903 subtask in place; with any
    // other (or no) subtask it constructs a new 903 task but
    // returns nullptr anyway (quirk, TERAMATI).
    CTask* CreateDealWithNextAccidentTask(
        CPed* ped, CAccident* accident); // 0x622EE8
    // First ped argument is never read (TERAMATI); m_vTarget
    // becomes the midpoint of the second ped's bones 0x29 and
    // 0x33.
    void CalcTargetPosWithOffset(CPed* ped,
                                 CPed* injuredPed); // 0x622C18
};
VALIDATE_SIZE(CTaskComplexMedicTreatInjuredPed, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexMedicTreatInjuredPed, m_pAmbulance,
                0x18);
VALIDATE_OFFSET(CTaskComplexMedicTreatInjuredPed, m_pColleague,
                0x20);
VALIDATE_OFFSET(CTaskComplexMedicTreatInjuredPed, m_bIsDriver,
                0x28);
VALIDATE_OFFSET(CTaskComplexMedicTreatInjuredPed, m_pAccident,
                0x30);
VALIDATE_OFFSET(CTaskComplexMedicTreatInjuredPed, m_vTarget, 0x38);
VALIDATE_OFFSET(CTaskComplexMedicTreatInjuredPed,
                m_bLeftAmbulance, 0x44);
#pragma GCC diagnostic pop
