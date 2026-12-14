#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (and
                                        // CTask via TaskAttack.h)

// CTaskComplexDieInCar — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:590, size 0x28). All 14
// ledger rows (12 unique addresses) reimplemented in
// TaskComplexDieInCar.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 215 (0xD7). Subtask types created
// here: 214 simple die in car, 705 leave car and die, 709
// simple car drive; 1302 (finished) and anything else make
// CreateSubTask return nullptr. CreateFirstSubTask sets ped
// state 54, forwards a cloned current event of type 9
// (name BELUM TERBUKTI) to the driver and every passenger
// except the dying ped, then picks 214 when the ped flag
// bForceDieInCar is set, the weapon is 51, or the vehicle
// type is 3/4; else 705 when the vehicle can step out, else
// 709 (after preparing the vehicle and arming a 2000 ms
// timer) when appearance is 1 and the ped is the driver,
// else 214. ControlSubTask only acts on a 709 subtask with
// the timer armed: once start+duration is reached
// (unsigned compare) it switches to 705, or to 214 when the
// ped was not created by 2 (CharCreatedBy) and the vehicle
// cannot step out.
//
// Quirks kept (TERAMATI): Clone/Serialize carry only the
// weapon (timer and flags restart zeroed, never saved); the
// ctor leaves bytes 0x26/0x27 untouched; byte 0x25 is only
// ever cleared inside this class (it restarts the timer in
// ControlSubTask) and never set here; the vehicle pointer
// is dereferenced without a null check on several paths;
// MakeAbortable/CreateNextSubTask/ControlSubTask have no
// subtask null check; the cloned event has byte 0x0D (not
// the base 0x0C) cleared, name BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU). eWeaponType is
//   forward-declared below (TaskComplexDie.h does the same;
//   including both headers is fine, they agree).
// - CPed/CEvent come forward-declared from
//   TaskComplexFollowNodeRoute.h, CVehicle below; the .cpp
//   reaches their fields by raw offset (each offset noted).
//   Externals are reached via asm labels with the original
//   mangled names. Inline subtasks get their vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing
//   them.
// - Member names past m_eMeansOfDeath are INFERENSI (DWARF
//   child entries were not recovered); offsets/types are
//   TERAMATI.

class CVehicle;
enum eWeaponType : int32;

class CTaskComplexDieInCar : public CTaskComplex {
public:
    CTaskComplexDieInCar(eWeaponType meansOfDeath); // 0x5F0288
    ~CTaskComplexDieInCar() override; // 0x5F02C8 / D0 0x5F02CC

    CTask* Clone() const override;      // 0x5FA9E0
    int32 GetTaskType() const override; // 0x5FAA30, returns 215
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FAA38
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F078C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F0344
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F0630
    void Serialize() override;                     // 0x5FAA5C

public: // protected in the original (access BELUM TERBUKTI)
    eWeaponType m_eMeansOfDeath; // 0x18
    int32 m_nStartTime;          // 0x1C (name INFERENSI)
    int32 m_nDuration;           // 0x20 (name INFERENSI)
    uint8 m_bTimerArmed;         // 0x24 (name INFERENSI)
    uint8 m_bRestartTimer;       // 0x25 (name INFERENSI)
    uint8 m_pad26[2];            // 0x26, untouched by ctor

    CTask* CreateSubTask(int32 type, CPed* ped) const; // 0x5F052C
    void PreparePedVehicleForPedDeath(CVehicle* vehicle) const;
    // 0x5F02F0
};
VALIDATE_SIZE(CTaskComplexDieInCar, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexDieInCar, m_eMeansOfDeath, 0x18);
VALIDATE_OFFSET(CTaskComplexDieInCar, m_nStartTime, 0x1C);
VALIDATE_OFFSET(CTaskComplexDieInCar, m_nDuration, 0x20);
VALIDATE_OFFSET(CTaskComplexDieInCar, m_bTimerArmed, 0x24);
VALIDATE_OFFSET(CTaskComplexDieInCar, m_bRestartTimer, 0x25);
#pragma GCC diagnostic pop
