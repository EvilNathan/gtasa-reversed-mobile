#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskSimple, CTaskTimer

// CTaskInteriorSitInChair — original in Task/TaskInterior.cpp
// (DWARF decl Task/TaskInterior.h:331, size 0x48). All 10
// ledger symbols (8 unique addresses) reimplemented in
// TaskInteriorSitInChair.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...),
// 0x641FB0..0x642784 plus GetTaskType at 0x643894. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 1407 (0x57F). Anim group 0x54; anim ids (names
// BELUM TERBUKTI, roles INFERENSI from use): 0x157 sit-down,
// 0x158 stand-up, 0x159 seated loop. While seated it may start
// an IK look-at ("TaskSitInChair", TERAMATI string) at the
// closest interior info; MakeAbortable(2) and the ProcessPed
// tail abort any IK look-at (AbortLookAt(ped, 250)).
// Quirks kept (TERAMATI): ctor/clone leave the padding at
// 0x14..0x17, 0x21..0x27, the CTaskTimer pad bytes at
// 0x3E..0x3F and 0x43..0x47 untouched; Clone copies only
// duration/info/doInstantly; dtor and MakeAbortable(2) install
// DefaultAnimCB via SetDeleteCallback (not SetFinishCallback),
// dtor does not null m_pAnim; MakeAbortable with any other
// priority only sets m_taskAborting and returns false;
// ProcessPed finished+no-stand-up-association and
// aborting+anims-not-loaded return true with no heading fix
// and no IK abort; the no-anim path re-checks AreAnimsLoaded(0)
// even after the aborting path already did, and every no-anim
// outcome still falls into the IK tail (so a just-started loop
// anim can roll a look-at the same frame); the final 0x157
// block dereferences m_pAnim, m_pInteriorInfo and the ped
// matrix without null checks and writes only the desired
// heading (+0x6C8); the seated heading flip (+pi) happens in
// the updatePedPos block for 0x159, not on the finished path;
// FindClosestInteriorInfo's return value is ignored (only the
// out info pointer is checked); timer Start does not clear
// m_bIsStopped.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (which also defines
//   CTaskComplex/CPointRoute). InteriorInfo_t/Interior_c/
//   InteriorGroup_c are only forward-declared: their canonical
//   header Core/Interior.h cannot be included with
//   TaskComplexFollowNodeRoute.h (both define CNodeAddress,
//   Interior.h vs Core/PathFind.h), so the .cpp reaches
//   pos/dir by raw offset. CPed/CEvent/CAnimBlendAssociation
//   are forward-declared via TaskAttack.h; the .cpp reaches
//   their fields by raw offset (each offset noted). Externals
//   are reached via asm labels with the original mangled
//   names.
// - TaskInteriorUseInfo.cpp currently constructs this task
//   inline (weak vtable reference); switch it to this header
//   at dedupe.

struct InteriorInfo_t;
class Interior_c;
class InteriorGroup_c;

class CTaskInteriorSitInChair : public CTaskSimple {
public:
    int32 m_duration;                    // 0x10
    uint8 m_pad14[4];                    // 0x14, untouched by ctor
    InteriorInfo_t* m_pInteriorInfo;     // 0x18
    uint8 m_doInstantly;                 // 0x20 bool8 (DWARF)
    uint8 m_pad21[7];                    // 0x21, untouched by ctor
    CAnimBlendAssociation* m_pAnim;      // 0x28
    AnimationId m_prevAnimId;            // 0x30, -1 initially
    CTaskTimer m_taskTimer;              // 0x34
    uint8 m_updatePedPos;                // 0x40 bool8
    uint8 m_taskFinished;                // 0x41 bool8
    uint8 m_taskAborting;                // 0x42 bool8
    uint8 m_pad43[5];                    // 0x43, untouched by ctor

    CTaskInteriorSitInChair(int32 duration,
                            InteriorInfo_t* pInteriorInfo,
                            uint8 doInstantly); // 0x641FB0 (C1/C2)
    ~CTaskInteriorSitInChair() override; // 0x64201C / D0 0x642064

    CTask* Clone() const override;      // 0x6420B4
    int32 GetTaskType() const override; // 0x643894, returns 1407
    // Priority 2: abort IK look-at if looking, blend delta
    // -1000, default delete callback, m_pAnim = nullptr, true.
    // Any other priority: m_taskAborting = 1, false (TERAMATI;
    // event unused).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x642130
    bool ProcessPed(CPed* ped) override;              // 0x6421C0

    // data->m_prevAnimId = anim id; stand-up (0x158), or
    // sit-down (0x157) while aborting, sets blend delta -1000
    // and m_taskFinished; always data->m_pAnim = nullptr.
    // Neither argument is null-checked (TERAMATI).
    static void FinishAnimCB(CAnimBlendAssociation* anim,
                             void* data); // 0x642738
};
VALIDATE_SIZE(CTaskInteriorSitInChair, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskInteriorSitInChair, m_duration, 0x10);
VALIDATE_OFFSET(CTaskInteriorSitInChair, m_pInteriorInfo, 0x18);
VALIDATE_OFFSET(CTaskInteriorSitInChair, m_doInstantly, 0x20);
VALIDATE_OFFSET(CTaskInteriorSitInChair, m_pAnim, 0x28);
VALIDATE_OFFSET(CTaskInteriorSitInChair, m_prevAnimId, 0x30);
VALIDATE_OFFSET(CTaskInteriorSitInChair, m_taskTimer, 0x34);
VALIDATE_OFFSET(CTaskInteriorSitInChair, m_updatePedPos, 0x40);
VALIDATE_OFFSET(CTaskInteriorSitInChair, m_taskFinished, 0x41);
VALIDATE_OFFSET(CTaskInteriorSitInChair, m_taskAborting, 0x42);
#pragma GCC diagnostic pop
