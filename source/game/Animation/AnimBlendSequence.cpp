#include "AnimBlendSequence.h"

#include "../Core/KeyGen.h"

// Reimplemented from the arm64 disassembly of the locked target
// (0x463E30..0x464478). External calls, all via PLT in the original:
//   CKeyGen::GetUppercaseKey @ 0x4D7280 (already reversed, reused)
//   CMemoryMgr::Malloc @ 0x6F7A68, ::Free @ 0x6F7A64,
//   ::MoveMemory @ 0x6F7C90 (declared in the header, not yet reversed)

namespace {
// fcvtzs + strh in the original: truncate toward zero with int32
// saturation (NaN -> 0), then keep the low 16 bits.
int16 TruncToInt16(float v) {
    if (!(v == v))
        return 0;
    if (v > 2147483647.0f)
        v = 2147483647.0f;
    if (v < -2147483648.0f)
        v = -2147483648.0f;
    return static_cast<int16>(
        static_cast<uint16>(static_cast<uint32>(static_cast<int32>(v))));
}
} // namespace

// 0x463E30. Quirk: only the low half of the union is written
// (m_boneTag = -1); the high half of m_nameHashKey is left
// uninitialised.
CAnimBlendSequence::CAnimBlendSequence()
    : m_bitsFlag(0), m_iNumKeyFrames(0), m_pKeyFrames(nullptr) {
    m_boneTag = -1;
}

// 0x463E44
CAnimBlendSequence::~CAnimBlendSequence() {
    if (!(m_bitsFlag & 0x8) && m_pKeyFrames)
        CMemoryMgr::Free(m_pKeyFrames);
}

// 0x463E5C
void CAnimBlendSequence::SetName(const char* name) {
    m_nameHashKey = CKeyGen::GetUppercaseKey(name);
}

// 0x463E84. tag == -1 is a no-op (does not clear an earlier tag).
void CAnimBlendSequence::SetBoneTag(int32 boneTag) {
    if (boneTag != -1) {
        m_boneTag = static_cast<int16>(boneTag);
        m_bitsFlag |= 0x10;
    }
}

// 0x463EA0. Frame size: translation ? 32/16 : 20/10
// (uncompressed/compressed). Negative frame count wraps through
// the uint32 return, as in the original.
uint32 CAnimBlendSequence::GetDataSize(bool compressed) {
    const int32 frameSize =
        (m_bitsFlag & 0x2) ? (compressed ? 16 : 32)
                           : (compressed ? 10 : 20);
    return static_cast<uint32>(m_iNumKeyFrames * frameSize);
}

// 0x463EDC. Quirk: flag bits are only ever set here, never cleared,
// so a second call accumulates bits from the first. The old
// m_pKeyFrames is overwritten without being freed.
void CAnimBlendSequence::SetNumFrames(int32 numFrames, bool hasTranslation,
                                      bool compressed, uint8* keyFrames) {
    m_bitsFlag |= hasTranslation ? 0x3 : 0x1;
    if (!keyFrames) {
        const int64 frameSize =
            hasTranslation ? (compressed ? 16 : 32)
                           : (compressed ? 10 : 20);
        keyFrames = static_cast<uint8*>(CMemoryMgr::Malloc(
            static_cast<unsigned long>(frameSize * numFrames)));
    }
    m_pKeyFrames = keyFrames;
    m_iNumKeyFrames = static_cast<int16>(numFrames);
    if (compressed)
        m_bitsFlag |= 0x4;
}

// 0x463F74. Negates each quaternion whose dot with the previous
// (already fixed) one is negative. Quirk: assumes uncompressed
// frames; the compressed flag is never checked, only translation.
void CAnimBlendSequence::RemoveQuaternionFlips() {
    if (m_iNumKeyFrames < 2)
        return;
    const int32 stride = (m_bitsFlag & 0x2)
                             ? static_cast<int32>(sizeof(CAnimBlendKeyFrame))
                             : static_cast<int32>(
                                   sizeof(CAnimBlendKeyFrameNoTrans));
    float prev[4];
    const auto* first =
        reinterpret_cast<const CAnimBlendKeyFrameNoTrans*>(m_pKeyFrames);
    for (int i = 0; i < 4; ++i)
        prev[i] = first->m_quatRotation.v[i];
    for (int32 i = 1; i < m_iNumKeyFrames; ++i) {
        auto* frame = reinterpret_cast<CAnimBlendKeyFrameNoTrans*>(
            m_pKeyFrames + i * stride);
        float* cur = frame->m_quatRotation.v;
        // fmadd chain order in the original: y, x, z, w.
        const float dot = __builtin_fmaf(
            prev[3], cur[3],
            __builtin_fmaf(prev[2], cur[2],
                     __builtin_fmaf(prev[0], cur[0], prev[1] * cur[1])));
        if (dot < 0.0f)
            for (int j = 0; j < 4; ++j)
                cur[j] = -cur[j];
        for (int j = 0; j < 4; ++j)
            prev[j] = cur[j];
    }
}

// 0x464014. Scales (TERAMATI .rodata): quat 1/4096, delta 1/60,
// translation 1/1024. A null argument allocates the destination
// (and clears the external-ownership bit); a supplied buffer sets
// it. The old buffer is freed unless externally owned — including
// Free(nullptr) when there was none. numFrames == 0 returns early
// with flags untouched; negative counts skip the loop but still
// free/replace/flag.
void CAnimBlendSequence::Uncompress(uint8* keyFrames) {
    if (m_iNumKeyFrames == 0)
        return;
    uint8* dst = keyFrames;
    if (m_bitsFlag & 0x2) {
        if (!dst)
            dst = static_cast<uint8*>(CMemoryMgr::Malloc(
                static_cast<unsigned long>(
                    static_cast<int64>(m_iNumKeyFrames) << 5)));
        const auto* src =
            reinterpret_cast<const CCompressedAnimBlendKeyFrame*>(
                m_pKeyFrames);
        auto* out = reinterpret_cast<CAnimBlendKeyFrame*>(dst);
        for (int32 i = 0; i < m_iNumKeyFrames; ++i, ++src, ++out) {
            out->m_quatRotation.v[0] = src->m_quatRotation.x * (1.0f / 4096.0f);
            out->m_quatRotation.v[1] = src->m_quatRotation.y * (1.0f / 4096.0f);
            out->m_quatRotation.v[2] = src->m_quatRotation.z * (1.0f / 4096.0f);
            out->m_quatRotation.v[3] = src->m_quatRotation.w * (1.0f / 4096.0f);
            out->m_fDeltaTime = src->m_fDeltaTime * (1.0f / 60.0f);
            out->m_vecTranslation.x = src->m_vecTranslation.x * (1.0f / 1024.0f);
            out->m_vecTranslation.y = src->m_vecTranslation.y * (1.0f / 1024.0f);
            out->m_vecTranslation.z = src->m_vecTranslation.z * (1.0f / 1024.0f);
        }
    } else {
        if (!dst)
            dst = static_cast<uint8*>(CMemoryMgr::Malloc(
                static_cast<unsigned long>(
                    static_cast<int64>(m_iNumKeyFrames) * 20)));
        const auto* src =
            reinterpret_cast<const CCompressedAnimBlendKeyFrameNoTrans*>(
                m_pKeyFrames);
        auto* out = reinterpret_cast<CAnimBlendKeyFrameNoTrans*>(dst);
        for (int32 i = 0; i < m_iNumKeyFrames; ++i, ++src, ++out) {
            out->m_quatRotation.v[0] = src->m_quatRotation.x * (1.0f / 4096.0f);
            out->m_quatRotation.v[1] = src->m_quatRotation.y * (1.0f / 4096.0f);
            out->m_quatRotation.v[2] = src->m_quatRotation.z * (1.0f / 4096.0f);
            out->m_quatRotation.v[3] = src->m_quatRotation.w * (1.0f / 4096.0f);
            out->m_fDeltaTime = src->m_fDeltaTime * (1.0f / 60.0f);
        }
    }
    if (!(m_bitsFlag & 0x8))
        CMemoryMgr::Free(m_pKeyFrames);
    m_pKeyFrames = dst;
    m_bitsFlag = keyFrames ? static_cast<uint16>(m_bitsFlag | 0x8)
                           : static_cast<uint16>(m_bitsFlag & ~0xC);
    m_bitsFlag &= static_cast<uint16>(~0x4);
}

// 0x464250. Tail-calls CompressKeyframes unless the (unsigned)
// frame count is zero.
void CAnimBlendSequence::RemoveUncompressedData(uint8* keyFrames) {
    if (static_cast<uint16>(m_iNumKeyFrames) != 0)
        CompressKeyframes(keyFrames);
}

// 0x464260. Inverse of Uncompress. Quirk: quat/translation
// truncate toward zero with no rounding, while delta time is
// fma(delta, 60, 0.5) truncated — so negative deltas round toward
// zero, not to nearest.
void CAnimBlendSequence::CompressKeyframes(uint8* keyFrames) {
    if (m_iNumKeyFrames == 0)
        return;
    uint8* dst = keyFrames;
    if (m_bitsFlag & 0x2) {
        if (!dst)
            dst = static_cast<uint8*>(CMemoryMgr::Malloc(
                static_cast<unsigned long>(
                    static_cast<int64>(m_iNumKeyFrames) << 4)));
        const auto* src =
            reinterpret_cast<const CAnimBlendKeyFrame*>(m_pKeyFrames);
        auto* out = reinterpret_cast<CCompressedAnimBlendKeyFrame*>(dst);
        for (int32 i = 0; i < m_iNumKeyFrames; ++i, ++src, ++out) {
            out->m_quatRotation.x = TruncToInt16(src->m_quatRotation.v[0] * 4096.0f);
            out->m_quatRotation.y = TruncToInt16(src->m_quatRotation.v[1] * 4096.0f);
            out->m_quatRotation.z = TruncToInt16(src->m_quatRotation.v[2] * 4096.0f);
            out->m_quatRotation.w = TruncToInt16(src->m_quatRotation.v[3] * 4096.0f);
            out->m_fDeltaTime =
                TruncToInt16(__builtin_fmaf(src->m_fDeltaTime, 60.0f, 0.5f));
            out->m_vecTranslation.x = TruncToInt16(src->m_vecTranslation.x * 1024.0f);
            out->m_vecTranslation.y = TruncToInt16(src->m_vecTranslation.y * 1024.0f);
            out->m_vecTranslation.z = TruncToInt16(src->m_vecTranslation.z * 1024.0f);
        }
    } else {
        if (!dst)
            dst = static_cast<uint8*>(CMemoryMgr::Malloc(
                static_cast<unsigned long>(
                    static_cast<int64>(m_iNumKeyFrames) * 10)));
        const auto* src =
            reinterpret_cast<const CAnimBlendKeyFrameNoTrans*>(m_pKeyFrames);
        auto* out =
            reinterpret_cast<CCompressedAnimBlendKeyFrameNoTrans*>(dst);
        for (int32 i = 0; i < m_iNumKeyFrames; ++i, ++src, ++out) {
            out->m_quatRotation.x = TruncToInt16(src->m_quatRotation.v[0] * 4096.0f);
            out->m_quatRotation.y = TruncToInt16(src->m_quatRotation.v[1] * 4096.0f);
            out->m_quatRotation.z = TruncToInt16(src->m_quatRotation.v[2] * 4096.0f);
            out->m_quatRotation.w = TruncToInt16(src->m_quatRotation.v[3] * 4096.0f);
            out->m_fDeltaTime =
                TruncToInt16(__builtin_fmaf(src->m_fDeltaTime, 60.0f, 0.5f));
        }
    }
    if (!(m_bitsFlag & 0x8))
        CMemoryMgr::Free(m_pKeyFrames);
    m_pKeyFrames = dst;
    m_bitsFlag = keyFrames ? static_cast<uint16>(m_bitsFlag | 0x8)
                           : static_cast<uint16>(m_bitsFlag & ~0xC);
    m_bitsFlag |= 0x4;
}

// 0x464474. Empty in the original (single ret).
void CAnimBlendSequence::Print() {}

// 0x464428. Quirk: a null return from CMemoryMgr::MoveMemory is
// stored and reported as success (true); only an unchanged
// pointer, external ownership, or no buffer report false.
bool CAnimBlendSequence::MoveMemory() {
    if (m_bitsFlag & 0x8)
        return false;
    if (!m_pKeyFrames)
        return false;
    uint8* moved =
        static_cast<uint8*>(CMemoryMgr::MoveMemory(m_pKeyFrames));
    if (moved == m_pKeyFrames)
        return false;
    m_pKeyFrames = moved;
    return true;
}
