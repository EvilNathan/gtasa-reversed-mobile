#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexBeInCouple — original in Task/TaskPartner.cpp
// (DWARF decl Task/TaskPartner.h:491, size 0x38). All 13 ledger
// symbols reimplemented in TaskComplexBeInCouple.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1215 (0x4BF). A couple walks together: the leader's
// subtask is a CTaskComplexWanderStandard, the follower's a
// CTaskComplexWalkAlongsidePed (type 1208, INFERENSI from the
// FindTaskByType argument); ControlSubTask validates the pair
// (partner alive, exactly one leader, partner's task points
// back), gives up past m_giveUpDist (2D), makes a leader who
// gets >2.0 from the follower wait (CTaskComplexWaitForPed,
// type 1213 INFERENSI), holds hands via IK PointArm when
// closer than 1.5, and occasionally LookAt each other.
//
// Quirks kept (TERAMATI): PartnerType_e at +0x18 and the
// padding +0x31..+0x37 are never written by ctor/Clone (Clone
// also resets m_prevSide instead of copying it);
// GetPartnerSide never returns SIDE_NONE (0) — it returns
// SIDE_LEFT (2) or SIDE_RIGHT (1) from a dot-product sign;
// MakeAbortable ignores priority, never forwards to the
// subtask and always returns true; CreateFirstSubTask is a
// tail jump through vtable slot 10 (CreateNextSubTask);
// ControlSubTask updates the walk-alongside offsets before
// checking that both active couple tasks exist.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU).
// - Peds/Population.cpp carries a local stand-in (wrong size
//   0x48) and tests/collision_stubs.cpp a weak inert ctor
//   stub; point Population at this header and drop the stub.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   ped fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed subtasks (WanderStandard,
//   WalkAlongsidePed, WaitForPed) get their vtable pointers
//   from weak extern references to the original vtable
//   symbols, so host tests link without stubbing them.

class CPed;
class CEvent;

class CTaskComplexBeInCouple : public CTaskComplex {
public:
    // DWARF TaskPartner.h:499 (unnamed enum; member name is
    // the DWARF name, as in CTaskComplexPartner).
    enum PartnerSide : int32 {
        SIDE_NONE = 0,
        SIDE_RIGHT = 1,
        SIDE_LEFT = 2,
    };

    PartnerSide PartnerType_e; // 0x18, never written (quirk)

    CTaskComplexBeInCouple(CPed* partner, uint8 isLeader,
                           uint8 holdHands,
                           uint8 lookAtEachOther,
                           float giveUpDist); // 0x651CA8 (C1/C2)
    ~CTaskComplexBeInCouple() override; // 0x651D40 / D0 0x651D80

    CTask* Clone() const override;      // 0x652E04
    int32 GetTaskType() const override; // 0x652E88, returns 1215
    // Forwards damage-ish events (types 9/15/31, slot-10
    // virtual bit0 set) to the partner's event group with
    // byte +0x0D temporarily cleared, aborts arm IK and
    // always returns true; priority unused (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x651DC8
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x651F78
    // Tail jump to vtable slot 10 (CreateNextSubTask).
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x652138
    CTask* ControlSubTask(CPed* ped) override;        // 0x652144

    // SIDE_LEFT when the ped is on the partner matrix's
    // negative right side, else SIDE_RIGHT; m_pPed and the
    // partner matrix row are dereferenced unchecked
    // (TERAMATI). Never returns SIDE_NONE.
    int32 GetPartnerSide(CPed* ped); // 0x652768
    // Aborts IK pointing on both arms (250 ms blend) when
    // IsArmPointing reports them active.
    void AbortArmIK(CPed* ped);      // 0x651EEC

public: // private in the original (DWARF: no accessibility)
    CPed* m_pPed;           // 0x20, partner
    uint8 m_isLeader;       // 0x28 (bool8)
    uint8 m_holdHands;      // 0x29 (bool8)
    uint8 m_lookAtEachOther; // 0x2A (bool8)
    uint8 m_pad2B;          // 0x2B, untouched (quirk)
    float m_giveUpDist;     // 0x2C
    uint8 m_prevSide;       // 0x30, PartnerSide of last PointArm
    uint8 m_pad31[7];       // 0x31, untouched (quirk)
};
VALIDATE_SIZE(CTaskComplexBeInCouple, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexBeInCouple, PartnerType_e, 0x18);
VALIDATE_OFFSET(CTaskComplexBeInCouple, m_pPed, 0x20);
VALIDATE_OFFSET(CTaskComplexBeInCouple, m_isLeader, 0x28);
VALIDATE_OFFSET(CTaskComplexBeInCouple, m_holdHands, 0x29);
VALIDATE_OFFSET(CTaskComplexBeInCouple, m_lookAtEachOther, 0x2A);
VALIDATE_OFFSET(CTaskComplexBeInCouple, m_giveUpDist, 0x2C);
VALIDATE_OFFSET(CTaskComplexBeInCouple, m_prevSide, 0x30);
#pragma GCC diagnostic pop
