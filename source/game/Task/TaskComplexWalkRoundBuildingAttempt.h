#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CPointRoute

// CTaskComplexWalkRoundBuildingAttempt — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:516, size 0x68). All 20 ledger
// symbols reimplemented in
// TaskComplexWalkRoundBuildingAttempt.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 509. Subtask types created here: 203 stand still,
// 411 hit wall, 421 scratch head, 422 look about, 900 go to
// point, 902 achieve heading (CreateSubTask) / follow point
// route (CreateNextSubTask), 905 follow point route
// (CreateSubTask) / finish silently (CreateNextSubTask); the
// 902/905 split differs between the two switches (quirk).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CPointRoute come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU);
//   CTask comes from TaskAttack.h via it.
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed subtasks (411/421/422) get their
//   vtable pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing them.

class CPed;
class CEntity;

class CTaskComplexWalkRoundBuildingAttempt : public CTaskComplex {
public:
    static const int32 ms_iMaxAttempts;    // 0x7605F8, 20
    static const float ms_SmallMovedEpsSqr; // 0x7605FC, 4
    static const float ms_LargeMovedEpsSqr; // 0x760600, 16

    // m_OffsetVector and the top two flag bits are left as
    // whatever the allocation contained (quirk, TERAMATI);
    // m_vNormal.z is forced to 0 before Normalise.
    CTaskComplexWalkRoundBuildingAttempt(
        int32 moveState, const CVector& target, const CVector& pos,
        const CVector& normal, bool isHeadOnCollision);
    // 0x61DD3C (C1/C2)
    // Tracking variant: the third vector is m_OffsetVector (the
    // target is recomputed from the entity matrix later);
    // m_vTarget is left untouched (quirk, TERAMATI). Registers
    // a reference on entity (even when null).
    CTaskComplexWalkRoundBuildingAttempt(
        int32 moveState, CEntity* entity, const CVector& offset,
        const CVector& pos, const CVector& normal,
        bool isHeadOnCollision); // 0x61DE00 (C1/C2)
    ~CTaskComplexWalkRoundBuildingAttempt() override;
    // 0x61DEE8 / D0 0x61DF40

    // Inline first ctor with the stored fields; m_iMoveState is
    // re-read as an unsigned byte (TERAMATI).
    CTask* Clone() const override;        // 0x62141C
    int32 GetTaskType() const override;   // 0x6214DC, returns 509
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x61DFA0
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x61DFE4
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x61E3FC
    CTask* ControlSubTask(CPed* ped) override;        // 0x61ED54
    void Serialize() override;                        // 0x6214E4

    static CTask* CreateTask(); // 0x586784

public: // private/protected in the original (DWARF)
    CPointRoute* m_pRoute;      // 0x18
    CPointRoute* m_pCrapRoute;  // 0x20
    // Anonymous unions: the repo CVector zero-initialises, the
    // original leaves one of m_vTarget/m_OffsetVector untouched
    // per ctor (quirk above), so no member may be defaulted.
    union { CVector m_vTarget; };       // 0x28
    union { CVector m_vPos; };          // 0x34
    union { CVector m_vNormal; };       // 0x40
    uint8 m_pad4C[4];                   // 0x4C
    CEntity* m_TargetEntity;            // 0x50
    union { CVector m_OffsetVector; };  // 0x58
    int8 m_iMoveState;                  // 0x64
    uint8 m_bIsHeadOnCollision : 1;     // 0x65 bit0
    uint8 m_bRouteComplete : 1;         // bit1
    uint8 m_bTrackingEntity : 1;        // bit2
    uint8 m_bCrapRouteComplete : 1;     // bit3
    uint8 m_bGivingUp : 1;              // bit4
    uint8 m_bRouteTaskHasBeenSet : 1;   // bit5
    int8 m_iAttempts;                   // 0x66
    uint8 m_pad67;                      // 0x67

    CTask* CreateSubTask(int32 type, CPed* ped) const; // 0x61E1B0
    void ComputeRoute(const CPed& ped);                // 0x61E604
    void ComputeMoveDir(const CPed& ped,
                        CVector& moveDir) const;       // 0x61E540
    void AddNormalToMoveDir(CVector& moveDir) const;   // 0x61E5D4
    void ComputeCrapRoute(const CPed& ped);            // 0x61EB58
};
VALIDATE_SIZE(CTaskComplexWalkRoundBuildingAttempt, 0x68);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWalkRoundBuildingAttempt, m_pRoute,
                0x18);
VALIDATE_OFFSET(CTaskComplexWalkRoundBuildingAttempt, m_pCrapRoute,
                0x20);
VALIDATE_OFFSET(CTaskComplexWalkRoundBuildingAttempt, m_vTarget,
                0x28);
VALIDATE_OFFSET(CTaskComplexWalkRoundBuildingAttempt, m_vPos, 0x34);
VALIDATE_OFFSET(CTaskComplexWalkRoundBuildingAttempt, m_vNormal,
                0x40);
VALIDATE_OFFSET(CTaskComplexWalkRoundBuildingAttempt, m_TargetEntity,
                0x50);
VALIDATE_OFFSET(CTaskComplexWalkRoundBuildingAttempt, m_OffsetVector,
                0x58);
VALIDATE_OFFSET(CTaskComplexWalkRoundBuildingAttempt, m_iMoveState,
                0x64);
VALIDATE_OFFSET(CTaskComplexWalkRoundBuildingAttempt, m_iAttempts,
                0x66);
#pragma GCC diagnostic pop
