#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer, CPointRoute

// CTaskComplexWalkRoundObject — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:670, size 0x68). All 15 ledger
// symbols (13 bodies; C1/C2 and D1/D2 share addresses)
// reimplemented in TaskComplexWalkRoundObject.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 510. Subtask types seen/created here: 203 stand
// still (CreateSubTask, and ControlSubTask's abort result),
// 902 go to point (CreateNextSubTask turns it into a route or
// a 903), 903 go to point and stand still, 905 follow point
// route. Unlike the car variant there is no direction/force
// state and m_iMoveState is a full int.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer/CPointRoute come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU);
//   CTask comes from TaskAttack.h via it. PedGeometryAnalyser.h
//   defines its own CPointRoute — do not include both headers
//   in one TU.
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
// - EventHandler.cpp already references this ctor via an asm
//   label; tests/collision_stubs.cpp has a weak stub for it
//   that the real definition here supersedes.

class CPed;
class CEntity;

class CTaskComplexWalkRoundObject : public CTaskComplex {
public:
    static const int32 ms_iWalkRoundTimeRunning; // 0x760604, 4000
    static const int32 ms_iWalkRoundTimeWalking; // 0x760608, 8000
    static const float
        ms_fObjectPosChangedThresholdSq; // 0x76060C, 0.0625
    static const float
        ms_fObjectDotAngleChangedThreshold; // 0x760610, 0.9

    // The three object vectors are left as whatever the
    // allocation contained (quirk, TERAMATI). The object
    // reference is registered only when non-null.
    CTaskComplexWalkRoundObject(int32 moveState,
                                const CVector& targetPos,
                                CEntity* object);
    // 0x61EF6C (C1/C2)
    ~CTaskComplexWalkRoundObject() override; // 0x61EFF0 / D0 0x61F03C

    // Inline ctor with the stored fields (TERAMATI).
    CTask* Clone() const override;        // 0x621710
    int32 GetTaskType() const override;   // 0x6217A0, returns 510
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x61F090
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x61F33C
    CTask* ControlSubTask(CPed* ped) override;     // 0x61F750
    void Serialize() override;                     // 0x6217A8

    static CTask* CreateTask(); // 0x586950

    // Declared in the original header (DWARF) but only ever
    // inlined — no out-of-line symbol in the ledger, so no
    // definition here either (TERAMATI).
    const CEntity* GetObject() const;

public: // protected in the original (DWARF)
    int32 m_iMoveState;              // 0x18
    union { CVector m_vTargetPos; }; // 0x1C
    CEntity* m_pObject;              // 0x28
    CPointRoute* m_pPointRoute;      // 0x30
    CTaskTimer m_timer;              // 0x38
    // Anonymous unions: the repo CVector zero-initialises, the
    // original leaves the object vectors untouched in the ctor
    // (quirk above), so no member may be defaulted.
    union { CVector m_ObjectPos; };         // 0x44
    union { CVector m_ObjectForwardsVec; }; // 0x50
    union { CVector m_ObjectRightVec; };    // 0x5C

    // Recomputes the route (without clearing it first — quirk)
    // and returns the ped's signed distance to its hit-side
    // bounding-box plane. The hit side is used unchecked, so
    // -1 reads before the plane arrays (quirk, TERAMATI).
    float ComputeRoute(CPed* ped); // 0x61F660
    // Route task when the route is non-empty, else nullptr;
    // the ped argument is unused (TERAMATI).
    CTask* CreateRouteTask(const CPed* ped) const; // 0x61F2D0
    // 203 stand still, 905 route task, anything else nullptr;
    // the ped argument is unused (TERAMATI).
    CTask* CreateSubTask(int32 type,
                         const CPed* ped) const; // 0x61F230
};
VALIDATE_SIZE(CTaskComplexWalkRoundObject, 0x68);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWalkRoundObject, m_iMoveState, 0x18);
VALIDATE_OFFSET(CTaskComplexWalkRoundObject, m_vTargetPos, 0x1C);
VALIDATE_OFFSET(CTaskComplexWalkRoundObject, m_pObject, 0x28);
VALIDATE_OFFSET(CTaskComplexWalkRoundObject, m_pPointRoute, 0x30);
VALIDATE_OFFSET(CTaskComplexWalkRoundObject, m_timer, 0x38);
VALIDATE_OFFSET(CTaskComplexWalkRoundObject, m_ObjectPos, 0x44);
VALIDATE_OFFSET(CTaskComplexWalkRoundObject, m_ObjectForwardsVec,
                0x50);
VALIDATE_OFFSET(CTaskComplexWalkRoundObject, m_ObjectRightVec,
                0x5C);
#pragma GCC diagnostic pop
