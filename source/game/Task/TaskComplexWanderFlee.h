#pragma once

#include "../../core/Types.h"
#include "TaskComplexWander.h" // CTaskComplexWander (via
                               // TaskComplexFollowNodeRoute.h +
                               // TaskAttack.h)

// CTaskComplexWanderFlee — original in Task/TaskFlee.cpp
// (DWARF decl Task/TaskFlee.h:16, size 0x38). All 9 symbols
// (6 ledger rows in Task/TaskFlee.cpp + weak Clone/
// GetWanderType/ScanForStuff, which the ledger omits)
// reimplemented in TaskComplexWanderFlee.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// No own members: size equals the CTaskComplexWander base
// (0x38, DWARF + Clone allocation). Wander type 6
// (WANDER_TYPE_FLEE); task type stays 912 from the base.
// Quirks kept: the ctor always passes sensibly=false and
// ms_fTargetRadius to the base, so Clone (fresh ctor from
// move state + dir only) resets sensibly/radius/nodes/flags
// instead of copying them; ScanForStuff is empty;
// ControlSubTask is a bare tail-call to the base.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - TaskComplexSmartFleePoint.cpp and
//   TaskComplexFleeAnyMeans.cpp construct this class inline
//   (base ctor + weak extern reference to its vtable);
//   replace those with this header at dedupe.
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h via
//   TaskComplexWander.h; TaskManager.h must not be included
//   in the same TU.

class CPed;

class CTaskComplexWanderFlee : public CTaskComplexWander {
public:
    // Base: (moveState, dir, false, ms_fTargetRadius).
    CTaskComplexWanderFlee(int32 moveState, uint8 dir); // 0x6250C4
    ~CTaskComplexWanderFlee() override; // 0x625104 / D0 0x625108

    CTask* Clone() const override;        // 0x627C70 (weak)
    int32 GetWanderType() const override; // 0x627CC8 (weak), 6
    void ScanForStuff(CPed* ped) override; // 0x627CD0 (weak), empty
    // Bare tail-call to CTaskComplexWander::ControlSubTask.
    CTask* ControlSubTask(CPed* ped) override; // 0x62512C
};
VALIDATE_SIZE(CTaskComplexWanderFlee, 0x38);
