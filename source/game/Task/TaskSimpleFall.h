#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/... fwd

// CTaskSimpleFall — original in Task/TaskJumpFall.cpp (DWARF
// decl Task/TaskJumpFall.h:105, size 0x30). All 12 ledger
// symbols reimplemented in TaskSimpleFall.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 207 (0xCF). No Serialize override in the ledger
// (vtable slot 8 stays the base one, TERAMATI). Anim ids seen
// in the code (TERAMATI): 0x7C/0x7D fall pair, 0xBF special
// case reusing 0x69/0x6A, 0x10 first-association probe (names
// BELUM TERBUKTI).
//
// Quirks kept (TERAMATI): ctor leaves padding 0x11..0x13 and
// 0x1C..0x1F untouched and seeds both pause fields from the
// one argument; Clone therefore resets the countdown to the
// pause length and clears finished/anim; dtor re-points a
// live anim's finish callback at DefaultAnimCB but does not
// null m_pAnim; MakeAbortable priority 2 sets blend delta
// -1000 on the fall anim and on m_animID's anim but leaves
// m_pAnim and its callback alone, while priority 1 only
// aborts for event slot-2 types 9 (with ped float +0x6AC
// < 1.0), 66, 93 or slot-3 type 71, calling the event
// virtuals repeatedly; ProcessPed always sets ped bits
// (+0x698 bit 3, +0x58C bit 20) and only returns true when
// the finished pause countdown expires under ped flag bits
// 0/51; StartAnim returns true with no anim at all when
// m_animID is 0xBF and neither 0x69 nor 0x6A is playing, and
// dereferences the BlendAnimation result without a null
// check; ProcessFall never reads `this` (ProcessPed even
// calls it with StartAnim's bool return in the this register
// on that path). DWARF also declares GetAnim/GetIsFinished/
// SetDownTime (TaskJumpFall.h:126/127/131) with no out-of-line
// symbol in the target or ledger, so they are declared only,
// not defined (inlined in the original: INFERENSI; bodies
// BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEvent/
//   CAnimBlendAssociation are forward-declared there; the .cpp
//   reaches their fields by raw offset (each offset noted).
//   Externals are reached via asm labels with the original
//   mangled names. Members are public here, matching the
//   other task headers in this tree (DWARF gives no
//   accessibility for the data members).
// - TaskComplexFallAndGetUp.cpp / TaskComplexFallAndStayDown
//   .cpp build this task inline by raw offset and reference
//   its vtable weakly — replace with this header at dedupe.

class CTaskSimpleFall : public CTaskSimple {
public:
    // Statics (addresses/values TERAMATI from nm + .rodata of
    // the locked build; const, not ledger rows). Note the
    // 0.667f loop-end compare in ProcessFall is a literal
    // pool load, not a load of ms_fFallingLoopEnd (TERAMATI).
    static const float ms_fFallingLoopStart; // 0x760BF0, 0.0f
    static const float ms_fFallingLoopEnd;   // 0x760BF4, 0.667f

    bool m_bIsFinished;             // 0x10
    uint8 m_pad11[3];               // 0x11, untouched by ctor
    AnimationId m_animID;           // 0x14
    AssocGroupId m_animGroup;       // 0x18
    uint8 m_pad1C[4];               // 0x1C, untouched by ctor
    CAnimBlendAssociation* m_pAnim; // 0x20
    uint32 m_nPauseLength;          // 0x28
    uint32 m_nPauseCountdown;       // 0x2C

    CTaskSimpleFall(AnimationId animID, AssocGroupId animGroup,
                    uint32 pauseLength); // 0x644000 (C1/C2)
    ~CTaskSimpleFall() override;         // 0x644054 / D0 0x64409C

    CTask* Clone() const override;      // 0x64CCB0
    int32 GetTaskType() const override; // 0x64CD10, returns 207
    // Priority 2: blend delta -1000 on fall anim (0x7D else
    // 0x7C) and on m_animID's anim, finished, countdown 0,
    // true; m_pAnim untouched. Priority 1: only for the event
    // types above; blend delta -8 (types 66/93) or -2 on the
    // fall anim and m_pAnim, default callback, m_pAnim
    // nulled, finished, true. Else false. The fall-anim lookup
    // runs before any priority check (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6440EC
    // Sets the two ped bits; finished + ped flag bit 0/51
    // counts the pause down (true on expiry, with a 500ms
    // player-pad shortcut); otherwise starts the anim if
    // missing and unfinished, runs ProcessFall, returns false
    // (TERAMATI).
    bool ProcessPed(CPed* ped) override; // 0x644284

    // Declared in DWARF, no symbol (see header note).
    CAnimBlendAssociation* GetAnim();
    bool GetIsFinished();
    void SetDownTime(int32 downTime);

    // data->m_pAnim = nullptr, data->m_bIsFinished = true;
    // the anim argument is unused, data is not null-checked.
    static void FinishAnimFallCB(CAnimBlendAssociation* anim,
                                 void* data); // 0x6446D8
    // False if ped ptr +0x150 is set. 0xBF reuses a playing
    // 0x69/0x6A anim (true even if neither). Otherwise reuses
    // m_animID's anim (time 0, blend 0/+8, flags |=5, &=~8) or
    // blends it (delta 8, flags |=4, &=~8, time 0.4 if 0x6A);
    // installs FinishAnimFallCB with this as data (TERAMATI).
    bool StartAnim(CPed* ped); // 0x6443C0
    // Falling-loop maintenance; `this` is never read. Player
    // on-ground-flag path loops the fall anim at 0.667s;
    // otherwise clears ped flag bit 36 and sets fall-anim
    // speed 3.0 (details in the .cpp, TERAMATI).
    void ProcessFall(CPed* ped); // 0x6444F8
};
VALIDATE_SIZE(CTaskSimpleFall, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleFall, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleFall, m_animID, 0x14);
VALIDATE_OFFSET(CTaskSimpleFall, m_animGroup, 0x18);
VALIDATE_OFFSET(CTaskSimpleFall, m_pAnim, 0x20);
VALIDATE_OFFSET(CTaskSimpleFall, m_nPauseLength, 0x28);
VALIDATE_OFFSET(CTaskSimpleFall, m_nPauseCountdown, 0x2C);
#pragma GCC diagnostic pop
