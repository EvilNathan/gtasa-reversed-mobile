#pragma once

#include "../../core/Types.h"
#include "AnimBlendHierarchy.h" // ListLink, CAnimBlendHierarchy,
                               // CAnimBlendSequence, CMemoryMgr

// Animation/AnimBlendAssociation.h in the original (DWARF decl
// lines 105 / 158). Layouts from DWARF in the target build; bodies
// in AnimBlendAssociation.cpp from the arm64 disassembly at
// 0x461730..0x46210C and 0x464478..0x464624 (UpdateTimeStep /
// UpdateTime / UpdateBlend live in AnimBlendUpdate.cpp originally).
// Status: reversed, NOT yet verified on device (see ledger).
//
// Neither class inherits anything (TERAMATI DWARF: no inheritance
// DIEs); each has its own vtable (32 bytes @ 0x82F4E0 / 0x82F500)
// whose only virtual slots are the destructor pair D1/D0, so
// vptr = vtable + 0x10. Members are public here (ponytail, same as
// AnimBlendNode.h); the original access level is not in DWARF.
//
// m_bitsFlag bits (TERAMATI usage in these two classes; names
// INFERENSI, so no enum is invented):
//   0x0001 playing: UpdateTime/UpdateTimeStep advance time
//          (set by Start, cleared by UpdateTime at the end)
//   0x0002 repeat: time wraps past the hierarchy total time
//   0x0004 delete this in UpdateBlend once blend amount hits 0
//          with a negative blend delta
//   0x0008 on finish (UpdateTime) set 0x0004 and blendDelta = -1
//   0x0020 UpdateTimeStep scales by hierarchy total time
//   0x4000 anim block referenced (ReferenceAnimBlock / copy ctors;
//          released in ~CAnimBlendAssociation)

struct RpClump;        // RenderWare, incomplete here
class CAnimBlendNode;  // parallel batch; only pointed to here
                       // (size 0x20, sequence @ 0x10, association
                       // @ 0x18 per DWARF; see AnimBlendNode.h)
class CAnimBlendAssociation;

// DWARF typedef, spelling as in the binary ("Assocation").
using CAnimBlendAssocationCallback = void (*)(CAnimBlendAssociation*,
                                              void*);

// DWARF AnimBlendCallbackType, 4 bytes.
enum AnimBlendCallbackType : int32 {
    ABCB_NONE = 0,
    ABCB_FINISH = 1,
    ABCB_DELETE = 2,
};

// CAnimBlendStaticAssociation — size 0x20. All 10 ledger symbols
// (C1/C2 and D1/D2 share bodies) reimplemented in the .cpp.
// Header-inline accessors below have DWARF decls but no symbols;
// bodies INFERENSI from the member names.
class CAnimBlendStaticAssociation {
public:
    virtual ~CAnimBlendStaticAssociation(); // 0x4618A0 / D0 0x4618D4

    CAnimBlendStaticAssociation(); // 0x461730
    CAnimBlendStaticAssociation(RpClump* clump,
                                CAnimBlendHierarchy* hierarchy);
    // 0x461758

    void Init(RpClump* clump, CAnimBlendHierarchy* hierarchy);
    // 0x46177C
    void AllocateSequenceArray(int32 numSequences); // 0x461910
    void FreeSequenceArray();                       // 0x4618C4

    // Header-inline in the original (INFERENSI bodies).
    void SetFlag(uint32 flag) {
        m_bitsFlag = static_cast<uint16>(m_bitsFlag | flag);
    }
    void ClearFlag(uint32 flag) {
        m_bitsFlag = static_cast<uint16>(m_bitsFlag & ~flag);
    }
    uint32 GetFlags() { return m_bitsFlag; }
    void SetFlags(uint32 flags) {
        m_bitsFlag = static_cast<uint16>(flags);
    }
    bool IsFlagSet(uint32 flag) { return (m_bitsFlag & flag) != 0; }
    CAnimBlendHierarchy* GetAnimHierarchy() {
        return m_pAnimBlendHierarchy;
    }
    CAnimBlendSequence* GetSequence(int32 index) {
        return m_pAnimBlendSequences[index];
    }
    int32 GetNumNodes() const { return m_iNumAnimBlendNodes; }
    // INFERENSI: hierarchy hash key (dereferences hierarchy).
    uint32 GetAnimHashKey() { return m_pAnimBlendHierarchy->GetHashKey(); }
    int32 GetAnimId() { return m_animId; }
    int32 GetAnimGrp() { return m_animGrp; }
    // BELUM TERBUKTI body; hierarchy presence is the guess.
    bool IsValid() { return m_pAnimBlendHierarchy != nullptr; }
    void SetAnimId(int32 animId) {
        m_animId = static_cast<int16>(animId);
    }
    void SetAnimGrp(int32 animGrp) {
        m_animGrp = static_cast<int16>(animGrp);
    }

    int16 m_iNumAnimBlendNodes; // 0x08 (default ctor leaves it
                                // uninitialised: quirk, TERAMATI)
    int16 m_animId;             // 0x0A
    int16 m_animGrp;            // 0x0C
    uint16 m_bitsFlag;          // 0x0E
    CAnimBlendSequence** m_pAnimBlendSequences; // 0x10
    CAnimBlendHierarchy* m_pAnimBlendHierarchy; // 0x18
};
VALIDATE_SIZE(CAnimBlendStaticAssociation, 0x20);
// offsetof on a polymorphic type is conditionally supported;
// the offsets are the DWARF ones and are checked here anyway.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAnimBlendStaticAssociation, m_iNumAnimBlendNodes, 0x8);
VALIDATE_OFFSET(CAnimBlendStaticAssociation, m_animId, 0xA);
VALIDATE_OFFSET(CAnimBlendStaticAssociation, m_animGrp, 0xC);
VALIDATE_OFFSET(CAnimBlendStaticAssociation, m_bitsFlag, 0xE);
VALIDATE_OFFSET(CAnimBlendStaticAssociation, m_pAnimBlendSequences, 0x10);
VALIDATE_OFFSET(CAnimBlendStaticAssociation, m_pAnimBlendHierarchy, 0x18);
#pragma GCC diagnostic pop

// CAnimBlendAssociation — size 0x60. All 28 ledger symbols
// (C1/C2 and D1/D2 share bodies) reimplemented in the .cpp.
// CheckValidity is declared in DWARF but has no symbol and its
// inline body was not recovered; declared only, not defined
// (BELUM TERBUKTI), same treatment as
// CAnimBlendClumpData::SetExtract3dVelocity.
class CAnimBlendAssociation {
public:
    virtual ~CAnimBlendAssociation(); // 0x461E30 / D0 0x461EBC

    CAnimBlendAssociation(); // 0x46196C
    CAnimBlendAssociation(RpClump* clump,
                          CAnimBlendHierarchy* hierarchy); // 0x4619A8
    CAnimBlendAssociation(CAnimBlendAssociation& other);    // 0x461B48
    CAnimBlendAssociation(CAnimBlendStaticAssociation& other);
    // 0x461CE0

    void CheckValidity(); // DWARF decl only, no symbol (see above)
    void Init(RpClump* clump, CAnimBlendHierarchy* hierarchy);
    // 0x4619E8
    void Init(CAnimBlendAssociation& other);           // 0x461BB4
    void Init(CAnimBlendStaticAssociation& other);     // 0x461D4C
    void AllocateAnimBlendNodeArray(int32 numNodes);   // 0x461F34
    void FreeAnimBlendNodeArray();                     // 0x461EAC
    void ReferenceAnimBlock();                         // 0x461CA4
    void SetCurrentTime(float time);                   // 0x461FAC
    void SyncAnimation(CAnimBlendAssociation* other);  // 0x462090
    CAnimBlendNode* GetNode(int32 index);              // 0x4620B0
    void Start(float time);                            // 0x4620C0
    void SetBlend(float blendAmount, float blendDelta); // 0x4620E4
    void SetBlendTo(float blendAmount, float blendDelta);
    // 0x4620D0: m_fBlendDelta = (blendAmount - m_fBlendAmount)
    // * blendDelta (parameter names INFERENSI)
    bool UpdateBlend(float delta);                     // 0x46455C
    bool UpdateTime(float a, float b); // 0x4644A4, args unused
    void UpdateTimeStep(float a, float b);             // 0x464478
    void SetFinishCallback(CAnimBlendAssocationCallback callback,
                           void* data); // 0x4620FC
    void SetDeleteCallback(CAnimBlendAssocationCallback callback,
                           void* data); // 0x4620EC

    // Header-inline in the original (INFERENSI bodies).
    void SetFlag(uint32 flag) {
        m_bitsFlag = static_cast<uint16>(m_bitsFlag | flag);
    }
    void ClearFlag(uint32 flag) {
        m_bitsFlag = static_cast<uint16>(m_bitsFlag & ~flag);
    }
    uint32 GetFlags() { return m_bitsFlag; }
    void SetFlags(uint32 flags) {
        m_bitsFlag = static_cast<uint16>(flags);
    }
    bool IsFlagSet(uint32 flag) { return (m_bitsFlag & flag) != 0; }
    void SetBlendAmount(float blendAmount) {
        m_fBlendAmount = blendAmount;
    }
    float GetBlendAmount() const { return m_fBlendAmount; }
    void SetBlendDelta(float blendDelta) { m_fBlendDelta = blendDelta; }
    float GetBlendDelta() const { return m_fBlendDelta; }
    void SetSpeed(float speed) { m_fSpeed = speed; }
    float GetSpeed() const { return m_fSpeed; }
    float GetTimeStep() const { return m_fTimeStep; }
    float GetCurrentTime() { return m_fCurrentTime; }
    // INFERENSI: hierarchy total time (dereferences hierarchy).
    float GetTotalTime() { return m_pAnimBlendHierarchy->GetTotalTime(); }
    CAnimBlendHierarchy* GetAnimHierarchy() {
        return m_pAnimBlendHierarchy;
    }
    int32 GetNumNodes() const { return m_iNumAnimBlendNodes; }
    ListLink* GetList() { return &m_list; }
    // INFERENSI: hierarchy hash key (dereferences hierarchy).
    uint32 GetAnimHashKey() { return m_pAnimBlendHierarchy->GetHashKey(); }
    int32 GetAnimId() { return m_animId; }
    int32 GetAnimGrp() { return m_animGrp; }
    void SetAnimId(int32 animId) {
        m_animId = static_cast<int16>(animId);
    }
    void SetAnimGrp(int32 animGrp) {
        m_animGrp = static_cast<int16>(animGrp);
    }

    ListLink m_list;            // 0x08
    int16 m_iNumAnimBlendNodes; // 0x18 (default ctor leaves it
                                // uninitialised: quirk, TERAMATI)
    int16 m_animGrp;            // 0x1A
    uint32 pad0;                // 0x1C (untouched by ctors)
    CAnimBlendNode* m_pAnimBlendNodes;          // 0x20
    CAnimBlendHierarchy* m_pAnimBlendHierarchy; // 0x28
    float m_fBlendAmount;       // 0x30
    float m_fBlendDelta;        // 0x34
    float m_fCurrentTime;       // 0x38
    float m_fSpeed;             // 0x3C
    float m_fTimeStep;          // 0x40
    int16 m_animId;             // 0x44
    uint16 m_bitsFlag;          // 0x46
    AnimBlendCallbackType m_cbType; // 0x48
    uint32 pad1;                // 0x4C (untouched by ctors)
    CAnimBlendAssocationCallback m_cb; // 0x50 (default/clump ctors
                                       // leave it uninitialised)
    void* m_pCBData;                  // 0x58 (ditto)
};
VALIDATE_SIZE(CAnimBlendAssociation, 0x60);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAnimBlendAssociation, m_list, 0x8);
VALIDATE_OFFSET(CAnimBlendAssociation, m_iNumAnimBlendNodes, 0x18);
VALIDATE_OFFSET(CAnimBlendAssociation, m_animGrp, 0x1A);
VALIDATE_OFFSET(CAnimBlendAssociation, m_pAnimBlendNodes, 0x20);
VALIDATE_OFFSET(CAnimBlendAssociation, m_pAnimBlendHierarchy, 0x28);
VALIDATE_OFFSET(CAnimBlendAssociation, m_fBlendAmount, 0x30);
VALIDATE_OFFSET(CAnimBlendAssociation, m_fBlendDelta, 0x34);
VALIDATE_OFFSET(CAnimBlendAssociation, m_fCurrentTime, 0x38);
VALIDATE_OFFSET(CAnimBlendAssociation, m_fSpeed, 0x3C);
VALIDATE_OFFSET(CAnimBlendAssociation, m_fTimeStep, 0x40);
VALIDATE_OFFSET(CAnimBlendAssociation, m_animId, 0x44);
VALIDATE_OFFSET(CAnimBlendAssociation, m_bitsFlag, 0x46);
VALIDATE_OFFSET(CAnimBlendAssociation, m_cbType, 0x48);
VALIDATE_OFFSET(CAnimBlendAssociation, m_cb, 0x50);
VALIDATE_OFFSET(CAnimBlendAssociation, m_pCBData, 0x58);
#pragma GCC diagnostic pop
