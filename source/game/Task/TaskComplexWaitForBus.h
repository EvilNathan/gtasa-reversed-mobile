#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via
                                        // TaskAttack.h: CTask)

// CTaskComplexWaitForBus — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h:1944, size 0x20). All 11
// ledger symbols reimplemented in TaskComplexWaitForBus.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Task type 237. CreateFirstSubTask builds a
// CTaskSimpleWaitForBus (238, size 0x18, m_pBus at +0x10)
// inline; when that finishes, CreateNextSubTask copies its
// m_pBus into this->m_pBus and returns a
// CTaskComplexEnterCarAsPassenger (700, size 0x70) for the
// bus. When the 700 subtask finishes, the ped is flagged
// bDontDragMeOutCar + bRemoveFromWorld and, if the player
// ped is a passenger or the driver of the bus, the
// player's bus-fare counter grows by 5; the task then ends
// (nullptr). Any other subtask type also ends it.
//
// Quirks kept (TERAMATI): m_pSubTask is dereferenced
// without a null check in CreateNextSubTask; m_pBus is not
// null-checked before IsPassenger/IsDriver, nor is the
// player-data pointer before the fare counter; the ped
// flags are set before FindPlayerPed is even called (so
// they stick when there is no player); Serialize saves
// only the task type, never m_pBus, and Clone resets
// m_pBus to nullptr via the ctor; CreateFirstSubTask and
// ControlSubTask ignore the ped argument. DWARF declares a
// static CreateTask (TaskBasic.h:1967) but the locked
// binary has no such symbol and the ledger has no such row
// (TERAMATI, nm), so it is not declared/implemented here.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical CTaskComplex copy in TaskManager.h must
//   not be included in the same TU). CTask/CTaskSimple
//   come from TaskAttack.h via it.
// - Task.cpp constructs this class through an asm-label
//   extern ctor; that resolves to the definition here.
// - CTaskSimpleWaitForBus (238) is not reversed yet; it is
//   built inline here exactly as the original does (weak
//   extern vtable, so host tests link without stubbing
//   it). CTaskComplexEnterCarAsPassenger is likewise
//   reached via an asm label with its original mangled
//   name. CPed/CVehicle are forward-declared only; the
//   .cpp reaches their fields by raw offset.

class CPed;
class CVehicle;

class CTaskComplexWaitForBus : public CTaskComplex {
public:
    // m_pBus starts nullptr; it is only filled in when the
    // 238 subtask finishes (TERAMATI).
    CTaskComplexWaitForBus(); // 0x5F4A2C (C1/C2)
    ~CTaskComplexWaitForBus() override; // 0x5F4A60 / D0
                                        // 0x5F4A64

    CTask* Clone() const override;      // 0x5FC0D4
    int32 GetTaskType() const override; // 0x5FC114, 237
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5F4AC8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5F4A88
    // Returns m_pSubTask unchanged; ped unused (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override;     // 0x5F4BA0
    void Serialize() override;                     // 0x5FC11C

public: // private in the original (INFERENSI: the DWARF
        // member carries no accessibility attribute);
        // public here for the host tests.
    CVehicle* m_pBus; // 0x18
};
VALIDATE_SIZE(CTaskComplexWaitForBus, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWaitForBus, m_pBus, 0x18);
#pragma GCC diagnostic pop
