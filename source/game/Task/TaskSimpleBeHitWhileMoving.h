#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/... fwd

// CTaskSimpleBeHitWhileMoving — original in Task/TaskAttack.cpp
// (DWARF decl Task/TaskAttack.h:601, size 0x28). All 11 ledger
// rows (9 unique addresses; C1/C2 and D1/D2 alias)
// reimplemented in TaskSimpleBeHitWhileMoving.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1009 (0x3F1). No Serialize override (inherited).
// StartAnim picks an anim id from m_nHitLevel/m_nDirn with
// rand()/IsPlayer gates (exact call order kept, see .cpp);
// anim names for the ids are BELUM TERBUKTI. Quirks kept
// (TERAMATI): ctor leaves padding 0x11..0x13/0x1C..0x1F
// untouched; Clone copies only hit level + direction;
// MakeAbortable ignores ped/event, priority 1..2 returns true
// WITHOUT setting m_bIsFinished, any other priority only sets
// anim flag bit2 + blend delta -4.0f and returns false;
// ProcessPed returns a plain false after StartAnim (no
// m_bIsFinished re-read); StartAnim always ends by installing
// FinishAnimBeHitWhileMovingCB on whatever m_pAnim currently
// is (possibly nullptr or a stale anim when no anim was
// started); the gated special path reuses an existing
// association without storing it in m_pAnim, and its blend
// fallback calls IsPlayer and discards the result; the dtor
// fades a live anim and re-points its callback at
// DefaultAnimCB but does not null m_pAnim.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEvent/
//   CAnimBlendAssociation are forward-declared there; the .cpp
//   reaches their fields by raw offset (each offset noted).
//   Externals are reached via asm labels with the original
//   mangled names. Members are public here, matching the other
//   task headers in this tree (original access BELUM TERBUKTI:
//   DWARF carries no accessibility tag on the members).

class CTaskSimpleBeHitWhileMoving : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10 (DWARF :625)
    uint8 m_pad11[3];               // 0x11, untouched by ctor
    int32 m_nHitLevel;              // 0x14 (DWARF :626)
    int32 m_nDirn;                  // 0x18 (DWARF :627)
    uint8 m_pad1C[4];               // 0x1C, untouched by ctor
    CAnimBlendAssociation* m_pAnim; // 0x20 (DWARF :628)

    CTaskSimpleBeHitWhileMoving(int32 hitLevel, int32 dirn);
    // 0x5E1B1C (C1/C2)
    ~CTaskSimpleBeHitWhileMoving() override;
    // 0x5E1B68 / D0 0x5E1BBC

    CTask* Clone() const override; // 0x5EE590, level+dirn only
    int32 GetTaskType() const override; // 0x5EE5E8, returns 1009
    // Priority 1..2: default callback + anim nulled, true
    // (m_bIsFinished untouched). Otherwise anim flag bit2 +
    // blend delta -4.0f only, false. Ped/event never read.
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5E1C18
    // Finished: true. Anim live: false. Otherwise StartAnim,
    // then plain false.
    bool ProcessPed(CPed* ped) override; // 0x5E1FD4

    // data->m_pAnim = nullptr, then data->m_bIsFinished = true
    // (in that order); anim unused, data not null-checked.
    static void FinishAnimBeHitWhileMovingCB(
        CAnimBlendAssociation* anim, void* data); // 0x5E1C98
    void StartAnim(CPed* ped);                    // 0x5E1CA8
};
VALIDATE_SIZE(CTaskSimpleBeHitWhileMoving, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleBeHitWhileMoving, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleBeHitWhileMoving, m_nHitLevel, 0x14);
VALIDATE_OFFSET(CTaskSimpleBeHitWhileMoving, m_nDirn, 0x18);
VALIDATE_OFFSET(CTaskSimpleBeHitWhileMoving, m_pAnim, 0x20);
#pragma GCC diagnostic pop
