#pragma once

#include "../../core/Types.h"
#include "EntitySeekPosCalculator.h"
#include "EntitySeekPosCalculatorEntitySurface.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer
                                        // (via TaskAttack.h: CTask)

// CTaskComplexSeekEntity<T> for T = CEntitySeekPosCalculator
// (base) and T = CEntitySeekPosCalculatorEntitySurface —
// original in Task/TaskSeekEntity.h (DWARF decl :171, size
// 0x60 for both instantiations, since both calculators are
// 0x08). The 22 ledger symbols (11 per instantiation:
// CreateTask, D2, D0, Clone, GetTaskType, MakeAbortable,
// Serialize, CreateNextSubTask, CreateFirstSubTask,
// ControlSubTask, CreateSubTask) are reimplemented in
// TaskSeekEntityBaseSurf.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// This header is deliberately separate from the other
// calculator instantiations reversed by other workers: do
// not include two such headers in one TU (the template
// definition would clash at integration; dedupe into one
// TaskSeekEntity.h then). CTaskComplex comes from
// TaskComplexFollowNodeRoute.h; the identical copy in
// TaskManager.h must not be included in the same TU.
//
// Task type 907. The seek-type word Serialize writes first
// is 0 for the base calculator and 4 for EntitySurface
// (TERAMATI; the calculator GetSeekType() inlined).
// Subtask types created here: 203 stand still, 219 tired,
// 244 sequence (optional turn-to-face + stand still 100),
// 704 leave car, 719 car drive timed, 903 go to point and
// stand still, 906 follow node route, 920 turn to face;
// 1302 (achieved + face entity) has no CreateSubTask case
// and ends the task with nullptr (quirk, TERAMATI).
//
// Quirks kept (TERAMATI): Clone forces m_bFaceEntityWhenDone
// back to true and clears m_bAchievedSeekEntity; Serialize
// saves only seek type, task type and the entity pool
// reference (all other fields reset to defaults by
// CreateTask); the ctor leaves the high nibble of the flag
// byte at 0x5C as allocation garbage; MakeAbortable and
// ControlSubTask dereference m_pSubTask with no null check;
// the base calculator's ComputeEntitySeekPos is a no-op, so
// in the original binary the seek position is the ped
// position and the 2D seek distance is always 0 (the
// uninitialized out vector was optimized to the ped
// position; reproduced explicitly, INFERENSI for the
// CreateSubTask target point, which was stack garbage in
// the original).
//
// The inline accessors declared in DWARF (GetSeekEntity,
// SetTargetRadius, SetMoveState, AchievedSeekEntity,
// GetSlowDownDistance, SetTrackingEntity,
// SetMaximumMoveState, SetGoToPointDistance,
// Set/GetEntitySeekPosCalculator) have no out-of-line
// symbol and their bodies are BELUM TERBUKTI from these two
// instantiations alone, so they are not declared here.

template <typename T>
class CTaskComplexSeekEntity : public CTaskComplex {
public:
    // Defaults folded into the inline ctor/CreateTask in the
    // original (no static symbols in the locked build).
    static constexpr int32 ms_iMaxSeekTime = 50000;
    static constexpr int32 ms_iPeriod = 1000;
    static constexpr float ms_fTargetRadius = 1.0f;
    static constexpr float ms_fSlowDownDistance = 2.0f;
    static constexpr float
        ms_fFollowNodeThresholdHeightChange = 2.0f;
    static constexpr float ms_fGoToPointDistance = 0.0f;

    // Registers a reference on entity when non-null. The
    // ctor itself was inlined everywhere in the original
    // (no ledger symbol); m_iMoveState starts at 6,
    // m_fGoToPointDistance at ms_fGoToPointDistance and both
    // timers zeroed (TERAMATI from Clone/CreateTask).
    CTaskComplexSeekEntity(
        CEntity* entity, int32 maxSeekTime = ms_iMaxSeekTime,
        int32 period = ms_iPeriod,
        float targetRadius = ms_fTargetRadius,
        float slowDownDistance = ms_fSlowDownDistance,
        float followNodeThresholdHeightChange =
            ms_fFollowNodeThresholdHeightChange,
        uint8 playTiredAnim = true,
        uint8 faceEntityWhenDone = true);
    ~CTaskComplexSeekEntity() override;

    CTask* Clone() const override;
    int32 GetTaskType() const override; // 907
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override;
    CTask* CreateNextSubTask(CPed* ped) override;
    CTask* CreateFirstSubTask(CPed* ped) override;
    CTask* ControlSubTask(CPed* ped) override;
    void Serialize() override;

    static CTask* CreateTask();

public: // protected in the original (DWARF)
    CTask* CreateSubTask(int32 type, CPed* ped) const;
    CVector ComputeSeekPos(const CPed* ped) const;

    CEntity* m_pEntity;      // 0x18
    int32 m_iMaxSeekTime;    // 0x20
    int32 m_iPeriod;         // 0x24
    float m_fTargetRadius;   // 0x28
    float m_fSlowDownDistance; // 0x2C
    float m_fGoToPointDistance; // 0x30
    float m_fFollowNodeThresholdHeightChange; // 0x34
    CTaskTimer m_scanTimer;  // 0x38
    CTaskTimer m_seekTimer;  // 0x44
    T m_entitySeekPosCalculator; // 0x50
    int32 m_iMoveState;      // 0x58
    uint8 m_bPlayTiredAnim : 1;      // 0x5C bit0
    uint8 m_bFaceEntityWhenDone : 1; // bit1
    uint8 m_bAchievedSeekEntity : 1; // bit2
    uint8 m_bTrackingEntity : 1;     // bit3
    // 0x5D..0x5F tail padding
};
VALIDATE_SIZE(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
              0x60);
VALIDATE_SIZE(CTaskComplexSeekEntity<
                  CEntitySeekPosCalculatorEntitySurface>,
              0x60);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
                m_pEntity, 0x18);
VALIDATE_OFFSET(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
                m_iMaxSeekTime, 0x20);
VALIDATE_OFFSET(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
                m_iPeriod, 0x24);
VALIDATE_OFFSET(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
                m_fTargetRadius, 0x28);
VALIDATE_OFFSET(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
                m_fSlowDownDistance, 0x2C);
VALIDATE_OFFSET(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
                m_fGoToPointDistance, 0x30);
VALIDATE_OFFSET(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
                m_fFollowNodeThresholdHeightChange, 0x34);
VALIDATE_OFFSET(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
                m_scanTimer, 0x38);
VALIDATE_OFFSET(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
                m_seekTimer, 0x44);
VALIDATE_OFFSET(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
                m_entitySeekPosCalculator, 0x50);
VALIDATE_OFFSET(CTaskComplexSeekEntity<CEntitySeekPosCalculator>,
                m_iMoveState, 0x58);
VALIDATE_OFFSET(CTaskComplexSeekEntity<
                    CEntitySeekPosCalculatorEntitySurface>,
                m_entitySeekPosCalculator, 0x50);
VALIDATE_OFFSET(CTaskComplexSeekEntity<
                    CEntitySeekPosCalculatorEntitySurface>,
                m_iMoveState, 0x58);
#pragma GCC diagnostic pop
// No VALIDATE_OFFSET for the flag bitfields (offsetof is
// ill-formed for bitfields); DWARF pins them to byte 0x5C
// bits 0..3 and the 0x60 size pins the tail.
