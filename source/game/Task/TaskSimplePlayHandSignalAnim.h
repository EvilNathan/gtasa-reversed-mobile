#pragma once

#include "../../core/Types.h"
#include "TaskAttack.h" // CTask, CTaskSimple, AnimationId, CPed/CEvent fwd

// CTaskSimplePlayHandSignalAnim — original in Task/TaskAnims.cpp
// (DWARF decl Task/TaskAnims.h:468, size 0x38). All 12 ledger
// symbols reimplemented in TaskSimplePlayHandSignalAnim.cpp from
// the arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Task type 425. ProcessPed returns true while the right arm is
// pointing, once finished, or when CObject::nNoTempObjects > 148;
// otherwise StartAnim blends a random hand-signal anim (320..324)
// from group 77 or 78 and spawns CHandObject(s) playing m_animId
// from group 79 (left) / 80 (right). Group 78 (ped holding
// something, left arm pointing, or the ped field at
// ped+0x8dc-stride+0x730 nonzero) creates only the left hand;
// group 77 creates both (TERAMATI asymmetry, quirk kept).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskSimpleAnim has no header of its own yet; the minimal
//   DWARF layout below is defined here. Its ctor/dtor bodies are
//   inline because the target inlines them into this class (the
//   ctor calls CTaskSimple's ctor directly; the dtor tail-calls
//   CTaskSimple's dtor after the anim cleanup). When
//   CTaskSimpleAnim itself is reversed, move it to its own header
//   and drop the TaskSimpleAnimDetail externals.
// - CTask/CTaskSimple/AnimationId come from TaskAttack.h.
//   CPed/CEvent/CAnimBlendAssociation are forward-declared only;
//   the .cpp reaches their fields by raw offset (each offset
//   noted) and other externals via asm labels with the original
//   mangled names.
// - TaskComplexPlayHandSignalAnim.cpp still constructs this task
//   inline by raw offsets with a weak vtable reference; point it
//   at this header when integrating.

class CHandObject;

namespace TaskSimpleAnimDetail {
extern "C" {
// Only for the inline CTaskSimpleAnim destructor below.
void ExtSetFinishCallback(void* association, void* callback,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
extern char ExtDefaultAnimCB[]
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
} // extern "C"
} // namespace TaskSimpleAnimDetail

// CTaskSimpleAnim (DWARF Task/TaskAnims.h:103, size 0x20).
// MakeAbortable/FinishRunAnimCB bodies live in Task/TaskAnims.cpp
// (not reversed here); declared only so the vtable/ABI match.
class CTaskSimpleAnim : public CTaskSimple {
public:
    // Parameter meaning INFERENSI: the derived ctor passes its
    // bool argument and bit2 (m_bHoldLastFrame) is set from it,
    // bits 0..1 cleared, bits 3..7 left untouched (TERAMATI).
    explicit CTaskSimpleAnim(bool holdLastFrame)
        : m_pAnim(nullptr) {
        m_bIsFinished = 0;
        m_bDontInterrupt = 0;
        m_bHoldLastFrame = holdLastFrame ? 1 : 0;
    }
    ~CTaskSimpleAnim() override {
        if (m_pAnim) {
            // CAnimBlendAssociation: uint16 flags at +0x46,
            // floats at +0x30/+0x34 (names BELUM TERBUKTI).
            TaskSimpleAnimDetail::ExtSetFinishCallback(
                m_pAnim, TaskSimpleAnimDetail::ExtDefaultAnimCB,
                nullptr);
            uint8* anim = reinterpret_cast<uint8*>(m_pAnim);
            *reinterpret_cast<uint16*>(anim + 0x46) |= 4;
            if (!m_bHoldLastFrame &&
                *reinterpret_cast<float*>(anim + 0x30) > 0.0f &&
                *reinterpret_cast<float*>(anim + 0x34) >= 0.0f)
                *reinterpret_cast<float*>(anim + 0x34) = -1.0f;
            m_pAnim = nullptr;
        }
    }

    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5D75F4
    static void FinishRunAnimCB(CAnimBlendAssociation* association,
                                void* data); // 0x5D7758

protected:
    CAnimBlendAssociation* m_pAnim; // 0x10
    uint8 m_bIsFinished : 1;        // 0x18 bit0
    uint8 m_bDontInterrupt : 1;     // bit1
    uint8 m_bHoldLastFrame : 1;     // bit2
    uint8 m_bDontBlendOut : 1;      // bit3
    uint8 m_bRunInSequence : 1;     // bit4
    uint8 m_bOffsetAtEnd : 1;       // bit5
    uint8 m_bOffsetAvailable : 1;   // bit6
    // 0x19..0x1F tail padding; derived m_animId reuses 0x1C.
};
VALIDATE_SIZE(CTaskSimpleAnim, 0x20);

class CTaskSimplePlayHandSignalAnim : public CTaskSimpleAnim {
public:
    // useFatHands is bool8 in DWARF, stored normalized to 0/1;
    // holdLastFrame lands in m_bHoldLastFrame (bit2). Flag bits
    // 3..7 keep whatever the allocation contained (quirk,
    // TERAMATI).
    CTaskSimplePlayHandSignalAnim(AnimationId animId,
                                  float blendDelta,
                                  uint8 useFatHands,
                                  bool holdLastFrame); // 0x5D83E0
    ~CTaskSimplePlayHandSignalAnim() override; // 0x5D845C/D0 0x5D855C

    CTask* Clone() const override;      // 0x5D96F8
    int32 GetTaskType() const override; // 0x5D9778, returns 425
    bool ProcessPed(CPed* ped) override; // 0x5D8580
    // Tail-call to CTaskSimpleAnim::MakeAbortable (TERAMATI).
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x5D8844
    void Serialize() override;                        // 0x5D9780

    static CTask* CreateTask(); // 0x585EC4

    void StartAnim(CPed* ped); // 0x5D860C

public: // access in the original BELUM TERBUKTI (DWARF members)
    AnimationId m_animId;    // 0x1C
    float m_fBlendDelta;     // 0x20
    bool m_useFatHands;      // 0x24
    uint8 m_pad25[3];        // 0x25
    CHandObject* m_pLeftHand;  // 0x28
    CHandObject* m_pRightHand; // 0x30
};
VALIDATE_SIZE(CTaskSimplePlayHandSignalAnim, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskSimplePlayHandSignalAnim, m_animId, 0x1C);
VALIDATE_OFFSET(CTaskSimplePlayHandSignalAnim, m_fBlendDelta, 0x20);
VALIDATE_OFFSET(CTaskSimplePlayHandSignalAnim, m_useFatHands, 0x24);
VALIDATE_OFFSET(CTaskSimplePlayHandSignalAnim, m_pLeftHand, 0x28);
VALIDATE_OFFSET(CTaskSimplePlayHandSignalAnim, m_pRightHand, 0x30);
#pragma GCC diagnostic pop
