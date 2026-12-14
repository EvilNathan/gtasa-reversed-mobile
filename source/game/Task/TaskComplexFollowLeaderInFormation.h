#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexFollowLeaderInFormation — original in
// Task/TaskSeekEntity.cpp (DWARF decl Task/TaskSeekEntity.h:924,
// size 0x40). All 13 ledger symbols reimplemented in
// TaskComplexFollowLeaderInFormation.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 913 (0x391). Subtask types handled/created: 202
// pause (2000), 203 stand still, 700 enter car as passenger,
// 704 leave car, 709 car drive, 902 achieve heading, 907 seek
// entity (inline-constructed, XY-offset calculator).
//
// Quirks kept (TERAMATI): m_iMoveState is always 4 (both
// ctors and Clone, whatever the source held); the formation
// index ctor maps (0,0) to offset 0 and any out-of-range
// row/col to offset 0; CreateNextSubTask dereferences
// m_pLeader and m_pSubTask with no null check, ControlSubTask
// dereferences m_pSubTask once the leader is non-null, and
// CreateFirstSubTask dereferences m_pLeader when the ped is
// in a vehicle; Clone copies group/leader/offset/max-distance
// only. The static data below is declared only (ms_offsets is
// BSS at 0xC9F594 filled by CFollowLeaderOffSets' ctor, a
// different class; ms_fMaxDistanceToLeader is -1.0f in .rodata
// at 0x760F70) — defining them here would add symbols beyond
// the 13 ledger rows.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in
//   the same TU).
// - CFollowLeaderOffSets has no header of its own yet; the
//   minimal DWARF layout below is only for the ms_offsets
//   declaration. Peds/Population.cpp and Peds/PedGroup.cpp
//   reach ms_offsets through their own declarations/asm
//   labels, and TaskComplexGangFollower.cpp through an asm
//   label; point them at this header.
// - CPed/CPedGroup are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   Inline-constructed objects (seek entity + its XY-offset
//   calculator, pause) get their vtable pointers from weak
//   extern references to the original vtable symbols, so host
//   tests link without stubbing them.

class CPed;
class CPedGroup;

// CFollowLeaderOffSets (DWARF Task/TaskSeekEntity.h:823, size
// 0x84): standing offsets, moving offsets, scale. Its ctor and
// GetOffSet/GetMovingOffSet/GetScale are inline-only or belong
// to another ledger class; not declared here.
class CFollowLeaderOffSets {
public:
    struct CVector2D {
        float x;
        float y;
    };
    CVector2D m_offsets[8];       // 0x00
    CVector2D m_movingOffsets[8]; // 0x40
    float m_fScale;               // 0x80
};
VALIDATE_SIZE(CFollowLeaderOffSets, 0x84);
VALIDATE_OFFSET(CFollowLeaderOffSets, m_offsets, 0x0);
VALIDATE_OFFSET(CFollowLeaderOffSets, m_movingOffsets, 0x40);
VALIDATE_OFFSET(CFollowLeaderOffSets, m_fScale, 0x80);

class CTaskComplexFollowLeaderInFormation : public CTaskComplex {
public:
    static const CFollowLeaderOffSets ms_offsets;
    static const float ms_fMaxDistanceToLeader; // -1.0f

    // row/col are the formation grid position (INFERENSI names;
    // TERAMATI mapping): row 1 -> offsets {7,4,2} for col
    // {-1,0,1}, row -1 -> {5,3,0}, row 0 -> col -1 = 6,
    // col 1 = 1, anything else (incl. col 0) = 0. m_vOffset.z
    // is 0. The leader is registered as a reference when
    // non-null (both ctors).
    CTaskComplexFollowLeaderInFormation(CPedGroup* pedGroup,
                                        CPed* leader,
                                        int32 row, int32 col,
                                        float maxDistanceToLeader);
    // 0x6629B4 (C1/C2)
    CTaskComplexFollowLeaderInFormation(
        CPedGroup* pedGroup, CPed* leader, const CVector& offset,
        float maxDistanceToLeader); // 0x662AC8 (C1/C2)
    ~CTaskComplexFollowLeaderInFormation() override;
    // 0x662B5C / D0 0x662B9C

    CTask* Clone() const override;      // 0x664990
    int32 GetTaskType() const override; // 0x664A18, returns 913
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x662BE4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x6630D4
    CTask* ControlSubTask(CPed* ped) override;     // 0x663128

    // Inline-only in the original (no ledger symbol); body
    // INFERENSI / BELUM TERBUKTI.
    const CPed* GetLeader() const { return m_pLeader; }

public: // protected in the original (DWARF)
    CTask* CreateSubTask(int32 type, const CPed* ped);
    // 0x662D90

    CPedGroup* m_pPedGroup;       // 0x18
    CPed* m_pLeader;              // 0x20 (registered reference)
    CVector m_vOffset;            // 0x28
    int32 m_iMoveState;           // 0x34, always 4 (TERAMATI)
    float m_fMaxDistanceToLeader; // 0x38
    uint8 m_pad3C[4];             // 0x3C, untouched by ctors
};
VALIDATE_SIZE(CTaskComplexFollowLeaderInFormation, 0x40);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFollowLeaderInFormation, m_pPedGroup,
                0x18);
VALIDATE_OFFSET(CTaskComplexFollowLeaderInFormation, m_pLeader,
                0x20);
VALIDATE_OFFSET(CTaskComplexFollowLeaderInFormation, m_vOffset,
                0x28);
VALIDATE_OFFSET(CTaskComplexFollowLeaderInFormation, m_iMoveState,
                0x34);
VALIDATE_OFFSET(CTaskComplexFollowLeaderInFormation,
                m_fMaxDistanceToLeader, 0x38);
#pragma GCC diagnostic pop
