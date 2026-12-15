#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskGangHassleVehicle — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:304, size 0x60). All 12 ledger
// symbols reimplemented in TaskGangHassleVehicle.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1205. Subtask types seen/created: 906 follow node
// route, 911 smart flee entity (created when the vehicle
// float at +0x634 is < 250), 925 track entity, 1000 kill ped
// on foot (timer out + aggressive), 1212 (never created here;
// blocks the track-entity and hassle-ped transitions).
// m_state: 0 tracking, 1 aligning, 2 hassling, 3 attacking
// driver (DWARF HVS_* enumerators; the state itself is the
// int8 m_state, while the enum-typed member PartnerType_e at
// 0x18 is never read or written by any of the 12 functions —
// quirk, TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - CPed/CVehicle/CEntity are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted) and
//   other externals via asm labels with the original mangled
//   names. Subtasks whose headers are already reversed
//   (TrackEntity/SmartFleeEntity/KillPedOnFoot/LeaveCar/
//   PlayHandSignalAnim) are constructed through those headers;
//   CTaskGangHasslePed has no header yet, so it is
//   inline-constructed with a weak extern reference to its
//   original vtable symbol, so host tests link without
//   stubbing it.

class CTaskGangHassleVehicle : public CTaskComplex {
public:
    enum HassleVehicleState : int32 {
        HVS_TRACKING_VEHICLE = 0,
        HVS_ALIGNING_TO_VEHICLE = 1,
        HVS_HASSLING_VEHICLE = 2,
        HVS_ATTACKING_DRIVER = 3,
    };

    // posId is ignored: m_posId is always set to -1, and
    // PartnerType_e/m_state/m_entityOffset and the padding are
    // left as whatever the allocation contained (quirks,
    // TERAMATI). Registers a reference on vehicle when non-null.
    CTaskGangHassleVehicle(CVehicle* vehicle, int32 posId,
                           uint8 beAggressive, float targetRadius,
                           float bbOffset); // 0x62C03C (C1/C2)
    ~CTaskGangHassleVehicle() override; // 0x62C0CC / D0 0x62C154

    // Fresh task from vehicle/beAggressive/targetRadius/
    // bbOffset only; posId/state/offset/driver/timer are not
    // copied (TERAMATI).
    CTask* Clone() const override;      // 0x62C178
    int32 GetTaskType() const override; // 0x6311C4, returns 1205
    // ped is never read (TERAMATI).
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x62C204
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x62C360
    CTask* ControlSubTask(CPed* ped) override;     // 0x62C67C

    // No vehicle null check when m_posId is 0..5 (quirk,
    // TERAMATI); other posIds just zero m_entityOffset.
    void CalcTargetOffset(); // 0x62C5A0
    // ped is never read; no vehicle/matrix null check
    // (quirks, TERAMATI).
    float GetTargetHeading(CPed* ped); // 0x62D170

public: // protected in the original (INFERENSI)
    HassleVehicleState PartnerType_e; // 0x18, unused (see above)
    uint8 m_pad1C[4];                 // 0x1C
    CVehicle* m_pVehicle;             // 0x20
    int32 m_posId;                    // 0x28
    uint8 m_beAggressive;             // 0x2C (bool8)
    uint8 m_pad2D[3];                 // 0x2D
    float m_targetRadius;             // 0x30
    float m_bbOffset;                 // 0x34
    // Anonymous union: the repo CVector zero-initialises, the
    // original leaves m_entityOffset untouched in the ctor.
    union { CVector m_entityOffset; }; // 0x38
    uint8 m_animsReferenced;           // 0x44 (bool8)
    int8 m_state;                      // 0x45
    uint8 m_pad46[2];                  // 0x46
    CPed* m_pDriver;                   // 0x48
    CTaskTimer m_timer;                // 0x50
    uint8 m_pad5C[4];                  // 0x5C
};
VALIDATE_SIZE(CTaskGangHassleVehicle, 0x60);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskGangHassleVehicle, PartnerType_e, 0x18);
VALIDATE_OFFSET(CTaskGangHassleVehicle, m_pVehicle, 0x20);
VALIDATE_OFFSET(CTaskGangHassleVehicle, m_posId, 0x28);
VALIDATE_OFFSET(CTaskGangHassleVehicle, m_beAggressive, 0x2C);
VALIDATE_OFFSET(CTaskGangHassleVehicle, m_targetRadius, 0x30);
VALIDATE_OFFSET(CTaskGangHassleVehicle, m_bbOffset, 0x34);
VALIDATE_OFFSET(CTaskGangHassleVehicle, m_entityOffset, 0x38);
VALIDATE_OFFSET(CTaskGangHassleVehicle, m_animsReferenced, 0x44);
VALIDATE_OFFSET(CTaskGangHassleVehicle, m_state, 0x45);
VALIDATE_OFFSET(CTaskGangHassleVehicle, m_pDriver, 0x48);
VALIDATE_OFFSET(CTaskGangHassleVehicle, m_timer, 0x50);
#pragma GCC diagnostic pop
