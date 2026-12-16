#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexPartner.h" // CTaskComplexPartner

// CTaskComplexPartnerShove — original in Task/TaskPartner.cpp
// (DWARF decl Task/TaskPartner.h:355, size 0x88). All 8
// ledger symbols (6 addresses; C1/C2 and D1/D2 share) are
// reimplemented in TaskComplexPartnerShove.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (read from the binary/
// DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Task type 1209. No members of its own (DWARF byte size
// 0x88 equals the base; Clone allocates 0x88). Only Clone,
// GetTaskType, GetPartnerSequence (slot 15) and the
// destructor are overridden; CreateNextSubTask/
// CreateFirstSubTask/ControlSubTask/StreamRequiredAnims/
// RemoveStreamedAnims are inherited from
// CTaskComplexPartner (vtable relocations TERAMATI).
// D1/D2 share the base destructor body at 0x64F160 (also
// PartnerGreet's); D0 (0x651078) adds CTask::operator
// delete.
//
// Quirks kept (TERAMATI): the ctor hard-codes fineTune=0 in
// the base, truncates its int argument to int8 m_numLoops,
// sets m_taskType=1209, and leaves m_animString empty
// (base writes only [0]=0; no "gangs"-style string, unlike
// Greet) and m_idString/PartnerType_e/PartnerState_e/
// m_targetPosOther/m_timeout unwritten (the CVector
// default initialisers zero m_targetPosOther here, a
// deviation inherited from the base header). Clone passes
// m_numLoops zero-extended (ldrb), so a negative byte goes
// through 255-style values before the ctor truncates it
// back. GetPartnerSequence's shove anim depends only on
// the m_isLeader byte being nonzero: leader 164, otherwise
// 142 (AssocGroupId 0; anim/group names BELUM TERBUKTI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplexPartner comes from TaskComplexPartner.h
//   (CTask/CTaskSimple via TaskAttack.h, CTaskComplex via
//   TaskComplexFollowNodeRoute.h; do not include
//   TaskManager.h in the same TU).
// - CPed is forward-declared only; the .cpp reaches
//   externals via asm labels with the original mangled
//   names.

class CPed;

class CTaskComplexPartnerShove : public CTaskComplexPartner {
public:
    // isLeader is bool8 (DWARF/mangling 'h'); any nonzero
    // byte counts and is stored as-is. numLoops name is
    // INFERENSI from the store to m_numLoops (+0x6F).
    CTaskComplexPartnerShove(char* idString, CPed* partner,
                             uint8 isLeader, float meetDist,
                             int32 numLoops,
                             CVector targetPos); // 0x650FC0 (C1/C2)
    ~CTaskComplexPartnerShove() override; // 0x64F160 / D0 0x651078

    CTask* Clone() const override;      // 0x652C48
    int32 GetTaskType() const override; // 0x652D00, returns 1209
    CTask* GetPartnerSequence() override; // 0x6510D0
};
VALIDATE_SIZE(CTaskComplexPartnerShove, 0x88);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexPartnerShove, m_taskType, 0x40);
VALIDATE_OFFSET(CTaskComplexPartnerShove, m_pPartner, 0x48);
VALIDATE_OFFSET(CTaskComplexPartnerShove, m_isLeader, 0x6C);
VALIDATE_OFFSET(CTaskComplexPartnerShove, m_numLoops, 0x6F);
#pragma GCC diagnostic pop
