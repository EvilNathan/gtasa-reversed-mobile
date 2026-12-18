#pragma once

#include "../../core/Types.h"
#include "../Core/PathFind.h" // CNodeAddress, CNodeRoute, CPathFind
#include "../Core/Vector.h"
#include "TaskAttack.h" // CTask, CTaskSimple

// CTaskComplexFollowNodeRoute — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:746, size 0x78). All 25 ledger
// symbols reimplemented in TaskComplexFollowNodeRoute.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 906. Subtask types created here: 203 stand still,
// 704 leave car, 900 go to point, 903 go to point and stand
// still, 926 go to point fine, 1302 (route finished; handled by
// CreateSubTask as nullptr). The m_bUseBlending path slows the
// ped before sharp turns (CalcGoToTaskType/CalcBlendRatio).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex and CTaskTimer and CPointRoute have no header
//   of their own yet; minimal DWARF layouts below.
//   PedGeometryAnalyser.h defines its own CPointRoute (member
//   names differ: DWARF here is m_iRouteSize/m_routePoints) —
//   do not include both headers in one TU.
// - CNodeAddress/CNodeRoute/CPathFind/ThePaths/
//   EmptyNodeAddress come from Core/PathFind.h (already
//   reversed); CTask/CTaskSimple from TaskAttack.h.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed subtasks (900/903) get their vtable
//   pointers from weak extern references to the original
//   vtable symbols, so host tests link without stubbing them.

class CPed;
class CEvent;

// CTaskComplex (DWARF Task.h:311, size 0x18). Virtual order
// TERAMATI: CTask slots 0..8, SetSubTask 9, CreateNextSubTask
// 10, CreateFirstSubTask 11, ControlSubTask 12. Bodies live in
// Task.cpp (not reversed here); declared only for vtable/ABI.
class CTaskComplex : public CTask {
public:
    CTask* m_pSubTask; // 0x10

    CTaskComplex();
    ~CTaskComplex() override;
    CTask* GetSubTask() const override;
    bool IsSimpleTask() const override;
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    virtual void SetSubTask(CTask* subTask);
    // Slots 10/11/12 are __cxa_pure_virtual in _ZTV12CTaskComplex
    // of ab39a4ce (TERAMATI), as are Clone/GetTaskType.
    virtual CTask* CreateNextSubTask(CPed* ped) = 0;
    virtual CTask* CreateFirstSubTask(CPed* ped) = 0;
    virtual CTask* ControlSubTask(CPed* ped) = 0;
};
VALIDATE_SIZE(CTaskComplex, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplex, m_pSubTask, 0x10);
#pragma GCC diagnostic pop

// CTaskTimer (DWARF size 0x0C). All methods were inlined at the
// call sites in this class (TERAMATI); the .cpp replicates the
// inlined arithmetic, including Stop() not checking m_bIsStopped
// and the unsigned out-of-time comparison.
class CTaskTimer {
public:
    int32 m_iStartTime; // 0x00
    int32 m_iDuration;  // 0x04
    uint8 m_bIsActive;  // 0x08
    uint8 m_bIsStopped; // 0x09
    uint8 m_pad[2];     // 0x0A
};
VALIDATE_SIZE(CTaskTimer, 0xC);
VALIDATE_OFFSET(CTaskTimer, m_iStartTime, 0x0);
VALIDATE_OFFSET(CTaskTimer, m_iDuration, 0x4);
VALIDATE_OFFSET(CTaskTimer, m_bIsActive, 0x8);
VALIDATE_OFFSET(CTaskTimer, m_bIsStopped, 0x9);

// CPointRoute (DWARF Route.h, size 0x64). Only the layout is
// used here; pool operator new/delete are external.
class CPointRoute {
public:
    int32 m_iRouteSize;      // 0x00
    CVector m_routePoints[8]; // 0x04

    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
};
VALIDATE_SIZE(CPointRoute, 0x64);
VALIDATE_OFFSET(CPointRoute, m_iRouteSize, 0x0);
VALIDATE_OFFSET(CPointRoute, m_routePoints, 0x4);

class CTaskComplexFollowNodeRoute : public CTaskComplex {
public:
    static const float ms_fTargetRadius;   // 0x760A38, 0.5
    static const float ms_fSlowDownDistance; // 0x760A3C, 3
    static const float
        ms_fFollowNodeThresholdHeightChange; // 0x760A40, 2
    static const int32 ms_iDefaultTime;      // 0x760A44, 50000

    // keepNodesHeadingAwayFromTarget is bit0, useBlending bit3
    // of the flags byte at 0x60. The other flag bits and (when
    // useBlending is false) the four speed floats are left as
    // whatever the allocation contained (quirk, TERAMATI);
    // m_CurrentNode.Index and the node-route point indices are
    // likewise untouched (only their Region is set to 0xFFFF).
    CTaskComplexFollowNodeRoute(int32 moveState,
                                const CVector& target,
                                float targetRadius,
                                float slowDownDistance,
                                float followNodeThresholdHeightChange,
                                bool keepNodesHeadingAwayFromTarget,
                                int32 time, bool useBlending);
    // 0x634D8C (C1/C2)
    ~CTaskComplexFollowNodeRoute() override; // 0x634EC4 / D0 0x634F0C

    CTask* Clone() const override;    // 0x63F90C
    int32 GetTaskType() const override; // 0x63FA2C, returns 906
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x634FB0
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x635EEC
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x635DE4
    CTask* ControlSubTask(CPed* ped) override;     // 0x636178
    void StopTimer(const CEvent* event) override;  // 0x634F5C
    void Serialize() override;                     // 0x63EB0C

    static CTask* CreateTask(); // 0x588CD4

    int32 GetRouteSize(); // 0x6358B0, 0 when no point route

    // No-op when nothing changed and force is false (exact
    // float compares, TERAMATI); otherwise retargets, recomputes
    // the route and sets m_bNewTarget.
    void SetTarget(const CPed* ped, const CVector& target,
                   float targetRadius, float slowDownDistance,
                   float followNodeThresholdHeightChange,
                   bool force); // 0x6350F4

public: // protected in the original (DWARF)
    CVector m_vTarget; // 0x18
    int32 m_iMoveState; // 0x24
    float m_fTargetRadius; // 0x28
    float m_fSlowDownDistance; // 0x2C
    float m_fFollowNodeThresholdHeightChange; // 0x30
    CNodeAddress m_startNode; // 0x34
    CNodeRoute* m_pNodeRoute; // 0x38
    CPointRoute* m_pPointRoute; // 0x40
    CNodeAddress m_CurrentNode; // 0x48
    int32 m_iProgress; // 0x4C
    int32 m_iTime; // 0x50
    CTaskTimer m_timer; // 0x54
    uint32 m_bKeepNodesHeadingAwayFromTarget : 1; // 0x60 bit0
    uint32 m_bLastRoutePointIsTarget : 1;         // bit1
    uint32 m_bNewTarget : 1;                      // bit2
    uint32 m_bUseBlending : 1;                    // bit3
    uint32 m_bWillSlowDown : 1;                   // bit4
    uint32 m_bSlowingDown : 1;                    // bit5
    uint32 m_bSpeedingUp : 1;                     // bit6
    float m_SpeedDecreaseDistance; // 0x64
    float m_SpeedIncreaseDistance; // 0x68
    float m_SpeedDecreaseAmt; // 0x6C
    float m_SpeedIncreaseAmt; // 0x70

protected:
    int32 CalcGoToTaskType(CPed* ped, int32 type); // 0x6358C8
    float CalcBlendRatio(CPed* ped, bool slowingDown); // 0x6364AC
    CVector GetLastWaypoint(CPed* ped); // 0x635ACC
    CVector GetNextWaypoint(CPed* ped); // 0x635B18
    void ComputePathNodes(const CPed* ped); // 0x6351BC
    void ComputeRoute();                    // 0x6357A0
    bool CanGoStraightThere(const CPed& ped, const CVector& from,
                            const CVector& to,
                            float radius) const; // 0x636638
    // Static in the original (no this, TERAMATI).
    static int32 GetSubTaskType(int32 progress,
                                bool lastRoutePointIsTarget,
                                const CPointRoute& route); // 0x635B58
    CTask* CreateSubTask(int32 type, CPed* ped) const; // 0x635B90
};
VALIDATE_SIZE(CTaskComplexFollowNodeRoute, 0x78);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_vTarget, 0x18);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_iMoveState, 0x24);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_fTargetRadius, 0x28);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_fSlowDownDistance,
                0x2C);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute,
                m_fFollowNodeThresholdHeightChange, 0x30);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_startNode, 0x34);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_pNodeRoute, 0x38);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_pPointRoute, 0x40);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_CurrentNode, 0x48);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_iProgress, 0x4C);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_iTime, 0x50);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_timer, 0x54);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute,
                m_SpeedDecreaseDistance, 0x64);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute,
                m_SpeedIncreaseDistance, 0x68);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_SpeedDecreaseAmt,
                0x6C);
VALIDATE_OFFSET(CTaskComplexFollowNodeRoute, m_SpeedIncreaseAmt,
                0x70);
#pragma GCC diagnostic pop
