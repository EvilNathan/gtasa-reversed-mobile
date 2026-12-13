// Host tests for CAnimBlendAssociation /
// CAnimBlendStaticAssociation. The classes they call into
// (CMemoryMgr, CAnimBlendNode, CAnimManager, RpAnimBlend clump
// helpers) are stubbed here with recording fakes; hierarchy /
// sequence / clump-data objects are raw storage with fields
// written at their DWARF offsets, so only
// AnimBlendAssociation.cpp is linked.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Animation/AnimBlendAssociation.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-6f; }

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// --- stubs ------------------------------------------------------------
static int mallocCalls = 0, freeCalls = 0;
static int mallocAlignCalls = 0, freeAlignCalls = 0;
static unsigned long lastMallocSize = 0, lastAlignSize = 0;
static unsigned long lastAlign = 0;

void* CMemoryMgr::Malloc(unsigned long size) {
    ++mallocCalls;
    lastMallocSize = size;
    return std::malloc(size ? size : 1);
}
void CMemoryMgr::Free(void* ptr) {
    ++freeCalls;
    std::free(ptr);
}
void* CMemoryMgr::MoveMemory(void* ptr) { return ptr; }

extern "C" {
void* StubMallocAlign(unsigned long size, unsigned long align)
    asm("_ZN10CMemoryMgr11MallocAlignEmm");
void* StubMallocAlign(unsigned long size, unsigned long align) {
    ++mallocAlignCalls;
    lastAlignSize = size;
    lastAlign = align;
    void* p = nullptr;
    if (posix_memalign(&p, align, size ? size : align) != 0)
        return nullptr;
    return p;
}
void StubFreeAlign(void* ptr) asm("_ZN10CMemoryMgr9FreeAlignEPv");
void StubFreeAlign(void* ptr) {
    ++freeAlignCalls;
    std::free(ptr);
}

static int nodeInitCalls = 0, findKeyFrameCalls = 0;
static int setupCompressedCalls = 0;
static float lastFindTime = -1.0f;
void StubNodeInit(void* node) asm("_ZN14CAnimBlendNode4InitEv");
void StubNodeInit(void* node) {
    ++nodeInitCalls;
    std::memset(node, 0, 0x20);
}
bool StubFindKeyFrame(void*, float time)
    asm("_ZN14CAnimBlendNode12FindKeyFrameEf");
bool StubFindKeyFrame(void*, float time) {
    ++findKeyFrameCalls;
    lastFindTime = time;
    return true;
}
bool StubSetupCompressed(void*)
    asm("_ZN14CAnimBlendNode23SetupKeyFrameCompressedEv");
bool StubSetupCompressed(void*) {
    ++setupCompressedCalls;
    return true;
}

static int addRefCalls = 0, removeRefCalls = 0, uncompressCalls = 0;
static int32 lastRefBlock = -999;
void StubAddRef(int32 block) asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void StubAddRef(int32 block) {
    ++addRefCalls;
    lastRefBlock = block;
}
void StubRemoveRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void StubRemoveRef(int32 block) {
    ++removeRefCalls;
    lastRefBlock = block;
}
void StubUncompress(CAnimBlendHierarchy*)
    asm("_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy");
void StubUncompress(CAnimBlendHierarchy*) { ++uncompressCalls; }

// Fake clump: AnimBlendFrameData array + hash/tag -> index maps.
alignas(8) static char g_frameStorage[4 * 0x20];
static AnimBlendFrameData* g_frames =
    reinterpret_cast<AnimBlendFrameData*>(g_frameStorage);
static int g_hashToIndex[8];
static int g_tagToIndex[8];
AnimBlendFrameData* StubFindFrame(RpClump*, uint32 hashKey)
    asm("_Z36RpAnimBlendClumpFindFrameFromHashKeyP7RpClumpj");
AnimBlendFrameData* StubFindFrame(RpClump*, uint32 hashKey) {
    if (hashKey >= 8 || g_hashToIndex[hashKey] < 0)
        return nullptr;
    return &g_frames[g_hashToIndex[hashKey]];
}
AnimBlendFrameData* StubFindBone(RpClump*, uint32 boneTag)
    asm("_Z24RpAnimBlendClumpFindBoneP7RpClumpj");
AnimBlendFrameData* StubFindBone(RpClump*, uint32 boneTag) {
    if (boneTag >= 8 || g_tagToIndex[boneTag] < 0)
        return nullptr;
    return &g_frames[g_tagToIndex[boneTag]];
}

static int defaultCbCalls = 0;
void StubDefaultCB(CAnimBlendAssociation*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultCB(CAnimBlendAssociation*, void*) { ++defaultCbCalls; }

int32 g_clumpOffset asm("ClumpOffset");
} // extern "C"

// --- fake objects -----------------------------------------------------
// Hierarchy raw storage: hashKey@0, sequences@8, numSequences@0x10,
// runCompressed@0x13, animBlock@0x14, totalTime@0x18.
struct FakeHierarchy {
    alignas(8) char storage[0x28];
    CAnimBlendHierarchy* get() {
        return reinterpret_cast<CAnimBlendHierarchy*>(storage);
    }
    FakeHierarchy(CAnimBlendSequence* seqs, int16 num, float total,
                  int32 block = 7, bool runCompressed = false) {
        std::memset(storage, 0, sizeof(storage));
        At<uint32>(storage, 0) = 0xABCD;
        At<CAnimBlendSequence*>(storage, 8) = seqs;
        At<int16>(storage, 0x10) = num;
        At<bool>(storage, 0x13) = runCompressed;
        At<int32>(storage, 0x14) = block;
        At<float>(storage, 0x18) = total;
    }
};

// Sequence raw storage: hashKey/boneTag@0, bitsFlag@4,
// numKeyFrames@6, size 0x10.
struct FakeSequence {
    alignas(8) char storage[0x10];
    CAnimBlendSequence* get() {
        return reinterpret_cast<CAnimBlendSequence*>(storage);
    }
    FakeSequence(uint32 hashOrTag, uint16 flags, int16 numKeyFrames) {
        std::memset(storage, 0, sizeof(storage));
        At<uint32>(storage, 0) = hashOrTag;
        At<uint16>(storage, 4) = flags;
        At<int16>(storage, 6) = numKeyFrames;
    }
};

// Clump: ClumpOffset bytes of pad, then CAnimBlendClumpData*
// (numBones@0x10, frameArray@0x20 in its storage).
struct FakeClump {
    alignas(8) char clumpStorage[128];
    alignas(8) char dataStorage[0x28];
    RpClump* get() { return reinterpret_cast<RpClump*>(clumpStorage); }
    explicit FakeClump(int32 numBones) {
        std::memset(clumpStorage, 0, sizeof(clumpStorage));
        std::memset(dataStorage, 0, sizeof(dataStorage));
        At<int32>(dataStorage, 0x10) = numBones;
        At<AnimBlendFrameData*>(dataStorage, 0x20) = g_frames;
        g_clumpOffset = 64;
        At<void*>(clumpStorage, 64) = dataStorage;
    }
};

static CAnimBlendSequence* NodeSeq(CAnimBlendAssociation& a, int i) {
    return At<CAnimBlendSequence*>(a.GetNode(i), 0x10);
}
static void* NodeAssoc(CAnimBlendAssociation& a, int i) {
    return At<void*>(a.GetNode(i), 0x18);
}

static int finishCbCalls = 0, deleteCbCalls = 0;
static void* lastCbData = nullptr;
static AnimBlendCallbackType cbTypeSeenInCallback = ABCB_NONE;
static void FinishCB(CAnimBlendAssociation* a, void* data) {
    ++finishCbCalls;
    lastCbData = data;
    cbTypeSeenInCallback = a->m_cbType;
}
static void DeleteCB(CAnimBlendAssociation*, void* data) {
    ++deleteCbCalls;
    lastCbData = data;
}

int main() {
    for (int i = 0; i < 8; ++i)
        g_hashToIndex[i] = g_tagToIndex[i] = -1;

    // Default ctors: documented defaults, arrays null.
    {
        CAnimBlendStaticAssociation s;
        CHECK(s.m_animId == -1 && s.m_animGrp == -1 && s.m_bitsFlag == 0);
        CHECK(s.m_pAnimBlendSequences == nullptr);
        CHECK(s.m_pAnimBlendHierarchy == nullptr);
        CHECK(!s.IsValid());
    }
    {
        CAnimBlendAssociation a;
        CHECK(a.m_animId == -1 && a.m_animGrp == -1 && a.m_bitsFlag == 0);
        CHECK(a.m_pAnimBlendNodes == nullptr);
        CHECK(a.m_pAnimBlendHierarchy == nullptr);
        CHECK(Near(a.m_fBlendAmount, 1.0f) && Near(a.m_fBlendDelta, 0));
        CHECK(Near(a.m_fCurrentTime, 0) && Near(a.m_fSpeed, 1.0f));
        CHECK(Near(a.m_fTimeStep, 0) && a.m_cbType == ABCB_NONE);
        CHECK(a.m_list.pNext == nullptr && a.m_list.pPrev == nullptr);
        // Inline accessors.
        a.SetFlag(0x5);
        CHECK(a.IsFlagSet(0x1) && a.GetFlags() == 0x5);
        a.ClearFlag(0x1);
        CHECK(a.GetFlags() == 0x4);
        a.SetFlags(0x1234);
        CHECK(a.GetFlags() == 0x1234);
        a.SetFlags(0);
        a.SetBlend(0.5f, -0.25f);
        CHECK(Near(a.GetBlendAmount(), 0.5f));
        CHECK(Near(a.GetBlendDelta(), -0.25f));
        a.SetBlendTo(1.0f, 2.0f); // (1 - 0.5) * 2
        CHECK(Near(a.GetBlendDelta(), 1.0f));
        a.SetSpeed(3.0f);
        CHECK(Near(a.GetSpeed(), 3.0f));
        a.SetAnimId(0x12345); // truncates to int16
        CHECK(a.GetAnimId() == 0x2345);
        a.SetAnimGrp(9);
        CHECK(a.GetAnimGrp() == 9);
        CHECK(a.GetList() == &a.m_list);
    }

    // Static Init: hash match, bone-tag match, no-keyframe skip,
    // unmatched slot stays null. Null clump only stores hierarchy.
    FakeSequence seqs[3] = {FakeSequence(1, 0, 5), FakeSequence(2, 0x10, 5),
                            FakeSequence(3, 0, 0)};
    g_hashToIndex[1] = 2;
    g_tagToIndex[2] = 0;
    g_hashToIndex[3] = 1; // skipped: 0 keyframes
    FakeHierarchy hier(reinterpret_cast<CAnimBlendSequence*>(seqs), 3, 2.0f);
    // NOTE: seqs are 0x10 apart in the array, matching the stride.
    {
        FakeClump clump(4);
        CAnimBlendStaticAssociation s(clump.get(), hier.get());
        CHECK(s.m_iNumAnimBlendNodes == 4);
        CHECK(s.m_pAnimBlendHierarchy == hier.get());
        CHECK(s.GetSequence(2) == seqs[0].get());
        CHECK(s.GetSequence(0) == seqs[1].get());
        CHECK(s.GetSequence(1) == nullptr);
        CHECK(s.GetSequence(3) == nullptr);
        CHECK(s.IsValid() && s.GetNumNodes() == 4);
        CHECK(s.GetAnimHashKey() == 0xABCD);
        CHECK(lastMallocSize == 4 * sizeof(void*));
    }
    {
        CAnimBlendStaticAssociation s;
        s.Init(nullptr, hier.get());
        CHECK(s.m_pAnimBlendHierarchy == hier.get());
        CHECK(s.m_pAnimBlendSequences == nullptr);
    }

    // Allocate/Free quirks: count not set, pointer not nulled.
    {
        CAnimBlendStaticAssociation s;
        s.m_iNumAnimBlendNodes = 42;
        s.AllocateSequenceArray(2);
        CHECK(s.m_iNumAnimBlendNodes == 42);
        CHECK(s.m_pAnimBlendSequences[0] == nullptr);
        void* ptr = s.m_pAnimBlendSequences;
        const int freesBefore = freeCalls;
        s.FreeSequenceArray();
        CHECK(freeCalls == freesBefore + 1);
        CHECK(s.m_pAnimBlendSequences == ptr); // not nulled
        s.m_pAnimBlendSequences = nullptr;     // avoid double free
    }
    {
        CAnimBlendAssociation a;
        a.m_iNumAnimBlendNodes = 42;
        const int initsBefore = nodeInitCalls;
        a.AllocateAnimBlendNodeArray(3);
        CHECK(a.m_iNumAnimBlendNodes == 42);
        CHECK(nodeInitCalls == initsBefore + 3);
        // 3 nodes * 0x20 = 96, rounded up to 128, align 64.
        CHECK(lastAlign == 0x40 && lastAlignSize == 128);
        void* ptr = a.m_pAnimBlendNodes;
        const int freesBefore = freeAlignCalls;
        a.FreeAnimBlendNodeArray();
        CHECK(freeAlignCalls == freesBefore + 1);
        CHECK(a.m_pAnimBlendNodes == ptr);
        a.m_pAnimBlendNodes = nullptr;
        CHECK(a.GetNode(2) ==
              reinterpret_cast<CAnimBlendNode*>(static_cast<char*>(nullptr) +
                                                2 * 0x20));
    }

    // Association Init from clump + SetCurrentTime paths.
    {
        FakeClump clump(4);
        CAnimBlendAssociation a(clump.get(), hier.get());
        CHECK(a.m_iNumAnimBlendNodes == 4);
        CHECK(NodeSeq(a, 2) == seqs[0].get());
        CHECK(NodeSeq(a, 0) == seqs[1].get());
        CHECK(NodeSeq(a, 1) == nullptr);
        for (int i = 0; i < 4; ++i)
            CHECK(NodeAssoc(a, i) == &a);
        CHECK(Near(a.GetTotalTime(), 2.0f));
        CHECK(a.GetAnimHashKey() == 0xABCD);

        const int uncompBefore = uncompressCalls;
        const int findBefore = findKeyFrameCalls;
        a.SetCurrentTime(0.5f);
        CHECK(Near(a.m_fCurrentTime, 0.5f));
        CHECK(uncompressCalls == uncompBefore + 1);
        CHECK(findKeyFrameCalls == findBefore + 2); // 2 nodes w/ seq
        CHECK(Near(lastFindTime, 0.5f));

        a.SetCurrentTime(5.0f); // clamp to total (no repeat flag)
        CHECK(Near(a.m_fCurrentTime, 2.0f));
        a.SetFlag(0x2);
        a.SetCurrentTime(5.0f); // wrap: 5 - 2 - 2 = 1
        CHECK(Near(a.m_fCurrentTime, 1.0f));
        a.ClearFlag(0x2);

        a.Start(0.25f);
        CHECK(a.IsFlagSet(0x1) && Near(a.m_fCurrentTime, 0.25f));

        // SyncAnimation: other at 1.0/2.0 -> this at 1.0.
        FakeClump clump2(4);
        CAnimBlendAssociation b(clump2.get(), hier.get());
        b.m_fCurrentTime = 1.0f;
        a.SyncAnimation(&b);
        CHECK(Near(a.m_fCurrentTime, 1.0f));
    }

    // Compressed hierarchy: SetupKeyFrameCompressed instead.
    {
        FakeHierarchy compHier(
            reinterpret_cast<CAnimBlendSequence*>(seqs), 3, 2.0f, 7, true);
        FakeClump clump(4);
        CAnimBlendAssociation a(clump.get(), compHier.get());
        const int setupBefore = setupCompressedCalls;
        const int findBefore = findKeyFrameCalls;
        a.SetCurrentTime(0.5f);
        CHECK(setupCompressedCalls == setupBefore + 2);
        CHECK(findKeyFrameCalls == findBefore);
    }

    // Copy ctors + ReferenceAnimBlock + dtor release.
    {
        FakeClump clump(4);
        CAnimBlendAssociation src(clump.get(), hier.get());
        src.m_animId = 11;
        src.m_animGrp = 12;
        src.SetFlags(0x3);
        const int addBefore = addRefCalls;
        {
            CAnimBlendAssociation copy(src);
            CHECK(addRefCalls == addBefore + 1);
            CHECK(lastRefBlock == 7);
            CHECK(copy.IsFlagSet(0x4000));
            CHECK(copy.m_animId == 11 && copy.m_animGrp == 12);
            CHECK(copy.m_iNumAnimBlendNodes == 4);
            CHECK(NodeSeq(copy, 2) == seqs[0].get());
            CHECK(NodeAssoc(copy, 2) == &copy);
            CHECK(Near(copy.m_fBlendAmount, 1.0f)); // not copied
            copy.ReferenceAnimBlock();              // already set
            CHECK(addRefCalls == addBefore + 1);
            const int removeBefore = removeRefCalls;
            (void)removeBefore;
        } // copy dtor releases the block ref
        CHECK(removeRefCalls >= 1 && lastRefBlock == 7);

        // Flag already set in source: no extra AddRef.
        src.SetFlag(0x4000);
        const int addBefore2 = addRefCalls;
        {
            CAnimBlendAssociation copy2(src);
            CHECK(addRefCalls == addBefore2);
        }
        src.ClearFlag(0x4000); // src dtor must not release
    }
    {
        FakeClump clump(4);
        CAnimBlendStaticAssociation stat(clump.get(), hier.get());
        stat.m_animId = 21;
        stat.SetFlags(0x1);
        const int addBefore = addRefCalls;
        CAnimBlendAssociation a(stat);
        CHECK(addRefCalls == addBefore + 1);
        CHECK(a.m_animId == 21 && a.IsFlagSet(0x4001));
        CHECK(NodeSeq(a, 0) == seqs[1].get());
        CHECK(NodeSeq(a, 1) == nullptr);
        CHECK(NodeAssoc(a, 0) == &a);
    }

    // Dtor unlinks from the intrusive list.
    {
        ListLink prev, next;
        {
            CAnimBlendAssociation a;
            a.m_list.pPrev = &prev;
            a.m_list.pNext = &next;
            prev.pNext = &a.m_list;
            next.pPrev = &a.m_list;
        }
        CHECK(prev.pNext == &next && next.pPrev == &prev);
    }

    // UpdateTimeStep.
    {
        FakeClump clump(4);
        CAnimBlendAssociation a(clump.get(), hier.get());
        a.m_fTimeStep = 9.0f;
        a.UpdateTimeStep(2.0f, 3.0f); // not playing: untouched
        CHECK(Near(a.m_fTimeStep, 9.0f));
        a.SetFlag(0x1);
        a.m_fSpeed = 2.0f;
        a.UpdateTimeStep(0.5f, 3.0f); // speed * a
        CHECK(Near(a.m_fTimeStep, 1.0f));
        a.SetFlag(0x20);
        a.UpdateTimeStep(0.5f, 3.0f); // (total * b) * a = 2*3*0.5
        CHECK(Near(a.m_fTimeStep, 3.0f));
        CHECK(Near(a.GetTimeStep(), 3.0f));
    }

    // UpdateTime: advance, repeat wrap-once, finish callback.
    {
        FakeClump clump(4);
        CAnimBlendAssociation a(clump.get(), hier.get());
        CHECK(a.UpdateTime(0, 0)); // not playing
        a.SetFlag(0x1);
        a.m_fCurrentTime = 1.5f;
        a.m_fTimeStep = 0.25f;
        CHECK(a.UpdateTime(0, 0) && Near(a.m_fCurrentTime, 1.75f));

        a.SetFlag(0x2); // repeat: subtract once even if still past
        a.m_fTimeStep = 5.0f;
        CHECK(a.UpdateTime(0, 0) && Near(a.m_fCurrentTime, 4.75f));
        // Now at/past end at entry: playing cleared, no advance.
        CHECK(a.UpdateTime(0, 0) && !a.IsFlagSet(0x1));
        CHECK(Near(a.m_fCurrentTime, 4.75f));
        a.ClearFlag(0x2);

        int data = 0;
        a.SetFinishCallback(FinishCB, &data);
        CHECK(a.m_cbType == ABCB_FINISH && a.m_pCBData == &data);
        a.SetFlag(0x1 | 0x8);
        a.m_fCurrentTime = 1.9f;
        a.m_fTimeStep = 0.5f;
        const int finishBefore = finishCbCalls;
        CHECK(a.UpdateTime(0, 0));
        CHECK(Near(a.m_fCurrentTime, 2.0f)); // clamped
        CHECK(a.IsFlagSet(0x4) && Near(a.m_fBlendDelta, -1.0f));
        CHECK(finishCbCalls == finishBefore + 1);
        CHECK(lastCbData == &data);
        CHECK(cbTypeSeenInCallback == ABCB_NONE); // cleared first
        CHECK(a.m_cbType == ABCB_FINISH);         // default installed
        CHECK(a.m_pCBData == nullptr);
        // Default callback is callable and does nothing harmful.
        a.m_cb(&a, nullptr);
        CHECK(defaultCbCalls >= 1);
    }

    // UpdateBlend: clamp high, fade to zero without delete flag,
    // delete-this path with delete callback.
    {
        CAnimBlendAssociation a;
        a.SetBlend(0.9f, 1.0f);
        CHECK(a.UpdateBlend(0.5f));
        CHECK(Near(a.m_fBlendAmount, 1.0f) && Near(a.m_fBlendDelta, 0));
        a.SetBlend(0.5f, -1.0f);
        CHECK(a.UpdateBlend(1.0f)); // hits 0, no flag 0x4: survives
        CHECK(Near(a.m_fBlendAmount, 0) && Near(a.m_fBlendDelta, 0));
        a.SetBlend(-0.5f, 1.0f); // below 0 but delta >= 0: left as-is
        CHECK(a.UpdateBlend(0.0f));
        CHECK(Near(a.m_fBlendAmount, -0.5f));
    }
    {
        int data = 0;
        const int deleteBefore = deleteCbCalls;
        const int freeAlignBefore = freeAlignCalls;
        CAnimBlendAssociation* a = new CAnimBlendAssociation();
        a->SetDeleteCallback(DeleteCB, &data);
        CHECK(a->m_cbType == ABCB_DELETE);
        a->SetFlag(0x4);
        a->SetBlend(0.5f, -1.0f);
        CHECK(!a->UpdateBlend(1.0f)); // deletes this
        CHECK(deleteCbCalls == deleteBefore + 1);
        CHECK(lastCbData == &data);
        (void)freeAlignBefore;
    }
    {
        // Flag 0x4 with no callback: still deletes.
        CAnimBlendAssociation* a = new CAnimBlendAssociation();
        a->SetFlag(0x4);
        a->SetBlend(0.1f, -1.0f);
        CHECK(!a->UpdateBlend(1.0f));
    }

    if (failures == 0)
        std::printf("test_anim_association: PASS\n");
    return failures ? 1 : 0;
}
