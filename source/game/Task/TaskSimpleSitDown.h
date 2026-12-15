#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent/... fwd

// CTaskSimpleSitDown — original in Task/TaskBasic.cpp (DWARF
// decl Task/TaskBasic.h:888, size 0x20). All 12 ledger symbols
// reimplemented in TaskSimpleSitDown.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 220 (0xDC). Quirks kept (TERAMATI): the ctor leaves
// the padding at 0x12..0x17 untouched; Clone copies only
// m_sitOnStep (finished/anim are reset); the dtor re-points a
// live anim's finish callback at DefaultAnimCB but does not
// null m_pAnim; StartAnim/ProcessPed pass the BlendAnimation
// result to SetFinishCallback without a null check, and
// ProcessPed inlines StartAnim; MakeAbortable priority 1 is
// priority 2 minus the -1000 blend-delta write, while any other
// priority sets anim flag bit 2 (u16 at +0x46) and blend delta
// -4.0f and returns false. DWARF also declares a static
// CreateTask (TaskBasic.h:919) but no such symbol is emitted
// in the target or listed in the ledger, so it is not defined
// here (why it is absent: BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEvent/
//   CAnimBlendAssociation are forward-declared there; the .cpp
//   reaches their fields by raw offset (each offset noted).
//   Externals are reached via asm labels with the original
//   mangled names. Members are public here, matching the other
//   task headers in this tree (original access BELUM TERBUKTI).
// - TaskComplexSitDownThenIdleThenStandUp.cpp currently
//   constructs this task inline via the extern vtable
//   (_ZTV18CTaskSimpleSitDown); switch it to this header at
//   dedupe.

class CTaskSimpleSitDown : public CTaskSimple {
public:
    uint8 m_sitOnStep;              // 0x10 bool8 (DWARF)
    bool m_bIsFinished;             // 0x11
    uint8 m_pad12[6];               // 0x12, untouched by ctor
    CAnimBlendAssociation* m_pAnim; // 0x18

    CTaskSimpleSitDown(uint8 sitOnStep); // 0x5F1778 (C1/C2)
    ~CTaskSimpleSitDown() override;      // 0x5F17B8 / D0 0x5F1800

    CTask* Clone() const override;      // 0x5FB23C
    int32 GetTaskType() const override; // 0x5FB28C, returns 220
    // Priority 2: blend delta -1000, default finish callback,
    // m_pAnim = nullptr, true. Priority 1: same minus the
    // blend-delta write. Other: anim flag bit 2 set, blend
    // delta -4.0f, false. No anim: true for 1/2, false else
    // (TERAMATI; ped/event unused).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5F1850
    // True once finished; otherwise starts the anim if missing
    // (StartAnim inlined) and returns false (TERAMATI).
    bool ProcessPed(CPed* ped) override;              // 0x5F18F4
    void Serialize() override;                        // 0x5FB294

    // Blends group 0x35/anim 0x134 on a step, group 0/anim
    // 0x94 otherwise (names BELUM TERBUKTI), delta 4.0f, and
    // installs FinishAnimSitDownCB with this as data.
    void StartAnim(CPed* ped); // 0x5F1968
    // data->m_pAnim = nullptr, data->m_bIsFinished = true;
    // the anim argument is unused, data is not null-checked.
    static void FinishAnimSitDownCB(CAnimBlendAssociation* anim,
                                    void* data); // 0x5F19BC
};
VALIDATE_SIZE(CTaskSimpleSitDown, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleSitDown, m_sitOnStep, 0x10);
VALIDATE_OFFSET(CTaskSimpleSitDown, m_bIsFinished, 0x11);
VALIDATE_OFFSET(CTaskSimpleSitDown, m_pAnim, 0x18);
#pragma GCC diagnostic pop
