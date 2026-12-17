#pragma once

#include <cstring>

#include "../../core/Types.h"
#include "EntitySeekPosCalculatorDriving.h"
#include "EntitySeekPosCalculatorVehicleId.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer
                                        // (via TaskAttack.h: CTask)

// CTaskComplexSeekEntity<T> for T = CEntitySeekPosCalculator-
// VehicleId and CEntitySeekPosCalculatorDriving — original in
// Task/TaskSeekEntity.h (DWARF decl :171, size 0x68 / 0x70).
// The 22 ledger symbols (11 per instantiation: CreateTask,
// D2, D0, Clone, GetTaskType, MakeAbortable, Serialize,
// CreateNextSubTask, CreateFirstSubTask, ControlSubTask,
// CreateSubTask) are reimplemented in TaskSeekEntityVehDrv.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI (read from
// the binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 907 for both. Serialize first saves the
// calculator seek id (5 VehicleId / 6 Driving, TERAMATI; the
// Task.cpp dispatcher reads it back to pick the
// instantiation), then the task type, then the entity pool
// reference; CreateTask reads only the entity part and
// constructs with the defaults 50000 / 1000 / 1.0f / 2.0f /
// 2.0f / true / true (TERAMATI inlined ctor). The ctor and
// the small accessors are inline-only in the original (no
// out-of-line symbol, TERAMATI via nm), so they are defined
// inline here; the default arguments are INFERENSI from the
// CreateTask values. The ms_* statics (DWARF decl :175-180)
// have no symbol in the locked build (constants folded,
// TERAMATI via nm) and are not declared; whether any TU
// odr-uses them is BELUM TERBUKTI.
//
// Quirks kept (TERAMATI, details in the .cpp): the flag
// byte's high nibble is left as allocation garbage by the
// ctor; Clone forces m_bFaceEntityWhenDone on and writes
// m_iMoveState twice; timers' m_bIsStopped byte is not
// cleared when (re)started; distances are 2D (z ignored);
// CreateNextSubTask's 219 branch runs a stack stand-still's
// ProcessPed and returns nullptr; ControlSubTask treats any
// non-906 seek subtask as 903 when updating its target.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): this header defines the
// CTaskComplexSeekEntity template for these two
// instantiations only — the other six calculator
// instantiations are separate work and must not redefine the
// template in the same TU; merge into one TaskSeekEntity.h
// then. CTaskComplex/CTaskTimer come from
// TaskComplexFollowNodeRoute.h (the TaskComplex.h /
// TaskManager.h copies must not be included in the same TU).
// CPed/CEntity are forward-declared only; the .cpp reaches
// their fields by raw offset (each offset noted) and other
// externals via asm labels with the original mangled names.

namespace seek_entity_detail {
extern "C" {
void RegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void CleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
} // extern "C"

// Per-calculator facts read from the two instantiations:
// the Serialize seek id (the calculator's inline
// GetSeekType(), TERAMATI as the saved constant) and the
// memberwise calculator copy Clone performs (vptr untouched,
// TERAMATI). The primary template is intentionally
// undefined: only the two instantiations of this file exist.
template <typename T>
struct Traits;
template <>
struct Traits<CEntitySeekPosCalculatorVehicleId> {
    static constexpr int32 kSeekType = 5;
    static void CopyCalculator(
        CEntitySeekPosCalculatorVehicleId& dst,
        const CEntitySeekPosCalculatorVehicleId& src) {
        dst.m_posId = src.m_posId;
    }
};
template <>
struct Traits<CEntitySeekPosCalculatorDriving> {
    static constexpr int32 kSeekType = 6;
    static void CopyCalculator(
        CEntitySeekPosCalculatorDriving& dst,
        const CEntitySeekPosCalculatorDriving& src) {
        dst.m_vOffset = src.m_vOffset;
    }
};
} // namespace seek_entity_detail

template <typename T>
class CTaskComplexSeekEntity : public CTaskComplex {
public:
    // Registers a reference on entity when non-null. The
    // flag byte's high nibble and both timers' stopped bytes
    // beyond the zeroed fields keep allocation garbage in
    // the original (quirk); the bitfield assignments below
    // reproduce the low-nibble read-modify-write.
    CTaskComplexSeekEntity(CEntity* entity,
                           const int32 maxSeekTime = 50000,
                           const int32 period = 1000,
                           const float targetRadius = 1.0f,
                           const float slowDownDistance = 2.0f,
                           const float followNodeThresholdHeightChange = 2.0f,
                           const uint8 playTiredAnim = 1,
                           const uint8 faceEntityWhenDone = 1)
        : m_pEntity(entity), m_iMaxSeekTime(maxSeekTime),
          m_iPeriod(period), m_fTargetRadius(targetRadius),
          m_fSlowDownDistance(slowDownDistance),
          m_fGoToPointDistance(0.0f),
          m_fFollowNodeThresholdHeightChange(
              followNodeThresholdHeightChange),
          m_iMoveState(6) {
        m_scanTimer.m_iStartTime = 0;
        m_scanTimer.m_iDuration = 0;
        m_scanTimer.m_bIsActive = 0;
        m_scanTimer.m_bIsStopped = 0;
        m_seekTimer.m_iStartTime = 0;
        m_seekTimer.m_iDuration = 0;
        m_seekTimer.m_bIsActive = 0;
        m_seekTimer.m_bIsStopped = 0;
        m_bPlayTiredAnim = playTiredAnim;
        m_bFaceEntityWhenDone = faceEntityWhenDone;
        m_bAchievedSeekEntity = 0;
        m_bTrackingEntity = 0;
        if (m_pEntity)
            RegisterReference();
    }
    ~CTaskComplexSeekEntity() override {
        if (m_pEntity)
            CleanUpOldReference();
    }

    CTask* Clone() const override;
    int32 GetTaskType() const override; // returns 907
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    CTask* CreateNextSubTask(CPed* ped) override;
    CTask* CreateFirstSubTask(CPed* ped) override;
    CTask* ControlSubTask(CPed* ped) override;
    void Serialize() override;

    static CTask* CreateTask();

    // Inline-only accessors (DWARF decl :208-238; bodies
    // INFERENSI from the inlined stores in Clone/Control).
    CEntity* GetSeekEntity() const { return m_pEntity; }
    void SetEntitySeekPosCalculator(const T& calculator) {
        seek_entity_detail::Traits<T>::CopyCalculator(
            m_entitySeekPosCalculator, calculator);
    }
    T* GetEntitySeekPosCalculator() {
        return &m_entitySeekPosCalculator;
    }
    void SetTargetRadius(const float radius) {
        m_fTargetRadius = radius;
    }
    void SetMoveState(const int32 moveState) {
        m_iMoveState = moveState;
    }
    bool AchievedSeekEntity() const {
        return m_bAchievedSeekEntity;
    }
    float GetSlowDownDistance() { return m_fSlowDownDistance; }
    void SetTrackingEntity(bool tracking) {
        m_bTrackingEntity = tracking;
    }
    void SetMaximumMoveState(int32 moveState) {
        m_iMoveState = moveState;
    }
    void SetGoToPointDistance(float distance) {
        m_fGoToPointDistance = distance;
    }

public: // protected in the original (DWARF)
    CEntity* m_pEntity;          // 0x18
    int32 m_iMaxSeekTime;        // 0x20
    int32 m_iPeriod;             // 0x24
    float m_fTargetRadius;       // 0x28
    float m_fSlowDownDistance;   // 0x2C
    float m_fGoToPointDistance;  // 0x30
    float m_fFollowNodeThresholdHeightChange; // 0x34
    CTaskTimer m_scanTimer;      // 0x38
    CTaskTimer m_seekTimer;      // 0x44
    T m_entitySeekPosCalculator; // 0x50
    int32 m_iMoveState;          // 0x60 / 0x68
    uint8 m_bPlayTiredAnim : 1;      // flag byte bit0
    uint8 m_bFaceEntityWhenDone : 1; // bit1
    uint8 m_bAchievedSeekEntity : 1; // bit2
    uint8 m_bTrackingEntity : 1;     // bit3

protected:
    CTask* CreateSubTask(int32 type, CPed* ped) const;
    // DWARF decl :277. The out vector is deliberately not
    // zeroed first (the original passes raw stack storage;
    // both calculators here always write it, TERAMATI).
    CVector ComputeSeekPos(const CPed* ped) const {
        alignas(CVector) char storage[sizeof(CVector)];
        CVector& out = reinterpret_cast<CVector&>(storage);
        m_entitySeekPosCalculator.T::ComputeEntitySeekPos(
            *ped, *m_pEntity, out);
        CVector result;
        std::memcpy(&result, storage, sizeof(result));
        return result;
    }

private:
    void RegisterReference() {
        seek_entity_detail::RegisterReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
    }
    void CleanUpOldReference() {
        seek_entity_detail::CleanUpOldReference(
            m_pEntity, reinterpret_cast<void**>(&m_pEntity));
    }
};

using CTaskComplexSeekEntityVehicleId =
    CTaskComplexSeekEntity<CEntitySeekPosCalculatorVehicleId>;
using CTaskComplexSeekEntityDriving =
    CTaskComplexSeekEntity<CEntitySeekPosCalculatorDriving>;

VALIDATE_SIZE(CTaskComplexSeekEntityVehicleId, 0x68);
VALIDATE_SIZE(CTaskComplexSeekEntityDriving, 0x70);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexSeekEntityVehicleId, m_pEntity, 0x18);
VALIDATE_OFFSET(CTaskComplexSeekEntityVehicleId, m_iMaxSeekTime,
                0x20);
VALIDATE_OFFSET(CTaskComplexSeekEntityVehicleId, m_iPeriod, 0x24);
VALIDATE_OFFSET(CTaskComplexSeekEntityVehicleId, m_fTargetRadius,
                0x28);
VALIDATE_OFFSET(CTaskComplexSeekEntityVehicleId,
                m_fSlowDownDistance, 0x2C);
VALIDATE_OFFSET(CTaskComplexSeekEntityVehicleId,
                m_fGoToPointDistance, 0x30);
VALIDATE_OFFSET(CTaskComplexSeekEntityVehicleId,
                m_fFollowNodeThresholdHeightChange, 0x34);
VALIDATE_OFFSET(CTaskComplexSeekEntityVehicleId, m_scanTimer,
                0x38);
VALIDATE_OFFSET(CTaskComplexSeekEntityVehicleId, m_seekTimer,
                0x44);
VALIDATE_OFFSET(CTaskComplexSeekEntityVehicleId,
                m_entitySeekPosCalculator, 0x50);
VALIDATE_OFFSET(CTaskComplexSeekEntityVehicleId, m_iMoveState,
                0x60);
VALIDATE_OFFSET(CTaskComplexSeekEntityDriving,
                m_entitySeekPosCalculator, 0x50);
VALIDATE_OFFSET(CTaskComplexSeekEntityDriving, m_iMoveState,
                0x68);
#pragma GCC diagnostic pop
