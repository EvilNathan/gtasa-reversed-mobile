#pragma once

#include <cstring>

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector (canonical)
#include "EntitySeekPosCalculatorFixedPos.h"
#include "EntitySeekPosCalculatorXYOffset.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer
                                        // (via TaskAttack.h: CTask)

// CTaskComplexSeekEntity<T> for T =
// CEntitySeekPosCalculatorFixedPos and
// CEntitySeekPosCalculatorXYOffset, plus
// CTaskComplexSeekEntityAnyMeans<CEntitySeekPosCalculator-
// XYOffset> — original in Task/TaskSeekEntity.h (DWARF decl
// :171 / :971, template param named T). All 29 ledger symbols
// (11 + 11 + 7: CreateTask, D2, D0, Clone, GetTaskType,
// MakeAbortable, Serialize, CreateNextSubTask,
// CreateFirstSubTask, ControlSubTask, CreateSubTask for the
// first two; D2, D0, Clone, GetTaskType, CreateNextSubTask,
// CreateFirstSubTask, ControlSubTask for AnyMeans) are
// reimplemented in TaskSeekEntityFixedXY.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified before starting). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// This header intentionally covers only the three
// instantiations above; the other calculators' instantiations
// are separate work (TaskSeekEntityStdRad.h /
// TaskSeekEntityVehDrv.h / TaskSeekEntityBaseSurf.h carry
// their own copies of the template) and there is no shared
// Task/TaskSeekEntity.h yet, so do not include this header
// together with another definition of CTaskComplexSeekEntity
// in one TU (integration conflict; merge into one
// TaskSeekEntity.h then). CTask/CTaskSimple come from
// TaskAttack.h and CTaskComplex from
// TaskComplexFollowNodeRoute.h (the identical copies in
// TaskManager.h / TaskComplex.h must not be included in the
// same TU). CPed/CEntity/CVehicle are forward-declared only;
// the .cpp reaches their fields by raw offset (each offset
// noted) and other externals via asm labels with the original
// mangled names. The inline-constructed CarDriveTimed /
// LeaveAnyCar subtasks get their vtable pointers from weak
// extern references to the original vtable symbols, so host
// tests link without stubbing them.
//
// Layout (DWARF TERAMATI): CTaskComplex base 0x00..0x17, then
// the protected members below in order. Both SeekEntity
// calculators are 0x18, so m_iMoveState is at 0x68, the flag
// byte at 0x6C and sizeof is 0x70 for both. Flag bits (DWARF
// bit offsets, TERAMATI): bit0 m_bPlayTiredAnim, bit1
// m_bFaceEntityWhenDone, bit2 m_bAchievedSeekEntity, bit3
// m_bTrackingEntity. The high nibble of the flag byte is
// never written by the ctor (only the low nibble is masked
// in), so it keeps allocation garbage (quirk, TERAMATI in
// every inline construction). AnyMeans is 0x50 with the
// calculator at 0x38 and no move-state/flag tail.
//
// Task type 907 for SeekEntity, 922 for AnyMeans. Serialize
// first saves the calculator seek type (7 FixedPos, 3
// XYOffset, TERAMATI; that it comes from T::GetSeekType() is
// INFERENSI), then the task type, then the entity type/pool
// reference; CreateTask therefore starts by loading the
// entity type (the seek type was already consumed by the
// dispatching caller). All other state (times, radii, move
// state, flags, calculator vector) is NOT serialized:
// CreateTask rebuilds with the defaults below (quirk,
// TERAMATI). AnyMeans has no Serialize/CreateTask of its own
// (base CTaskComplex behaviour, TERAMATI via its vtable).
//
// The ctors and the small accessors have no out-of-line
// symbol in the locked build (TERAMATI via nm), i.e. they are
// inline-only in the original; they are defined inline here
// for the same reason (always_inline so this TU emits no
// ctor/accessor symbol beyond the 29 ledger rows). Ctor
// parameter order/types are DWARF TERAMATI (CEntity*, const
// int, const int, const float x3, const bool8, const bool8;
// bool8 is uint8 — mangling h, not bool's b); which parameter
// feeds which member is TERAMATI from Clone/CreateTask, and
// the default values are the ms_* constants (INFERENSI that
// the defaults spell the ms_* names; the values are
// TERAMATI). m_fGoToPointDistance has no ctor parameter and
// starts at 0, m_iMoveState starts at 6, both timers start
// zeroed, and the entity reference is registered when
// non-null.

class CPed;
class CEntity;
class CVehicle;
class CEvent;

namespace seek_entity_fixed_xy_detail {
// CEntity::RegisterReference / CleanUpOldReference in the
// original; the asm labels keep this header free of a
// CEntity definition.
extern "C" {
void RegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void CleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
} // extern "C"

// Per-calculator facts read from the two instantiations: the
// Serialize seek type (the calculator's inline GetSeekType(),
// TERAMATI as the saved constant) and the memberwise
// calculator copy Clone/SetEntitySeekPosCalculator perform
// (vptr and tail padding untouched, TERAMATI). The primary
// template is intentionally undefined: only the two
// instantiations of this file exist.
template <typename T>
struct Traits;
template <>
struct Traits<CEntitySeekPosCalculatorFixedPos> {
    static constexpr int32 kSeekType = 7;
    static void CopyCalculator(
        CEntitySeekPosCalculatorFixedPos& dst,
        const CEntitySeekPosCalculatorFixedPos& src) {
        dst.m_vecPos = src.m_vecPos;
    }
};
template <>
struct Traits<CEntitySeekPosCalculatorXYOffset> {
    static constexpr int32 kSeekType = 3;
    static void CopyCalculator(
        CEntitySeekPosCalculatorXYOffset& dst,
        const CEntitySeekPosCalculatorXYOffset& src) {
        dst.m_vOffset = src.m_vOffset;
    }
};
} // namespace seek_entity_fixed_xy_detail

template <typename T>
class CTaskComplexSeekEntity : public CTaskComplex {
public:
    // DWARF decl lines 175-180. Values TERAMATI from
    // CreateTask / inline constructions; constexpr so no
    // symbol is emitted (the originals are folded, TERAMATI
    // via nm).
    static constexpr int32 ms_iMaxSeekTime = 50000;
    static constexpr int32 ms_iPeriod = 1000;
    static constexpr float ms_fTargetRadius = 1.0f;
    static constexpr float ms_fSlowDownDistance = 2.0f;
    static constexpr float ms_fFollowNodeThresholdHeightChange =
        2.0f;
    static constexpr float ms_fGoToPointDistance = 0.0f;

    // Registers a reference on entity when non-null. The
    // flag byte's high nibble and the timers' pad bytes keep
    // allocation garbage in the original (quirk); the
    // bitfield assignments below reproduce the low-nibble
    // read-modify-write.
    __attribute__((always_inline)) CTaskComplexSeekEntity(
        CEntity* entity, int32 maxSeekTime = ms_iMaxSeekTime,
        int32 period = ms_iPeriod,
        float targetRadius = ms_fTargetRadius,
        float slowDownDistance = ms_fSlowDownDistance,
        float followNodeThresholdHeightChange =
            ms_fFollowNodeThresholdHeightChange,
        uint8 playTiredAnim = 1, uint8 faceEntityWhenDone = 1)
        : m_pEntity(entity), m_iMaxSeekTime(maxSeekTime),
          m_iPeriod(period), m_fTargetRadius(targetRadius),
          m_fSlowDownDistance(slowDownDistance),
          m_fGoToPointDistance(ms_fGoToPointDistance),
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
            seek_entity_fixed_xy_detail::RegisterReference(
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

    // Inline-only accessors (DWARF decl lines 208-238).
    // Bodies are INFERENSI from the names and the inlined
    // stores in Clone/Control; none has a ledger symbol.
    __attribute__((always_inline)) CEntity* GetSeekEntity()
        const {
        return m_pEntity;
    }
    __attribute__((always_inline)) void
    SetEntitySeekPosCalculator(const T& calculator) {
        seek_entity_fixed_xy_detail::Traits<T>::CopyCalculator(
            m_entitySeekPosCalculator, calculator);
    }
    __attribute__((always_inline)) T*
    GetEntitySeekPosCalculator() {
        return &m_entitySeekPosCalculator;
    }
    __attribute__((always_inline)) void
    SetTargetRadius(float targetRadius) {
        m_fTargetRadius = targetRadius;
    }
    __attribute__((always_inline)) void
    SetMoveState(int32 moveState) {
        m_iMoveState = moveState;
    }
    __attribute__((always_inline)) bool AchievedSeekEntity()
        const {
        return m_bAchievedSeekEntity != 0;
    }
    __attribute__((always_inline)) float GetSlowDownDistance() {
        return m_fSlowDownDistance;
    }
    __attribute__((always_inline)) void
    SetTrackingEntity(bool tracking) {
        m_bTrackingEntity = tracking;
    }
    // Whether this clamps against the current move state is
    // BELUM TERBUKTI (Clone writes the same value through
    // both setters, TERAMATI); plain assignment is the
    // INFERENSI body.
    __attribute__((always_inline)) void
    SetMaximumMoveState(int32 moveState) {
        m_iMoveState = moveState;
    }
    __attribute__((always_inline)) void
    SetGoToPointDistance(float distance) {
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
    int32 m_iMoveState;          // 0x68
    uint8 m_bPlayTiredAnim : 1;       // flags 0x6C bit0
    uint8 m_bFaceEntityWhenDone : 1;  // bit1
    uint8 m_bAchievedSeekEntity : 1;  // bit2
    uint8 m_bTrackingEntity : 1;      // bit3

protected:
    CTask* CreateSubTask(int32 type, CPed* ped) const;
    // DWARF decl line 277. Inline in the original: forwards
    // to the calculator with a direct (devirtualised) call,
    // TERAMATI at the call sites. The out vector is
    // deliberately not zeroed first (the original passes raw
    // stack storage; both calculators here always write it
    // via ComputeClearTarget, TERAMATI). No null check on
    // m_pEntity (quirk, TERAMATI).
    __attribute__((always_inline)) CVector
    ComputeSeekPos(const CPed* ped) const {
        alignas(CVector) char storage[sizeof(CVector)];
        CVector& out = reinterpret_cast<CVector&>(storage);
        m_entitySeekPosCalculator.T::ComputeEntitySeekPos(
            *ped, *m_pEntity, out);
        CVector result;
        std::memcpy(&result, storage, sizeof(result));
        return result;
    }
};

template <typename T>
class CTaskComplexSeekEntityAnyMeans : public CTaskComplex {
public:
    // DWARF decl lines 975-976. Values TERAMATI from Clone /
    // inline constructions; constexpr, no symbol emitted.
    static constexpr int32 ms_iPeriod = 1000;
    static constexpr float ms_fTargetRadius = 8.0f;

    // DWARF decl line 978: (CEntity*, const int, const
    // float); defaults INFERENSI from the Clone values. The
    // scan timer starts zeroed (pad bytes untouched, quirk)
    // and the entity reference is registered when non-null.
    __attribute__((always_inline))
    CTaskComplexSeekEntityAnyMeans(
        CEntity* entity, int32 period = ms_iPeriod,
        float targetRadius = ms_fTargetRadius)
        : m_pEntity(entity), m_iPeriod(period),
          m_fTargetRadius(targetRadius) {
        m_scanTimer.m_iStartTime = 0;
        m_scanTimer.m_iDuration = 0;
        m_scanTimer.m_bIsActive = 0;
        m_scanTimer.m_bIsStopped = 0;
        if (m_pEntity)
            seek_entity_fixed_xy_detail::RegisterReference(
                m_pEntity,
                reinterpret_cast<void**>(&m_pEntity));
    }
    ~CTaskComplexSeekEntityAnyMeans() override;

    CTask* Clone() const override;
    int32 GetTaskType() const override; // returns 922
    CTask* CreateNextSubTask(CPed* ped) override;
    CTask* CreateFirstSubTask(CPed* ped) override;
    CTask* ControlSubTask(CPed* ped) override;

    // Inline-only accessor (DWARF decl line 994); body
    // INFERENSI from the Clone copy (vptr untouched).
    __attribute__((always_inline)) void
    SetEntitySeekPosCalculator(const T& calculator) {
        seek_entity_fixed_xy_detail::Traits<T>::CopyCalculator(
            m_entitySeekPosCalculator, calculator);
    }

public: // protected in the original (DWARF, no access
        // specifier recorded for the members)
    CEntity* m_pEntity;          // 0x18
    int32 m_iPeriod;             // 0x20
    float m_fTargetRadius;       // 0x24
    CTaskTimer m_scanTimer;      // 0x28
    T m_entitySeekPosCalculator; // 0x38

protected:
    // DWARF decl line 1004: (const CPed*, CVector&). Inline
    // in the original, where the XYOffset calculator body is
    // inlined into the call sites (entity position + offset,
    // z included, then ComputeClearTarget, TERAMATI); calling
    // the calculator directly is the same computation
    // (INFERENSI equivalence). No null check on m_pEntity
    // (quirk, TERAMATI).
    __attribute__((always_inline)) void
    ComputeSeekPos(const CPed* ped, CVector& outSeekPos) const {
        m_entitySeekPosCalculator.T::ComputeEntitySeekPos(
            *ped, *m_pEntity, outSeekPos);
    }
};

using CTaskComplexSeekEntityFixedPos =
    CTaskComplexSeekEntity<CEntitySeekPosCalculatorFixedPos>;
using CTaskComplexSeekEntityXYOffset =
    CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>;
using CTaskComplexSeekEntityAnyMeansXYOffset =
    CTaskComplexSeekEntityAnyMeans<
        CEntitySeekPosCalculatorXYOffset>;

VALIDATE_SIZE(CTaskComplexSeekEntityFixedPos, 0x70);
VALIDATE_SIZE(CTaskComplexSeekEntityXYOffset, 0x70);
VALIDATE_SIZE(CTaskComplexSeekEntityAnyMeansXYOffset, 0x50);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexSeekEntityFixedPos, m_pEntity, 0x18);
VALIDATE_OFFSET(CTaskComplexSeekEntityFixedPos, m_iMaxSeekTime,
                0x20);
VALIDATE_OFFSET(CTaskComplexSeekEntityFixedPos, m_iPeriod, 0x24);
VALIDATE_OFFSET(CTaskComplexSeekEntityFixedPos, m_fTargetRadius,
                0x28);
VALIDATE_OFFSET(CTaskComplexSeekEntityFixedPos,
                m_fSlowDownDistance, 0x2C);
VALIDATE_OFFSET(CTaskComplexSeekEntityFixedPos,
                m_fGoToPointDistance, 0x30);
VALIDATE_OFFSET(CTaskComplexSeekEntityFixedPos,
                m_fFollowNodeThresholdHeightChange, 0x34);
VALIDATE_OFFSET(CTaskComplexSeekEntityFixedPos, m_scanTimer,
                0x38);
VALIDATE_OFFSET(CTaskComplexSeekEntityFixedPos, m_seekTimer,
                0x44);
VALIDATE_OFFSET(CTaskComplexSeekEntityFixedPos,
                m_entitySeekPosCalculator, 0x50);
VALIDATE_OFFSET(CTaskComplexSeekEntityFixedPos, m_iMoveState,
                0x68);
VALIDATE_OFFSET(CTaskComplexSeekEntityXYOffset,
                m_entitySeekPosCalculator, 0x50);
VALIDATE_OFFSET(CTaskComplexSeekEntityXYOffset, m_iMoveState,
                0x68);
VALIDATE_OFFSET(CTaskComplexSeekEntityAnyMeansXYOffset, m_pEntity,
                0x18);
VALIDATE_OFFSET(CTaskComplexSeekEntityAnyMeansXYOffset, m_iPeriod,
                0x20);
VALIDATE_OFFSET(CTaskComplexSeekEntityAnyMeansXYOffset,
                m_fTargetRadius, 0x24);
VALIDATE_OFFSET(CTaskComplexSeekEntityAnyMeansXYOffset,
                m_scanTimer, 0x28);
VALIDATE_OFFSET(CTaskComplexSeekEntityAnyMeansXYOffset,
                m_entitySeekPosCalculator, 0x38);
#pragma GCC diagnostic pop
