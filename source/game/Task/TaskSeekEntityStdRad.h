#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (canonical)
#include "EntitySeekPosCalculatorRadiusAngleOffset.h"
#include "EntitySeekPosCalculatorStandard.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer
                                        // (via TaskAttack.h: CTask)

// CTaskComplexSeekEntity<T> for T =
// CEntitySeekPosCalculatorStandard and
// CEntitySeekPosCalculatorRadiusAngleOffset — original in
// Task/TaskSeekEntity.h (DWARF decl line 171, template param
// named T). All 22 ledger symbols (11 per instantiation:
// D2/D0, Clone, GetTaskType, MakeAbortable, Serialize,
// CreateNextSubTask, CreateFirstSubTask, ControlSubTask,
// CreateSubTask, CreateTask) are reimplemented in
// TaskSeekEntityStdRad.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// This header intentionally covers only the two instantiations
// above; the other calculators' instantiations are separate
// work and there is no shared Task/TaskSeekEntity.h yet, so do
// not include this header together with another definition of
// CTaskComplexSeekEntity in one TU (integration conflict).
// CTask/CTaskSimple come from TaskAttack.h and CTaskComplex
// from TaskComplexFollowNodeRoute.h (the identical copy in
// TaskManager.h must not be included in the same TU).
// CPed/CEntity/CVehicle are forward-declared only; the .cpp
// reaches their fields by raw offset (each offset noted) and
// other externals via asm labels with the original mangled
// names. The inline-constructed CarDriveTimed subtask gets its
// vtable pointer from a weak extern reference to the original
// vtable symbol, so host tests link without stubbing it.
//
// Layout (DWARF TERAMATI, both instantiations): CTaskComplex
// base 0x00..0x17, then the protected members below in order.
// m_entitySeekPosCalculator sits at 0x50; its size moves the
// tail: Standard (calc 0x08) m_iMoveState 0x58, flags 0x5C,
// sizeof 0x60; RadiusAngleOffset (calc 0x10) m_iMoveState
// 0x60, flags 0x64, sizeof 0x68. Flag bits (DWARF bit offsets,
// TERAMATI): bit0 m_bPlayTiredAnim, bit1 m_bFaceEntityWhenDone,
// bit2 m_bAchievedSeekEntity, bit3 m_bTrackingEntity. The high
// nibble of the flag byte is never written by the ctor (only
// the low nibble is masked in), so it keeps allocation garbage
// (quirk, TERAMATI in every inline construction).
//
// Task type 907 for both. Serialize first saves the
// calculator seek type (1 Standard, 2 RadiusAngleOffset,
// TERAMATI; that it comes from T::GetSeekType() is INFERENSI),
// then the task type, then the entity type/pool reference;
// CreateTask therefore starts by loading the entity type (the
// seek type was already consumed by the dispatching caller).
// All other state (times, radii, move state, flags, calculator
// radius/angle) is NOT serialized: CreateTask rebuilds with
// the defaults below (quirk, TERAMATI).
//
// The ctor and the small accessors have no out-of-line symbol
// in the locked build (TERAMATI via nm), i.e. they are
// inline-only in the original; they are defined inline here
// for the same reason. Ctor parameter order/types are DWARF
// TERAMATI (CEntity*, const int, const int, const float x3,
// const bool8, const bool8; bool8 is uint8); which parameter
// feeds which member is TERAMATI from Clone/CreateTask, and
// the default values are the ms_* constants (INFERENSI that
// the defaults spell the ms_* names; the values are TERAMATI).
// m_fGoToPointDistance has no ctor parameter and starts at 0,
// m_iMoveState starts at 6, both timers start zeroed, and the
// entity reference is registered when non-null.

class CPed;
class CEntity;
class CVehicle;
class CEvent;

namespace seek_entity_std_rad_detail {
// CEntity::RegisterReference(CEntity**) in the original; the
// asm label keeps this header free of a CEntity definition.
extern "C" void RegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
} // namespace seek_entity_std_rad_detail

template <typename T>
class CTaskComplexSeekEntity : public CTaskComplex {
public:
    // DWARF decl lines 175-180. Values TERAMATI from CreateTask
    // / inline constructions; constexpr so no symbol is emitted
    // (the originals are folded, TERAMATI via nm).
    static constexpr int32 ms_iMaxSeekTime = 50000;
    static constexpr int32 ms_iPeriod = 1000;
    static constexpr float ms_fTargetRadius = 1.0f;
    static constexpr float ms_fSlowDownDistance = 2.0f;
    static constexpr float ms_fFollowNodeThresholdHeightChange =
        2.0f;
    static constexpr float ms_fGoToPointDistance = 0.0f;

    CTaskComplexSeekEntity(
        CEntity* entity, int32 maxSeekTime = ms_iMaxSeekTime,
        int32 period = ms_iPeriod,
        float targetRadius = ms_fTargetRadius,
        float slowDownDistance = ms_fSlowDownDistance,
        float followNodeThresholdHeightChange =
            ms_fFollowNodeThresholdHeightChange,
        uint8 playTiredAnim = true, uint8 faceEntityWhenDone = true)
        : m_pEntity(entity), m_iMaxSeekTime(maxSeekTime),
          m_iPeriod(period), m_fTargetRadius(targetRadius),
          m_fSlowDownDistance(slowDownDistance),
          m_fGoToPointDistance(ms_fGoToPointDistance),
          m_fFollowNodeThresholdHeightChange(
              followNodeThresholdHeightChange),
          m_scanTimer{}, m_seekTimer{}, m_entitySeekPosCalculator{},
          m_iMoveState(6), m_bPlayTiredAnim(playTiredAnim & 1),
          m_bFaceEntityWhenDone(faceEntityWhenDone & 1),
          m_bAchievedSeekEntity(false), m_bTrackingEntity(false) {
        if (m_pEntity)
            seek_entity_std_rad_detail::RegisterReference(
                m_pEntity,
                reinterpret_cast<void**>(&m_pEntity));
    }
    ~CTaskComplexSeekEntity() override;

    CTask* Clone() const override;
    int32 GetTaskType() const override; // returns 907
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    CTask* CreateNextSubTask(CPed* ped) override;
    CTask* CreateFirstSubTask(CPed* ped) override;
    CTask* ControlSubTask(CPed* ped) override;
    void Serialize() override;

    static CTask* CreateTask();

    // Inline-only accessors (DWARF decl lines 208-238). Bodies
    // are INFERENSI from the names; none has a ledger symbol.
    CEntity* GetSeekEntity() const { return m_pEntity; }
    void SetEntitySeekPosCalculator(const T& calculator) {
        m_entitySeekPosCalculator = calculator;
    }
    T* GetEntitySeekPosCalculator() {
        return &m_entitySeekPosCalculator;
    }
    void SetTargetRadius(float targetRadius) {
        m_fTargetRadius = targetRadius;
    }
    void SetMoveState(int32 moveState) { m_iMoveState = moveState; }
    bool AchievedSeekEntity() const {
        return m_bAchievedSeekEntity != 0;
    }
    float GetSlowDownDistance() { return m_fSlowDownDistance; }
    void SetTrackingEntity(bool tracking) {
        m_bTrackingEntity = tracking;
    }
    // Declared only: the exact clamp (if any) is BELUM
    // TERBUKTI, and inventing a body would hide that.
    void SetMaximumMoveState(int32 moveState);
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
    int32 m_iMoveState;          // 0x58 / 0x60
    uint8 m_bPlayTiredAnim : 1;       // flags bit0
    uint8 m_bFaceEntityWhenDone : 1;  // flags bit1
    uint8 m_bAchievedSeekEntity : 1;  // flags bit2
    uint8 m_bTrackingEntity : 1;      // flags bit3

protected:
    CTask* CreateSubTask(int32 type, CPed* ped) const;
    // DWARF decl line 277. Inline in the original: forwards to
    // the calculator (for Standard that inlines to the entity
    // position; RadiusAngleOffset calls out). No null check on
    // m_pEntity (quirk, TERAMATI at the call sites).
    __attribute__((always_inline)) CVector
    ComputeSeekPos(const CPed* ped) const {
        CVector seekPos;
        m_entitySeekPosCalculator.ComputeEntitySeekPos(
            *ped, *m_pEntity, seekPos);
        return seekPos;
    }
};
