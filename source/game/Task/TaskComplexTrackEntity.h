#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexTrackEntity — original in Task/TaskGangs.cpp
// (DWARF decl Task/TaskGangs.h:238, size 0x68). All 15 ledger
// symbols reimplemented in TaskComplexTrackEntity.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. DWARF carries no
// member list for this class, so member names are INFERENSI;
// offsets/types are TERAMATI.
//
// Task type 925. Subtasks cycle: stand still (203) -> go to
// point fine (926, inline-built) when inside m_fMinDist, else
// follow node route (906) towards the entity; a finished
// 926/906 goes back to stand still via CreateNextSubTask.
// Member-name notes: m_nMoveState is only ever tested against
// 0 (it caps the move ratio at 2 when zero); m_iTime is only
// read by Clone (the timer duration at 0x44 is never set by
// this class — external code must start m_timer, BELUM
// TERBUKTI who). m_vTargetPos/m_fTargetMoveRatio/
// m_fDistToTargetSq and the padding are left untouched by the
// ctor (quirk, TERAMATI); m_fMoveRatio starts at -1.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CTaskTimer come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same TU).
// - CPed/CEntity are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline GoToPointFine subtask gets its vtable pointer
//   from a weak extern reference to the original vtable
//   symbol, so host tests link without stubbing it.

class CTaskComplexTrackEntity : public CTaskComplex {
public:
    // Registers a reference on entity unconditionally (no
    // null check, quirk, TERAMATI).
    CTaskComplexTrackEntity(CEntity* entity, CVector offsetPos,
                            uint8 moveState, int32 time,
                            float minDist, float maxDist,
                            uint8 trackHeading);
    // 0x62B7A0 (C1/C2)
    ~CTaskComplexTrackEntity() override; // 0x62B854 / D0 0x62B894

    CTask* Clone() const override;      // 0x62B8EC
    int32 GetTaskType() const override; // 0x6311BC, returns 925
    // Tail-calls the subtask's MakeAbortable with no null
    // check (quirk, TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x62B8DC
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x62B9C8
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x62BAEC
    CTask* ControlSubTask(CPed* ped) override;        // 0x62BB3C

    void SetOffsetPos(CVector offsetPos); // 0x62C028
    float GetDistToTargetSq();            // 0x62C034

public: // private in the original (INFERENSI)
    CEntity* m_pEntity; // 0x18
    // Anonymous union: the repo CVector zero-initialises, the
    // original leaves m_vTargetPos untouched in the ctor.
    union { CVector m_vOffsetPos; }; // 0x20
    uint8 m_nMoveState;              // 0x2C
    uint8 m_pad2D[3];                // 0x2D
    int32 m_iTime;                   // 0x30
    float m_fMinDist;                // 0x34
    float m_fMaxDist;                // 0x38
    uint8 m_bTrackHeading;           // 0x3C
    uint8 m_pad3D[3];                // 0x3D
    CTaskTimer m_timer;              // 0x40
    float m_fMoveRatio;              // 0x4C, ctor sets -1
    float m_fTargetMoveRatio;        // 0x50
    union { CVector m_vTargetPos; }; // 0x54
    float m_fDistToTargetSq;         // 0x60, 2D (z ignored)
    uint8 m_pad64[4];                // 0x64

    // Offset z is ignored in both branches; with
    // m_bTrackHeading the offset x/y are rotated by the
    // entity matrix right/forward vectors (quirks, TERAMATI).
    void CalcTargetPos(CPed* ped); // 0x62BDDC
    // ped is unused; ratio rises at most 0.2 per call but
    // falls instantly (quirk, TERAMATI).
    void CalcMoveRatio(CPed* ped); // 0x62BF70
};
VALIDATE_SIZE(CTaskComplexTrackEntity, 0x68);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_pEntity, 0x18);
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_vOffsetPos, 0x20);
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_nMoveState, 0x2C);
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_iTime, 0x30);
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_fMinDist, 0x34);
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_fMaxDist, 0x38);
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_bTrackHeading, 0x3C);
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_timer, 0x40);
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_fMoveRatio, 0x4C);
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_fTargetMoveRatio, 0x50);
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_vTargetPos, 0x54);
VALIDATE_OFFSET(CTaskComplexTrackEntity, m_fDistToTargetSq, 0x60);
#pragma GCC diagnostic pop
