#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/... fwd

// CTaskSimpleTurn180 — original in Task/TaskBasic.cpp (DWARF
// decl Task/TaskBasic.h:1326, size 0x20). All 12 ledger symbols
// reimplemented in TaskSimpleTurn180.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 228 (0xE4). Quirks kept (TERAMATI): the ctor leaves
// the padding at 0x11..0x17 untouched; Clone copies no state;
// the dtor re-points a live anim's finish callback at
// DefaultAnimCB but does not null m_pAnim; MakeAbortable always
// returns false (ped/priority/event all unused, anim untouched);
// ProcessPed, once finished, calls CPed::RestoreHeadingRate on
// every call before returning true, and when starting the anim
// it zeroes the ped float at +0x6CC (m_fHeadingChangeRate in
// Peds/Ped.h, name INFERENSI here) before blending — the
// standalone StartAnim does NOT zero it, so ProcessPed inlines
// a variant rather than StartAnim itself; both pass the
// BlendAnimation result to SetFinishCallback without a null
// check; Serialize saves only the task type, no member. DWARF
// also declares a static CreateTask (TaskBasic.h:1353) but no
// such symbol is emitted in the target or listed in the ledger,
// so it is not defined here (why it is absent: BELUM TERBUKTI).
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

class CTaskSimpleTurn180 : public CTaskSimple {
public:
    bool m_bIsFinished;             // 0x10 (DWARF TaskBasic.h:1360)
    uint8 m_pad11[7];               // 0x11, untouched by ctor
    CAnimBlendAssociation* m_pAnim; // 0x18 (DWARF :1361)

    CTaskSimpleTurn180();            // 0x5F2B70 (C1/C2)
    ~CTaskSimpleTurn180() override;  // 0x5F2BA8 / D0 0x5F2BF0

    CTask* Clone() const override;      // 0x5FBB14, fresh state
    int32 GetTaskType() const override; // 0x5FBB58, returns 228
    // Always false; nothing is touched (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5FBB60
    // Finished: RestoreHeadingRate(ped), true. Otherwise starts
    // the anim if missing (zeroing ped +0x6CC first) and
    // returns false (TERAMATI).
    bool ProcessPed(CPed* ped) override; // 0x5F2C40
    void Serialize() override;           // 0x5FBB68, type only

    // Blends group 0 / anim 0x88 (name BELUM TERBUKTI), delta
    // 4.0f, and installs FinishAnimTurn180CB with this as data.
    // Unlike ProcessPed, does not zero ped +0x6CC.
    void StartAnim(CPed* ped); // 0x5F2CAC
    // data->m_bIsFinished = true, data->m_pAnim = nullptr (in
    // that order); the anim argument is unused, data is not
    // null-checked.
    static void FinishAnimTurn180CB(CAnimBlendAssociation* anim,
                                    void* data); // 0x5F2CF0
};
VALIDATE_SIZE(CTaskSimpleTurn180, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleTurn180, m_bIsFinished, 0x10);
VALIDATE_OFFSET(CTaskSimpleTurn180, m_pAnim, 0x18);
#pragma GCC diagnostic pop
