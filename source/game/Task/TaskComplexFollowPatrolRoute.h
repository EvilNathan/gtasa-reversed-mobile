#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CPointRoute

// CTaskComplexFollowPatrolRoute — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:1734, size 0x40). All 16 ledger
// symbols reimplemented in TaskComplexFollowPatrolRoute.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 931. Subtask types created here: 200 none, 401
// run named anim, 900 go to point, 903 go to point and stand
// still, 906 follow node route (when aborting). GetSubTaskType
// also returns 1302 (route finished; CreateSubTask makes
// nullptr for it). Modes behave as in FollowPointRoute
// (INFERENSI names): TICKET_SINGLE 0, TICKET_RETURN 1,
// TICKET_SEASON 2, TICKET_LOOP 3.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CPointRoute come from
//   TaskComplexFollowNodeRoute.h (no header of their own yet).
//   PedGeometryAnalyser.h defines its own CPointRoute — do not
//   include both headers in one TU.
// - CPatrolRoute/CAnimNameDescriptor have no header of their
//   own yet; minimal DWARF layouts below (Control/Route.h:178,
//   Task/TaskAnims.h:15). Core/Pools.h only forward-declares
//   CPatrolRoute, so including both is fine.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   ped fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed subtasks (200/900/903/906) get
//   their vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.

// CAnimNameDescriptor (DWARF Task/TaskAnims.h:15, size 0x28).
class CAnimNameDescriptor {
public:
    char m_animName[24];      // 0x00
    char m_animGroupName[16]; // 0x18
};
VALIDATE_SIZE(CAnimNameDescriptor, 0x28);
VALIDATE_OFFSET(CAnimNameDescriptor, m_animName, 0x0);
VALIDATE_OFFSET(CAnimNameDescriptor, m_animGroupName, 0x18);

// CPatrolRoute (DWARF Control/Route.h:178, size 0x1A4). Only
// the layout is used here; pool operator new/delete and
// Reverse are external.
class CPatrolRoute {
public:
    int32 m_iRouteSize;              // 0x000
    CAnimNameDescriptor m_anims[8];  // 0x004
    CVector m_routePoints[8];        // 0x144

    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
    void Reverse();
};
VALIDATE_SIZE(CPatrolRoute, 0x1A4);
VALIDATE_OFFSET(CPatrolRoute, m_iRouteSize, 0x0);
VALIDATE_OFFSET(CPatrolRoute, m_anims, 0x4);
VALIDATE_OFFSET(CPatrolRoute, m_routePoints, 0x144);

class CTaskComplexFollowPatrolRoute : public CTaskComplex {
public:
    static const float ms_fTargetRadius;     // 0x760AA4, 0.5
    static const float ms_fSlowDownDistance; // 0x760AA8, 5
    static CPatrolRoute ms_patrolRoute;      // 0xC9ECE8 (BSS)

    enum : int32 {
        TICKET_SINGLE = 0,
        TICKET_RETURN = 1,
        TICKET_SEASON = 2,
        TICKET_LOOP = 3,
    };

    // m_bNewRoute is bit0, m_bIsAborting bit1 of the flags
    // byte at 0x30. The other flag bits and
    // m_PedPositionWhenAborted are left as whatever the
    // allocation contained (quirk, TERAMATI). The route is
    // copied without an 8-point cap (quirk, TERAMATI).
    CTaskComplexFollowPatrolRoute(int32 moveState,
                                  const CPatrolRoute& route,
                                  int32 mode, float targetRadius,
                                  float slowDownDistance);
    // 0x63BF6C (C1/C2)
    ~CTaskComplexFollowPatrolRoute() override; // 0x63C280 / D0 0x63C2BC

    CTask* Clone() const override;      // 0x640210
    int32 GetTaskType() const override; // 0x640250, returns 931
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x63C300
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x63C794
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x63C958
    CTask* ControlSubTask(CPed* ped) override;        // 0x63CBF8
    void Serialize() override;                        // 0x640258

    static CTask* CreateTask(); // 0x58A600

    // No-op when nothing changed and force is false (exact
    // float compares, TERAMATI); otherwise copies the route
    // into the existing allocation and resets progress,
    // traversals and m_bNewRoute.
    void SetRoute(const CPatrolRoute& route, float targetRadius,
                  float slowDownDistance, bool force); // 0x63C0C0

public: // protected in the original (DWARF)
    int16 m_iMode;            // 0x18
    int16 m_iRouteTraversals; // 0x1A
    int16 m_iMoveState;       // 0x1C
    int16 m_iProgress;        // 0x1E
    float m_fTargetRadius;    // 0x20
    float m_fSlowDownDistance; // 0x24
    CPatrolRoute* m_pRoute;   // 0x28
    uint32 m_bNewRoute : 1;   // 0x30 bit0
    uint32 m_bIsAborting : 1; // bit1
    // CVector layout without CVector's default member
    // initialisers: the original ctor leaves this member
    // untouched (r8 A/B diff), so it must not be zeroed.
    struct RawVec {
        float x, y, z;
        operator CVector() const { return CVector(x, y, z); }
        RawVec& operator=(const CVector& v) {
            x = v.x; y = v.y; z = v.z; return *this;
        }
    };
    RawVec m_PedPositionWhenAborted; // 0x34

protected:
    // Non-const and stateful (TERAMATI): at the route end it
    // counts a traversal and, per mode, reverses the route
    // in place and/or restarts progress, then re-evaluates.
    int32 GetSubTaskType();        // 0x63C36C
    CTask* CreateSubTask(int32 type); // 0x63C418
};
VALIDATE_SIZE(CTaskComplexFollowPatrolRoute, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFollowPatrolRoute, m_iMode, 0x18);
VALIDATE_OFFSET(CTaskComplexFollowPatrolRoute, m_iRouteTraversals,
                0x1A);
VALIDATE_OFFSET(CTaskComplexFollowPatrolRoute, m_iMoveState, 0x1C);
VALIDATE_OFFSET(CTaskComplexFollowPatrolRoute, m_iProgress, 0x1E);
VALIDATE_OFFSET(CTaskComplexFollowPatrolRoute, m_fTargetRadius,
                0x20);
VALIDATE_OFFSET(CTaskComplexFollowPatrolRoute, m_fSlowDownDistance,
                0x24);
VALIDATE_OFFSET(CTaskComplexFollowPatrolRoute, m_pRoute, 0x28);
VALIDATE_OFFSET(CTaskComplexFollowPatrolRoute,
                m_PedPositionWhenAborted, 0x34);
#pragma GCC diagnostic pop
