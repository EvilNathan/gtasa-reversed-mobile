#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTask

// CTaskComplexExtinguishFireOnFoot — original in
// Task/TaskEmergencyServices.cpp (DWARF decl
// Task/TaskEmergencyServices.h:424, size 0x28). All 12 ledger
// symbols reimplemented in
// TaskComplexExtinguishFireOnFoot.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 110. CreateFirstSubTask asks gFireManager for the
// nearest fire (ignoreExtinguishing=false, ignoreScript=true,
// parameter names INFERENSI from CFireManager) and, when its
// 3D squared distance to the ped is < 100.0, stores the fire
// position in m_vFirePos and builds a
// CTaskComplexGoToPointAndStandStill (type 903, move state 6,
// target radius 2.0, slow-down distance =
// CTaskComplexGoToPointAndStandStill::ms_fSlowDownDistance).
// CreateNextSubTask then builds a CTaskSimpleGunControl (type
// 1020, no target entity, target pos &m_vFirePos, no move
// target, firing task 4, burst length 1, duration -1); after
// the gun-control task it loops back to CreateFirstSubTask.
// Any other subtask type ends the task (nullptr).
// ControlSubTask just returns the current subtask.
// FindNearestFire is the same search + distance gate without
// touching m_vFirePos (this is otherwise unused, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTask come from TaskComplexFollowNodeRoute.h
//   (which also defines CTaskTimer/CPointRoute); do not
//   include TaskManager.h or another header defining them in
//   one TU. TaskSimpleGunControl.h likewise cannot join this
//   TU (its CTask/CTaskSimple come via TaskSimpleUseGun.h),
//   so that ctor is an asm-label external in the .cpp.
// - CPed/CFire are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
// - CreateTask is declared in the original header (DWARF
//   TaskEmergencyServices.h:449) but has no out-of-line
//   symbol in the locked build / ledger, so it is declared
//   only, not defined (body BELUM TERBUKTI).

class CPed;
class CFire;

class CTaskComplexExtinguishFireOnFoot : public CTaskComplex {
public:
    CTaskComplexExtinguishFireOnFoot(const CVector& firePos);
    // 0x624568 (C1/C2)
    ~CTaskComplexExtinguishFireOnFoot() override;
    // 0x6245AC / D0 0x6245B0

    CTask* Clone() const override; // 0x624EFC (weak in orig)
    int32 GetTaskType() const override; // 0x624F4C, returns 110
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6245D4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x624664
    CTask* ControlSubTask(CPed* ped) override;     // 0x6247E0
    void Serialize() override; // 0x624F54 (weak in orig)

    static CTask* CreateTask(); // DWARF only, no symbol

    // Protected in the original (DWARF); public here so host
    // tests can call it, matching the member access below.
    CFire* FindNearestFire(CPed* ped); // 0x624750

public: // protected in the original (DWARF)
    CVector m_vFirePos; // 0x18
};
VALIDATE_SIZE(CTaskComplexExtinguishFireOnFoot, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexExtinguishFireOnFoot, m_vFirePos,
                0x18);
#pragma GCC diagnostic pop
