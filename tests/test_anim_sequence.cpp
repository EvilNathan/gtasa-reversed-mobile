// Host tests for CAnimBlendSequence. CMemoryMgr is not reversed
// yet, so the test provides counting stubs over malloc/free.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Animation/AnimBlendSequence.h"
#include "../source/game/Core/KeyGen.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

// --- CMemoryMgr stubs -------------------------------------------------
static int mallocCalls = 0;
static int freeCalls = 0;
static unsigned long lastMallocSize = 0;
static int moveMode = 0; // 0 = new ptr, 1 = same ptr, 2 = nullptr

void* CMemoryMgr::Malloc(unsigned long size) {
    ++mallocCalls;
    lastMallocSize = size;
    return std::malloc(size);
}
void CMemoryMgr::Free(void* ptr) {
    ++freeCalls;
    std::free(ptr);
}
void* CMemoryMgr::MoveMemory(void* ptr) {
    if (moveMode == 1)
        return ptr;
    if (moveMode == 2)
        return nullptr;
    void* fresh = std::malloc(256);
    std::memcpy(fresh, ptr, 256);
    std::free(ptr);
    return fresh;
}

// Protected members read back at their DWARF offsets.
static uint16 Bits(const CAnimBlendSequence& s) {
    uint16 v;
    std::memcpy(&v, reinterpret_cast<const char*>(&s) + 4, 2);
    return v;
}
static int16 NumFrames(const CAnimBlendSequence& s) {
    int16 v;
    std::memcpy(&v, reinterpret_cast<const char*>(&s) + 6, 2);
    return v;
}
static uint8* Frames(const CAnimBlendSequence& s) {
    uint8* v;
    std::memcpy(&v, reinterpret_cast<const char*>(&s) + 8, sizeof(v));
    return v;
}
static int16 BoneTag(const CAnimBlendSequence& s) {
    int16 v;
    std::memcpy(&v, &s, 2);
    return v;
}

int main() {
    // Ctor: boneTag -1, flags/num 0, no frames. MoveMemory/Print
    // on empty sequence.
    {
        CAnimBlendSequence s;
        CHECK(BoneTag(s) == -1 && Bits(s) == 0 && NumFrames(s) == 0 &&
              Frames(s) == nullptr);
        CHECK(!s.MoveMemory());
        s.Print();
        CHECK(s.GetDataSize(false) == 0 && s.GetDataSize(true) == 0);
        // Zero frames: Uncompress/Compress are no-ops, flags intact.
        s.Uncompress(nullptr);
        s.CompressKeyframes(nullptr);
        s.RemoveUncompressedData(nullptr);
        CHECK(Bits(s) == 0 && Frames(s) == nullptr);
    }
    // SetName hashes via CKeyGen::GetUppercaseKey (case-insensitive).
    {
        CAnimBlendSequence s;
        s.SetName("walk");
        uint32 hash;
        std::memcpy(&hash, &s, 4);
        CHECK(hash == CKeyGen::GetUppercaseKey("WALK"));
    }
    // SetBoneTag: -1 no-op, otherwise stores tag + sets bit 0x10.
    {
        CAnimBlendSequence s;
        s.SetBoneTag(-1);
        CHECK(BoneTag(s) == -1 && Bits(s) == 0);
        s.SetBoneTag(7);
        CHECK(BoneTag(s) == 7 && Bits(s) == 0x10);
        s.SetBoneTag(-1); // does not clear
        CHECK(BoneTag(s) == 7 && Bits(s) == 0x10);
    }
    // SetNumFrames allocation sizes + GetDataSize, all 4 combos.
    {
        CAnimBlendSequence s;
        s.SetNumFrames(3, true, false, nullptr); // trans, uncompressed
        CHECK(lastMallocSize == 96 && Bits(s) == 0x3 && NumFrames(s) == 3);
        CHECK(s.GetDataSize(false) == 96 && s.GetDataSize(true) == 48);
    }
    {
        CAnimBlendSequence s;
        s.SetNumFrames(3, false, true, nullptr); // noTrans, compressed
        CHECK(lastMallocSize == 30 && Bits(s) == 0x5);
        CHECK(s.GetDataSize(false) == 60 && s.GetDataSize(true) == 30);
    }
    // Uncompress (trans) with internal allocation, then compress
    // back; check scales, flag transitions, old buffer freed.
    {
        CAnimBlendSequence s;
        s.SetNumFrames(2, true, true, nullptr); // compressed trans
        auto* cf = reinterpret_cast<CCompressedAnimBlendKeyFrame*>(Frames(s));
        cf[0].m_quatRotation = {4096, -2048, 0, 1024};
        cf[0].m_fDeltaTime = 30;
        cf[0].m_vecTranslation = {1024, -512, 256};
        cf[1].m_quatRotation = {0, 0, 0, -4096};
        cf[1].m_fDeltaTime = -30;
        cf[1].m_vecTranslation = {0, 0, 0};
        const int freesBefore = freeCalls;
        s.Uncompress(nullptr);
        CHECK(freeCalls == freesBefore + 1); // old compressed freed
        CHECK(lastMallocSize == 64);
        CHECK(Bits(s) == 0x3); // compressed + external bits cleared
        auto* f = reinterpret_cast<CAnimBlendKeyFrame*>(Frames(s));
        CHECK(Near(f[0].m_quatRotation.v[0], 1.0f) &&
              Near(f[0].m_quatRotation.v[1], -0.5f) &&
              Near(f[0].m_quatRotation.v[3], 0.25f));
        CHECK(Near(f[0].m_fDeltaTime, 0.5f));
        CHECK(Near(f[0].m_vecTranslation.x, 1.0f) &&
              Near(f[0].m_vecTranslation.y, -0.5f) &&
              Near(f[0].m_vecTranslation.z, 0.25f));
        CHECK(Near(f[1].m_quatRotation.v[3], -1.0f) &&
              Near(f[1].m_fDeltaTime, -0.5f));
        // Compress back via RemoveUncompressedData (num != 0 path).
        s.RemoveUncompressedData(nullptr);
        CHECK(Bits(s) == 0x7); // compressed bit set again
        CHECK(lastMallocSize == 32);
        cf = reinterpret_cast<CCompressedAnimBlendKeyFrame*>(Frames(s));
        CHECK(cf[0].m_quatRotation.x == 4096 &&
              cf[0].m_quatRotation.y == -2048 &&
              cf[0].m_quatRotation.w == 1024);
        CHECK(cf[0].m_fDeltaTime == 30); // fma(0.5,60,0.5)=30.5 trunc
        CHECK(cf[1].m_fDeltaTime == -29); // quirk: fma(-0.5,60,0.5)=-29.5 trunc toward zero
        CHECK(cf[0].m_vecTranslation.x == 1024 &&
              cf[0].m_vecTranslation.y == -512);
    }
    // External buffer: bit 0x8 set by Uncompress(buf), dtor and
    // Compress must not free it; MoveMemory refuses.
    {
        uint8* ext = static_cast<uint8*>(std::malloc(64));
        CAnimBlendSequence s;
        s.SetNumFrames(1, false, true, nullptr);
        auto* cf =
            reinterpret_cast<CCompressedAnimBlendKeyFrameNoTrans*>(Frames(s));
        cf->m_quatRotation = {2048, 0, 0, 2048};
        cf->m_fDeltaTime = 60;
        s.Uncompress(ext);
        CHECK(Frames(s) == ext && Bits(s) == (0x1 | 0x8));
        auto* f = reinterpret_cast<CAnimBlendKeyFrameNoTrans*>(ext);
        CHECK(Near(f->m_quatRotation.v[0], 0.5f) &&
              Near(f->m_fDeltaTime, 1.0f));
        CHECK(!s.MoveMemory()); // externally owned
        const int freesBefore = freeCalls;
        s.CompressKeyframes(nullptr); // allocates, must NOT free ext
        CHECK(freeCalls == freesBefore);
        CHECK(Bits(s) == (0x1 | 0x4)); // external cleared, compressed set
        std::free(ext);
    }
    // RemoveQuaternionFlips: negative dot negates, zero dot does not.
    {
        CAnimBlendSequence s;
        s.SetNumFrames(3, false, false, nullptr);
        auto* f = reinterpret_cast<CAnimBlendKeyFrameNoTrans*>(Frames(s));
        f[0].m_quatRotation = {{0, 0, 0, 1}};
        f[1].m_quatRotation = {{0, 0, 0, -1}}; // dot -1 -> flip
        f[2].m_quatRotation = {{-1, 0, 0, 0}}; // dot 0 -> keep
        s.RemoveQuaternionFlips();
        CHECK(f[1].m_quatRotation.v[3] == 1.0f);
        CHECK(f[2].m_quatRotation.v[0] == -1.0f);
    }
    {
        // Single frame: no-op even though flips would apply.
        CAnimBlendSequence s;
        s.SetNumFrames(1, true, false, nullptr);
        auto* f = reinterpret_cast<CAnimBlendKeyFrame*>(Frames(s));
        f->m_quatRotation = {{0, 0, 0, -1}};
        s.RemoveQuaternionFlips();
        CHECK(f->m_quatRotation.v[3] == -1.0f);
    }
    // MoveMemory: moved / same / nullptr quirks.
    {
        CAnimBlendSequence s;
        s.SetNumFrames(2, false, false, nullptr);
        uint8* before = Frames(s);
        moveMode = 1;
        CHECK(!s.MoveMemory() && Frames(s) == before);
        moveMode = 0;
        CHECK(s.MoveMemory() && Frames(s) != before);
        moveMode = 2;
        CHECK(s.MoveMemory() && Frames(s) == nullptr); // quirk: success
        moveMode = 0;
    }
    // Destructor frees owned buffer exactly once.
    {
        const int freesBefore = freeCalls;
        {
            CAnimBlendSequence s;
            s.SetNumFrames(4, true, false, nullptr);
        }
        CHECK(freeCalls == freesBefore + 1);
    }

    if (failures == 0)
        std::printf("PASS test_anim_sequence\n");
    return failures ? 1 : 0;
}
