#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskSimple, CTaskTimer

// CTaskInteriorLieInBed — original in Task/TaskInterior.cpp
// (DWARF decl Task/TaskInterior.h:387, size 0x48). All 10
// ledger symbols (8 distinct addresses) reimplemented in
// TaskInteriorLieInBed.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...),
// 0x642784..0x642E68 plus GetTaskType at 0x64389C. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 1406 (0x57E). Anim group 0x54; m_animOffset is
// the base anim id 0x151 (left side) or 0x154 (right side),
// +1 is the lying loop and +2 the get-up anim (roles
// INFERENSI from use; anim names BELUM TERBUKTI).
//
// Quirks kept (TERAMATI): the ctor's rightHandSide argument
// is NOT stored to m_rightHandSide (+0x20) — it only selects
// m_animOffset 0x151 vs 0x154, so +0x20 keeps whatever the
// allocation contained; Clone passes that untouched byte
// back as rightHandSide, so a clone's m_animOffset is
// derived from the uninitialised byte, not from the
// original's m_animOffset. Ctor/clone also leave the padding
// at 0x14..0x17, 0x22..0x27, the CTaskTimer pad bytes at
// 0x3E..0x3F and 0x43 untouched. Dtor and MakeAbortable(2)
// install DefaultAnimCB via SetDeleteCallback (not
// SetFinishCallback); the dtor does not null m_pAnim.
// MakeAbortable with any other priority only sets
// m_taskAborting and returns false; priority 2 also writes
// ped+0x538 struct +0x3E4/+0x3E6 (names BELUM TERBUKTI) with
// no null check on the ped. ProcessPed re-checks
// AreAnimsLoaded(0) on the no-anim path even after the
// aborting path already did, returns true (writing the same
// ped+0x538 fields) when aborting but anims are not loaded,
// dereferences m_pAnim and the ped matrix without null
// checks in its final base-anim block, and passes a null
// matrix through to operator*(CMatrix, CVector) in the
// updatePedPos block; timer Start does not clear
// m_bIsStopped.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from Task/TaskAttack.h and
//   CTaskComplex/CTaskTimer from
//   Task/TaskComplexFollowNodeRoute.h; do not include
//   TaskManager.h in the same TU. InteriorGroup_c/Interior_c/
//   InteriorInfo_t are only forward-declared: their
//   canonical header Core/Interior.h cannot be included with
//   TaskComplexFollowNodeRoute.h (both define CNodeAddress,
//   Interior.h vs Core/PathFind.h), so the .cpp reaches
//   InteriorInfo_t pos/dir by raw offset (canonical layout
//   in Core/Interior.h: pos +0x04, dir +0x10).
//   CPed/CEvent/CAnimBlendAssociation are forward-declared
//   via TaskAttack.h; the .cpp reaches their fields by raw
//   offset (each offset noted). Externals are reached via
//   asm labels with the original mangled names.
// - Task/TaskInteriorUseInfo.cpp currently constructs this
//   task inline via CTask::operator new(0x48) and a weak
//   vtable reference; switch it to this header at dedupe.

class InteriorGroup_c;
class Interior_c;
struct InteriorInfo_t;

class CTaskInteriorLieInBed : public CTaskSimple {
public:
    int32 m_duration;                    // 0x10
    uint8 m_pad14[4];                    // 0x14, untouched by ctor
    InteriorInfo_t* m_pInteriorInfo;     // 0x18
    uint8 m_rightHandSide;               // 0x20 bool8 (DWARF);
                                         // ctor does NOT store it
    uint8 m_doInstantly;                 // 0x21 bool8 (DWARF)
    uint8 m_pad22[6];                    // 0x22, untouched by ctor
    CAnimBlendAssociation* m_pAnim;      // 0x28
    AnimationId m_prevAnimId;            // 0x30, -1 initially
    CTaskTimer m_taskTimer;              // 0x34
    uint8 m_updatePedPos;                // 0x40 bool8
    uint8 m_taskFinished;                // 0x41 bool8
    uint8 m_taskAborting;                // 0x42 bool8
    uint8 m_pad43;                       // 0x43, untouched by ctor
    int32 m_animOffset;                  // 0x44, 0x151 or 0x154

    // rightHandSide only selects m_animOffset (0x154 when
    // nonzero, else 0x151); it is not stored (quirk above).
    CTaskInteriorLieInBed(int32 duration,
                          InteriorInfo_t* pInteriorInfo,
                          uint8 rightHandSide,
                          uint8 doInstantly); // 0x642784 (C1/C2)
    ~CTaskInteriorLieInBed() override; // 0x642810 / D0 0x642858

    // Copies duration/info/doInstantly; rightHandSide is read
    // back from the untouched +0x20 byte (quirk, TERAMATI).
    CTask* Clone() const override;      // 0x6428A8
    int32 GetTaskType() const override; // 0x64389C, returns 1406
    // Priority 2: blend delta -1000, default delete callback,
    // m_pAnim = nullptr, ped+0x538 fields written, true. Any
    // other priority: m_taskAborting = 1, false (TERAMATI;
    // event unused).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x642944
    bool ProcessPed(CPed* ped) override;              // 0x6429B4

    // data->m_prevAnimId = anim id; get-up (m_animOffset+2),
    // or base anim while aborting, sets blend delta -1000 and
    // m_taskFinished; always data->m_pAnim = nullptr. Neither
    // argument is null-checked (TERAMATI).
    static void FinishAnimCB(CAnimBlendAssociation* anim,
                             void* data); // 0x642E10
};
VALIDATE_SIZE(CTaskInteriorLieInBed, 0x48);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskInteriorLieInBed, m_duration, 0x10);
VALIDATE_OFFSET(CTaskInteriorLieInBed, m_pInteriorInfo, 0x18);
VALIDATE_OFFSET(CTaskInteriorLieInBed, m_rightHandSide, 0x20);
VALIDATE_OFFSET(CTaskInteriorLieInBed, m_doInstantly, 0x21);
VALIDATE_OFFSET(CTaskInteriorLieInBed, m_pAnim, 0x28);
VALIDATE_OFFSET(CTaskInteriorLieInBed, m_prevAnimId, 0x30);
VALIDATE_OFFSET(CTaskInteriorLieInBed, m_taskTimer, 0x34);
VALIDATE_OFFSET(CTaskInteriorLieInBed, m_updatePedPos, 0x40);
VALIDATE_OFFSET(CTaskInteriorLieInBed, m_taskFinished, 0x41);
VALIDATE_OFFSET(CTaskInteriorLieInBed, m_taskAborting, 0x42);
VALIDATE_OFFSET(CTaskInteriorLieInBed, m_animOffset, 0x44);
#pragma GCC diagnostic pop
