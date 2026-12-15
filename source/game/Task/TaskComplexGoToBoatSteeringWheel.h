#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex (via TaskAttack.h: CTask)

// CTaskComplexGoToBoatSteeringWheel — original in
// Task/TaskCarAccessories.cpp (DWARF decl
// Task/TaskCarAccessories.h:1537, size 0x38). All 12 ledger
// symbols (9 bodies; C1/C2 and D1/D2 share addresses)
// reimplemented in TaskComplexGoToBoatSteeringWheel.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Task type 830. Subtask flow (TERAMATI): CreateFirstSubTask
// stamps m_iStartTime from CTimer::m_snTimeInMilliseconds,
// computes m_vTargetPos and creates 903
// (CTaskComplexGoToPointAndStandStill, move state 4, its
// ms_fTargetRadius/ms_fSlowDownDistance statics, both
// bools false); the ped argument is unused. CreateSubTask
// also makes 203 (CTaskSimpleStandStill, -1/false/false/
// 8.0f); any other type is nullptr. CreateNextSubTask only
// sets m_bAchievedPoint when the finished subtask was 903
// and always returns nullptr (ped unused, null m_pSubTask
// dereferenced — quirks). ControlSubTask: a player ped
// that IsPlayerToQuitCarEnter accepts (needs a non-null
// vehicle) is switched to a fresh 203; otherwise, when the
// subtask has a sub-subtask whose type is not 203, the
// target is recomputed and pushed into the subtask fields
// +0x1C..+0x30 (CTaskComplexGoToPointAndStandStill layout:
// m_vTarget/m_fTargetRadius/m_fSlowDownDistance/flags bit2
// m_bNewTarget) once it moved more than 0.04 squared units
// — the exact-equality no-change check after that distance
// gate is dead code kept from the inlined SetTarget
// (TERAMATI). It returns m_pSubTask (reloaded) otherwise;
// a null m_pSubTask is dereferenced on that path (quirk).
// There is no MakeAbortable/Serialize override (not in the
// ledger), so the CTaskComplex/CTask slots are inherited
// (TERAMATI). DWARF also declares GetAchievedSteeringWheel
// (:1560) with no out-of-line symbol, so it is inline here
// (body INFERENSI from the name/field; the byte at +0x30 is
// what TaskComplexEnterBoatAsDriver reads).
//
// ComputeTargetPos (TERAMATI): the dummy-position vector is
// read from the model-info table at
// CModelInfo::ms_modelInfoPtrs[(int16)vehicle+0x32], entry
// +0x90 plus 0x30 unless the int at entry+0x6C is 5 (same
// idiom as Vehicles/Bike.cpp; field names BELUM TERBUKTI),
// rotated by Multiply3x3 with the vehicle matrix at +0x18
// and added to the vehicle position (matrix+0x30, or
// vehicle+0x08 when there is no matrix). A null vehicle is
// dereferenced (quirk). The ctor leaves m_vTargetPos
// untouched (quirk, hence the anonymous union below), and
// Clone does not copy m_vTargetPos/m_bAchievedPoint/
// m_iStartTime (fresh ctor state, quirk).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h;
//   the identical copy in TaskManager.h must not be
//   included in the same TU.
// - CPed/CVehicle are forward-declared only; the .cpp
//   reaches vehicle/model-info/subtask fields by raw
//   offset (each offset noted) and other externals via asm
//   labels with the original mangled names.
//   TaskComplexEnterBoatAsDriver.cpp already references
//   this ctor via an asm label; switch it to this
//   header/ctor at dedupe.

class CPed;
class CVehicle;

class CTaskComplexGoToBoatSteeringWheel : public CTaskComplex {
public:
    // The vehicle reference is registered only when
    // non-null; m_vTargetPos is left uninitialised
    // (TERAMATI).
    CTaskComplexGoToBoatSteeringWheel(CVehicle* vehicle);
    // 0x615394 (C1/C2)
    ~CTaskComplexGoToBoatSteeringWheel() override;
    // 0x6153EC (D1/D2) / D0 0x61542C

    CTask* Clone() const override;      // 0x617258
    int32 GetTaskType() const override; // 0x6172B8, returns 830
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x615474
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6155EC
    CTask* ControlSubTask(CPed* ped) override;     // 0x6156F8

    bool GetAchievedSteeringWheel() const {
        return m_bAchievedPoint;
    }

public: // protected in the original (DWARF order, INFERENSI)
    union { CVector m_vTargetPos; }; // 0x18, untouched by ctor
    CVehicle* m_pTargetVehicle;      // 0x28
    bool m_bAchievedPoint;           // 0x30
    uint8 m_pad31[3];                // 0x31
    int32 m_iStartTime;              // 0x34

    // 903/203 only; any other type nullptr. Non-const in
    // the original (TERAMATI). 0x6154B4.
    CTask* CreateSubTask(int32 type);
    // 0x6158E8; see header note for the dummy-position
    // lookup. Inlined at every call site in this class.
    void ComputeTargetPos();
};
VALIDATE_SIZE(CTaskComplexGoToBoatSteeringWheel, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexGoToBoatSteeringWheel, m_vTargetPos,
                0x18);
VALIDATE_OFFSET(CTaskComplexGoToBoatSteeringWheel,
                m_pTargetVehicle, 0x28);
VALIDATE_OFFSET(CTaskComplexGoToBoatSteeringWheel,
                m_bAchievedPoint, 0x30);
VALIDATE_OFFSET(CTaskComplexGoToBoatSteeringWheel, m_iStartTime,
                0x34);
#pragma GCC diagnostic pop
