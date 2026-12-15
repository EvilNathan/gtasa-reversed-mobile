#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTask

// CTaskComplexExtinguishFires — original in
// Task/TaskThreatResponse.cpp (DWARF decl
// Task/TaskThreatResponse.h:157, size 0x20). All 12 ledger
// symbols reimplemented in TaskComplexExtinguishFires.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Task type 604. The ped repeatedly goes to the nearest
// fire within CNearbyFireScanner::ms_fNearbyFireRange
// (20.0 in the locked build, read from .rodata): subtask
// 903 (go to point and stand still, move state 6, radius
// 1.5) on the way, then 1020 (gun control, firing task 5)
// when the current weapon type is 42 (extinguisher, name
// from Weapons/Weapon.h) or 203 (stand still, 2000 ms)
// otherwise. After 203/1020 the tracked fire is
// extinguished if it is still the nearest, then
// CreateFirstSubTask looks for the next one. ControlSubTask
// retargets a 903 subtask in place when the nearest fire
// changes, and restarts via CreateFirstSubTask when a 1020
// subtask's fire is no longer the nearest (if abortable).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTask come from
//   TaskComplexFollowNodeRoute.h (which also defines
//   CTaskTimer/CPointRoute); do not include TaskManager.h
//   or another header defining them in one TU. The .cpp
//   additionally includes Core/FireManager.h (CFire /
//   CFireManager layout, already reversed) and
//   TaskComplexGoToPointAndStandStill.h (903 layout/ctor);
//   TaskSimpleGunControl.h cannot join that TU (its
//   CTask/CTaskSimple come via TaskSimpleUseGun.h), so the
//   gun-control and stand-still ctors are asm-label
//   externals there.
// - CPed/CFire are forward-declared only here; the .cpp
//   reaches ped fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names.
// - CreateTask is declared in the original header (DWARF
//   TaskThreatResponse.h:180) but has no out-of-line symbol
//   in the locked build / ledger, so it is declared only,
//   not defined (body BELUM TERBUKTI).

class CPed;
class CFire;

class CTaskComplexExtinguishFires : public CTaskComplex {
public:
    CTaskComplexExtinguishFires(); // 0x666554 (C1/C2)
    ~CTaskComplexExtinguishFires() override;
    // 0x666588 / D0 0x66658C

    CTask* Clone() const override; // 0x6670A4 (weak in orig)
    int32 GetTaskType() const override; // 0x6670E4, 604
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6665B0
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x666848
    CTask* ControlSubTask(CPed* ped) override;     // 0x666934
    void Serialize() override; // 0x6670EC (weak in orig)

    static CTask* CreateTask(); // DWARF only, no symbol

    // Private in the original (DWARF: no accessibility
    // attribute, after m_pFire); public here so host tests
    // can call it. Nearest fire
    // within ms_fNearbyFireRange of the ped, else nullptr;
    // this/m_pFire are not touched (TERAMATI).
    CFire* GetNearestFire(CPed* ped) const; // 0x6667B0

public: // private in the original (DWARF)
    CFire* m_pFire; // 0x18
};
VALIDATE_SIZE(CTaskComplexExtinguishFires, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexExtinguishFires, m_pFire, 0x18);
#pragma GCC diagnostic pop
