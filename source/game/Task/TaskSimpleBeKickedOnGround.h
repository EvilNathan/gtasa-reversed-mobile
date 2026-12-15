#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/... fwd

// CTaskSimpleBeKickedOnGround — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:570, size 0x20). All 11 ledger
// rows (9 unique addresses; C1/C2 and D1/D2 alias)
// reimplemented in TaskSimpleBeKickedOnGround.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 1007 (0x3EF). StartAnim: anim group 0,
// anim id 36 when no association with flags mask 0x800 exists
// on the ped clump, else 39; blend delta 8.0, current time
// reset to 0, anim flags bit 0 set and bit 3 cleared
// (TERAMATI; anim names BELUM TERBUKTI).
//
// Quirks kept (TERAMATI):
// - MakeAbortable priority 1..2 detaches the anim (default
//   callback, pointer nulled) and returns true but does NOT
//   set m_bIsFinished; any other priority returns false, sets
//   anim flags bit 2 and blend delta -4.0, but keeps the anim
//   pointer and its finish callback. The ped/event arguments
//   are never read.
// - StartAnim asks CLocalisation::KickingWhenDown twice. The
//   first false finishes the task without starting an anim.
//   The second false only skips a dead RwV3dTransformPoints of
//   a zero vector through a bone matrix (result discarded);
//   the finish callback is still installed either way.
// - BlendAnimation/SetCurrentTime results are dereferenced
//   (flags) without null checks.
// - The destructor sets blend delta -4.0 and installs the
//   default callback, but does not null m_pAnim.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEvent/
//   CAnimBlendAssociation are forward-declared there; the .cpp
//   reaches their fields by raw offset. Externals are reached
//   via asm labels with the original mangled names. Members
//   are public here, matching the other task headers.

class CTaskSimpleBeKickedOnGround : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[7];               // 0x11
    CAnimBlendAssociation* m_pAnim; // 0x18

    CTaskSimpleBeKickedOnGround();      // 0x5E1864
    ~CTaskSimpleBeKickedOnGround() override; // 0x5E189C / D0 0x5E18F0

    CTask* Clone() const override;      // 0x5EE544
    int32 GetTaskType() const override; // 0x5EE588, returns 1007
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E194C
    bool ProcessPed(CPed* ped) override;              // 0x5E1AE4

    static void FinishAnimBeKickedOnGroundCB(
        CAnimBlendAssociation* anim, void* data); // 0x5E19CC
    void StartAnim(CPed* ped);                    // 0x5E19DC
};
VALIDATE_SIZE(CTaskSimpleBeKickedOnGround, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleBeKickedOnGround, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleBeKickedOnGround, m_pAnim, 0x18);
#pragma GCC diagnostic pop
