#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexPartner.h" // CTaskComplexPartner

// CTaskComplexPartnerGreet — original in Task/TaskPartner.cpp
// (DWARF decl Task/TaskPartner.h:194, size 0x90). All 10
// ledger symbols (8 addresses; C1/C2 and D1/D2 share) are
// reimplemented in TaskComplexPartnerGreet.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1203. CreateNextSubTask/ControlSubTask/
// RemoveStreamedAnims are inherited from CTaskComplexPartner
// (vtable relocations TERAMATI); this class overrides Clone,
// GetTaskType, CreateFirstSubTask, StreamRequiredAnims and
// GetPartnerSequence (slot 15). D1/D2 share the base
// destructor body at 0x64F160 (also PartnerShove's).
//
// Quirks kept (TERAMATI): the ctor hard-codes fineTune=1 and
// numLoops=1 in the base, sets m_taskType=1203 and
// m_animString="gangs", and never writes m_idString,
// PartnerType_e, PartnerState_e, m_targetPosOther or
// m_timeout (the CVector default initialisers zero
// m_targetPosOther here, a deviation inherited from the base
// header). CreateFirstSubTask is a byte-for-byte logic copy
// of the base version, including the chat-audio branch gated
// on m_taskType==1204 (unreachable through this ctor, which
// sets 1203) reading/writing bytes +0x86/+0x87 (base padding)
// and +0x88 — which in this class is the low byte of
// m_subType, so forcing that branch would clobber it.
// StreamRequiredAnims is gated on
// CTaskComplexGangLeader::ShouldLoadGangAnims: when gang
// anims should not load it removes the anim-block ref and
// clears m_animsReferenced; when they should load and the
// block is not loaded yet it requests the model without
// setting m_animsReferenced. GetPartnerSequence draws five
// rand() values even when m_subType is out of range, and the
// leader/non-leader task order and chat/stand-still times
// are asymmetric (see .cpp).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplexPartner comes from TaskComplexPartner.h
//   (CTask/CTaskSimple via TaskAttack.h, CTaskComplex via
//   TaskComplexFollowNodeRoute.h; do not include
//   TaskManager.h in the same TU).
// - CPed is forward-declared only; the .cpp reaches
//   externals via asm labels with the original mangled
//   names. The inline-constructed CTaskSimpleChat task gets
//   its vtable pointer from a weak extern reference to the
//   original vtable symbol, so host tests link without
//   stubbing it.

class CPed;

class CTaskComplexPartnerGreet : public CTaskComplexPartner {
public:
    // subType selects the greet anim in GetPartnerSequence
    // (0..5; other values add no greet anim, TERAMATI).
    // isLeader is bool8 (DWARF); any nonzero byte counts and
    // is stored as-is.
    CTaskComplexPartnerGreet(char* idString, CPed* partner,
                             uint8 isLeader, float meetDist,
                             int32 subType,
                             CVector targetPos); // 0x64FEC4 (C1/C2)
    ~CTaskComplexPartnerGreet() override; // 0x64F160 / D0 0x64FF9C

    CTask* Clone() const override;      // 0x6528B0
    int32 GetTaskType() const override; // 0x652980, returns 1203
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x64FFF4
    void StreamRequiredAnims() override;           // 0x650090
    CTask* GetPartnerSequence() override;          // 0x650120

public: // protected in the original (DWARF decl line 228)
    int32 m_subType; // 0x88
};
VALIDATE_SIZE(CTaskComplexPartnerGreet, 0x90);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexPartnerGreet, m_subType, 0x88);
#pragma GCC diagnostic pop
