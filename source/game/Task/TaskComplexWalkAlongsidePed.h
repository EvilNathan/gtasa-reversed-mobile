#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexWalkAlongsidePed — original in
// Task/TaskPartner.cpp (DWARF decl Task/TaskPartner.h:392,
// size 0x30). All 12 ledger symbols reimplemented in
// TaskComplexWalkAlongsidePed.cpp from the arm64 disassembly
// of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1208. Subtask types created here: 203 stand
// still, 704 leave car, 907 seek entity (inline-constructed
// CTaskComplexSeekEntity<CEntitySeekPosCalculatorXYOffset>
// with m_Offset as the calculator offset). The follower
// walks alongside m_pTargetPed; ControlSubTask keeps the
// seek/go-to target at targetMatrix * m_Offset, nudges both
// peds' move-anim speeds apart/together depending on which
// side of that point the follower is, and replaces the
// subtask with a stand-still (recording the current
// target-minus-ped delta into m_Offset) once the pair is
// closer than 2.0 (2D) and the ped has been static long
// enough (intelligence counter at +0x414 >= 9, name
// INFERENSI).
//
// Quirks kept (TERAMATI): the ctor registers the reference
// unconditionally (even for a null target) and stores
// m_giveUpDist again after RegisterReference; Clone re-runs
// the ctor, so m_Offset resets to zero instead of being
// copied; MakeAbortable/CreateNextSubTask/ControlSubTask
// dereference m_pSubTask unchecked; CreateFirstSubTask
// picks leave-car (704) only when the ped flag byte at
// +0x585 bit0 is set AND the vehicle pointer at +0x708 is
// null, seek (907) otherwise; the give-up test is 2D and
// NaN distance gives up; the speed-nudge distance test
// sends NaN down the slow-down path; ped/target flag bit48
// at +0x58C is written on the keep-subtask path only, not
// when giving up, aborting, or creating the stand-still.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU).
// - CPed/CEvent are forward-declared only; the .cpp reaches
//   their fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. The inline-constructed seek subtask gets its
//   vtable pointers from weak extern references to the
//   original vtable symbols, so host tests link without
//   stubbing them.
// - TaskComplexBeInCouple.cpp already inline-constructs
//   this class by raw stores and GroupEventHandler.cpp
//   calls its ctor/dtor as externals; both keep working
//   against the symbols defined here.
// - The static below is declared only (value 5.0 TERAMATI
//   in .rodata at 0x760C7C; no code here loads it — the
//   literals 4.0/0.0625 etc. are immediates/.rodata loads
//   in the original); defining it would add a symbol beyond
//   the 12 ledger rows.

class CPed;
class CEvent;

class CTaskComplexWalkAlongsidePed : public CTaskComplex {
public:
    static const float ms_fTargetSlowDownDist; // 0x760C7C, 5

    CTaskComplexWalkAlongsidePed(CPed* targetPed,
                                 float giveUpDist); // 0x65117C
    ~CTaskComplexWalkAlongsidePed() override; // 0x6511DC/D0 0x65121C

    CTask* Clone() const override;     // 0x652D08
    int32 GetTaskType() const override; // 0x652D78, returns 1208
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x651264
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x6513F8
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x651274
    CTask* ControlSubTask(CPed* ped) override;     // 0x65146C

public: // protected in the original (DWARF)
    CPed* m_pTargetPed; // 0x18
    float m_giveUpDist; // 0x20
    CVector m_Offset;   // 0x24

protected:
    CTask* CreateSubTask(int32 type, CPed* ped) const; // 0x6512AC
};
VALIDATE_SIZE(CTaskComplexWalkAlongsidePed, 0x30);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexWalkAlongsidePed, m_pTargetPed, 0x18);
VALIDATE_OFFSET(CTaskComplexWalkAlongsidePed, m_giveUpDist, 0x20);
VALIDATE_OFFSET(CTaskComplexWalkAlongsidePed, m_Offset, 0x24);
#pragma GCC diagnostic pop
