#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "TaskComplexFollowNodeRoute.h" // CTaskComplex

// CTaskComplexPartner — original in Task/TaskPartner.cpp
// (DWARF decl Task/TaskPartner.h:35, size 0x88, abstract).
// All 15 ledger symbols reimplemented in
// TaskComplexPartner.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Base task type 256; subclasses override GetTaskType
// (Deal 1202 TERAMATI) and GetPartnerSequence (pure virtual
// slot 15; Clone is also pure, slot 2). StreamRequiredAnims /
// RemoveStreamedAnims are new virtuals (slots 13/14). The
// deleting destructor D0 (0x64F1B0) is a bare `brk #1` trap
// in the original (abstract class); the compiler-generated D0
// here calls CTask::operator delete instead — deleting
// through this base is unreachable in the original either way.
//
// Quirks kept (TERAMATI): the ctor ignores its char* idString
// argument and never writes PartnerType_e, PartnerState_e,
// m_idString, m_taskType, m_targetPosOther, m_timeout or
// m_animString[1..15] (subclass ctors set m_taskType and
// m_animString; the rest stays whatever the allocation held).
// m_targetPosOther is a RawVec (no default initialisers):
// the original leaves it untouched (r8 A/B).
// CreateFirstSubTask reads/writes bytes at +0x86..+0x88,
// which are CTaskComplexPartnerChat members (m_useAudio,
// m_defaultToNonAudio, m_chatStarted; DWARF) past this
// class's 0x88 size — only reachable for the Chat subclass
// (m_taskType 1204).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - CTaskComplex comes from TaskComplexFollowNodeRoute.h
//   (the identical copy in TaskManager.h must not be
//   included in the same TU).
// - CPed is forward-declared only; the .cpp reaches its
//   fields by raw offset (each offset noted) and other
//   externals via asm labels with the original mangled
//   names. The inline-constructed CTaskComplexWanderStandard
//   gets its vtable pointer from a weak extern reference to
//   the original vtable symbol, so host tests link without
//   stubbing it.

class CPed;

class CTaskComplexPartner : public CTaskComplex {
public:
    // DWARF TaskPartner.h:43 / :56 (unnamed enums; the member
    // names below are the DWARF names).
    enum PartnerType : int32 {
        PT_DRUG_DEAL = 0,
        PT_GREET_A = 1,
        PT_GREET_B = 2,
        PT_GREET_C = 3,
        PT_GREET_D = 4,
        PT_GREET_E = 5,
        PT_GREET_F = 6,
        PT_CHAT = 7,
        PT_SHOVE = 8,
    };
    enum PartnerState : int32 {
        PS_NOT_READY = 0,
        PS_WAITING_TO_SYNC = 1,
        PS_WAITING_FOR_TARGET_PT = 2,
        PS_GOING_TO_TARGET = 3,
        PS_AT_TARGET = 4,
        PS_FINE_TUNING = 5,
        PS_DOING_PARTNER_SEQ = 6,
    };

    PartnerType PartnerType_e;   // 0x18
    PartnerState PartnerState_e; // 0x1C

    // idString is never read (TERAMATI); see header quirk note.
    CTaskComplexPartner(char* idString, CPed* partner,
                        uint8 isLeader, float meetDist,
                        uint8 fineTune, int32 numLoops,
                        CVector targetPos); // 0x64F09C (C2)
    ~CTaskComplexPartner() override; // 0x64F160 / D0 0x64F1B0

    CTask* Clone() const override = 0;   // slot 2
    int32 GetTaskType() const override;  // 0x6527D8, returns 256
    CTask* CreateNextSubTask(CPed* ped) override;  // 0x64F1B4
    CTask* CreateFirstSubTask(CPed* ped) override; // 0x64F940
    CTask* ControlSubTask(CPed* ped) override;     // 0x64F9DC
    virtual void StreamRequiredAnims();            // 0x64FB14, slot 13
    virtual void RemoveStreamedAnims();            // 0x64FB88, slot 14
    virtual CTask* GetPartnerSequence() = 0;       // slot 15

    // Writes *outThis/*outOther around the meet point, unless
    // the separation loop gives up after 11 iterations, in
    // which case m_abortTask is set and the outputs are left
    // untouched (TERAMATI).
    void CalcTargetPositions(CPed* ped, CVector* outThis,
                             CVector* outOther); // 0x64F798
    uint8 IsPartnerStillValid(CPed* ped);        // 0x64F6F0, bool8
    // Partner's m_state, or 0 when the partner has no matching
    // task; dereferences m_pPartner unchecked (TERAMATI).
    int32 GetPartnerState();                     // 0x64F740
    void SetTargetPos(CVector* pos);             // 0x64F784
    // Only takes effect while m_firstToTarget is still -1.
    void SetFirstToTargetFlag(uint8 flag);       // 0x64F76C

public: // protected in the original (DWARF)
    char m_idString[32];      // 0x20
    int32 m_taskType;         // 0x40
    uint8 m_pad44[4];         // 0x44
    CPed* m_pPartner;         // 0x48
    float m_meetDist;         // 0x50
    CVector m_targetPos;      // 0x54
    // CVector layout without CVector's default member
    // initialisers: the original ctor leaves this member
    // untouched (r8 A/B diff), so it must not be zeroed.
    struct RawVec {
        float x, y, z;
        operator CVector() const { return CVector(x, y, z); }
        RawVec& operator=(const CVector& v) {
            x = v.x; y = v.y; z = v.z; return *this;
        }
    };
    RawVec m_targetPosOther; // 0x60
    uint8 m_isLeader;         // 0x6C (bool8)
    int8 m_state;             // 0x6D
    int8 m_firstToTarget;     // 0x6E
    int8 m_numLoops;          // 0x6F
    uint8 m_abortTask;        // 0x70 (bool8)
    uint8 m_fineTune;         // 0x71 (bool8)
    char m_animString[16];    // 0x72
    uint8 m_animsReferenced;  // 0x82 (bool8)
    uint8 m_pad83;            // 0x83
    int16 m_timeout;          // 0x84
    uint8 m_pad86[2];         // 0x86 (Chat members, see above)
};
VALIDATE_SIZE(CTaskComplexPartner, 0x88);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTaskComplexPartner, PartnerType_e, 0x18);
VALIDATE_OFFSET(CTaskComplexPartner, PartnerState_e, 0x1C);
VALIDATE_OFFSET(CTaskComplexPartner, m_idString, 0x20);
VALIDATE_OFFSET(CTaskComplexPartner, m_taskType, 0x40);
VALIDATE_OFFSET(CTaskComplexPartner, m_pPartner, 0x48);
VALIDATE_OFFSET(CTaskComplexPartner, m_meetDist, 0x50);
VALIDATE_OFFSET(CTaskComplexPartner, m_targetPos, 0x54);
VALIDATE_OFFSET(CTaskComplexPartner, m_targetPosOther, 0x60);
VALIDATE_OFFSET(CTaskComplexPartner, m_isLeader, 0x6C);
VALIDATE_OFFSET(CTaskComplexPartner, m_state, 0x6D);
VALIDATE_OFFSET(CTaskComplexPartner, m_firstToTarget, 0x6E);
VALIDATE_OFFSET(CTaskComplexPartner, m_numLoops, 0x6F);
VALIDATE_OFFSET(CTaskComplexPartner, m_abortTask, 0x70);
VALIDATE_OFFSET(CTaskComplexPartner, m_fineTune, 0x71);
VALIDATE_OFFSET(CTaskComplexPartner, m_animString, 0x72);
VALIDATE_OFFSET(CTaskComplexPartner, m_animsReferenced, 0x82);
VALIDATE_OFFSET(CTaskComplexPartner, m_timeout, 0x84);
#pragma GCC diagnostic pop
