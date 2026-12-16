#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskInteriorShopKeeper — original in Task/TaskInterior.cpp
// (DWARF decl Task/TaskInterior.h:186, size 0x40). All 10
// ledger symbols reimplemented in TaskInteriorShopKeeper.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...), 0x641384..0x6415F8 plus
// GetTaskType at 0x64387C. Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1405 (0x57D). The keeper stands at a type-10
// interior info (INFERENSI: the shop counter) via a
// CTaskInteriorUseInfo subtask with duration 0. CreateFirst-
// SubTask finds the info when none is set yet, marks it
// beingUsed, and passes doInstantly=1 only when m_isSetup was
// still false (flipping it to true); an already-setup keeper
// gets doInstantly=0. ControlSubTask normally just returns
// m_pSubTask, but when m_startServeAnim is set (by whom is
// BELUM TERBUKTI here) it clears the flag and returns a
// CTaskSimpleRunAnim (group 86 ANIM_INT_SHOP_PED, anim 327
// ANIM_INT_SHOP_SERVE per Animation/AnimManager.h, blend 4.0,
// no loop).
//
// Quirks kept (TERAMATI): ctor/clone leave the pad bytes
// 0x19..0x1F and 0x29..0x2F untouched; Clone copies group,
// m_isSetup and both interior pointers but resets
// m_startServeAnim to 0; CreateNextSubTask neither searches
// for an info nor marks beingUsed, and builds the subtask
// even when m_pInteriorInfo is null; CreateFirstSubTask
// ignores the FindInteriorInfo return value and writes
// beingUsed=1 through m_pInteriorInfo with no null check (a
// failed search dereferences null); the dtor clears
// beingUsed but does not null m_pInteriorInfo; ped is ignored
// by CreateFirst/CreateNext/Control.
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
//   so the .cpp reaches InteriorInfo_t::beingUsed by raw
//   offset (+0x01, canonical layout in Core/Interior.h).
//   Externals are reached via asm labels with the original
//   mangled names; the inline-constructed subtask gets its
//   vtable pointer from a weak extern reference to the
//   original vtable symbol, so host tests link without
//   stubbing it.
// - Core/Interior.cpp and tests/test_interior.cpp currently
//   carry local stand-ins of this class (ctor only, derived
//   from CTask), and tests/collision_stubs.cpp has a weak
//   inert stub of the ctor; switch them to this header /
//   drop the stub at dedupe.

class InteriorGroup_c;
class Interior_c;
struct InteriorInfo_t;

class CTaskInteriorShopKeeper : public CTaskComplex {
public:
    uint8 m_startServeAnim;              // 0x18 bool8
    uint8 m_pad19[7];                    // 0x19, untouched
    InteriorGroup_c* m_pInteriorGroup;   // 0x20
    uint8 m_isSetup;                     // 0x28 bool8
    uint8 m_pad29[7];                    // 0x29, untouched
    InteriorInfo_t* m_pInteriorInfo;     // 0x30
    Interior_c* m_pInterior;             // 0x38

    CTaskInteriorShopKeeper(InteriorGroup_c* group,
                            uint8 isSetup); // 0x641384 (C1/C2)
    // Clears m_pInteriorInfo->beingUsed when set (TERAMATI).
    ~CTaskInteriorShopKeeper() override; // 0x6413D4 / D0 0x6413F4

    CTask* Clone() const override;      // 0x641438
    int32 GetTaskType() const override; // 0x64387C, returns 1405
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6414A8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x641500
    CTask* ControlSubTask(CPed* ped) override;     // 0x6415A8
};
VALIDATE_SIZE(CTaskInteriorShopKeeper, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskInteriorShopKeeper, m_startServeAnim, 0x18);
VALIDATE_OFFSET(CTaskInteriorShopKeeper, m_pInteriorGroup, 0x20);
VALIDATE_OFFSET(CTaskInteriorShopKeeper, m_isSetup, 0x28);
VALIDATE_OFFSET(CTaskInteriorShopKeeper, m_pInteriorInfo, 0x30);
VALIDATE_OFFSET(CTaskInteriorShopKeeper, m_pInterior, 0x38);
#pragma GCC diagnostic pop
