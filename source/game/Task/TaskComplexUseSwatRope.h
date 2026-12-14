#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexUseSwatRope — original in
// Task/TaskEmergencyServices.cpp (DWARF decl
// Task/TaskEmergencyServices.h:334, size 0x30). All 16 ledger
// symbols reimplemented in TaskComplexUseSwatRope.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 108. Subtask types created/handled here: 200
// none (inline-constructed), 202 pause (inline-constructed,
// 100000 ms), 423 abseil (inline-constructed from
// CTaskSimpleRunAnim, anim 152 "Abseil"), 1302 finished
// (CreateSubTask zeroes the ped velocity and returns
// nullptr). IsInterruptable/AbortUrgently are new virtuals
// (vtable slots 13/14, TERAMATI) and both return false.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU).
// - Vehicles/Heli.h carries a minimal stand-in definition
//   of this class (as a direct CTask subclass, ctor only);
//   do not include both headers in one TU.
// - CPed/CHeli/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-constructed subtasks
//   (200/202/423) get their vtable pointers from weak
//   extern references to the original vtable symbols, so
//   host tests link without stubbing them.

class CPed;
class CHeli;
class CEvent;

class CTaskComplexUseSwatRope : public CTaskComplex {
public:
    static const float ms_fJumpHeight;      // 0x76068C, 2
    static const float ms_fRopeSpeed;       // 0x760690, 0.003
    static const float ms_fAbseilSpeed;     // 0x760694, -0.03
    static const float ms_fAbseilTurnSpeed; // 0x760698, -0.05

    // Only bit0 of the flag byte at 0x20 is written; the
    // other bits keep whatever the allocation contained
    // (quirk, TERAMATI). The heli ctor registers the heli
    // reference unconditionally, even when heli is null.
    CTaskComplexUseSwatRope(int32 ropeId); // 0x623D84 (C1/C2)
    CTaskComplexUseSwatRope(int32 ropeId,
                            CHeli* heli); // 0x623DCC (C1/C2)
    // Unregisters the heli only when abseiling from one
    // (bit0 set) and it is non-null (TERAMATI).
    ~CTaskComplexUseSwatRope() override; // 0x623E28 / D0 0x623E70

    // m_fPositionAlongRope is not copied; the clone starts
    // at 0 (quirk, TERAMATI).
    CTask* Clone() const override;      // 0x624DE8
    int32 GetTaskType() const override; // 0x624E94, returns 108
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x623EC0
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x624000
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x624154
    CTask* ControlSubTask(CPed* ped) override;     // 0x6241AC
    virtual bool IsInterruptable(const CPed* ped) const; // 0x624E9C
    virtual bool AbortUrgently(CPed* ped);               // 0x624EA4

public: // protected in the original (DWARF)
    int32 m_iRopeID;             // 0x18
    float m_fPositionAlongRope;  // 0x1C
    uint8 m_bAbseilingFromHeli : 1; // 0x20 bit0
    uint8 m_pad21[7];            // 0x21
    CHeli* m_pHeli;              // 0x28

protected:
    // Does not read `this` at all (TERAMATI).
    CTask* CreateSubTask(int32 type, CPed* ped) const; // 0x624060
};
VALIDATE_SIZE(CTaskComplexUseSwatRope, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexUseSwatRope, m_iRopeID, 0x18);
VALIDATE_OFFSET(CTaskComplexUseSwatRope, m_fPositionAlongRope,
                0x1C);
VALIDATE_OFFSET(CTaskComplexUseSwatRope, m_pHeli, 0x28);
#pragma GCC diagnostic pop
