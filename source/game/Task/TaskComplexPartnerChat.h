#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexPartner.h" // CTaskComplexPartner

// CTaskComplexPartnerChat — original in Task/TaskPartner.cpp
// (DWARF decl Task/TaskPartner.h:235, size 0x90). All 11
// ledger symbols reimplemented in TaskComplexPartnerChat.cpp
// from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1204. CreateNextSubTask/CreateFirstSubTask/
// ControlSubTask/StreamRequiredAnims/RemoveStreamedAnims are
// inherited from CTaskComplexPartner (vtable relocations
// TERAMATI); this class overrides Clone, GetTaskType,
// MakeAbortable, Serialize and GetPartnerSequence (slot 15).
//
// Layout conflict (do not edit that file from here; dedupe
// when integrating): DWARF puts m_useAudio at 0x86 and
// m_defaultToNonAudio at 0x87, reusing the base tail padding
// past m_timeout (0x84), with m_chatStarted at 0x88. The repo
// CTaskComplexPartner header spells that padding out as
// m_pad86[2], so declaring the two bool8 members here would
// push them to 0x88/0x89. They are therefore accessed as
// m_pad86[0]/m_pad86[1] (aliases noted below) and only
// m_chatStarted is a real member. Dedupe: drop m_pad86 from
// TaskComplexPartner.h and declare m_useAudio/
// m_defaultToNonAudio here; offsets/size are unchanged.
// CTaskComplex comes via TaskComplexPartner.h ->
// TaskComplexFollowNodeRoute.h; do not include TaskManager.h
// in the same TU. CPed is forward-declared only; the .cpp
// reaches its fields by raw offset and other externals via
// asm labels with the original mangled names. The
// inline-constructed CTaskComplexChat/CTaskSimpleChat tasks
// get their vtable pointers from weak extern references to
// the original vtable symbols, so host tests link without
// stubbing them.
//
// Quirks kept (TERAMATI): a nonzero useAudio forces
// m_numLoops to 4 in the ctor (and therefore in Clone and
// CreateTask, which both go through the ctor), discarding
// the numLoops argument; m_idString is strcpy'd with no
// bounds check (the base ctor ignores idString, this class
// copies it); m_fineTune is always 0 (no such ctor arg);
// PartnerType_e/PartnerState_e/m_targetPosOther/m_timeout/
// m_animString[1..15] are never written by the ctor (the
// CVector default initialisers zero m_targetPosOther here,
// a deviation inherited from the base header).

class CPed;

class CTaskComplexPartnerChat : public CTaskComplexPartner {
public:
    // useAudio/defaultToNonAudio are bool8 (DWARF); any
    // nonzero byte counts, the stored byte is kept as-is.
    CTaskComplexPartnerChat(char* idString, CPed* partner,
                            uint8 isLeader, float meetDist,
                            int32 numLoops, uint8 useAudio,
                            uint8 defaultToNonAudio,
                            CVector targetPos); // 0x650590 (C1/C2)
    ~CTaskComplexPartnerChat() override; // 0x650684, D0 0x6506F8

    CTask* Clone() const override;      // 0x652988
    int32 GetTaskType() const override; // 0x652A7C, returns 1204
    bool MakeAbortable(CPed* ped, int32 priority,
                       const CEvent* event) override; // 0x650774
    void Serialize() override;                        // 0x652A84
    CTask* GetPartnerSequence() override;             // 0x6507C8

    static CTask* CreateTask(); // 0x58B010

public: // protected in the original (DWARF)
    // uint8 m_useAudio;         // 0x86 == m_pad86[0], see above
    // uint8 m_defaultToNonAudio; // 0x87 == m_pad86[1]
    uint8 m_chatStarted; // 0x88 (bool8)
    uint8 m_pad89[7];    // 0x89
};
VALIDATE_SIZE(CTaskComplexPartnerChat, 0x90);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexPartnerChat, m_pad86, 0x86);
VALIDATE_OFFSET(CTaskComplexPartnerChat, m_chatStarted, 0x88);
#pragma GCC diagnostic pop
