#include "AnimBlendHierarchy.h"

#include "../Core/KeyGen.h"

// Reimplemented from the arm64 disassembly of the locked target
// (0x46210C..0x462D6C). External calls, all via PLT in the original:
//   CKeyGen::GetUppercaseKey @ 0x4D7280 (already reversed, reused)
//   CMemoryMgr::Malloc @ 0x6F7A68, ::Free @ 0x6F7A64,
//   ::MoveMemory @ 0x6F7C90 (declared in AnimBlendSequence.h)
//   CMemoryMgr::MallocAlign @ 0x6F7C50, ::FreeAlign @ 0x6F7C88,
//   CAnimManager::RemoveFromUncompressedCache @ 0x4668AC,
//   CAnimManager::UncompressAnimation @ 0x466740
// The last four classes/methods are not yet reversed in this repo;
// they are declared with asm labels so the mangled names match the
// binary without redefining CMemoryMgr (AnimBlendSequence.h) or
// pre-empting a future CAnimManager header.
extern "C" {
void* CMemoryMgr_MallocAlign(unsigned long size, unsigned long align)
    asm("_ZN10CMemoryMgr11MallocAlignEmm");
void CMemoryMgr_FreeAlign(void* ptr) asm("_ZN10CMemoryMgr9FreeAlignEPv");
void CAnimManager_RemoveFromUncompressedCache(CAnimBlendHierarchy* hier)
    asm("_ZN12CAnimManager27RemoveFromUncompressedCacheEP19CAnimBlendHierarchy");
void CAnimManager_UncompressAnimation(CAnimBlendHierarchy* hier)
    asm("_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy");
}

namespace {
// CAnimBlendSequence members are protected in its header; the
// original accesses them directly (same subsystem). Layout TERAMATI
// from DWARF: hashKey u32@0, bitsFlag u16@4, numKeyFrames i16@6,
// pKeyFrames u8*@8, size 0x10.
uint32& SeqHashKey(CAnimBlendSequence* s) {
    return *reinterpret_cast<uint32*>(s);
}
uint16 SeqFlags(CAnimBlendSequence* s) {
    return *reinterpret_cast<uint16*>(reinterpret_cast<uint8*>(s) + 4);
}
int16 SeqNumKeyFrames(CAnimBlendSequence* s) {
    return *reinterpret_cast<int16*>(reinterpret_cast<uint8*>(s) + 6);
}
uint8*& SeqKeyFrames(CAnimBlendSequence* s) {
    return *reinterpret_cast<uint8**>(reinterpret_cast<uint8*>(s) + 8);
}

// Shared body of ~CAnimBlendHierarchy / RemoveAnimSequences /
// Shutdown (identical in the original). Quirk: only sequence[0]'s
// flag 0x8 decides whether a shared keyframe block is freed.
void RemoveSequences(CAnimBlendHierarchy* self,
                     CAnimBlendSequence*& sequences, int16& numSequences,
                     float& totalTime) {
    uint8* block = nullptr;
    if (sequences && (SeqFlags(sequences) & 0x8))
        block = SeqKeyFrames(sequences);
    CAnimManager_RemoveFromUncompressedCache(self);
    delete[] sequences;
    sequences = nullptr;
    numSequences = 0;
    totalTime = 0.0f;
    if (block)
        CMemoryMgr::Free(block);
}
} // namespace

// --- CAnimBlendClumpData ---

// 0x46210C. Zeroes list, count, velocity and frame array
// (pad at 0x14 untouched).
CAnimBlendClumpData::CAnimBlendClumpData()
    : m_list(), m_numBones(0), m_pExtractedVelocity(nullptr),
      m_pFrameDataArray(nullptr) {}

// 0x46211C. Unlinks from the intrusive list, frees the frame array
// with FreeAlign (not Free). m_pExtractedVelocity is not freed.
CAnimBlendClumpData::~CAnimBlendClumpData() {
    if (m_list.pPrev)
        m_list.pPrev->pNext = m_list.pNext;
    if (m_list.pNext)
        m_list.pNext->pPrev = m_list.pPrev;
    m_list.pNext = nullptr;
    m_list.pPrev = nullptr;
    if (m_pFrameDataArray)
        CMemoryMgr_FreeAlign(m_pFrameDataArray);
}

// 0x462154. Frame array is 64-byte aligned, size rounded up to a
// multiple of 64. Quirk: the byte count is computed in 32 bits
// (numBones << 5) before sign-extension, so huge/negative counts
// wrap exactly as in the original.
void CAnimBlendClumpData::SetNumberOfBones(int32 numBones) {
    if (m_pFrameDataArray)
        CMemoryMgr_FreeAlign(m_pFrameDataArray);
    const int64 bytes =
        static_cast<int64>(static_cast<int32>(
            static_cast<uint32>(numBones) << 5));
    m_pFrameDataArray = static_cast<AnimBlendFrameData*>(
        CMemoryMgr_MallocAlign(
            static_cast<unsigned long>((bytes + 0x3f) & ~int64(0x3f)),
            0x40));
    m_numBones = numBones;
}

// 0x46219C
void CAnimBlendClumpData::ForAllFrames(AnimBlendFrameCallback callback,
                                       void* data) {
    for (int32 i = 0; i < m_numBones; ++i)
        callback(&m_pFrameDataArray[i], data);
}

// 0x462208 / 0x46220C. Empty in the original (single ret); the SPR
// path does not exist in this build.
void CAnimBlendClumpData::LoadFramesIntoSPR() {}
void CAnimBlendClumpData::ForAllFramesInSPR(AnimBlendFrameCallback,
                                            void*, uint32) {}

// --- CAnimBlendHierarchy ---

// 0x462210. Quirk: m_hashKey is left uninitialised.
CAnimBlendHierarchy::CAnimBlendHierarchy()
    : m_pSequences(nullptr), m_NumSequences(0), m_bIsCompressed(false),
      m_bRunCompressed(false), m_animBlock(-1), m_fTotalTime(0.0f),
      m_pLink(nullptr) {}

// 0x462228
CAnimBlendHierarchy::~CAnimBlendHierarchy() {
    RemoveSequences(this, m_pSequences, m_NumSequences, m_fTotalTime);
}

// 0x4622D4. Byte-identical to the destructor body.
void CAnimBlendHierarchy::RemoveAnimSequences() {
    RemoveSequences(this, m_pSequences, m_NumSequences, m_fTotalTime);
}

// 0x462380. As RemoveAnimSequences, plus m_bIsCompressed = false
// (after the block free). m_bRunCompressed/m_animBlock/m_hashKey
// are not reset.
void CAnimBlendHierarchy::Shutdown() {
    RemoveSequences(this, m_pSequences, m_NumSequences, m_fTotalTime);
    m_bIsCompressed = false;
}

// 0x462420. Linear scan by uppercase hash key; nullptr if absent.
// Quirk: m_pSequences is dereferenced without a null check when
// m_NumSequences >= 1.
CAnimBlendSequence* CAnimBlendHierarchy::FindSequence(char* name) {
    const uint32 hashKey = CKeyGen::GetUppercaseKey(name);
    for (int32 i = 0; i < m_NumSequences; ++i)
        if (SeqHashKey(&m_pSequences[i]) == hashKey)
            return &m_pSequences[i];
    return nullptr;
}

// 0x46247C
void CAnimBlendHierarchy::SetName(const char* name) {
    m_hashKey = CKeyGen::GetUppercaseKey(name);
}

// 0x4624A4. m_fTotalTime becomes the largest last-frame time over
// all sequences, then each sequence's absolute frame times are
// converted in place to per-frame deltas (backwards). Frame stride
// 0x20 with translation (flag 0x2), else 0x14; delta time at +0x10.
// Quirk: a sequence with 0 keyframes reads the float before its
// keyframe buffer, as in the original.
void CAnimBlendHierarchy::CalcTotalTime() {
    m_fTotalTime = 0.0f;
    for (int32 i = 0; i < m_NumSequences; ++i) {
        CAnimBlendSequence* seq = &m_pSequences[i];
        const int32 stride = (SeqFlags(seq) & 0x2) ? 0x20 : 0x14;
        uint8* frames = SeqKeyFrames(seq);
        const int32 numFrames = SeqNumKeyFrames(seq);
        auto delta = [&](int32 j) -> float& {
            return *reinterpret_cast<float*>(frames + j * stride + 0x10);
        };
        if (delta(numFrames - 1) > m_fTotalTime)
            m_fTotalTime = delta(numFrames - 1);
        for (int32 j = numFrames - 1; j >= 1; --j)
            delta(j) -= delta(j - 1);
    }
}

// 0x46259C. Compressed twin of CalcTotalTime: stride 0x10/0xA,
// int16 delta time at +0x8 in 1/60s ticks (scale float at
// 0x73EAFc in .rodata, TERAMATI 0x3C888889). Delta conversion wraps
// in int16, as in the original.
void CAnimBlendHierarchy::CalcTotalTimeCompressed() {
    m_fTotalTime = 0.0f;
    for (int32 i = 0; i < m_NumSequences; ++i) {
        CAnimBlendSequence* seq = &m_pSequences[i];
        const int32 stride = (SeqFlags(seq) & 0x2) ? 0x10 : 0xA;
        uint8* frames = SeqKeyFrames(seq);
        const int32 numFrames = SeqNumKeyFrames(seq);
        auto delta = [&](int32 j) -> int16& {
            return *reinterpret_cast<int16*>(frames + j * stride + 0x8);
        };
        const float lastTime = delta(numFrames - 1) * (1.0f / 60.0f);
        if (lastTime > m_fTotalTime)
            m_fTotalTime = lastTime;
        for (int32 j = numFrames - 1; j >= 1; --j)
            delta(j) = static_cast<int16>(delta(j) - delta(j - 1));
    }
}

// 0x4626A8
void CAnimBlendHierarchy::RemoveQuaternionFlips() {
    for (int32 i = 0; i < m_NumSequences; ++i)
        m_pSequences[i].RemoveQuaternionFlips();
}

// 0x462700. Allocates one block sized for every sequence's
// keyframes (uint32 sum, wraps as in the original); Malloc(0) when
// there are no sequences.
uint8* CAnimBlendHierarchy::AllocSequenceBlock(bool compressed) {
    uint32 size = 0;
    for (int32 i = 0; i < m_NumSequences; ++i)
        size += m_pSequences[i].GetDataSize(compressed);
    return static_cast<uint8*>(CMemoryMgr::Malloc(size));
}

// 0x46277C. Quirk: m_pSequences is dereferenced without a null
// check; returns nullptr unless sequence[0] has flag 0x8.
uint8* CAnimBlendHierarchy::GetSequenceBlock() {
    if (SeqFlags(m_pSequences) & 0x8)
        return SeqKeyFrames(m_pSequences);
    return nullptr;
}

namespace {
// Shared body of Uncompress / CompressKeyframes /
// RemoveUncompressedData: allocate a fresh block, convert each
// sequence into its slice (size recomputed after conversion), then
// free the old block. Quirk: sequence[0] is dereferenced for the
// old block even when m_NumSequences < 1.
void RebuildBlock(CAnimBlendHierarchy* self,
                  CAnimBlendSequence* sequences, int16& numSequences,
                  bool compressed,
                  void (CAnimBlendSequence::*convert)(uint8*),
                  uint8* (CAnimBlendHierarchy::*alloc)(bool)) {
    uint8* block = (self->*alloc)(compressed);
    uint8* oldBlock =
        (SeqFlags(sequences) & 0x8) ? SeqKeyFrames(sequences) : nullptr;
    uint8* ptr = block;
    for (int32 i = 0; i < numSequences; ++i) {
        (sequences[i].*convert)(ptr);
        ptr += sequences[i].GetDataSize(compressed);
    }
    if (oldBlock)
        CMemoryMgr::Free(oldBlock);
}
} // namespace

// 0x462798. After rebuilding uncompressed, m_bIsCompressed = false;
// if m_fTotalTime was 0 (never calculated), quaternion flips are
// removed and the total time is calculated now.
void CAnimBlendHierarchy::Uncompress() {
    RebuildBlock(this, m_pSequences, m_NumSequences, false,
                 &CAnimBlendSequence::Uncompress,
                 &CAnimBlendHierarchy::AllocSequenceBlock);
    m_bIsCompressed = false;
    if (m_fTotalTime == 0.0f) {
        RemoveQuaternionFlips();
        CalcTotalTime();
    }
}

// 0x4629E8. Quirk: unlike RemoveUncompressedData, this does not
// set m_bIsCompressed.
void CAnimBlendHierarchy::CompressKeyframes() {
    RebuildBlock(this, m_pSequences, m_NumSequences, true,
                 &CAnimBlendSequence::CompressKeyframes,
                 &CAnimBlendHierarchy::AllocSequenceBlock);
}

// 0x462B0C
void CAnimBlendHierarchy::RemoveUncompressedData() {
    RebuildBlock(this, m_pSequences, m_NumSequences, true,
                 &CAnimBlendSequence::RemoveUncompressedData,
                 &CAnimBlendHierarchy::AllocSequenceBlock);
    m_bIsCompressed = true;
}

// 0x462C28. With a shared block (sequence[0] flag 0x8): move the
// block once and shift every sequence's keyframe pointer by the
// same delta (quirk: including sequences without flag 0x8); false
// if there is no block or it did not move. Without a block: OR of
// each sequence's own MoveMemory (no short-circuit). False when
// there are no sequences at all.
bool CAnimBlendHierarchy::MoveMemory() {
    if (!m_pSequences)
        return false;
    if (SeqFlags(m_pSequences) & 0x8) {
        uint8* block = SeqKeyFrames(m_pSequences);
        if (!block)
            return false;
        uint8* moved =
            static_cast<uint8*>(CMemoryMgr::MoveMemory(block));
        if (moved == block)
            return false;
        const int64 delta = moved - block;
        for (int32 i = 0; i < m_NumSequences; ++i)
            SeqKeyFrames(&m_pSequences[i]) += delta;
        return true;
    }
    bool moved = false;
    for (int32 i = 0; i < m_NumSequences; ++i)
        moved = m_pSequences[i].MoveMemory() || moved;
    return moved;
}

// 0x462D10
void CAnimBlendHierarchy::Print() {
    CAnimManager_UncompressAnimation(this);
    for (int32 i = 0; i < m_NumSequences; ++i)
        m_pSequences[i].Print();
}
