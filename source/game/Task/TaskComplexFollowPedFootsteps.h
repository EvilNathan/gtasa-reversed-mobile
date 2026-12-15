#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CPointRoute

// CTaskComplexFollowPedFootsteps — original in
// Task/TaskSeekEntity.cpp (DWARF decl Task/TaskSeekEntity.h:1206,
// size 0x38). All 12 ledger symbols reimplemented in
// TaskComplexFollowPedFootsteps.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI. DWARF carries no member list for
// this class in the target, so member names are INFERENSI;
// offsets/types are TERAMATI from the code.
//
// Task type 936. Subtask types created here: 203 stand still,
// 500 hit head, 900 go to point, 907 seek entity
// (inline-constructed, standard calculator); 1302 is the
// finished type (CreateSubTask returns nullptr for it). The
// ped records the followed ped's positions into a CPointRoute
// (max 8 points) and walks the route; move state 4, or 6 when
// the remaining route is long.
//
// Quirks kept (TERAMATI): the ctor clears only bit0 of the
// flags byte at 0x32 (other bits and bytes 0x33..0x37 keep the
// allocation garbage), zeroes the route size before and after
// storing the route pointer, and sets m_iLastLosTime to 0 (so
// the first ControlSubTask almost always re-checks line of
// sight); Clone is a fresh ctor with only the followed ped
// copied (route/times/move state reset); CreateFirstSubTask
// and the 907 case of CreateNextSubTask compare the SQUARED
// distance against 1.4 (ms_fKeepWithinRadius itself, not its
// square 1.96 as used in ControlSubTask); CreateSubTask(900)
// pops the front route point with no size guard (size 0 would
// go to -1); the move-state total sums SQUARED segment lengths
// plus the squared ped-to-leader distance. The statics below
// are declared only (.rodata values in comments); defining
// them here would add symbols beyond the 12 ledger rows, and
// the code uses the folded literals the compiler emitted.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex/CPointRoute come from
//   TaskComplexFollowNodeRoute.h (the identical CTaskComplex
//   copy in TaskManager.h must not be included in the same
//   TU). That header's CTaskComplex lacks the virtual
//   CreateSubTask (vtable slot 13, TERAMATI in this class's
//   vtable); declaring it virtual here lands it in slot 13.
//   When CTaskComplex gains it, add override here.
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled names.
//   The inline-constructed seek task and its calculator get
//   their vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.

class CPed;
class CEvent;

class CTaskComplexFollowPedFootsteps : public CTaskComplex {
public:
    static const float ms_fKeepWithinRadius;  // 0x760F74, 1.4
    static const float ms_fTooCloseRadius;    // 0x760F78, 0.35
    static const float ms_fGotoPointRadius;   // 0x760F7C, 0.01
    static const float ms_fRunToKeepUpRadius; // 0x760F80, 3.5
    static const int32 ms_iMsecsInterval;     // 0x760F84, 166
    static const int32 ms_iLosFreq;           // 0x760F88, 500
    static const float ms_fSeekEntityRadius;  // 0x760F8C, 8

    // ped is registered as a reference when non-null.
    explicit CTaskComplexFollowPedFootsteps(CPed* ped);
    // 0x663ED8 (C1/C2)
    ~CTaskComplexFollowPedFootsteps() override;
    // 0x663F60 / D0 0x663FB0

    CTask* Clone() const override;      // 0x664CE0
    int32 GetTaskType() const override; // 0x664D78, returns 936
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x664008
    CTask* CreateNextSubTask(CPed* ped) override;     // 0x6641EC
    CTask* CreateFirstSubTask(CPed* ped) override;    // 0x66430C
    CTask* ControlSubTask(CPed* ped) override;        // 0x6643A4

public: // protected in the original (INFERENSI)
    virtual CTask* CreateSubTask(int32 type, const CPed* ped);
    // 0x664018, vtable slot 13

    CPed* m_pPedToFollow;      // 0x18 (registered reference)
    int32 m_iLastPointTime;    // 0x20, ctor: current time
    int32 m_iLastLosTime;      // 0x24, ctor: 0
    CPointRoute* m_pPointRoute; // 0x28
    int16 m_iMoveState;        // 0x30, ctor: 4
    uint8 m_bLineOfSightClear : 1; // 0x32 bit0; other bits of
                                   // the byte untouched by ctor
    uint8 m_pad33[5];          // 0x33, untouched by ctor
};
VALIDATE_SIZE(CTaskComplexFollowPedFootsteps, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexFollowPedFootsteps, m_pPedToFollow,
                0x18);
VALIDATE_OFFSET(CTaskComplexFollowPedFootsteps, m_iLastPointTime,
                0x20);
VALIDATE_OFFSET(CTaskComplexFollowPedFootsteps, m_iLastLosTime,
                0x24);
VALIDATE_OFFSET(CTaskComplexFollowPedFootsteps, m_pPointRoute,
                0x28);
VALIDATE_OFFSET(CTaskComplexFollowPedFootsteps, m_iMoveState,
                0x30);
#pragma GCC diagnostic pop
