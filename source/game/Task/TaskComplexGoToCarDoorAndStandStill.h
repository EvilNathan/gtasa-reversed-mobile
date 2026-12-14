#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer, CPointRoute

// CTaskComplexGoToCarDoorAndStandStill — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:27, size 0x68). All 16 ledger
// symbols reimplemented in
// TaskComplexGoToCarDoorAndStandStill.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 800. Subtask types created/seen here: 202 pause
// (inline ctor), 203 stand still, 810 wait for door not in
// use (inline ctor), 828 go to point near door until door
// not in use, 900 go to point, 905 follow point route.
//
// Quirks kept (TERAMATI): Serialize saves m_iMaxSeekTime
// where CreateTask loads an int and converts it to
// m_fMaxSeekDistance, resetting the time to
// ms_iMaxSeekTime; the seek timer is started in some
// CreateFirstSubTask branches but never read anywhere in
// this class; several branches never start it at all.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer/CPointRoute come from
//   TaskComplexFollowNodeRoute.h; the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same
//   TU. CTask comes from TaskAttack.h via it.
//   PedGeometryAnalyser.h defines its own CPointRoute — do
//   not include both headers in one TU.
// - CPed/CVehicle/CEvent are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted)
//   and other externals via asm labels with the original
//   mangled names. The inline-constructed subtasks (202/810)
//   get their vtable pointers from weak extern references
//   to the original vtable symbols, so host tests link
//   without stubbing them.
// - TaskComplexEnterCar.cpp already references this ctor and
//   four of the statics via asm labels;
//   tests/collision_stubs.cpp has weak stubs for them that
//   the real definitions here supersede. Its test fakes use
//   different static values (slow 3, seek 10, time 5000)
//   than the binary (4, 50, 30000) — test-only, noted here.

class CPed;
class CVehicle;
class CEvent;

class CTaskComplexGoToCarDoorAndStandStill
    : public CTaskComplex {
public:
    static const float ms_fTargetRadius;     // 0x75FC38, 0.5
    static const float ms_fSlowDownDistance; // 0x75FC3C, 4
    static const float ms_fMaxSeekDistance;  // 0x75FC40, 50
    static const int32 ms_iMaxSeekTime;      // 0x75FC44, 30000
    static const float ms_fSmallDistSq;      // 0x75FC48, 0.01

    // The pad bytes at 0x25..0x27 and 0x5A..0x5F are left as
    // whatever the allocation contained (quirk, TERAMATI).
    // The vehicle reference is registered only when
    // non-null.
    CTaskComplexGoToCarDoorAndStandStill(
        CVehicle* vehicle, int32 moveState, bool isDriver,
        int32 targetSeat, float targetRadius,
        float slowDownDistance, float maxSeekDistance,
        int32 maxSeekTime); // 0x60CC60 (C1/C2)
    // Cleans up the vehicle reference and deletes the route
    // with CPointRoute::operator delete (both only when
    // non-null, TERAMATI).
    ~CTaskComplexGoToCarDoorAndStandStill() override;
    // 0x60CD2C / D0 0x60CD78

    // Inline ctor with the stored fields (TERAMATI).
    CTask* Clone() const override;        // 0x616298
    int32 GetTaskType() const override;   // 0x616350, 800
    // While trying to enter in water, a type-202 subtask
    // refuses abort for event types 66 and 33 (the event
    // type is queried twice when the first check fails);
    // otherwise forwards to the subtask, dereferencing it
    // even when null (quirk, TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x60D134
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x60CDCC
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x60D250
    CTask* ControlSubTask(CPed* ped) override;     // 0x60D7D0
    void Serialize() override;                     // 0x616358

    static CTask* CreateTask(); // 0x5884D4

    // Declared in the original header (DWARF) but only ever
    // inlined — no out-of-line symbol in the ledger, so the
    // bodies are inline here too (semantics INFERENSI from
    // the names/fields).
    int32 GetTargetDoor() const { return m_iTargetDoor; }
    void SetTargetDoor(int32 door) { m_iTargetDoor = door; }
    void SetTargetDoorPos(CVector& pos) { m_vTarget = pos; }
    void SetTargetSeat(int32 seat) { m_iTargetSeat = seat; }
    const CVector& GetTargetDoorPos() const {
        return m_vTarget;
    }
    bool HasAchievedDoor() const {
        return m_bAchievedTargetDoor;
    }
    void SetTryingToEnterInWater() {
        m_bTryingToEnterInWater = true;
    }

public: // protected in the original (DWARF)
    CVehicle* m_pTargetVehicle; // 0x18
    int32 m_iMoveState;         // 0x20
    bool m_bIsDriver;           // 0x24
    uint8 m_pad25[3];           // 0x25
    float m_fTargetRadius;      // 0x28
    float m_fSlowDownDistance;  // 0x2C
    float m_fMaxSeekDistance;   // 0x30
    int32 m_iMaxSeekTime;       // 0x34
    CTaskTimer m_timer;         // 0x38
    int32 m_iTargetDoor;        // 0x44
    CVector m_vTarget;          // 0x48
    int32 m_iTargetSeat;        // 0x54
    bool m_bTryingToEnterInWater; // 0x58
    bool m_bAchievedTargetDoor;   // 0x59
    uint8 m_pad5A[6];             // 0x5A
    CPointRoute* m_RouteToDoor;   // 0x60

    CTask* CreateSubTask(int32 type, CPed* ped) const;
    // 0x60CF88; unknown types return nullptr (TERAMATI)
    // Squared ped/vehicle distance < m_fMaxSeekDistance^2;
    // a null vehicle is dereferenced (quirk, TERAMATI).
    bool IsVehicleInRange(const CPed& ped) const; // 0x60D1E8
    // Fills m_RouteToDoor (allocated on first use) with the
    // closest-surface point of the ped, the bounding-box
    // route points and the closest-surface point of
    // m_vTarget, capped at 8 points (TERAMATI).
    void ComputeRouteToDoor(const CPed& ped); // 0x60D590
};
VALIDATE_SIZE(CTaskComplexGoToCarDoorAndStandStill, 0x68);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill,
                m_pTargetVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill,
                m_iMoveState, 0x20);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_bIsDriver,
                0x24);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill,
                m_fTargetRadius, 0x28);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill,
                m_fSlowDownDistance, 0x2C);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill,
                m_fMaxSeekDistance, 0x30);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill,
                m_iMaxSeekTime, 0x34);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_timer,
                0x38);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill,
                m_iTargetDoor, 0x44);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill, m_vTarget,
                0x48);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill,
                m_iTargetSeat, 0x54);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill,
                m_bTryingToEnterInWater, 0x58);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill,
                m_bAchievedTargetDoor, 0x59);
VALIDATE_OFFSET(CTaskComplexGoToCarDoorAndStandStill,
                m_RouteToDoor, 0x60);
#pragma GCC diagnostic pop
