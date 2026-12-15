#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CPointRoute

// CTaskComplexDrivePointRoute — original in Task/TaskCar.cpp
// (DWARF decl Task/TaskCar.h:1760, size 0x40). All 12 ledger
// symbols reimplemented in TaskComplexDrivePointRoute.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 721. Drives m_pVehicle along a copied CPointRoute
// one point at a time: CreateFirstSubTask builds an inline
// CTaskComplexDriveToPoint (710, size 0x50) aimed at
// m_routePoints[m_iProgress]; CreateNextSubTask first
// increments m_iProgress and returns nullptr only when it
// becomes exactly m_iRouteSize (a progress already past the
// end keeps building subtasks reading past the points —
// quirk, TERAMATI); ControlSubTask returns m_pSubTask
// unchanged. The ped argument is unused by all three.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CPointRoute come from
//   TaskComplexFollowNodeRoute.h; do not include TaskManager.h
//   or PedGeometryAnalyser.h (its own CPointRoute) in the
//   same TU.
// - The DriveToPoint subtask is constructed inline by raw
//   offset (as in the original) instead of including
//   TaskComplexDriveToPoint.h; its field offsets below match
//   that header. The intermediate CTaskComplexCarDrive vtable
//   write is kept too.
// - CPed/CVehicle are forward-declared only (via
//   TaskAttack.h); externals are reached via asm labels with
//   the original mangled names.
//
// Quirks kept (TERAMATI): the ctor does NOT register a
// reference on m_pVehicle (unlike DriveToPoint) and the dtor
// does not clean one up — only m_pRoute is deleted; the
// route copy loop has no 8-point bound, it copies
// m_iRouteSize points verbatim; Clone() resets m_iProgress
// to 0 instead of copying it; Serialize() does not save
// m_iProgress and writes -1 for a null vehicle without
// calling GettPoolVehicleRef.

class CTaskComplexDrivePointRoute : public CTaskComplex {
public:
    CTaskComplexDrivePointRoute(CVehicle* vehicle,
                                const CPointRoute& route,
                                float cruiseSpeed, int32 mode,
                                int32 desiredCarModel,
                                float targetRadius,
                                int32 drivingStyle);
    // 0x607A5C (C1/C2)
    ~CTaskComplexDrivePointRoute() override;
    // 0x607B1C (D1/D2), D0 0x607B58

    CTask* Clone() const override;      // 0x60C4FC
    int32 GetTaskType() const override; // 0x60C5BC, returns 721
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x607B9C
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x607C88
    CTask* ControlSubTask(CPed* ped) override;     // 0x607D50
    void Serialize() override;                     // 0x60C5C4

    static CTask* CreateTask(); // 0x587C44

public: // protected in the original (DWARF)
    CVehicle* m_pVehicle;   // 0x18
    CPointRoute* m_pRoute;  // 0x20
    float m_fCruiseSpeed;   // 0x28
    int32 m_iMode;          // 0x2C
    int32 m_iDesiredCarModel; // 0x30
    float m_fTargetRadius;  // 0x34
    int32 m_iDrivingStyle;  // 0x38
    int32 m_iProgress;      // 0x3C
};
VALIDATE_SIZE(CTaskComplexDrivePointRoute, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_pVehicle, 0x18);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_pRoute, 0x20);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_fCruiseSpeed,
                0x28);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_iMode, 0x2C);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_iDesiredCarModel,
                0x30);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_fTargetRadius,
                0x34);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_iDrivingStyle,
                0x38);
VALIDATE_OFFSET(CTaskComplexDrivePointRoute, m_iProgress, 0x3C);
#pragma GCC diagnostic pop
