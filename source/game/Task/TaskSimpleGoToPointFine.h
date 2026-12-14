#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEntity/... fwd

// CTaskSimpleGoToPointFine — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:185, size 0x30). All 14 ledger
// symbols reimplemented in TaskSimpleGoToPointFine.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF carries no
// member list for either class below, so member names are
// INFERENSI; offsets/types/sizes are TERAMATI.
//
// Task type 926. The ctor's CEntity* argument is never read
// (quirk, TERAMATI) and the base move state is forced to 4
// (PEDMOVE_WALK, INFERENSI name). Clone likewise forces move
// state 4 and does not copy m_nFlags (the base ctor only masks
// the fresh byte with 0xC0), so a clone loses both (quirk,
// TERAMATI). BaseRatio maps 4/5/6/7 to 1/0/2/3 and everything
// else to 0 — jog (5) yielding 0 is kept as read (TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleGoTo (Task/TaskGoTo.h:40, size 0x28) is not
//   reversed yet; it is declared minimally below so the Fine
//   layout/vtable match. Its ctor/dtor/HasCircledTarget/
//   SetUpIK/QuitIK/ms_fTargetRadius stay external (asm labels
//   in the .cpp). Other TUs reach the GoTo/Fine ctors and the
//   Fine vtable through asm labels (TaskComplexTrackEntity,
//   TaskComplexFollowNodeRoute, TaskComplexFollowPointRoute);
//   replace those with this header at dedupe.
// - eMoveState is forward-declared (full enum in Peds/Ped.h,
//   not included to avoid its include web; same mangling).
// - CPed/CEntity/CAnimBlendAssociation are forward-declared
//   only; the .cpp reaches their fields by raw offset (each
//   offset noted).

enum eMoveState : int32;

// CTaskSimpleGoTo (DWARF size 0x28, no new virtuals: vtable
// TERAMATI identical in shape to CTaskSimple's). The ctor
// stores moveState/target/radius and masks m_nFlags with 0xC0
// (upper bits of the fresh allocation survive, TERAMATI from
// its disassembly at 0x631664); bytes 0x25..0x27 are untouched
// by every function read here (BELUM TERBUKTI whether they are
// members or padding).
class CTaskSimpleGoTo : public CTaskSimple {
public:
    static float ms_fTargetRadius; // 0x760A10, value 0.5f

    int32 m_nMoveState;   // 0x10 (eMoveState, INFERENSI)
    CVector m_vecTarget;  // 0x14
    float m_fRadius;      // 0x20
    uint8 m_nFlags;       // 0x24
    uint8 m_pad25[3];     // 0x25

    CTaskSimpleGoTo(int32 moveState, const CVector& target,
                    float radius); // 0x631664 (C2 only)
    ~CTaskSimpleGoTo() override;   // 0x6316D4

    bool HasCircledTarget(CPed* ped); // 0x6316DC
    void SetUpIK(CPed* ped);          // 0x631794
    void QuitIK(CPed* ped);           // 0x63196C
};
VALIDATE_SIZE(CTaskSimpleGoTo, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleGoTo, m_nMoveState, 0x10);
VALIDATE_OFFSET(CTaskSimpleGoTo, m_vecTarget, 0x14);
VALIDATE_OFFSET(CTaskSimpleGoTo, m_fRadius, 0x20);
VALIDATE_OFFSET(CTaskSimpleGoTo, m_nFlags, 0x24);
#pragma GCC diagnostic pop

class CTaskSimpleGoToPointFine : public CTaskSimpleGoTo {
public:
    float m_fMoveRatio; // 0x28
    uint8 m_pad2C[4];   // 0x2C

    // entity is ignored (quirk, TERAMATI).
    CTaskSimpleGoToPointFine(float moveRatio, CVector target,
                             float radius,
                             CEntity* entity); // 0x62B0E0
    ~CTaskSimpleGoToPointFine() override; // 0x62B13C / D0 0x62B140

    CTask* Clone() const override;      // 0x631140
    int32 GetTaskType() const override; // 0x6311B4, returns 926
    // priority/event are ignored; always returns true
    // (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x62B164
    bool ProcessPed(CPed* ped) override;              // 0x62B218

    void Finish(CPed* ped);            // 0x62B1C4
    void SetBlendedMoveAnim(CPed* ped); // 0x62B324
    static float BaseRatio(eMoveState moveState); // 0x62B718
    // No-op when target and radius already match (radius is
    // compared against ms_fTargetRadius); otherwise stores the
    // target, resets the radius to ms_fTargetRadius and sets
    // m_nFlags = (m_nFlags & 0xD0) | 0x20 (TERAMATI; bit names
    // BELUM TERBUKTI).
    void SetTargetPos(CVector target); // 0x62B73C
    void SetMoveRatio(float moveRatio); // 0x62B798
};
VALIDATE_SIZE(CTaskSimpleGoToPointFine, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleGoToPointFine, m_fMoveRatio, 0x28);
#pragma GCC diagnostic pop
