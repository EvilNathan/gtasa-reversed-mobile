#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskSimpleGoToPointFine.h" // CTaskSimpleGoTo (via
                                     // TaskAttack.h: CTask,
                                     // CTaskSimple, CPed/CEvent fwd)

// CTaskSimpleGoToPoint — original in Task/TaskGoTo.cpp (DWARF
// decl Task/TaskGoTo.h:117, size 0x38). All 9 ledger symbols
// reimplemented in TaskSimpleGoToPoint.cpp (Clone/GetTaskType
// inline below, weak in the locked build as here) from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF carries no
// member list, so member names are INFERENSI; offsets/types/
// sizes are TERAMATI.
//
// Task type 900. Layout: CTaskSimpleGoTo (0x28: move state
// 0x10, target 0x14, radius 0x20, flags 0x24) plus a second
// flag byte at 0x25 (inside the base's m_pad25) and the
// previous ped position at 0x28. The ctor masks the flag
// bytes with 0xC0 / 0xE0, so the upper bits of the fresh
// allocation survive (quirk, TERAMATI), and it never touches
// m_aPrevPos (quirk, TERAMATI). Flag byte 0x25 bits (TERAMATI
// uses; names INFERENSI): bit 0 = ctor bool 1 (player move
// blend ratio is then taken from &target instead of nullptr),
// bit 1 = abort pending (MakeAbortable priority other than
// 1/2; ProcessPed then finishes without setting heading),
// bit 2 = finished latch, bit 3 = ctor bool 2 (must overshoot
// target: inside the radius it keeps going while the approach
// dot product is >= 0, and the velocity check is skipped),
// bit 4 = set
// by other tasks (tracking entity, per consumer TUs; blocks
// the circled/arrival finish and is cleared by the SetUpIK
// tail), bits 5..7 preserved allocation garbage. Clone copies
// only move state/target/radius and flag bits 0+3, so the
// circled/IK/finished state is lost (quirk, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleGoTo is declared in TaskSimpleGoToPointFine.h
//   (its ctor/dtor/HasCircledTarget/SetUpIK/QuitIK are not
//   reversed yet and stay external); including that header is
//   the reuse path until GoTo gets its own header. Other TUs
//   reach this class's ctor/vtable through asm labels and
//   inline ctor copies; replace those with this header at
//   dedupe.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted).

class CTaskSimpleGoToPoint : public CTaskSimpleGoTo {
public:
    // Previous ped position, written every ProcessPed arrival
    // check before it is read for the overshoot dot product.
    // float[3], not CVector: CVector's default ctor would zero
    // it, the original leaves it untouched in the ctor.
    float m_aPrevPos[3]; // 0x28
    uint8 m_pad34[4];    // 0x34

    // Second flag byte at 0x25 (base m_pad25[0]).
    uint8& Flags2() { return m_pad25[0]; }
    uint8 Flags2() const { return m_pad25[0]; }

    CTaskSimpleGoToPoint(int32 moveState, const CVector& target,
                         float radius, bool flag0,
                         bool mustOvershoot); // 0x6319C4
    ~CTaskSimpleGoToPoint() override; // 0x6316D4 / D0 0x631A68

    CTask* Clone() const override { // 0x63ED40, weak
        return new CTaskSimpleGoToPoint(
            m_nMoveState, m_vecTarget, m_fRadius,
            (Flags2() & 0x01) != 0, (Flags2() & 0x08) != 0);
    }
    int32 GetTaskType() const override { // 0x63EDE8, weak
        return 900;
    }
    // event is ignored (TERAMATI). Priority 1/2 aborts (at 2 a
    // temporary CTaskSimpleStandStill is processed first);
    // any other priority only sets the abort-pending bit and
    // returns false.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x631A8C
    bool ProcessPed(CPed* ped) override;              // 0x631B4C
};
VALIDATE_SIZE(CTaskSimpleGoToPoint, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleGoToPoint, m_pad25, 0x25);
VALIDATE_OFFSET(CTaskSimpleGoToPoint, m_aPrevPos, 0x28);
VALIDATE_OFFSET(CTaskSimpleGoToPoint, m_pad34, 0x34);
#pragma GCC diagnostic pop
