#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// Keyframe structs — Animation/AnimBlendKeyFrame.h in the original.
// Layouts from DWARF in the target build (AnimBlendKeyFrame.h:21/29/
// 40/48, Collision/CompressedFloat.h:24/28/33, Maths/Quaternion.h:22).
// Only what CAnimBlendSequence touches.
struct QuaternionData {
    float v[4]; // x, y, z, w (order TERAMATI in Uncompress/Compress)
};
VALIDATE_SIZE(QuaternionData, 0x10);

struct CompressedQuat {
    int16 x, y, z, w; // member names INFERENSI; int16[4] TERAMATI
};
VALIDATE_SIZE(CompressedQuat, 0x8);

using CompressedFloat = int16; // DWARF typedef to int16

struct CompressedVector {
    int16 x, y, z; // member names INFERENSI; int16[3] TERAMATI
};
VALIDATE_SIZE(CompressedVector, 0x6);

struct CAnimBlendKeyFrame {
    QuaternionData m_quatRotation; // 0x00
    float m_fDeltaTime;            // 0x10
    CVector m_vecTranslation;      // 0x14
};
VALIDATE_SIZE(CAnimBlendKeyFrame, 0x20);
VALIDATE_OFFSET(CAnimBlendKeyFrame, m_fDeltaTime, 0x10);
VALIDATE_OFFSET(CAnimBlendKeyFrame, m_vecTranslation, 0x14);

struct CAnimBlendKeyFrameNoTrans {
    QuaternionData m_quatRotation; // 0x00
    float m_fDeltaTime;            // 0x10
};
VALIDATE_SIZE(CAnimBlendKeyFrameNoTrans, 0x14);
VALIDATE_OFFSET(CAnimBlendKeyFrameNoTrans, m_fDeltaTime, 0x10);

struct CCompressedAnimBlendKeyFrame {
    CompressedQuat m_quatRotation;    // 0x00
    CompressedFloat m_fDeltaTime;     // 0x08
    CompressedVector m_vecTranslation; // 0x0A
};
VALIDATE_SIZE(CCompressedAnimBlendKeyFrame, 0x10);
VALIDATE_OFFSET(CCompressedAnimBlendKeyFrame, m_fDeltaTime, 0x8);
VALIDATE_OFFSET(CCompressedAnimBlendKeyFrame, m_vecTranslation, 0xA);

struct CCompressedAnimBlendKeyFrameNoTrans {
    CompressedQuat m_quatRotation; // 0x00
    CompressedFloat m_fDeltaTime;  // 0x08
};
VALIDATE_SIZE(CCompressedAnimBlendKeyFrameNoTrans, 0xA);
VALIDATE_OFFSET(CCompressedAnimBlendKeyFrameNoTrans, m_fDeltaTime, 0x8);

// External dependency, not yet reversed in this repo: CMemoryMgr
// (RwStuff/MemoryMgr.cpp). Declared here only so this class links;
// move to its own header when that class is reversed.
//   Malloc     _ZN10CMemoryMgr6MallocEm    @ 0x6F7A68
//   Free       _ZN10CMemoryMgr4FreeEPv      @ 0x6F7A64
//   MoveMemory _ZN10CMemoryMgr10MoveMemoryEPv @ 0x6F7C90
class CMemoryMgr {
public:
    static void* Malloc(unsigned long size);
    static void Free(void* ptr);
    static void* MoveMemory(void* ptr);
};

// CAnimBlendSequence — Animation/AnimBlendSequence.cpp in the
// original (DWARF decl AnimBlendSequence.h:30, size 0x10). All 14
// ledger symbols reimplemented in AnimBlendSequence.cpp from the
// arm64 disassembly at 0x463E30..0x464478. Status: reversed, NOT
// yet verified on device (see ledger).
//
// The header-only inline accessors declared in DWARF (SetFlag,
// ClearFlag, IsFlagSet, GetNameHashKey, HasBoneTag, GetBoneTag,
// GetNumKeyFrames, GetKeyFrame, GetCompressedKeyFrame) have no
// symbols in the binary and are not reimplemented here.
//
// m_bitsFlag bits (TERAMATI usage; names INFERENSI):
//   0x01 set by every SetNumFrames call (meaning not proven)
//   0x02 keyframes carry translation (32/16-byte frames vs 20/10)
//   0x04 keyframes are compressed
//   0x08 m_pKeyFrames is externally owned: dtor/Uncompress/
//        Compress/MoveMemory must not free or move it
//   0x10 m_boneTag is valid (SetBoneTag with tag != -1)
class CAnimBlendSequence {
public:
    CAnimBlendSequence();
    ~CAnimBlendSequence();

    uint32 GetDataSize(bool compressed);
    void SetName(const char* name);
    void SetNumFrames(int32 numFrames, bool hasTranslation,
                      bool compressed, uint8* keyFrames);
    void SetBoneTag(int32 boneTag);
    void RemoveQuaternionFlips();
    void Uncompress(uint8* keyFrames);
    void RemoveUncompressedData(uint8* keyFrames);
    void CompressKeyframes(uint8* keyFrames);
    void Print();
    bool MoveMemory();

protected:
    friend struct CAnimBlendSequenceLayout; // offsetof checks below
    union {
        uint32 m_nameHashKey; // 0x00
        int16 m_boneTag;      // 0x00
    };
    uint16 m_bitsFlag;      // 0x04
    int16 m_iNumKeyFrames;  // 0x06
    uint8* m_pKeyFrames;    // 0x08

};

VALIDATE_SIZE(CAnimBlendSequence, 0x10);

// VALIDATE_OFFSET equivalents via a friend, because the members
// are protected (offsetof access check).
struct CAnimBlendSequenceLayout {
    static_assert(offsetof(CAnimBlendSequence, m_nameHashKey) == 0x0);
    static_assert(offsetof(CAnimBlendSequence, m_boneTag) == 0x0);
    static_assert(offsetof(CAnimBlendSequence, m_bitsFlag) == 0x4);
    static_assert(offsetof(CAnimBlendSequence, m_iNumKeyFrames) == 0x6);
    static_assert(offsetof(CAnimBlendSequence, m_pKeyFrames) == 0x8);
};
