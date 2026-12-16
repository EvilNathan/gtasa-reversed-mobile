#pragma once

#include "../../core/Types.h"
#include "TaskSimpleDie.h" // CTaskSimpleDie base (CTask/
                           // CTaskSimple via TaskAttack.h)

// CTaskSimpleDieInCar — original in Task/TaskBasic.cpp
// (DWARF decl Task/TaskBasic.h, size 0x38). All 10 ledger
// rows (8 unique addresses) reimplemented in
// TaskSimpleDieInCar.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The class derives from CTaskSimpleDie and adds no members
// (TERAMATI: same 0x38 size, D1/D2 folded onto
// CTaskSimpleDie's at 0x5EFEAC, vtable MakeAbortable slot
// still points at CTaskSimpleDie::MakeAbortable). It
// overrides Clone, GetTaskType (214, 0xD6), Serialize and
// ProcessPed. The ctor is CTaskSimpleDie(group, anim,
// blendDelta 4.0f, animSpeed 0.0f) with the base ctor
// inlined in the original (TERAMATI field stores: hierarchy
// null, flags 0, 0x2C byte &= 0xFC, m_pAnim null).
// ProcessPed delegates to CTaskSimpleDie::ProcessPed and
// discards its result, always returning false (TERAMATI).
// Serialize writes task type, m_animGroup, m_animID;
// CreateTask loads them back in that order (group first).
//
// Quirks kept (TERAMATI): Clone carries only group/anim —
// hierarchy, flags, blend delta, anim speed and the
// finished/sent-death bits all restart at ctor defaults;
// Serialize never saves those either; the ctor clears only
// bits 0-1 of the 0x2C byte (inherited quirk).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Base is CTaskSimpleDie from TaskSimpleDie.h, which
//   brings CTask/CTaskSimple from TaskAttack.h; including
//   TaskManager.h (duplicate CTaskComplex) in the same TU
//   as TaskComplexFollowNodeRoute.h stays forbidden, this
//   header includes neither. TaskComplexDieInCar.cpp
//   currently constructs this class inline by raw offset
//   (anim 187 driver / 188 passenger, names BELUM
//   TERBUKTI); it can switch to this ctor at dedupe.
// - Member names/offsets are inherited from
//   TaskSimpleDie.h (TERAMATI there).

class CTaskSimpleDieInCar : public CTaskSimpleDie {
public:
    CTaskSimpleDieInCar(AssocGroupId animGroup,
                        AnimationId animID); // 0x5F01C0
    ~CTaskSimpleDieInCar() override; // D1/D2 0x5EFEAC (folded
                                     // onto CTaskSimpleDie),
                                     // D0 0x5F0220

    CTask* Clone() const override;      // 0x5FA868
    int32 GetTaskType() const override; // 0x5FA8D4, returns 214
    bool ProcessPed(CPed* ped) override; // 0x5F0270
    void Serialize() override;           // 0x5FA8DC

    static CTask* CreateTask(); // 0x584B80
};
VALIDATE_SIZE(CTaskSimpleDieInCar, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleDieInCar, m_animGroup, 0x10);
VALIDATE_OFFSET(CTaskSimpleDieInCar, m_animID, 0x14);
VALIDATE_OFFSET(CTaskSimpleDieInCar, m_pAnimHierarchy, 0x18);
VALIDATE_OFFSET(CTaskSimpleDieInCar, m_flags, 0x20);
VALIDATE_OFFSET(CTaskSimpleDieInCar, m_fBlendDelta, 0x24);
VALIDATE_OFFSET(CTaskSimpleDieInCar, m_fAnimSpeed, 0x28);
VALIDATE_OFFSET(CTaskSimpleDieInCar, m_pAnim, 0x30);
#pragma GCC diagnostic pop
