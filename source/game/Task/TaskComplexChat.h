#pragma once

#include "../../core/Types.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex, CTaskTimer

// CTaskComplexChat — original in Task/TaskPartner.cpp
// (DWARF decl Task/TaskPartner.h:310, size 0x38). All 10
// ledger rows (8 unique addresses; C1=C2, D1=D2) reimplemented
// in TaskComplexChat.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 1218. GetSubTask/IsSimpleTask/StopTimer/
// MakeAbortable/Serialize/SetSubTask are inherited
// (CTaskComplex/CTask vtable relocations TERAMATI); this class
// overrides Clone, GetTaskType, CreateNextSubTask,
// CreateFirstSubTask and ControlSubTask. CreateNextSubTask
// always returns nullptr, so the task ends when its first
// subtask finishes (INFERENSI).
//
// CTaskComplex comes via TaskComplexFollowNodeRoute.h (which
// also brings CTask/CTaskSimple from TaskAttack.h); do not
// include TaskManager.h in the same TU. CPed is
// forward-declared only; the .cpp reaches its intelligence
// pointer by raw offset (+0x538) and other externals via asm
// labels with the original mangled names. The
// inline-constructed CTaskSimpleChat subtask gets its vtable
// pointer from a weak extern reference to the original vtable
// symbol, so host tests link without stubbing it.
//
// Quirks kept (TERAMATI): Clone copies m_taskFinished but not
// m_timeout (reset to 0 by the ctor); padding bytes
// +0x19..+0x1F, +0x2F and +0x34..+0x37 are never written;
// m_isChatter/m_taskFinished are bool8 (any nonzero byte
// counts, stored as-is); ControlSubTask dereferences
// m_pSubTask unchecked when m_taskFinished is set, and the
// m_timeout counter only advances while the chatter is not
// talking, finishing both partners once the pre-increment
// value reaches 50.

class CPed;

class CTaskComplexChat : public CTaskComplex {
public:
    // isChatter is bool8 (DWARF); speechContext is Int16 and
    // is sign-tested in CreateFirstSubTask before Say().
    CTaskComplexChat(uint8 isChatter, CPed* partner,
                     int32 stage,
                     int16 speechContext); // 0x650B44 (C1/C2)
    ~CTaskComplexChat() override; // 0x650BBC, D0 0x650BFC

    CTask* Clone() const override;      // 0x650C44
    int32 GetTaskType() const override; // 0x652C40, returns 1218
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x650CD4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x650CDC
    CTask* ControlSubTask(CPed* ped) override;     // 0x650EA8

public: // protected in the original (DWARF)
    uint8 m_isChatter;           // 0x18 (bool8)
    uint8 m_pad19[7];            // 0x19
    CPed* m_pPartner;            // 0x20
    int32 m_stage;               // 0x28
    int16 m_GlobalSpeechContext; // 0x2C
    uint8 m_taskFinished;        // 0x2E (bool8)
    uint8 m_pad2F;               // 0x2F
    int32 m_timeout;             // 0x30
    uint8 m_pad34[4];            // 0x34
};
VALIDATE_SIZE(CTaskComplexChat, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexChat, m_isChatter, 0x18);
VALIDATE_OFFSET(CTaskComplexChat, m_pPartner, 0x20);
VALIDATE_OFFSET(CTaskComplexChat, m_stage, 0x28);
VALIDATE_OFFSET(CTaskComplexChat, m_GlobalSpeechContext, 0x2C);
VALIDATE_OFFSET(CTaskComplexChat, m_taskFinished, 0x2E);
VALIDATE_OFFSET(CTaskComplexChat, m_timeout, 0x30);
#pragma GCC diagnostic pop
