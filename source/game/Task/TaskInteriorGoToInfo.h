#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTask/CTaskSimple

// CTaskInteriorGoToInfo — original in Task/TaskInterior.cpp
// (DWARF decl Task/TaskInterior.h:237, size 0x30). All 10
// ledger rows (8 unique symbols; C1=C2, D1=D2) reimplemented
// in TaskInteriorGoToInfo.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...),
// 0x6415F8..0x6419F4 plus GetTaskType at 0x643884. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Task type 1401 (0x579). Vtable 0x839EA8 (address point
// +0x10): only Clone/GetTaskType/CreateNextSubTask/
// CreateFirstSubTask/ControlSubTask are overridden;
// MakeAbortable/GetSubTask/IsSimpleTask/SetSubTask stay
// CTaskComplex's, StopTimer/Serialize stay CTask's (TERAMATI
// relocations). CreateFirstSubTask: when m_doInstantly the
// ped is teleported onto info->pos facing info->dir and no
// subtask is returned; otherwise a CTaskSimpleGoToPoint
// (alloc 0x38) when the ped is already in m_pInterior, else
// a CTaskComplexFollowNodeRoute (alloc 0x78) to the door
// node of m_pInterior. CreateNextSubTask: only after a 906
// (FollowNodeRoute) or 900 (GoToPoint) subtask; within
// 0.2 (2D, squared <= 0.04) of info->pos it creates a
// CTaskSimpleAchieveHeading (alloc 0x20) facing info->dir,
// further away another FollowNodeRoute to info->pos.
//
// Quirks kept (TERAMATI): ctor/clone leave pad 0x29..0x2F
// untouched; the dtor is a bare tail-call to
// CTaskComplex::~CTaskComplex (no beingUsed clearing, unlike
// CTaskInteriorUseInfo); CreateNextSubTask calls the
// subtask's GetTaskType twice when it is not 906, ignores z
// in the distance (adds a literal 0.0f), and dereferences
// m_pSubTask/ped with no null check; the instant teleport
// writes ped+0x14 only when the ped has no matrix (with a
// matrix it calls CMatrix::SetRotateZOnly instead), writes
// the heading to both ped+0x6C4 and ped+0x6C8 either way,
// and returns nullptr; the cross-interior FollowNodeRoute
// gets its m_startNode (+0x34) from the ped's current
// interior's door address, not m_pInterior's, and
// m_pInterior is dereferenced (+0x418) with no null check on
// that path. ControlSubTask returns m_pSubTask, or nullptr
// when there is no info.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h and
//   CTaskComplex/CTaskTimer from
//   TaskComplexFollowNodeRoute.h (which also defines
//   CPointRoute and pulls in Core/PathFind.h for
//   CNodeAddress/ThePaths); do not include TaskManager.h in
//   the same TU. InteriorInfo_t/Interior_c/InteriorGroup_c
//   are only forward-declared: their canonical header
//   Core/Interior.h cannot be included with
//   TaskComplexFollowNodeRoute.h (both define CNodeAddress,
//   Interior.h vs Core/PathFind.h), so the .cpp reaches
//   pos/dir (+0x04/+0x10) and Interior_c::m_doorAddr
//   (+0x418) by raw offset (canonical layout in
//   Core/Interior.h). CPed is forward-declared via
//   TaskAttack.h; ped+0x08/+0x14 (pos/heading fallback),
//   ped+0x18 (matrix ptr, pos at matrix+0x30) and
//   ped+0x6C4/+0x6C8 (heading copies) are reached by raw
//   offset (names BELUM TERBUKTI). Externals are reached via
//   asm labels with the original mangled names.

struct InteriorInfo_t;
class Interior_c;
class InteriorGroup_c;

class CTaskInteriorGoToInfo : public CTaskComplex {
public:
    InteriorInfo_t* m_pInteriorInfo; // 0x18 (name INFERENSI)
    Interior_c* m_pInterior;         // 0x20 (name INFERENSI)
    uint8 m_doInstantly; // 0x28 bool8 (name INFERENSI, as in
                         // CTaskInteriorUseInfo)
    uint8 m_pad29[7];    // 0x29, untouched by ctor

    CTaskInteriorGoToInfo(InteriorInfo_t* pInteriorInfo,
                          Interior_c* pInterior,
                          uint8 doInstantly); // 0x6415F8 (C1/C2)
    // Bare CTaskComplex dtor tail-call (TERAMATI).
    ~CTaskInteriorGoToInfo() override; // 0x641644 / D0 0x641648

    CTask* Clone() const override;      // 0x64166C
    int32 GetTaskType() const override; // 0x643884, returns 1401
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6416C4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x64181C
    CTask* ControlSubTask(CPed* ped) override;     // 0x6419DC
};
VALIDATE_SIZE(CTaskInteriorGoToInfo, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskInteriorGoToInfo, m_pInteriorInfo, 0x18);
VALIDATE_OFFSET(CTaskInteriorGoToInfo, m_pInterior, 0x20);
VALIDATE_OFFSET(CTaskInteriorGoToInfo, m_doInstantly, 0x28);
#pragma GCC diagnostic pop
