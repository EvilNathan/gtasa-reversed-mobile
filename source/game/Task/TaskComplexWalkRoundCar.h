#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer, CPointRoute

// CTaskComplexWalkRoundCar — original in
// Task/TaskCollisionResponse.cpp (DWARF decl
// Task/TaskCollisionResponse.h:430, size 0x70). All 18 ledger
// symbols (16 bodies; C1/C2 and D1/D2 share addresses)
// reimplemented in TaskComplexWalkRoundCar.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 508. Subtask types seen/created here: 902 achieve
// heading (CreateNextSubTask turns it into the route task),
// 905 follow point route (created by CreateRouteTask and
// inline in CreateFirstSubTask), 701 enter car (player only,
// aborted by ControlSubTask when quitting the enter).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer/CPointRoute come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU);
//   CTask comes from TaskAttack.h via it. PedGeometryAnalyser.h
//   defines its own CPointRoute — do not include both headers
//   in one TU.
// - CPed/CVehicle are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
// - EventHandler.cpp already references this ctor via an asm
//   label; TaskComplexFollowPointRoute.cpp references
//   GoingForDoor() the same way. tests/collision_stubs.cpp has
//   weak stubs for both that the real definitions here
//   supersede.

class CPed;
class CVehicle;

class CTaskComplexWalkRoundCar : public CTaskComplex {
public:
    static const int32 ms_iWalkRoundTimeWalking; // 0x7605E8, 20000
    static const int32 ms_iWalkRoundTimeRunning; // 0x7605EC, 15000
    static const float
        ms_fVehiclePosChangedThresholdSq; // 0x7605F0, 0.0625
    static const float
        ms_fVehicleDotAngleChangedThreshold; // 0x7605F4, 0.9

    // The direction bitfield (bits 2..5 of 0x19), the top
    // nibble of 0x1A and the three vehicle vectors are left as
    // whatever the allocation contained (quirk, TERAMATI);
    // only m_bGoingForDoor/m_bNewVehicle and the low nibble of
    // m_iForceThisDirectionRoundCar are written. The vehicle
    // reference is registered only when non-null here (unlike
    // SetNewVehicle).
    CTaskComplexWalkRoundCar(int32 moveState,
                             const CVector& targetPos,
                             const CVehicle* vehicle,
                             bool goingForDoor,
                             int32 forceThisDirection);
    // 0x61CFF0 (C1/C2)
    ~CTaskComplexWalkRoundCar() override; // 0x61D0A8 / D0 0x61D0F4

    // Inline ctor with the stored fields; m_iMoveState is
    // re-read as an unsigned byte (TERAMATI).
    CTask* Clone() const override;        // 0x6211F0
    int32 GetTaskType() const override;   // 0x6212B4, returns 508
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x61D148
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x61D2A8
    CTask* ControlSubTask(CPed* ped) override;     // 0x61D594
    void Serialize() override;                     // 0x6212BC

    static CTask* CreateTask(); // 0x586660

    // Declared in the original header (DWARF) but only ever
    // inlined — no out-of-line symbol in the ledger, so no
    // definition here either (TERAMATI).
    const CVehicle* GetVehicle() const;
    // True only when going for a door of a big vehicle
    // (m_bGoingForDoor && vehicle && vehicle bIsBig flag).
    bool GoingForDoor() const; // 0x61DD10
    int32 GetDirectionGoingRoundCar();
    // Registers the new vehicle reference even when null and
    // clears the route (quirk, TERAMATI).
    void SetNewVehicle(CVehicle* vehicle,
                       int32 forceThisDirection); // 0x61D238

public: // protected in the original (DWARF)
    int8 m_iMoveState;                     // 0x18
    uint8 m_bGoingForDoor : 1;             // 0x19 bit0
    uint8 m_bNewVehicle : 1;               // bit1
    int8 m_iDirectionGoingRoundCar : 4;    // bits2..5
    int8 m_iForceThisDirectionRoundCar : 4; // 0x1A bits0..3
    // Anonymous unions: the repo CVector zero-initialises, the
    // original leaves the vehicle vectors untouched in the
    // ctor (quirk above), so no member may be defaulted.
    union { CVector m_vTargetPos; };          // 0x1C
    CVehicle* m_pVehicle;                     // 0x28
    CPointRoute* m_pPointRoute;               // 0x30
    CTaskTimer m_timer;                       // 0x38
    union { CVector m_VehiclePos; };          // 0x44
    union { CVector m_VehicleForwardsVec; };  // 0x50
    union { CVector m_VehicleRightVec; };     // 0x5C
    int32 m_iEnterCarStartTime;               // 0x68

    // Route task when the route is non-empty, else nullptr;
    // the ped argument is unused (TERAMATI).
    CTask* CreateRouteTask(CPed* ped); // 0x61D1CC
    // Big vehicles return 0; small ones return the ped's
    // signed distance to its hit-side bounding-box plane
    // (0 when no side is hit).
    float ComputeRoute(const CPed* ped); // 0x61D56C
    float ComputeRouteRoundSmallCar(const CPed* ped); // 0x61DAF0
    float ComputeRouteRoundBigCar(const CPed* ped);   // 0x61D7F8
};
VALIDATE_SIZE(CTaskComplexWalkRoundCar, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWalkRoundCar, m_iMoveState, 0x18);
VALIDATE_OFFSET(CTaskComplexWalkRoundCar, m_vTargetPos, 0x1C);
VALIDATE_OFFSET(CTaskComplexWalkRoundCar, m_pVehicle, 0x28);
VALIDATE_OFFSET(CTaskComplexWalkRoundCar, m_pPointRoute, 0x30);
VALIDATE_OFFSET(CTaskComplexWalkRoundCar, m_timer, 0x38);
VALIDATE_OFFSET(CTaskComplexWalkRoundCar, m_VehiclePos, 0x44);
VALIDATE_OFFSET(CTaskComplexWalkRoundCar, m_VehicleForwardsVec,
                0x50);
VALIDATE_OFFSET(CTaskComplexWalkRoundCar, m_VehicleRightVec, 0x5C);
VALIDATE_OFFSET(CTaskComplexWalkRoundCar, m_iEnterCarStartTime,
                0x68);
#pragma GCC diagnostic pop
