#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskSimple, CTaskTimer

// CTaskInteriorSitAtDesk — original in Task/TaskInterior.cpp
// (DWARF decl Task/TaskInterior.h:451, size 0x50). All 12
// ledger symbols reimplemented in TaskInteriorSitAtDesk.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...), 0x642E68..0x6438AC.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 1408 (0x580). Anim group 0x55; anim ids (names
// BELUM TERBUKTI, roles INFERENSI from use): 0x148 sit-down,
// 0x149 stand-up, 0x14A..0x14C loop, 0x14D..0x150 one-off.
// Quirks kept (TERAMATI): ctor/clone leave the padding at
// 0x14..0x17, 0x21..0x27, the CTaskTimer pad bytes at
// 0x3E..0x3F/0x4A..0x4B and 0x4F untouched; Clone copies only
// duration/info/doInstantly; dtor and MakeAbortable(2) install
// DefaultAnimCB via SetDeleteCallback (not SetFinishCallback),
// dtor does not null m_pAnim; MakeAbortable with any other
// priority only sets m_taskAborting and returns false;
// ProcessPed re-checks AreAnimsLoaded(2) on the no-anim path
// even after the aborting path already did, dereferences
// m_pAnim and the ped matrix without null checks in its final
// 0x148 block, and writes only the desired heading (+0x6C8)
// there; the one-off anim selection is inlined in ProcessPed
// instead of calling StartRandomOneOffAnim; timer Start does
// not clear m_bIsStopped.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (which also defines
//   CTaskComplex/CPointRoute). InteriorInfo_t is only
//   forward-declared: its canonical header Core/Interior.h
//   cannot be included with TaskComplexFollowNodeRoute.h
//   (both define CNodeAddress, Interior.h vs Core/PathFind.h),
//   so the .cpp reaches pos/dir by raw offset.
//   CPed/CEvent/CAnimBlendAssociation are
//   forward-declared via TaskAttack.h; the .cpp reaches their
//   fields by raw offset (each offset noted). Externals are
//   reached via asm labels with the original mangled names.
// - Core/Interior.cpp currently constructs this task inline
//   via CTask::operator new(0x50); switch it to this header at
//   dedupe.

struct InteriorInfo_t;

class CTaskInteriorSitAtDesk : public CTaskSimple {
public:
    int32 m_duration;                    // 0x10
    uint8 m_pad14[4];                    // 0x14, untouched by ctor
    InteriorInfo_t* m_pInteriorInfo;     // 0x18
    uint8 m_doInstantly;                 // 0x20 bool8 (DWARF)
    uint8 m_pad21[7];                    // 0x21, untouched by ctor
    CAnimBlendAssociation* m_pAnim;      // 0x28
    AnimationId m_prevAnimId;            // 0x30, -1 initially
    CTaskTimer m_taskTimer;              // 0x34
    CTaskTimer m_animTimer;              // 0x40
    uint8 m_updatePedPos;                // 0x4C bool8
    uint8 m_taskFinished;                // 0x4D bool8
    uint8 m_taskAborting;                // 0x4E bool8
    uint8 m_pad4F;                       // 0x4F, untouched by ctor

    CTaskInteriorSitAtDesk(int32 duration,
                           InteriorInfo_t* pInteriorInfo,
                           uint8 doInstantly); // 0x642E68 (C1/C2)
    ~CTaskInteriorSitAtDesk() override; // 0x642EDC / D0 0x642F24

    CTask* Clone() const override;      // 0x642F74
    int32 GetTaskType() const override; // 0x6438A4, returns 1408
    // Priority 2: blend delta -1000, default delete callback,
    // m_pAnim = nullptr, true. Any other priority:
    // m_taskAborting = 1, false (TERAMATI; ped/event unused).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x642FF8
    bool ProcessPed(CPed* ped) override;              // 0x643058

    // Random loop anim 0x14A/0x14B/0x14C (percent roll and
    // thresholds in the .cpp), blended with the given delta;
    // starts m_animTimer for the rolled duration.
    void StartRandomLoopAnim(CPed* ped, float blendDelta);
    // 0x6435E4
    // Random one-off anim 0x14D..0x150, blend delta 4.0f.
    void StartRandomOneOffAnim(CPed* ped); // 0x643700
    // data->m_prevAnimId = anim id; stand-up (0x149), or
    // sit-down (0x148) while aborting, sets blend delta -1000
    // and m_taskFinished; always data->m_pAnim = nullptr.
    // Neither argument is null-checked (TERAMATI).
    static void FinishAnimCB(CAnimBlendAssociation* anim,
                             void* data); // 0x643598
};
VALIDATE_SIZE(CTaskInteriorSitAtDesk, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskInteriorSitAtDesk, m_duration, 0x10);
VALIDATE_OFFSET(CTaskInteriorSitAtDesk, m_pInteriorInfo, 0x18);
VALIDATE_OFFSET(CTaskInteriorSitAtDesk, m_doInstantly, 0x20);
VALIDATE_OFFSET(CTaskInteriorSitAtDesk, m_pAnim, 0x28);
VALIDATE_OFFSET(CTaskInteriorSitAtDesk, m_prevAnimId, 0x30);
VALIDATE_OFFSET(CTaskInteriorSitAtDesk, m_taskTimer, 0x34);
VALIDATE_OFFSET(CTaskInteriorSitAtDesk, m_animTimer, 0x40);
VALIDATE_OFFSET(CTaskInteriorSitAtDesk, m_updatePedPos, 0x4C);
VALIDATE_OFFSET(CTaskInteriorSitAtDesk, m_taskFinished, 0x4D);
VALIDATE_OFFSET(CTaskInteriorSitAtDesk, m_taskAborting, 0x4E);
#pragma GCC diagnostic pop
