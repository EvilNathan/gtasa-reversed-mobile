#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskSimple

// CTaskInteriorUseInfo — original in Task/TaskInterior.cpp
// (DWARF decl Task/TaskInterior.h:283, size 0x30). All 11
// ledger symbols reimplemented in TaskInteriorUseInfo.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), 0x6419F4..0x641FB0 plus GetTaskType at
// 0x64388C. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 1400 (0x578). CreateFirstSubTask marks the info
// beingUsed and creates a CTaskInteriorGoToInfo (type 1401,
// INFERENSI from the CreateNextSubTask compare); when that
// subtask finishes, CreateNextSubTask switches on the info
// type byte (1..10, TERAMATI jump table) and creates the
// matching use task: 1 SitInChair, 2 StandStill(9999999),
// 3/4 LieInBed (anim 0x151/0x154), 5 RunTimedAnim, 6
// SitAtDesk, 7 StandStill(5000), 8 Say+RunAnim, 9 Say+Sequence
// (only while the group ped's task is type 1405), 10
// StandStill(0, true). Types 5/7/8/9 first require
// InteriorManager_c::AreAnimsLoaded(0/2/1/1).
//
// Quirks kept (TERAMATI): ctor/clone leave the pad bytes at
// 0x2D..0x2F untouched; the dtor clears info->beingUsed but
// does not null m_pInteriorInfo; MakeAbortable dereferences
// m_pInteriorInfo and m_pSubTask with no null check (unlike
// ControlSubTask/CreateFirst/CreateNext, which return nullptr
// on a null info); the CreateNextSubTask failure path clears
// ped+0x180 only when info->pNoCollisionEntity is set, while
// the null-info early return does not touch the ped at all;
// ControlSubTask stores pNoCollisionEntity into ped+0x180
// (MakeAbortable stores nullptr there instead); the inline
// SitInChair/LieInBed/SitAtDesk/GoToInfo constructions leave
// their padding bytes untouched (LieInBed writes its byte at
// +0x21, not +0x20).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple/CTaskComplex come from
//   TaskComplexFollowNodeRoute.h (which also defines
//   CPointRoute); do not include TaskManager.h in the same TU.
//   InteriorInfo_t/Interior_c are only forward-declared: their
//   canonical header Core/Interior.h cannot be included with
//   TaskComplexFollowNodeRoute.h (both define CNodeAddress,
//   Interior.h vs Core/PathFind.h), so the .cpp reaches
//   type/beingUsed/pNoCollisionEntity by raw offset (canonical
//   layout in Core/Interior.h: type +0x00, beingUsed +0x01,
//   pNoCollisionEntity +0x20; Interior_c::m_pInteriorGroup
//   +0x18). CPed/CEvent are forward-declared via TaskAttack.h;
//   ped+0x180 and ped+0x538 are reached by raw offset (names
//   BELUM TERBUKTI). Externals are reached via asm labels with
//   the original mangled names; the inline-constructed
//   subtasks get their vtable pointers from weak extern
//   references to the original vtable symbols, so host tests
//   link without stubbing them.

struct InteriorInfo_t;
class Interior_c;

class CTaskInteriorUseInfo : public CTaskComplex {
public:
    InteriorInfo_t* m_pInteriorInfo; // 0x18 (name INFERENSI)
    Interior_c* m_pInterior;         // 0x20 (name INFERENSI)
    int32 m_duration;                // 0x28 (name INFERENSI)
    uint8 m_doInstantly;             // 0x2C bool8 (name INFERENSI)
    uint8 m_pad2D[3];                // 0x2D, untouched by ctor

    CTaskInteriorUseInfo(InteriorInfo_t* pInteriorInfo,
                         Interior_c* pInterior, int32 duration,
                         uint8 doInstantly); // 0x6419F4 (C1/C2)
    // Clears m_pInteriorInfo->beingUsed when set (TERAMATI).
    ~CTaskInteriorUseInfo() override; // 0x641A50 / D0 0x641A70

    CTask* Clone() const override;      // 0x641AB4
    int32 GetTaskType() const override; // 0x64388C, returns 1400
    // If info->pNoCollisionEntity: ped+0x180 = nullptr. Then
    // forwards to m_pSubTask (neither pointer null-checked).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x641B1C
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x641B3C
    // info->beingUsed = 1, then a fresh GoToInfo subtask;
    // nullptr when there is no info (TERAMATI).
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x641F1C
    // ped+0x180 = info->pNoCollisionEntity when set; returns
    // m_pSubTask, or nullptr when there is no info.
    CTask* ControlSubTask(CPed* ped) override;        // 0x641F8C
};
VALIDATE_SIZE(CTaskInteriorUseInfo, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskInteriorUseInfo, m_pInteriorInfo, 0x18);
VALIDATE_OFFSET(CTaskInteriorUseInfo, m_pInterior, 0x20);
VALIDATE_OFFSET(CTaskInteriorUseInfo, m_duration, 0x28);
VALIDATE_OFFSET(CTaskInteriorUseInfo, m_doInstantly, 0x2C);
#pragma GCC diagnostic pop
