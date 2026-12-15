#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskInteriorBeInHouse — original in Task/TaskInterior.cpp
// (DWARF decl Task/TaskInterior.h:38, size 0x30). All 11
// ledger symbols (C1=C2, D1=D2 aliases; 9 unique addresses)
// reimplemented in TaskInteriorBeInHouse.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...), 0x640A40..0x640D98 + GetTaskType
// 0x64385C. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1402 (0x57A). CreateFirstSubTask/CreateNextSubTask
// both build a CTaskInteriorUseInfo (0x30, constructed inline
// in the original; m_pInteriorInfo +0x18, m_pInterior +0x20,
// m_duration +0x28, m_doInstantly +0x2C — DWARF names) from
// GetInfoForPedToUse's result; first passes doInstantly=1,
// next passes 0 and first sets bit7 of the ped flag qword at
// +0x58C (flag name BELUM TERBUKTI). ControlSubTask ignores
// the ped and returns m_pSubTask. Clone copies only the
// interior group (curr interior/info reset to nullptr).
//
// GetInfoForPedToUse (TERAMATI): clears m_pCurrInteriorInfo
// only (not m_pCurrInterior); percent roll
// trunc((rand()&0xFFFF)*1.52587890625e-05f*100.0f), so
// 0..99. Threshold is 0 when the ped type int at +0x720 is
// in 7..16 (unsigned (type-7)<10), else 90; the 3/4 search
// below runs only when threshold > roll (never for types
// 7..16, roll<90 otherwise). Search order, each step only
// while no info found yet: types 3 then 4, or 4 then 3,
// chosen by bit0 of a second rand() (second tried only if
// the first FindInteriorInfo returns 0), duration=-1; then
// type 1 (only when roll<=99, always true for this roll),
// duration=-1; then type 5, duration=5000+
// trunc((rand()&0xFFFF)*1.52587890625e-05f*25000.0f) set
// whether or not type 5 was found; then type 1 again,
// duration=-1; then type 2, duration=-1. The meanings of
// info types 1..5 are BELUM TERBUKTI. FindInteriorInfo's
// return byte is only checked in the 3/4 step; later steps
// test m_pCurrInteriorInfo instead.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskComplex come from TaskComplexFollowNodeRoute.h
//   (which also defines CTaskTimer/CPointRoute).
//   InteriorGroup_c/Interior_c/InteriorInfo_t are only
//   forward-declared: their canonical header Core/Interior.h
//   cannot be included with TaskComplexFollowNodeRoute.h
//   (both define CNodeAddress, Interior.h vs Core/PathFind.h),
//   so the .cpp reaches FindInteriorInfo via an asm label.
// - Core/Interior.cpp carries a local stand-in declaration of
//   this class (public CTask) and constructs it inline via
//   CTask::operator new(0x30); switch it to this header at
//   dedupe. CTaskInteriorUseInfo has no header yet; the .cpp
//   constructs it inline exactly as the original does, with
//   a weak extern reference to its vtable symbol.

class InteriorGroup_c;
class Interior_c;
struct InteriorInfo_t;

class CTaskInteriorBeInHouse : public CTaskComplex {
public:
    InteriorGroup_c* m_pInteriorGroup;   // 0x18
    Interior_c* m_pCurrInterior;         // 0x20
    InteriorInfo_t* m_pCurrInteriorInfo; // 0x28

    explicit CTaskInteriorBeInHouse(
        InteriorGroup_c* pInteriorGroup); // 0x640A40 (C1/C2)
    ~CTaskInteriorBeInHouse() override;   // 0x640A7C / D0 0x640A80

    CTask* Clone() const override;      // 0x640AA4
    int32 GetTaskType() const override; // 0x64385C, returns 1402
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x640AF0
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x640D20
    CTask* ControlSubTask(CPed* ped) override;     // 0x640D90

    // Picks m_pCurrInterior/m_pCurrInteriorInfo and writes the
    // use duration through pDuration (search order and quirks
    // in the header comment above). 0x640B6C
    void GetInfoForPedToUse(CPed* ped, int32* pDuration);
};
VALIDATE_SIZE(CTaskInteriorBeInHouse, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskInteriorBeInHouse, m_pInteriorGroup, 0x18);
VALIDATE_OFFSET(CTaskInteriorBeInHouse, m_pCurrInterior, 0x20);
VALIDATE_OFFSET(CTaskInteriorBeInHouse, m_pCurrInteriorInfo, 0x28);
#pragma GCC diagnostic pop
