#pragma once

#include "../../core/Types.h"
#include "../Maths/Quaternion.h" // RwV3d
#include "AnimBlendSequence.h"

// Animation/AnimBlendHierarchy.h + AnimBlendClumpData.h in the
// original. Layouts from DWARF in the target build; bodies in
// AnimBlendHierarchy.cpp from the arm64 disassembly at
// 0x46210C..0x462D6C. Status: reversed, NOT yet verified on device
// (see ledger).

struct RwFrame; // RenderWare, incomplete here
struct RpHAnimBlendInterpFrame;

template <typename T>
class CLink; // Core/List.h in the original; only pointed to here

// DWARF List.h: struct ListLink, size 0x10.
struct ListLink {
    ListLink* pNext = nullptr; // 0x00
    ListLink* pPrev = nullptr; // 0x08
};
VALIDATE_SIZE(ListLink, 0x10);
VALIDATE_OFFSET(ListLink, pNext, 0x0);
VALIDATE_OFFSET(ListLink, pPrev, 0x8);

// DWARF AnimBlendClumpData.h: struct AnimBlendFrameData, size 0x20.
struct AnimBlendFrameData {
    int8 Flags = 0; // 0x00
    uint8 pad0[3];
    union { // 0x04
        RwV3d posn;
        RwV3d bonePosition;
    };
    union { // 0x10
        RwFrame* pFrame;
        RpHAnimBlendInterpFrame* pStdKeyFrame;
    };
    int32 boneTag = 0; // 0x18
    uint32 pad1 = 0;   // 0x1C
};
VALIDATE_SIZE(AnimBlendFrameData, 0x20);
VALIDATE_OFFSET(AnimBlendFrameData, Flags, 0x0);
VALIDATE_OFFSET(AnimBlendFrameData, posn, 0x4);
VALIDATE_OFFSET(AnimBlendFrameData, pFrame, 0x10);
VALIDATE_OFFSET(AnimBlendFrameData, boneTag, 0x18);

using AnimBlendFrameCallback = void (*)(AnimBlendFrameData*, void*);

// CAnimBlendClumpData — DWARF decl AnimBlendClumpData.h, size 0x28.
// 6 ledger symbols (ctor/dtor/SetNumberOfBones/ForAllFrames/
// LoadFramesIntoSPR/ForAllFramesInSPR); the rest are header-inline
// in the original (no symbols) and defined inline here.
// SetExtract3dVelocity(bool) is declared in DWARF but its inline
// body was not recovered; not reimplemented (BELUM TERBUKTI).
class CAnimBlendClumpData {
public:
    CAnimBlendClumpData();
    ~CAnimBlendClumpData();

    void SetNumberOfBones(int32 numBones);
    void ForAllFrames(AnimBlendFrameCallback callback, void* data);
    void LoadFramesIntoSPR(); // empty in the original
    void ForAllFramesInSPR(AnimBlendFrameCallback callback, void* data,
                           uint32 flags); // empty in the original

    // Header-inline in the original (INFERENSI bodies).
    int32 GetNumberOfBones() { return m_numBones; }
    void SetNumberOfFrames(int32 numFrames) { SetNumberOfBones(numFrames); }
    int32 GetNumberOfFrames() { return m_numFrames; }
    AnimBlendFrameData* GetFrameDataArray() { return m_pFrameDataArray; }
    void SetVelocityPtr(float* velocity) { m_pExtractedVelocity = velocity; }
    float* GetVelocityPtr() { return m_pExtractedVelocity; }
    ListLink* GetList() { return &m_list; }

protected:
    friend struct CAnimBlendClumpDataLayout; // offsetof checks below
    ListLink m_list; // 0x00
    union {          // 0x10
        int32 m_numFrames;
        int32 m_numBones;
    };
    uint32 pad0;                        // 0x14
    float* m_pExtractedVelocity;        // 0x18
    AnimBlendFrameData* m_pFrameDataArray; // 0x20
};
VALIDATE_SIZE(CAnimBlendClumpData, 0x28);

// VALIDATE_OFFSET equivalents via a friend (members are protected).
struct CAnimBlendClumpDataLayout {
    static_assert(offsetof(CAnimBlendClumpData, m_list) == 0x0);
    static_assert(offsetof(CAnimBlendClumpData, m_numBones) == 0x10);
    static_assert(offsetof(CAnimBlendClumpData, m_pExtractedVelocity) == 0x18);
    static_assert(offsetof(CAnimBlendClumpData, m_pFrameDataArray) == 0x20);
};

// CAnimBlendHierarchy — DWARF decl AnimBlendHierarchy.h:13, size
// 0x28. 16 ledger symbols; accessors below are header-inline in the
// original (no symbols) and defined inline here.
//
// Keyframe storage model (TERAMATI): when sequence[0] has flag 0x8,
// all sequences' keyframes live in one block owned by the hierarchy
// (sequence[0].m_pKeyFrames is its base); only sequence[0] is ever
// checked for this. AllocSequenceBlock/Uncompress/CompressKeyframes/
// RemoveUncompressedData (re)build that block.
class CAnimBlendHierarchy {
public:
    CAnimBlendHierarchy();
    ~CAnimBlendHierarchy();

    void Shutdown();
    void SetName(const char* name);
    void RemoveAnimSequences();
    CAnimBlendSequence* FindSequence(char* name);
    void CalcTotalTime();
    void CalcTotalTimeCompressed();
    void RemoveQuaternionFlips();
    void Uncompress();
    void CompressKeyframes();
    void RemoveUncompressedData();
    bool MoveMemory();
    void Print();

    // Header-inline in the original (INFERENSI bodies).
    uint32 GetHashKey() { return m_hashKey; }
    void SetAnimBlock(int32 animBlock) { m_animBlock = animBlock; }
    int32 GetAnimBlock() const { return m_animBlock; }
    void SetNumSequences(int32 numSequences) {
        m_NumSequences = static_cast<int16>(numSequences);
    }
    void SetAnimSequences(CAnimBlendSequence* sequences) {
        m_pSequences = sequences;
    }
    int32 GetNumSequences() { return m_NumSequences; }
    CAnimBlendSequence* GetAnimSequences() { return m_pSequences; }
    CAnimBlendSequence* GetAnimSequence(int32 index) {
        return &m_pSequences[index];
    }
    float GetTotalTime() const { return m_fTotalTime; }
    void SetCompressed(bool compressed) { m_bIsCompressed = compressed; }
    bool IsUncompressed() { return !m_bIsCompressed; }
    void SetRunCompressed(bool runCompressed) {
        m_bRunCompressed = runCompressed;
    }
    bool IsRunningCompressed() { return m_bRunCompressed; }
    void SetLinkPtr(CLink<CAnimBlendHierarchy*>* link) { m_pLink = link; }
    CLink<CAnimBlendHierarchy*>* GetLinkPtr() { return m_pLink; }

protected:
    friend struct CAnimBlendHierarchyLayout; // offsetof checks below
    uint8* GetSequenceBlock();
    uint8* AllocSequenceBlock(bool compressed);

    uint32 m_hashKey;                 // 0x00 (ctor leaves uninitialised)
    uint32 pad0;                      // 0x04
    CAnimBlendSequence* m_pSequences; // 0x08
    int16 m_NumSequences;             // 0x10
    bool m_bIsCompressed;             // 0x12
    bool m_bRunCompressed;            // 0x13
    int32 m_animBlock;                // 0x14
    float m_fTotalTime;               // 0x18
    uint32 pad1;                      // 0x1C
    CLink<CAnimBlendHierarchy*>* m_pLink; // 0x20
};
VALIDATE_SIZE(CAnimBlendHierarchy, 0x28);

// VALIDATE_OFFSET equivalents via a friend (members are protected).
struct CAnimBlendHierarchyLayout {
    static_assert(offsetof(CAnimBlendHierarchy, m_hashKey) == 0x0);
    static_assert(offsetof(CAnimBlendHierarchy, m_pSequences) == 0x8);
    static_assert(offsetof(CAnimBlendHierarchy, m_NumSequences) == 0x10);
    static_assert(offsetof(CAnimBlendHierarchy, m_bIsCompressed) == 0x12);
    static_assert(offsetof(CAnimBlendHierarchy, m_bRunCompressed) == 0x13);
    static_assert(offsetof(CAnimBlendHierarchy, m_animBlock) == 0x14);
    static_assert(offsetof(CAnimBlendHierarchy, m_fTotalTime) == 0x18);
    static_assert(offsetof(CAnimBlendHierarchy, m_pLink) == 0x20);
};
