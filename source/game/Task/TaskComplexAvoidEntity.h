#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer,
                                        // CColSphere (via TaskAttack.h)

// CTaskComplexAvoidEntity — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1072, size 0x68). All 18 ledger
// symbols reimplemented in TaskComplexAvoidEntity.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 939. The subtask is a CTaskSimpleGoToPoint (900,
// built inline) towards m_vDetourTarget. Unlike the ped variant
// (917) there is no ped flag, no timer use after the ctor zeroes
// m_Timer, and no Serialize/CreateTask override (the vtable
// keeps CTask::Serialize, TERAMATI) — ms_iPeriod and m_Timer are
// dead in all 18 functions. MakeAbortable always succeeds
// without asking the subtask, CreateNextSubTask always finishes,
// and NearbyEntitiesInSphere is a stub returning false (quirks,
// TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU);
//   CTask/CColSphere/CEntity/CPed come from TaskAttack.h via it.
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline GoToPoint subtask gets its vtable pointers from
//   weak extern references to the original vtable symbols, so
//   host tests link without stubbing them.

class CTaskComplexAvoidEntity : public CTaskComplex {
public:
    static const float ms_fEntityAvoidRadius; // 0x760A60, 0.7
    static const int32 ms_iPeriod;            // 0x760A64, 500

    // m_vStartPoint/m_vNewTarget and the top seven flag bits are
    // left as whatever the allocation contained (quirk,
    // TERAMATI). Registers a reference on entity when non-null.
    CTaskComplexAvoidEntity(int32 moveState, CEntity* entity,
                            const CVector& target);
    // 0x638E64 (C1/C2)
    ~CTaskComplexAvoidEntity() override; // 0x638F00 / D0 0x638F40

    CTask* Clone() const override;      // 0x63FC38
    int32 GetTaskType() const override; // 0x63FCD4, returns 939
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x6391B8
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x63920C
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x639260
    CTask* ControlSubTask(CPed* ped) override;        // 0x639618

    // Declared in DWARF (TaskGoTo.h:1099) but inlined at every
    // call site in the locked build; body INFERENSI.
    CEntity* GetEntity() const { return m_pEntity; }

public: // private in the original (DWARF)
    CEntity* m_pEntity; // 0x18
    int32 m_iMoveState; // 0x20
    // Anonymous unions: the repo CVector zero-initialises, the
    // original leaves m_vStartPoint/m_vNewTarget untouched in
    // the ctor (quirk above), so no member may be defaulted.
    union { CVector m_vStartPoint; };   // 0x24
    union { CVector m_vTarget; };       // 0x30
    union { CVector m_vDetourTarget; }; // 0x3C
    union { CVector m_vNewTarget; };    // 0x48
    CTaskTimer m_Timer;                 // 0x54
    uint8 m_bDoingIK : 1;               // 0x60 bit0
    uint8 m_pad61[7];                   // 0x61

    void ComputeAvoidSphere(const CPed& ped,
                            CColSphere& sphere); // 0x63958C
    bool ComputeDetourTarget(const CPed& ped);   // 0x6393C4
    // Sphere is not mutated here (const&), unlike the 917 task.
    bool ComputeDetourTarget(const CPed& ped,
                             const CColSphere& sphere); // 0x6395F8
    // Stub in the original: always returns false (TERAMATI).
    bool NearbyEntitiesInSphere(const CPed& ped,
                                const CColSphere& sphere,
                                CEntity** nearby,
                                CEntity** out); // 0x639450
    // this is unused; centre z is forced to 0 and the radius
    // uses xy distance plus each entity's col-model bound
    // radius (quirks, TERAMATI).
    void ComputeSphere(CColSphere& sphere,
                       CEntity** entities); // 0x639458
    void SetUpIK(CPed* ped);                // 0x638F88
    void QuitIK(CPed* ped);                 // 0x639160
};
VALIDATE_SIZE(CTaskComplexAvoidEntity, 0x68);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexAvoidEntity, m_pEntity, 0x18);
VALIDATE_OFFSET(CTaskComplexAvoidEntity, m_iMoveState, 0x20);
VALIDATE_OFFSET(CTaskComplexAvoidEntity, m_vStartPoint, 0x24);
VALIDATE_OFFSET(CTaskComplexAvoidEntity, m_vTarget, 0x30);
VALIDATE_OFFSET(CTaskComplexAvoidEntity, m_vDetourTarget, 0x3C);
VALIDATE_OFFSET(CTaskComplexAvoidEntity, m_vNewTarget, 0x48);
VALIDATE_OFFSET(CTaskComplexAvoidEntity, m_Timer, 0x54);
#pragma GCC diagnostic pop
