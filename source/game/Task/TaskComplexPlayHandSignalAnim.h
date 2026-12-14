#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexPlayHandSignalAnim — original in Task/TaskAnims.cpp
// (DWARF decl Task/TaskAnims.h:525, size 0x28). All 15 ledger
// symbols reimplemented in TaskComplexPlayHandSignalAnim.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 426. CreateFirstSubTask returns a stand-still
// (type 203); ControlSubTask streams the hand models (394/395,
// or 396/397 when m_useFatHands) and the "ghands" anim block,
// AddRef-ing each once loaded, and once the anims are
// referenced and the subtask is the stand-still it returns
// CreateSubTask(425): a sequence of a random-length stand-still
// plus the inline-constructed CTaskSimplePlayHandSignalAnim.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h (the
//   identical copy in TaskManager.h must not be included in the
//   same TU). AnimationId is the forward-declared enum from
//   TaskAttack.h via it.
// - CPed is forward-declared only; the .cpp reaches its fields
//   by raw offset (+0x32 int16 model index, +0x720 int32 ped
//   type) and other externals via asm labels with the original
//   mangled names. The inline-constructed simple task gets its
//   vtable pointer from a weak extern reference to the original
//   vtable symbol, so host tests link without stubbing it.
// - TaskComplexGangLeader.cpp still declares this ctor as an
//   external; point it at this header when integrating.

class CPed;

class CTaskComplexPlayHandSignalAnim : public CTaskComplex {
public:
    static int32 ms_animBlock; // 0x88CD54, init -1 (TERAMATI)

    // Only the three m_referenced* bits are cleared; m_useFatHands
    // and the unused flag bits keep whatever the allocation
    // contained until CreateFirstSubTask sets m_useFatHands
    // (quirk, TERAMATI). Clone() goes through this ctor, so it
    // does not copy m_useFatHands either (quirk, TERAMATI).
    CTaskComplexPlayHandSignalAnim(AnimationId animId,
                                   float blendDelta); // 0x5D8848
    ~CTaskComplexPlayHandSignalAnim() override; // 0x5D889C/D0 0x5D89D0

    CTask* Clone() const override;      // 0x5D98D0
    int32 GetTaskType() const override; // 0x5D992C, returns 426
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x5D8C7C, nullptr
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x5D8B88
    // ped argument is never read (TERAMATI).
    CTask* ControlSubTask(CPed* ped) override; // 0x5D8C84
    void Serialize() override;                 // 0x5D9934

    static CTask* CreateTask(); // 0x585FB8

public: // protected in the original (DWARF members; helper
        // access BELUM TERBUKTI)
    AnimationId m_animId;  // 0x18
    float m_fBlendDelta;   // 0x1C
    uint8 m_referencedLeft : 1;  // 0x20 bit0
    uint8 m_referencedRight : 1; // bit1
    uint8 m_referencedAnims : 1; // bit2
    uint8 m_useFatHands : 1;     // bit3
    uint8 m_pad21[7];            // 0x21

    // 425: sequence(stand-still rand 0..1500ms, simple hand
    // signal); 203: stand-still(0, true, false, 8); else nullptr.
    CTask* CreateSubTask(int32 type); // 0x5D89F4
    // Ped-type table 320/321/322/324 for types 7/8/9/11, -1 for
    // type 14, else 323 (TERAMATI; note this differs from
    // CreateFirstSubTask, where type 14 gives 323 and types
    // 10/12/13 are invalid).
    AnimationId GetAnimIdForPed(CPed* ped); // 0x5D8B18
    // bool8 in DWARF. True for ped models 103/105/107. The
    // original leaves 0x10001 in w0 for model 103 (and similar
    // high bits for 105); only the low byte is reproduced here,
    // matching the bool8 ABI its callers read (deviation noted).
    uint8 UseFatHands(CPed* ped); // 0x5D8B58
};
VALIDATE_SIZE(CTaskComplexPlayHandSignalAnim, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexPlayHandSignalAnim, m_animId, 0x18);
VALIDATE_OFFSET(CTaskComplexPlayHandSignalAnim, m_fBlendDelta, 0x1C);
#pragma GCC diagnostic pop
