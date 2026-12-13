#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CPointRoute

// CTaskComplexFollowPointRoute — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:621, size 0x50). All 20 ledger
// symbols (18 bodies; C1/C2 and D1/D2 share addresses)
// reimplemented in TaskComplexFollowPointRoute.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 905. Subtask types created here: 200 none, 203
// stand still, 704 leave car, 900 go to point, 903 go to point
// and stand still, 926 go to point fine. GetSubTaskType also
// returns 1302 (route finished; CreateSubTask makes nullptr
// for it). Modes (DWARF enum at TaskGoTo.h:629): TICKET_SINGLE
// 0, TICKET_RETURN 1, TICKET_SEASON 2, TICKET_LOOP 3.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CPointRoute come from
//   TaskComplexFollowNodeRoute.h (no header of their own yet).
//   PedGeometryAnalyser.h defines its own CPointRoute — do not
//   include both headers in one TU.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed subtasks (200/900/903) get their
//   vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.
// - EventHandler.cpp and TaskComplexWalkRoundBuildingAttempt
//   .cpp already reference this ctor and the ms_f* statics via
//   asm labels; tests/collision_stubs.cpp has weak stubs for
//   them that the real definitions here supersede.

class CTaskComplexFollowPointRoute : public CTaskComplex {
public:
    static const float ms_fTargetRadius;     // 0x760A30, 0.5
    static const float ms_fSlowDownDistance; // 0x760A34, 5
    static CPointRoute ms_pointRoute;        // 0xC9EC74 (BSS)

    enum : int32 {
        TICKET_SINGLE = 0,
        TICKET_RETURN = 1,
        TICKET_SEASON = 2,
        TICKET_LOOP = 3,
    };

    // mustOvershootTarget is bit0, standStillAfterMove bit2,
    // useBlending bit3 of the flags byte at 0x3C. The other
    // flag bits and (when useBlending is false) the four speed
    // floats are left as whatever the allocation contained
    // (quirk, TERAMATI). The route points are copied without
    // an 8-point cap (quirk, TERAMATI).
    CTaskComplexFollowPointRoute(int32 moveState,
                                 const CPointRoute& route,
                                 int32 mode, float targetRadius,
                                 float slowDownDistance,
                                 bool mustOvershootTarget,
                                 bool useBlending,
                                 bool standStillAfterMove);
    // 0x633948 (C1/C2)
    ~CTaskComplexFollowPointRoute() override; // 0x633B84 / D0 0x633BC0

    CTask* Clone() const override;      // 0x63F698
    int32 GetTaskType() const override; // 0x63F6E8, returns 905
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x633C04
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x634250
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x6346D4
    CTask* ControlSubTask(CPed* ped) override;        // 0x634AF4
    void Serialize() override;                        // 0x63F6F0

    static CTask* CreateTask(); // 0x588B38

    // No-op when nothing changed and force is false (exact
    // float compares, TERAMATI); otherwise copies the route
    // into the existing allocation and resets progress,
    // traversals and m_bNewRoute.
    void SetRoute(const CPointRoute& route, float targetRadius,
                  float slowDownDistance, bool force); // 0x633A78

public: // protected in the original (DWARF)
    int32 m_iMode;           // 0x18
    int32 m_iRouteTraversals; // 0x1C
    int32 m_iMoveState;      // 0x20
    float m_fTargetRadius;   // 0x24
    float m_fSlowDownDistance; // 0x28
    CPointRoute* m_pRoute;   // 0x30
    int32 m_iProgress;       // 0x38
    uint32 m_bMustOvershootTarget : 1; // 0x3C bit0
    uint32 m_bNewRoute : 1;            // bit1
    uint32 m_bStandStillAfterMove : 1; // bit2
    uint32 m_bUseBlending : 1;         // bit3
    uint32 m_bWillSlowDown : 1;        // bit4
    uint32 m_bSlowingDown : 1;         // bit5
    uint32 m_bSpeedingUp : 1;          // bit6
    float m_SpeedDecreaseDistance; // 0x40
    float m_SpeedIncreaseDistance; // 0x44
    float m_SpeedDecreaseAmt;      // 0x48
    float m_SpeedIncreaseAmt;      // 0x4C

protected:
    // Non-const and stateful (TERAMATI): at the route end it
    // counts a traversal and, per mode, reverses the route in
    // place and/or restarts progress, then recurses.
    int32 GetSubTaskType(); // 0x633D54
    CTask* CreateSubTask(int32 type, CPed* ped); // 0x633EE8
    int32 CalcGoToTaskType(CPed* ped, int32 type); // 0x634374
    float CalcBlendRatio(CPed* ped, bool slowingDown); // 0x634938
    CVector GetLastWaypoint(CPed* ped); // 0x6345DC
    CVector GetNextWaypoint(CPed* ped); // 0x634664
};
VALIDATE_SIZE(CTaskComplexFollowPointRoute, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFollowPointRoute, m_iMode, 0x18);
VALIDATE_OFFSET(CTaskComplexFollowPointRoute, m_iRouteTraversals,
                0x1C);
VALIDATE_OFFSET(CTaskComplexFollowPointRoute, m_iMoveState, 0x20);
VALIDATE_OFFSET(CTaskComplexFollowPointRoute, m_fTargetRadius,
                0x24);
VALIDATE_OFFSET(CTaskComplexFollowPointRoute, m_fSlowDownDistance,
                0x28);
VALIDATE_OFFSET(CTaskComplexFollowPointRoute, m_pRoute, 0x30);
VALIDATE_OFFSET(CTaskComplexFollowPointRoute, m_iProgress, 0x38);
VALIDATE_OFFSET(CTaskComplexFollowPointRoute,
                m_SpeedDecreaseDistance, 0x40);
VALIDATE_OFFSET(CTaskComplexFollowPointRoute,
                m_SpeedIncreaseDistance, 0x44);
VALIDATE_OFFSET(CTaskComplexFollowPointRoute, m_SpeedDecreaseAmt,
                0x48);
VALIDATE_OFFSET(CTaskComplexFollowPointRoute, m_SpeedIncreaseAmt,
                0x4C);
#pragma GCC diagnostic pop
