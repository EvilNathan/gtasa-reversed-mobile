#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexPartner.h" // CTaskComplexPartner

// CTaskComplexPartnerDeal — original in Task/TaskPartner.cpp
// (DWARF decl Task/TaskPartner.h:159, size 0x88, no members
// of its own; public CTaskComplexPartner at +0). All 10
// ledger rows (8 unique addresses: C1/C2 share 0x64FBC4,
// D1/D2 share 0x64F160) reimplemented in
// TaskComplexPartnerDeal.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Task type 1202. Vtable (16 slots, relocations TERAMATI):
// overrides Clone (2), GetTaskType (5), CreateFirstSubTask
// (11), StreamRequiredAnims (13) and GetPartnerSequence
// (15); CreateNextSubTask/ControlSubTask/RemoveStreamedAnims
// are inherited from CTaskComplexPartner, MakeAbortable from
// CTaskComplex, StopTimer/Serialize from CTask. There is no
// Serialize/CreateTask of its own.
//
// Quirks kept (TERAMATI): the ctor ignores idString entirely
// (never copied, unlike PartnerChat), forces fineTune=1 and
// numLoops=1 through the base ctor, sets m_taskType=1202 and
// m_animString="gangs"; Clone therefore resets numLoops to 1
// and m_animsReferenced/m_abortTask/m_state to ctor values.
// CreateFirstSubTask is a byte-for-byte copy of the base
// function, including the Chat-only branch gated on
// m_taskType==1204 that reads/writes bytes at +0x86..+0x88 —
// +0x88 is one past this class's 0x88 size, reachable only
// if m_taskType is mutated to 1204 after construction.
// StreamRequiredAnims gates the "gangs" block on
// CTaskComplexGangLeader::ShouldLoadGangAnims and, unlike
// the base, has no empty-m_animString check and no index
// bounds check. The D1/D2 destructor is ICF-merged with
// CTaskComplexPartner's (same address 0x64F160); the empty
// body here reaches the same CleanUpOldReference +
// RemoveStreamedAnims through the base destructor.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): CTaskComplex comes via
// TaskComplexPartner.h -> TaskComplexFollowNodeRoute.h (the
// identical copy in TaskManager.h must not be included in
// the same TU); CPed is forward-declared only and other
// externals are reached via asm labels with the original
// mangled names. GroupEventHandler.cpp/EventHandler.cpp
// still declare this ctor/dtor as externals, and
// tests/collision_stubs.cpp still carries weak inert stubs
// for them — remove those when integrating.

class CPed;

class CTaskComplexPartnerDeal : public CTaskComplexPartner {
public:
    // idString is never read (TERAMATI); see header note.
    CTaskComplexPartnerDeal(char* idString, CPed* partner,
                            uint8 isLeader, float meetDist,
                            CVector targetPos); // 0x64FBC4 (C1/C2)
    ~CTaskComplexPartnerDeal() override; // 0x64F160, D0 0x64FC94

    CTask* Clone() const override;      // 0x6527E0
    int32 GetTaskType() const override; // 0x6528A8, returns 1202
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x64FCEC
    void StreamRequiredAnims() override;           // 0x64FD88
    CTask* GetPartnerSequence() override;          // 0x64FE18
};
VALIDATE_SIZE(CTaskComplexPartnerDeal, 0x88);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexPartnerDeal, m_idString, 0x20);
VALIDATE_OFFSET(CTaskComplexPartnerDeal, m_taskType, 0x40);
VALIDATE_OFFSET(CTaskComplexPartnerDeal, m_pPartner, 0x48);
VALIDATE_OFFSET(CTaskComplexPartnerDeal, m_meetDist, 0x50);
VALIDATE_OFFSET(CTaskComplexPartnerDeal, m_targetPos, 0x54);
VALIDATE_OFFSET(CTaskComplexPartnerDeal, m_isLeader, 0x6C);
VALIDATE_OFFSET(CTaskComplexPartnerDeal, m_numLoops, 0x6F);
VALIDATE_OFFSET(CTaskComplexPartnerDeal, m_animString, 0x72);
VALIDATE_OFFSET(CTaskComplexPartnerDeal, m_animsReferenced, 0x82);
#pragma GCC diagnostic pop
