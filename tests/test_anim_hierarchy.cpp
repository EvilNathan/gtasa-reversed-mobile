// Host test for CAnimBlendHierarchy + CAnimBlendClumpData.
// Stubs the not-yet-reversed externals (CMemoryMgr, CAnimManager)
// with counting malloc/free equivalents.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <new>

#include "game/Animation/AnimBlendHierarchy.h"
#include "game/Core/KeyGen.h"

static int g_failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++g_failures;                                               \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

// --- external stubs ---
static int g_mallocCount = 0, g_freeCount = 0, g_freeAlignCount = 0;
static int g_removeCacheCount = 0, g_uncompressAnimCount = 0;
static unsigned long g_lastAlignSize = 0, g_lastAlign = 0;
static int g_moveMode = 0; // 0 = stay, 1 = move to a fresh block
static std::size_t g_moveCopySize = 0;

void* CMemoryMgr::Malloc(unsigned long size) {
    ++g_mallocCount;
    return std::malloc(size ? size : 1);
}
void CMemoryMgr::Free(void* ptr) {
    ++g_freeCount;
    std::free(ptr);
}
void* CMemoryMgr::MoveMemory(void* ptr) {
    if (g_moveMode == 0)
        return ptr;
    void* moved = std::malloc(g_moveCopySize ? g_moveCopySize : 1);
    std::memcpy(moved, ptr, g_moveCopySize);
    std::free(ptr);
    return moved;
}
extern "C" {
void* CMemoryMgr_MallocAlign(unsigned long size, unsigned long align)
    asm("_ZN10CMemoryMgr11MallocAlignEmm");
void* CMemoryMgr_MallocAlign(unsigned long size, unsigned long align) {
    g_lastAlignSize = size;
    g_lastAlign = align;
    void* ptr = nullptr;
    if (posix_memalign(&ptr, align, size ? size : align) != 0)
        return nullptr;
    return ptr;
}
void CMemoryMgr_FreeAlign(void* ptr) asm("_ZN10CMemoryMgr9FreeAlignEPv");
void CMemoryMgr_FreeAlign(void* ptr) {
    ++g_freeAlignCount;
    std::free(ptr);
}
void CAnimManager_RemoveFromUncompressedCache(CAnimBlendHierarchy*)
    asm("_ZN12CAnimManager27RemoveFromUncompressedCacheEP19CAnimBlendHierarchy");
void CAnimManager_RemoveFromUncompressedCache(CAnimBlendHierarchy*) {
    ++g_removeCacheCount;
}
void CAnimManager_UncompressAnimation(CAnimBlendHierarchy*)
    asm("_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy");
void CAnimManager_UncompressAnimation(CAnimBlendHierarchy*) {
    ++g_uncompressAnimCount;
}
} // extern "C"

// Raw sequence layout (DWARF): flags u16@4, keyframes u8*@8.
static uint16 SeqFlags(CAnimBlendSequence* s) {
    return *reinterpret_cast<uint16*>(reinterpret_cast<uint8*>(s) + 4);
}
static uint8* SeqFrames(CAnimBlendSequence* s) {
    return *reinterpret_cast<uint8**>(reinterpret_cast<uint8*>(s) + 8);
}
static float& FrameDelta(uint8* frames, int stride, int i) {
    return *reinterpret_cast<float*>(frames + i * stride + 0x10);
}
static int16& CompDelta(uint8* frames, int stride, int i) {
    return *reinterpret_cast<int16*>(frames + i * stride + 0x8);
}

// Sequence with absolute uncompressed frame times.
static void InitSeq(CAnimBlendSequence& seq, const char* name, bool trans,
                    const float* times, int numFrames) {
    const int stride = trans ? 0x20 : 0x14;
    uint8* buf = static_cast<uint8*>(CMemoryMgr::Malloc(stride * numFrames));
    std::memset(buf, 0, stride * numFrames);
    for (int i = 0; i < numFrames; ++i) {
        FrameDelta(buf, stride, i) = times[i];
        // identity quaternion w=1 at +0xC
        *reinterpret_cast<float*>(buf + i * stride + 0xC) = 1.0f;
    }
    seq.SetName(name);
    seq.SetNumFrames(numFrames, trans, false, buf);
}

int main() {
    // Ctor quirk: m_hashKey uninitialised, animBlock -1.
    {
        alignas(CAnimBlendHierarchy) unsigned char raw[sizeof(CAnimBlendHierarchy)];
        std::memset(raw, 0xAA, sizeof(raw));
        auto* h = new (raw) CAnimBlendHierarchy();
        CHECK(h->GetHashKey() == 0xAAAAAAAAu);
        CHECK(h->GetAnimBlock() == -1);
        CHECK(h->GetNumSequences() == 0);
        CHECK_NEAR(h->GetTotalTime(), 0.0f);
        CHECK(h->IsUncompressed());
        CHECK(!h->IsRunningCompressed());
        CHECK(h->GetLinkPtr() == nullptr);
        CHECK(h->FindSequence(const_cast<char*>("x")) == nullptr);
        CHECK(!h->MoveMemory());
        h->CalcTotalTime();
        CHECK_NEAR(h->GetTotalTime(), 0.0f);
        h->~CAnimBlendHierarchy();
    }

    // SetName / FindSequence / CalcTotalTime (absolute -> deltas).
    {
        CAnimBlendHierarchy h;
        h.SetName("walk");
        CHECK(h.GetHashKey() == CKeyGen::GetUppercaseKey("WALK"));
        auto* seqs = new CAnimBlendSequence[2];
        const float t0[] = {0.5f, 1.5f, 3.0f};
        const float t1[] = {1.0f, 2.0f};
        InitSeq(seqs[0], "root", false, t0, 3);
        InitSeq(seqs[1], "spine", true, t1, 2);
        h.SetAnimSequences(seqs);
        h.SetNumSequences(2);
        CHECK(h.FindSequence(const_cast<char*>("SPINE")) == &seqs[1]);
        CHECK(h.FindSequence(const_cast<char*>("nope")) == nullptr);
        h.CalcTotalTime();
        CHECK_NEAR(h.GetTotalTime(), 3.0f);
        CHECK_NEAR(FrameDelta(SeqFrames(&seqs[0]), 0x14, 0), 0.5f);
        CHECK_NEAR(FrameDelta(SeqFrames(&seqs[0]), 0x14, 1), 1.0f);
        CHECK_NEAR(FrameDelta(SeqFrames(&seqs[0]), 0x14, 2), 1.5f);
        CHECK_NEAR(FrameDelta(SeqFrames(&seqs[1]), 0x20, 1), 1.0f);

        // MoveMemory without a shared block: OR of per-sequence moves.
        g_moveMode = 0;
        CHECK(!h.MoveMemory());
        g_moveMode = 1;
        g_moveCopySize = 64;
        uint8* before = SeqFrames(&seqs[0]);
        CHECK(h.MoveMemory());
        CHECK(SeqFrames(&seqs[0]) != before);
        g_moveMode = 0;

        // RemoveAnimSequences: cache removal + per-sequence frees.
        const int freesBefore = g_freeCount;
        const int cacheBefore = g_removeCacheCount;
        h.RemoveAnimSequences();
        CHECK(g_removeCacheCount == cacheBefore + 1);
        CHECK(g_freeCount == freesBefore + 2); // each seq buffer
        CHECK(h.GetNumSequences() == 0);
        CHECK(h.GetAnimSequences() == nullptr);
        CHECK_NEAR(h.GetTotalTime(), 0.0f);
    }

    // CalcTotalTimeCompressed: ticks at 1/60, int16 delta conversion.
    {
        CAnimBlendHierarchy h;
        auto* seqs = new CAnimBlendSequence[1];
        uint8* buf = static_cast<uint8*>(CMemoryMgr::Malloc(0xA * 3));
        std::memset(buf, 0, 0xA * 3);
        CompDelta(buf, 0xA, 0) = 30;
        CompDelta(buf, 0xA, 1) = 90;
        CompDelta(buf, 0xA, 2) = 120;
        seqs[0].SetNumFrames(3, false, true, buf);
        h.SetAnimSequences(seqs);
        h.SetNumSequences(1);
        h.CalcTotalTimeCompressed();
        CHECK_NEAR(h.GetTotalTime(), 2.0f);
        CHECK(CompDelta(buf, 0xA, 0) == 30);
        CHECK(CompDelta(buf, 0xA, 1) == 60);
        CHECK(CompDelta(buf, 0xA, 2) == 30);
    } // dtor frees seq buffer

    // Uncompress compressed sequences into one shared block, then
    // CompressKeyframes (quirk: m_bIsCompressed untouched), then
    // Shutdown frees the block exactly once.
    {
        CAnimBlendHierarchy h;
        auto* seqs = new CAnimBlendSequence[2];
        // seq0: no-trans compressed, absolute ticks 30/60/120
        uint8* b0 = static_cast<uint8*>(CMemoryMgr::Malloc(0xA * 3));
        std::memset(b0, 0, 0xA * 3);
        for (int i = 0; i < 3; ++i)
            *reinterpret_cast<int16*>(b0 + i * 0xA + 6) = 4096; // quat w
        CompDelta(b0, 0xA, 0) = 30;
        CompDelta(b0, 0xA, 1) = 60;
        CompDelta(b0, 0xA, 2) = 120;
        seqs[0].SetNumFrames(3, false, true, b0);
        // seq1: trans compressed, absolute ticks 60/90
        uint8* b1 = static_cast<uint8*>(CMemoryMgr::Malloc(0x10 * 2));
        std::memset(b1, 0, 0x10 * 2);
        for (int i = 0; i < 2; ++i)
            *reinterpret_cast<int16*>(b1 + i * 0x10 + 6) = 4096;
        CompDelta(b1, 0x10, 0) = 60;
        CompDelta(b1, 0x10, 1) = 90;
        seqs[1].SetNumFrames(2, true, true, b1);
        h.SetAnimSequences(seqs);
        h.SetNumSequences(2);
        h.SetCompressed(true);
        CHECK(!h.IsUncompressed());

        h.Uncompress();
        CHECK(h.IsUncompressed());
        CHECK(SeqFlags(&seqs[0]) & 0x8);
        CHECK(SeqFlags(&seqs[1]) & 0x8);
        // contiguous slices of one block
        CHECK(SeqFrames(&seqs[1]) ==
              SeqFrames(&seqs[0]) + seqs[0].GetDataSize(false));
        // total time was 0, so flips+CalcTotalTime ran: max last = 2s,
        // deltas converted
        CHECK_NEAR(h.GetTotalTime(), 2.0f);
        CHECK_NEAR(FrameDelta(SeqFrames(&seqs[0]), 0x14, 0), 0.5f);
        CHECK_NEAR(FrameDelta(SeqFrames(&seqs[0]), 0x14, 1), 0.5f);
        CHECK_NEAR(FrameDelta(SeqFrames(&seqs[0]), 0x14, 2), 1.0f);

        // Print goes through CAnimManager::UncompressAnimation.
        const int uaBefore = g_uncompressAnimCount;
        h.Print();
        CHECK(g_uncompressAnimCount == uaBefore + 1);

        // MoveMemory with shared block: stay -> false, move -> true
        // and both sequence pointers shift by the same delta.
        g_moveMode = 0;
        CHECK(!h.MoveMemory());
        g_moveMode = 1;
        g_moveCopySize = 3 * 0x14 + 2 * 0x20;
        uint8* p0 = SeqFrames(&seqs[0]);
        uint8* p1 = SeqFrames(&seqs[1]);
        CHECK(h.MoveMemory());
        CHECK(SeqFrames(&seqs[1]) - SeqFrames(&seqs[0]) == p1 - p0);
        CHECK(SeqFrames(&seqs[0]) != p0);
        g_moveMode = 0;

        h.CompressKeyframes();
        CHECK(h.IsUncompressed()); // quirk: flag not set here
        CHECK(CompDelta(SeqFrames(&seqs[0]), 0xA, 2) == 60);

        const int freesBefore = g_freeCount;
        h.Shutdown();
        CHECK(g_freeCount == freesBefore + 1); // shared block only
        CHECK(h.GetNumSequences() == 0);
        CHECK(h.IsUncompressed());
    }

    // RemoveUncompressedData sets m_bIsCompressed.
    {
        CAnimBlendHierarchy h;
        auto* seqs = new CAnimBlendSequence[1];
        const float t[] = {0.5f, 1.0f};
        InitSeq(seqs[0], "root", false, t, 2);
        h.SetAnimSequences(seqs);
        h.SetNumSequences(1);
        h.RemoveUncompressedData();
        CHECK(!h.IsUncompressed());
        CHECK(SeqFlags(&seqs[0]) & 0x8);
    } // dtor frees shared block

    // CAnimBlendClumpData: aligned alloc, ForAllFrames, list unlink.
    {
        CAnimBlendClumpData a, b, c;
        a.GetList()->pNext = b.GetList();
        b.GetList()->pPrev = a.GetList();
        b.GetList()->pNext = c.GetList();
        c.GetList()->pPrev = b.GetList();

        b.SetNumberOfBones(3);
        CHECK(b.GetNumberOfBones() == 3);
        CHECK(b.GetNumberOfFrames() == 3);
        CHECK(g_lastAlign == 64);
        CHECK(g_lastAlignSize == 128); // align64(3 * 0x20)
        CHECK(reinterpret_cast<uintptr_t>(b.GetFrameDataArray()) % 64 == 0);

        static int visited = 0;
        b.ForAllFrames(
            [](AnimBlendFrameData* frame, void* data) {
                frame->boneTag = visited++;
                *static_cast<int*>(data) += 1;
            },
            &visited);
        // visited used as both tag source and counter: 0,2,4 -> ends 6
        CHECK(visited == 6);
        CHECK(b.GetFrameDataArray()[0].boneTag == 0);
        CHECK(b.GetFrameDataArray()[1].boneTag == 2);
        CHECK(b.GetFrameDataArray()[2].boneTag == 4);

        b.SetNumberOfFrames(1); // alias path frees + reallocs
        CHECK(b.GetNumberOfBones() == 1);
        CHECK(g_lastAlignSize == 64);

        float velocity = 0.0f;
        b.SetVelocityPtr(&velocity);
        CHECK(b.GetVelocityPtr() == &velocity);
        b.LoadFramesIntoSPR();
        b.ForAllFramesInSPR(nullptr, nullptr, 0);
    } // dtors: b unlinks itself, a/c dtors then see null links
    {
        // Explicit unlink check with heap objects.
        auto* a = new CAnimBlendClumpData();
        auto* b = new CAnimBlendClumpData();
        auto* c = new CAnimBlendClumpData();
        a->GetList()->pNext = b->GetList();
        b->GetList()->pPrev = a->GetList();
        b->GetList()->pNext = c->GetList();
        c->GetList()->pPrev = b->GetList();
        const int faBefore = g_freeAlignCount;
        delete b;
        CHECK(a->GetList()->pNext == c->GetList());
        CHECK(c->GetList()->pPrev == a->GetList());
        CHECK(g_freeAlignCount == faBefore); // no frame array allocated
        delete a;
        delete c;
    }

    if (g_failures == 0)
        std::printf("test_anim_hierarchy: PASS\n");
    return g_failures ? 1 : 0;
}
