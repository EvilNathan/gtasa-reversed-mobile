#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex
#include "TaskSimpleUseGun.h"           // CTaskSimpleUseGun

// CTaskComplexGoToPointAiming — original in
// Task/TaskGoTo.cpp (DWARF decl Task/TaskGoTo.h:247, size
// 0x50). All 13 ledger symbols reimplemented in
// TaskComplexGoToPointAiming.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 924. Subtask types created here: 903 go to
// point and stand still (inline ctor), 1020 gun control.
// CreateNextSubTask calls the subtask's GetTaskType, throws
// the result away and always returns nullptr (TERAMATI).
//
// Quirks kept (TERAMATI): the ctor's inlined SetTarget
// compares the move target, radius AND slow-down distance
// against uninitialised members (here m_vecMovePos is
// zeroed by CVector's default member initialisers — a
// deviation; the two floats stay uninitialised), and the
// other flag bits keep whatever the allocation contained;
// several branches compare GetTaskType() against 901, a
// value this class never returns (only a subclass could);
// ControlSubTask rewrites a 903 subtask with hardcoded
// radius 0.5 / slow-down 2.0 instead of this task's own
// values; Serialize does not save radius/slow-down at all
// and CreateTask restores the class statics; Serialize of
// an aim entity whose type is not 2/3/4 saves the type but
// no pool reference.
//
// Integration conflicts (do not edit those files from
// here; dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU. CTask/CTaskSimple come from
//   TaskAttack.h via it. CTaskSimpleUseGun is the already
//   reversed header of the same name.
// - CPed/CEntity are forward-declared only; the .cpp
//   reaches ped/entity fields by raw offset (each offset
//   noted) and other externals via asm labels with the
//   original mangled names. The inline-constructed 903
//   subtask gets its vtable pointer from a weak extern
//   reference to the original vtable symbol, so host tests
//   link without stubbing it.

class CPed;
class CEntity;

class CTaskComplexGoToPointAiming : public CTaskComplex {
public:
    static const float ms_fTargetRadius;     // 0x760A28, 0.5
    static const float ms_fSlowDownDistance; // 0x760A2C, 4

    CTaskComplexGoToPointAiming(int32 moveState,
                                const CVector& movePos,
                                CEntity* aimEntity,
                                CVector aimPos,
                                float moveTargetRadius,
                                float slowDownDistance);
    // 0x632E5C (C1/C2)
    ~CTaskComplexGoToPointAiming() override;
    // 0x63E110 / D0 0x632F54

    CTask* Clone() const override;       // 0x63F1B0
    int32 GetTaskType() const override;  // 0x63F2B4, 924
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x632F9C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x633118
    CTask* ControlSubTask(CPed* ped) override;     // 0x633240
    void Serialize() override;                     // 0x63F2BC

    static CTask* CreateTask(); // 0x58A148

    // Declared in the original header (DWARF) but only
    // ever inlined — no out-of-line symbols in the ledger,
    // so the bodies are inline here too. The SetTarget
    // compare/assign logic is TERAMATI from the ctor; the
    // meaning of its bool is BELUM TERBUKTI (no member is
    // left for it to write, and the ctor's inlined copy
    // writes nothing for it), so it is ignored. The
    // trivial accessors are INFERENSI from the
    // names/fields.
    void SetTarget(const CVector& movePos,
                   float moveTargetRadius,
                   float slowDownDistance, bool /*unknown*/) {
        if (m_vecMovePos.x != movePos.x ||
            m_vecMovePos.y != movePos.y ||
            m_vecMovePos.z != movePos.z ||
            m_fMoveTargetRadius != moveTargetRadius ||
            m_fSlowDownDistance != slowDownDistance) {
            m_vecMovePos = movePos;
            m_fMoveTargetRadius = moveTargetRadius;
            m_fSlowDownDistance = slowDownDistance;
            m_bNewTarget = true;
        }
    }
    void SetMoveState(int32 moveState) {
        m_iMoveState = moveState;
    }
    int32 GetMoveState() const { return m_iMoveState; }

public: // protected in the original (DWARF)
    int32 m_iMoveState;         // 0x18
    uint8 m_pad1C[4];           // 0x1C
    CEntity* m_pAimEntity;      // 0x20
    CVector m_vecAimPos;        // 0x28
    CVector m_vecMovePos;       // 0x34
    float m_fMoveTargetRadius;  // 0x40
    float m_fSlowDownDistance;  // 0x44
    uint8 m_bNewTarget : 1;     // 0x48 bit0
    uint8 m_pad49[7];           // 0x49

    CTask* CreateSubTask(int32 type) const; // 0x632FC0
};
VALIDATE_SIZE(CTaskComplexGoToPointAiming, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGoToPointAiming, m_iMoveState,
                0x18);
VALIDATE_OFFSET(CTaskComplexGoToPointAiming, m_pAimEntity,
                0x20);
VALIDATE_OFFSET(CTaskComplexGoToPointAiming, m_vecAimPos,
                0x28);
VALIDATE_OFFSET(CTaskComplexGoToPointAiming, m_vecMovePos,
                0x34);
VALIDATE_OFFSET(CTaskComplexGoToPointAiming,
                m_fMoveTargetRadius, 0x40);
VALIDATE_OFFSET(CTaskComplexGoToPointAiming,
                m_fSlowDownDistance, 0x44);
VALIDATE_OFFSET(CTaskComplexGoToPointAiming, m_pad49, 0x49);
#pragma GCC diagnostic pop
