#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/CEvent fwd

// CTaskSimpleAchieveHeading — original in Task/TaskGoTo.cpp
// (DWARF decl Task/TaskGoTo.h:167, size 0x20). All 13 ledger
// symbols reimplemented in TaskSimpleAchieveHeading.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI. Member names/types/
// offsets are DWARF (TaskGoTo.h:230-234).
//
// Task type 902. Quirks kept as read (TERAMATI):
// - The ctor only clears bit 0 of the byte at 0x1C; the other
//   bits of the fresh allocation survive (m_bDoingIK is a
//   1-bit field, so this is just the bitfield store).
// - QuitIK never clears m_bDoingIK.
// - MakeAbortable with priority != 2 sets m_fHeadingTolerance
//   to 2*pi and returns false; priority 2 restores the heading
//   rate and returns true. Both paths first copy the ped's
//   current heading over its desired heading.
// - ProcessPed returns true at once when bit 0 of ped+0x585 is
//   set (name BELUM TERBUKTI), without touching anything.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h; the identical
//   copies in TaskManager.h must not be included in the same
//   TU. CPed/CEvent are forward-declared only; the .cpp reaches
//   ped fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
// - ms_fHeadingChangeRateFrac/ms_fHeadingTolerance are
//   declared but NOT defined here (originals are const float
//   in .rodata, 0.5f/0.2f TERAMATI; no function of this class
//   reads them). Other TUs reach them and the ctor/vtable via
//   asm labels (TaskComplexCrossRoadLookAndAchieveHeading,
//   TaskComplexTurnToFaceEntityOrCoord, ...); replace those
//   with this header at dedupe and define the statics once.

class CTaskSimpleAchieveHeading : public CTaskSimple {
public:
    static const float ms_fHeadingChangeRateFrac; // 0x760A14, 0.5f
    static const float ms_fHeadingTolerance;      // 0x760A18, 0.2f

    float m_fDesiredHeading;        // 0x10
    float m_fHeadingChangeRateFrac; // 0x14
    float m_fHeadingTolerance;      // 0x18
    uint8 m_bDoingIK : 1;           // 0x1C bit 0
    uint8 m_pad1D[3];               // 0x1D

    CTaskSimpleAchieveHeading(float desiredHeading,
                              float headingChangeRateFrac,
                              float headingTolerance); // 0x63202C
    ~CTaskSimpleAchieveHeading() override; // 0x63208C / D0 0x632090

    CTask* Clone() const override;      // 0x63EDF0
    int32 GetTaskType() const override; // 0x63EE54, returns 902
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x63210C
    void Serialize() override;                        // 0x63EE5C
    bool ProcessPed(CPed* ped) override;              // 0x63231C

    void SetUpIK(CPed* ped); // 0x6321A4
    void QuitIK(CPed* ped);  // 0x6320B4
    static CTask* CreateTask(); // 0x5888A8
};
VALIDATE_SIZE(CTaskSimpleAchieveHeading, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleAchieveHeading, m_fDesiredHeading, 0x10);
VALIDATE_OFFSET(CTaskSimpleAchieveHeading,
                m_fHeadingChangeRateFrac, 0x14);
VALIDATE_OFFSET(CTaskSimpleAchieveHeading, m_fHeadingTolerance,
                0x18);
#pragma GCC diagnostic pop
