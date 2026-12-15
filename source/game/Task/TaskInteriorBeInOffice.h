#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskInteriorBeInOffice — original in Task/TaskInterior.cpp
// (DWARF decl Task/TaskInterior.h:90, size 0x30). All 11
// ledger symbols reimplemented in TaskInteriorBeInOffice.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...), 0x640D98..0x6410C0 plus
// GetTaskType at 0x643864. Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1403 (0x57B). GetInfoForPedToUse picks the next
// interior info for the ped: if the current info is type 6
// (SitAtDesk, per CTaskInteriorUseInfo) it looks for a type 7
// info with a 5000..9999 duration; otherwise it looks for a
// type 6 info and rolls a percent — above 20 the duration is
// -1, at or below 20 it is 5000..29999 (TERAMATI constants
// 5000/25000 and the >20 compare; the meaning of -1 for the
// subtask is BELUM TERBUKTI here).
//
// Quirks kept (TERAMATI): the FindInteriorInfo return value is
// ignored, only m_pCurrInteriorInfo == nullptr is tested, and
// while it stays null the type-6 search + duration roll repeat
// forever (no retry limit); a failed type-7 search falls into
// that same type-6 loop; CreateNextSubTask sets bit7 of the
// ped+0x58C flag qword (name BELUM TERBUKTI) before searching,
// CreateFirstSubTask does not and ignores its ped; the subtask
// is a CTaskInteriorUseInfo constructed inline (its doInstantly
// byte is 1 from CreateFirstSubTask, 0 from CreateNextSubTask,
// pad bytes 0x2D..0x2F untouched); Clone copies only the group
// pointer; ControlSubTask just returns m_pSubTask.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskComplex come from TaskComplexFollowNodeRoute.h
//   (which also defines CTaskSimple/CTaskTimer/CPointRoute);
//   do not include TaskManager.h in the same TU.
//   InteriorGroup_c/Interior_c/InteriorInfo_t are only
//   forward-declared: their canonical header Core/Interior.h
//   cannot be included with TaskComplexFollowNodeRoute.h
//   (both define CNodeAddress, Interior.h vs Core/PathFind.h),
//   so the .cpp reaches InteriorInfo_t::type by raw offset
//   (+0x00, canonical layout in Core/Interior.h). CPed is
//   forward-declared via TaskAttack.h; ped+0x58C is reached by
//   raw offset. Externals are reached via asm labels with the
//   original mangled names; the inline-constructed subtask
//   gets its vtable pointer from a weak extern reference to
//   the original vtable symbol, so host tests link without
//   stubbing it.
// - Core/Interior.cpp and tests/test_interior.cpp currently
//   carry local stand-ins of this class (ctor only, derived
//   from CTask); switch them to this header at dedupe.

class InteriorGroup_c;
class Interior_c;
struct InteriorInfo_t;

class CTaskInteriorBeInOffice : public CTaskComplex {
public:
    InteriorGroup_c* m_pInteriorGroup;   // 0x18
    Interior_c* m_pCurrInterior;        // 0x20
    InteriorInfo_t* m_pCurrInteriorInfo; // 0x28

    CTaskInteriorBeInOffice(InteriorGroup_c* group);
    // 0x640D98 (C1/C2)
    ~CTaskInteriorBeInOffice() override; // 0x640DD4 / D0 0x640DD8

    CTask* Clone() const override;      // 0x640DFC
    int32 GetTaskType() const override; // 0x643864, returns 1403
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x640E48
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x641048
    CTask* ControlSubTask(CPed* ped) override;     // 0x6410B8

    // Picks m_pCurrInterior/m_pCurrInteriorInfo via
    // InteriorGroup_c::FindInteriorInfo and writes the rolled
    // duration (see header note). Retries type 6 forever while
    // no info is found (quirk, TERAMATI).
    void GetInfoForPedToUse(int32* duration); // 0x640EC4
};
VALIDATE_SIZE(CTaskInteriorBeInOffice, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskInteriorBeInOffice, m_pInteriorGroup, 0x18);
VALIDATE_OFFSET(CTaskInteriorBeInOffice, m_pCurrInterior, 0x20);
VALIDATE_OFFSET(CTaskInteriorBeInOffice, m_pCurrInteriorInfo,
                0x28);
#pragma GCC diagnostic pop
