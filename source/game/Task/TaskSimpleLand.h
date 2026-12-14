#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, CPed/... fwd

// CTaskSimpleLand — original in Task/TaskJumpFall.cpp (DWARF
// decl Task/TaskJumpFall.h:372, size 0x20). All 13 ledger
// symbols reimplemented in TaskSimpleLand.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// GetTaskType returns 242 (0xF2).
//
// Quirks kept (TERAMATI): the ctor preserves the flag byte's
// top five bits and never writes bytes 0x1D..0x1F
// (indeterminate); m_bDontPlayAnim is set exactly when the
// anim id is -1 and m_bFirstTime always starts set; the dtor
// resets only the finish callback (not the delete callback);
// ProcessPed registers the finish callback on the blend result
// without a null check, and the first-time player branch
// dereferences m_pAnim without a null check; the finished
// branch overwrites m_pAnim with each of associations 0/1/2
// before nulling it; a dont-play task finishes on its first
// frame with m_bDontPlayAnim still set; Clone copies only
// m_animID (via the ctor).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTask/CTaskSimple come from TaskAttack.h. CPed/CEvent/
//   CAnimBlendAssociation are forward-declared only; the .cpp
//   reaches their fields by raw offset (each offset noted).
//   Externals are reached via asm labels with the original
//   mangled names.
// - TaskComplexFallToDeath.cpp builds this class inline by raw
//   offset (layout matches this header) and references its
//   vtable weakly; Peds/Ped.cpp reaches RightFootLanded /
//   LeftFootLanded via asm labels — replace with this header
//   at dedupe.
// - DWARF gives no accessibility for the members; all are
//   public here for the host tests.

class CTaskSimpleLand : public CTaskSimple {
public:
    CAnimBlendAssociation* m_pAnim; // 0x10
    AnimationId m_animID;           // 0x18
    union {                         // 0x1C flag byte
        struct {
            uint8 m_bIsFinished : 1;
            uint8 m_bDontPlayAnim : 1;
            uint8 m_bFirstTime : 1;
        };
        uint8 m_flags1C;
    };
    uint8 m_pad1D[3]; // 0x1D (never written by the ctor)

    CTaskSimpleLand(AnimationId animID); // 0x645D9C (C1/C2)
    ~CTaskSimpleLand() override;         // 0x645DF4 / D0 0x645E3C

    CTask* Clone() const override;      // 0x64D2F8
    int32 GetTaskType() const override; // 0x64D360, returns 242
    // Priority 2 only: kills the anim (blend delta -1000,
    // flag bit 2, both callbacks reset to default), clears
    // ped flag bit 10 at +0x584, returns true; event unused
    // (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x645E8C
    void Serialize() override;        // 0x64D368
    bool ProcessPed(CPed* ped) override; // 0x645F24

    // data is the task: clears m_pAnim and sets m_bIsFinished
    // (null data tolerated); anim ids 0x77 and 10 additionally
    // get blend delta -100 (TERAMATI).
    static void FinishAnimLandCB(CAnimBlendAssociation* anim,
                                 void* data); // 0x646104
    // bool8 in DWARF. True when the anim's current time is at
    // least the threshold and currentTime - timeStep is below
    // it; threshold 0.1 right / 0.2 left (TERAMATI).
    bool RightFootLanded(); // 0x64613C
    bool LeftFootLanded();  // 0x64617C

    // Declared in DWARF but with no out-of-line symbol in the
    // locked build; declared only so the 13 ledger symbols
    // stay exact.
    static CTask* CreateTask();
};
VALIDATE_SIZE(CTaskSimpleLand, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimpleLand, m_pAnim, 0x10);
VALIDATE_OFFSET(CTaskSimpleLand, m_animID, 0x18);
VALIDATE_OFFSET(CTaskSimpleLand, m_flags1C, 0x1C);
#pragma GCC diagnostic pop
