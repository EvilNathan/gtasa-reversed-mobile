// Host tests for CAnimManager + AnimManagerData free functions.
// The real Animation classes (AssocGroup/Association/Hierarchy/
// Sequence/Node) and CKeyGen are linked; only not-yet-reversed
// externals (RenderWare streams/clumps, CStreaming, CFileMgr,
// CFileLoader, CModelInfo, CMemoryMgr) are stubbed with fakes.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "game/Animation/AnimManager.h"
#include "game/Core/KeyGen.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_STR(a, b) CHECK(std::strcmp((a), (b)) == 0)
#define CHECK_FLOAT(a, b) CHECK(std::fabs((a) - (b)) < 0.0001f)

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(p) + offset);
}
static float& HierTotalTime(CAnimBlendHierarchy* h) {
    return At<float>(h, 0x18);
}
static uint16 SeqFlags(CAnimBlendSequence* s) {
    return At<uint16>(s, 4);
}
static int16 SeqNumFrames(CAnimBlendSequence* s) {
    return At<int16>(s, 6);
}
static uint8* SeqKeyFrames(CAnimBlendSequence* s) {
    return At<uint8*>(s, 8);
}

// --- CMemoryMgr stub ---------------------------------------------
void* CMemoryMgr::Malloc(unsigned long size) {
    return std::malloc(size ? size : 1);
}
void CMemoryMgr::Free(void* ptr) { std::free(ptr); }
void* CMemoryMgr::MoveMemory(void* ptr) { return ptr; }

struct RpAtomic {
    uint8 bytes[0x40];
};
struct RpClump {
    uint8 pad[16];
    CAnimBlendClumpData* data;
};
struct RwStream {
    std::vector<uint8> data;
    std::size_t pos = 0;
};

// --- recording fakes ---------------------------------------------
static std::vector<int32> removedModels;
static std::string lastSetDir;
static std::string lastOpenName, lastOpenMode;
static unsigned long long lastClosedFile = 0;
static std::vector<std::string> fileLines;
static std::size_t fileLineIndex = 0;
static int checkForPumpCalls = 0;
static int clumpInitCalls = 0, clumpDestroyCalls = 0;
static int forAllAtomicsCalls = 0;
static void* lastForAllCallback = nullptr;
static RpAtomic fakeAtomic;
static char fakeGeometry[16];
static bool atomicPresent = true, skinPresent = false;
static std::map<std::string, std::vector<uint8>> fakeFiles;
static std::string lastStreamName;
static int lastStreamType = -1, lastStreamAccess = -1;
static int streamCloseCalls = 0;

extern "C" {
void StubRemoveModel(int32 model) asm("_ZN10CStreaming11RemoveModelEi");
void StubRemoveModel(int32 model) { removedModels.push_back(model); }
void StubSetDir(const char* dir) asm("_ZN8CFileMgr6SetDirEPKc");
void StubSetDir(const char* dir) { lastSetDir = dir; }
unsigned long long StubOpenFile(const char* name, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
unsigned long long StubOpenFile(const char* name, const char* mode) {
    lastOpenName = name;
    lastOpenMode = mode;
    fileLineIndex = 0;
    return 123;
}
char* StubLoadLine(unsigned long long)
    asm("_ZN11CFileLoader8LoadLineEy");
char* StubLoadLine(unsigned long long) {
    if (fileLineIndex >= fileLines.size())
        return nullptr;
    return fileLines[fileLineIndex++].data();
}
extern void* StubModelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
void* StubModelInfoPtrs[16] = {};
void* StubGetModelInfo(const char*, int32*)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");
void* StubGetModelInfo(const char*, int32*) { return nullptr; }
void* StubGetModelInfoFromHashKey(uint32, int32*)
    asm("_ZN10CModelInfo23GetModelInfoFromHashKeyEjPi");
void* StubGetModelInfoFromHashKey(uint32, int32*) { return nullptr; }
extern int32 StubLastPositionSearched
    asm("_ZN10CModelInfo23ms_lastPositionSearchedE");
int32 StubLastPositionSearched = 0;
void StubRpAnimBlendClumpInit(RpClump*)
    asm("_Z20RpAnimBlendClumpInitP7RpClump");
void StubRpAnimBlendClumpInit(RpClump*) { ++clumpInitCalls; }
RpAtomic* StubGetFirstAtomic(RpClump*) asm("_Z14GetFirstAtomicP7RpClump");
RpAtomic* StubGetFirstAtomic(RpClump*) {
    At<void*>(&fakeAtomic, 0x30) = fakeGeometry;
    return atomicPresent ? &fakeAtomic : nullptr;
}
void* StubRpSkinGeometryGetSkin(void*) asm("RpSkinGeometryGetSkin");
void* StubRpSkinGeometryGetSkin(void* geometry) {
    CHECK(geometry == fakeGeometry);
    return skinPresent ? fakeGeometry : nullptr;
}
RpClump* StubRpClumpForAllAtomics(RpClump* clump, void* callback, void*)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
RpClump* StubRpClumpForAllAtomics(RpClump* clump, void* callback,
                                  void*) {
    ++forAllAtomicsCalls;
    lastForAllCallback = callback;
    return clump;
}
RpAtomic* StubAtomicRemoveAnimFromSkinCB(RpAtomic* atomic, void*)
    asm("_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv");
RpAtomic* StubAtomicRemoveAnimFromSkinCB(RpAtomic* atomic, void*) {
    return atomic;
}
void StubRpClumpDestroy(RpClump*) asm("_Z14RpClumpDestroyP7RpClump");
void StubRpClumpDestroy(RpClump*) { ++clumpDestroyCalls; }
void StubCheckForPump() asm("_Z12CheckForPumpv");
void StubCheckForPump() { ++checkForPumpCalls; }
extern int32 StubClumpOffset asm("ClumpOffset");
int32 StubClumpOffset = 16;
extern CAnimManager::AnimDescriptor StubStdAnimDescs[]
    asm("aStdAnimDescs");
CAnimManager::AnimDescriptor StubStdAnimDescs[191] = {
    {ANIM_STD_WALK, 0x20}, {ANIM_STD_RUN, 0x10}, {ANIM_STD_IDLE, 0}};
void* StubMallocAlign(unsigned long size, unsigned long)
    asm("_ZN10CMemoryMgr11MallocAlignEmm");
void* StubMallocAlign(unsigned long size, unsigned long) {
    return std::malloc(size ? size : 64);
}
void StubFreeAlign(void* ptr) asm("_ZN10CMemoryMgr9FreeAlignEPv");
void StubFreeAlign(void* ptr) { std::free(ptr); }
void* StubFindFrame(RpClump*, uint32)
    asm("_Z36RpAnimBlendClumpFindFrameFromHashKeyP7RpClumpj");
void* StubFindFrame(RpClump*, uint32) { return nullptr; }
void* StubFindBone(RpClump*, uint32)
    asm("_Z24RpAnimBlendClumpFindBoneP7RpClumpj");
void* StubFindBone(RpClump*, uint32) { return nullptr; }
void StubDefaultAnimCB(CAnimBlendAssociation*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(CAnimBlendAssociation*, void*) {}
} // extern "C"

void CFileMgr::CloseFile(unsigned long long file) {
    lastClosedFile = file;
}

// --- RenderWare stream fake --------------------------------------
RwStream* RwStreamOpen(RwStreamType type, RwStreamAccessType access,
                       const void* data) {
    lastStreamType = static_cast<int>(type);
    lastStreamAccess = static_cast<int>(access);
    lastStreamName = static_cast<const char*>(data);
    RwStream* stream = new RwStream;
    auto it = fakeFiles.find(lastStreamName);
    if (it != fakeFiles.end())
        stream->data = it->second;
    return stream;
}
bool RwStreamClose(RwStream* stream, void*) {
    ++streamCloseCalls;
    delete stream;
    return true;
}
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length) {
    std::size_t available = stream->pos < stream->data.size()
                                ? stream->data.size() - stream->pos
                                : 0;
    std::size_t count = length < available ? length : available;
    if (count)
        std::memcpy(data, stream->data.data() + stream->pos, count);
    if (count < length)
        std::memset(static_cast<uint8*>(data) + count, 0, length - count);
    stream->pos += length;
    return static_cast<uint32>(count);
}
bool RwStreamReadInt32(RwStream* stream, int32* data, uint32 length) {
    return RwStreamRead(stream, data, length) == length;
}

// --- stream builders ---------------------------------------------
static void PutBytes(std::vector<uint8>& out, const void* data,
                     std::size_t size) {
    const uint8* p = static_cast<const uint8*>(data);
    out.insert(out.end(), p, p + size);
}
static void PutInt(std::vector<uint8>& out, int32 value) {
    PutBytes(out, &value, 4);
}
static void PutFloat(std::vector<uint8>& out, float value) {
    PutBytes(out, &value, 4);
}
static void PutFixed(std::vector<uint8>& out, const char* text,
                     std::size_t size) {
    std::size_t len = std::strlen(text);
    if (len > size)
        len = size;
    PutBytes(out, text, len);
    out.insert(out.end(), size - len, 0);
}
static void PutChunk(std::vector<uint8>& out, const char* type,
                     const std::vector<uint8>& payload) {
    PutBytes(out, type, 4);
    PutInt(out, static_cast<int32>(payload.size()));
    PutBytes(out, payload.data(), payload.size());
    while (out.size() % 4)
        out.push_back(0);
}
static RwStream* MakeStream(const std::vector<uint8>& data) {
    RwStream* stream = new RwStream;
    stream->data = data;
    return stream;
}
static void LoadBytes(const std::vector<uint8>& data, bool compressed,
                      const char (*names)[32] = nullptr) {
    RwStream* stream = MakeStream(data);
    CAnimManager::LoadAnimFile(stream, compressed, names);
    CHECK(stream->pos == data.size());
    delete stream;
}

static void ResetBlocksAndAnimations(int32 hierarchySlots) {
    for (int32 i = 0; i < hierarchySlots; ++i)
        CAnimManager::ms_aAnimations[i].Shutdown();
    std::memset(CAnimManager::ms_aAnimBlocks, 0,
                sizeof(CAnimManager::ms_aAnimBlocks));
    CAnimManager::ms_numAnimations = 0;
    CAnimManager::ms_numAnimBlocks = 0;
}

struct FakeClump {
    RpClump clump;
    CAnimBlendClumpData data;
    FakeClump() {
        std::memset(&clump, 0, sizeof(clump));
        clump.data = &data;
    }
    ~FakeClump() { DeleteAssociations(); }
    void DeleteAssociations() {
        while (data.GetList()->pNext) {
            ListLink* link = data.GetList()->pNext;
            auto* assoc = reinterpret_cast<CAnimBlendAssociation*>(
                reinterpret_cast<uint8*>(link) - 8);
            delete assoc;
        }
    }
    CAnimBlendAssociation* Head() {
        ListLink* link = data.GetList()->pNext;
        return link ? reinterpret_cast<CAnimBlendAssociation*>(
                          reinterpret_cast<uint8*>(link) - 8)
                    : nullptr;
    }
};

static CAnimBlendHierarchy* SetupHierarchy(CAnimBlendHierarchy* h,
                                           const char* name,
                                           int32 animBlock,
                                           float totalTime) {
    h->Shutdown();
    h->SetName(name);
    h->SetAnimBlock(animBlock);
    h->SetCompressed(false);
    h->SetRunCompressed(false);
    HierTotalTime(h) = totalTime;
    return h;
}

int main() {
    using M = CAnimManager;

    // Built-in definition table from .data.
    CHECK(M::ms_numAnimations == 0);
    CHECK(M::ms_numAnimBlocks == 0);
    CHECK_STR(M::ms_aAnimAssocDefinitions[0].pName, "default");
    CHECK_STR(M::ms_aAnimAssocDefinitions[0].pBlockName, "ped");
    CHECK(M::ms_aAnimAssocDefinitions[0].associatedClumpId == 7);
    CHECK(M::ms_aAnimAssocDefinitions[0].numReqAnims == 191);
    CHECK_STR(M::ms_aAnimAssocDefinitions[1].pName, "door");
    CHECK(M::ms_aAnimAssocDefinitions[1].associatedClumpId == -1);
    CHECK_STR(M::ms_aAnimAssocDefinitions[117].pName,
              "nvadaplaneanims");
    CHECK_STR(M::ms_aAnimAssocDefinitions[117].pBlockName, "nevada");
    CHECK(M::ms_aAnimAssocDefinitions[117].numReqAnims == 40);
    CHECK(M::ms_aAnimAssocDefinitions[118].pName[0] == '\0');
    CHECK_STR(M::GetAnimGroupName(ANIM_STD_PED), "default");
    CHECK_STR(M::GetAnimBlockName(ANIM_VEH_NEVADA), "nevada");
    CHECK(M::GetFirstAssocGroup("PED") == ANIM_STD_PED);
    CHECK(M::GetFirstAssocGroup("nevada") == ANIM_VEH_NEVADA);
    CHECK(M::GetFirstAssocGroup("no-such-block") ==
          ANIM_NUM_ASSOCGROUPS);

    // AnimManagerData free functions + empty SwapEndianness.
    CHECK_STR(ConvertBoneTag2BoneName(0), "Root");
    CHECK_STR(ConvertBoneTag2BoneName(5), "Head");
    CHECK_STR(ConvertBoneTag2BoneName(21), "Bip01 R Clavicle");
    CHECK_STR(ConvertBoneTag2BoneName(302), "L Breast");
    CHECK(ConvertBoneTag2BoneName(9) == nullptr);
    CHECK(ConvertBoneTag2BoneName(303) == nullptr);
    CHECK(ConvertBoneTag2BoneName(-1) == nullptr);
    CHECK(ConvertPedNode2BoneTag(1) == 3);
    CHECK(ConvertPedNode2BoneTag(18) == 8);
    CHECK(ConvertPedNode2BoneTag(0) == -1);
    CHECK(ConvertPedNode2BoneTag(19) == -1);
    {
        CAnimManager::CIFFRKey key = {};
        key.time = 3.5f;
        SwapEndianness(&key);
        CHECK_FLOAT(key.time, 3.5f);
        CompressedQuat quat = {1, 2, 3, 4};
        SwapEndianness(&quat);
        CHECK(quat.w == 4);
    }

    // Initialise: cache, ANIMGRP.DAT definitions, ped block.
    fileLines = {"# comment", "",
                 "testgrp testblock ignored 2", "walk", "run", "end",
                 "door2 ped ignored 1", "open", "end"};
    M::Initialise();
    CHECK(lastSetDir == "");
    CHECK(lastOpenName == "DATA\\ANIMGRP.DAT");
    CHECK(lastOpenMode == "rb");
    CHECK(lastClosedFile == 123);
    CHECK(M::ms_numAnimAssocDefinitions == 120);
    CHECK(M::GetNumAnimAssocDefinitions() == 120);
    CHECK_STR(M::ms_aAnimAssocDefinitions[118].pName, "testgrp");
    CHECK_STR(M::ms_aAnimAssocDefinitions[118].pBlockName, "testblock");
    CHECK(M::ms_aAnimAssocDefinitions[118].associatedClumpId == 7);
    CHECK(M::ms_aAnimAssocDefinitions[118].numReqAnims == 2);
    CHECK(M::ms_aAnimAssocDefinitions[118].aAnimDesc ==
          StubStdAnimDescs);
    CHECK_STR(M::ms_aAnimAssocDefinitions[118].aReqAnims[0], "walk");
    CHECK_STR(M::ms_aAnimAssocDefinitions[118].aReqAnims[1], "run");
    CHECK_STR(M::ms_aAnimAssocDefinitions[119].pName, "door2");
    CHECK(M::ms_aAnimAssocDefinitions[120].pName[0] == '\0');
    CHECK(M::ms_animCache.m_pStore != nullptr);
    CHECK(M::ms_numAnimBlocks == 1);
    CHECK_STR(M::ms_aAnimBlocks[0].m_name, "ped");
    CHECK(M::ms_aAnimBlocks[0].m_firstAssocGroup == 0);
    CHECK(M::ms_aAnimBlocks[0].m_numAnims == 0);

    // AddAnimAssocDefinition scan + name slots.
    {
        static M::AnimDescriptor descs[2] = {{ANIM_STD_IDLE, 0x4},
                                            {ANIM_STD_RUN, 0x8}};
        M::ms_numAnimAssocDefinitions = 118; // scan past filled 118/119
        M::AnimAssocDefinition* def = M::AddAnimAssocDefinition(
            "added", "addedblock", 9, 2, descs);
        CHECK(def == &M::ms_aAnimAssocDefinitions[120]);
        CHECK(M::ms_numAnimAssocDefinitions == 121);
        CHECK(def->associatedClumpId == 9);
        CHECK(def->aAnimDesc == descs);
        CHECK(def->aReqAnims[1] - def->aReqAnims[0] == 24);
        CHECK(def->aReqAnims[0][0] == '\0');
        M::AddAnimToAssocDefinition(def, "first");
        M::AddAnimToAssocDefinition(def, "second");
        CHECK_STR(def->aReqAnims[0], "first");
        CHECK_STR(def->aReqAnims[1], "second");
        CHECK(M::ms_aAnimAssocDefinitions[121].pName[0] == '\0');
    }

    // Register / lookup / refs / GetAnimation.
    CHECK(M::RegisterAnimBlock("PED") == 0);
    CHECK(M::RegisterAnimBlock("custom") == 1);
    CHECK(M::ms_aAnimBlocks[1].m_firstAssocGroup == 118);
    CHECK(M::GetAnimationBlock("CuStOm") == &M::ms_aAnimBlocks[1]);
    CHECK(M::GetAnimationBlockIndex("custom") == 1);
    CHECK(M::GetAnimationBlock("missing") == nullptr);
    CHECK(M::GetAnimationBlockIndex("missing") == -1);
    CHECK(M::GetAnimationBlock(1) == &M::ms_aAnimBlocks[1]);
    M::AddAnimBlockRef(1);
    M::AddAnimBlockRef(1);
    CHECK(M::GetNumRefsToAnimBlock(1) == 2);
    M::RemoveAnimBlockRef(1);
    CHECK(M::GetNumRefsToAnimBlock(1) == 1);
    M::RemoveAnimBlockRefWithoutDelete(1);
    CHECK(M::GetNumRefsToAnimBlock(1) == 0);
    {
        CAnimBlock& block = M::ms_aAnimBlocks[1];
        block.m_animIndex = 0;
        block.m_numAnims = 2;
        SetupHierarchy(&M::ms_aAnimations[0], "walk", 1, 2.0f);
        SetupHierarchy(&M::ms_aAnimations[1], "run", 1, 2.0f);
        CHECK(M::GetAnimation("WALK", &block) == &M::ms_aAnimations[0]);
        CHECK(M::GetAnimation(CKeyGen::GetUppercaseKey("run"), &block) ==
              &M::ms_aAnimations[1]);
        CHECK(M::GetAnimation("jump", &block) == nullptr);
        CHECK(M::GetAnimation(1) == &M::ms_aAnimations[1]);
    }

    // Uncompressed cache: insert, move-to-front, remove, evict,
    // run-compressed total time.
    {
        auto makeCompressed = [](CAnimBlendHierarchy& h, const char* name) {
            SetupHierarchy(&h, name, 0, 0.0f);
            auto* seq = new CAnimBlendSequence[1];
            seq[0].SetName("root");
            seq[0].SetNumFrames(2, false, true, nullptr);
            auto* frames = reinterpret_cast<
                CCompressedAnimBlendKeyFrameNoTrans*>(SeqKeyFrames(&seq[0]));
            frames[0].m_quatRotation = {0, 0, 0, 4096};
            frames[0].m_fDeltaTime = 30;
            frames[1].m_quatRotation = {0, 0, 0, 4096};
            frames[1].m_fDeltaTime = 60;
            h.SetAnimSequences(seq);
            h.SetNumSequences(1);
            h.SetCompressed(true);
        };
        CAnimBlendHierarchy a, b, c;
        makeCompressed(a, "cache-a");
        makeCompressed(b, "cache-b");
        M::UncompressAnimation(&a);
        CHECK(!a.IsUncompressed() == false);
        CHECK(a.GetLinkPtr() != nullptr);
        CHECK(M::ms_animCache.m_firstLink.m_pNext->item == &a);
        M::UncompressAnimation(&b);
        CHECK(M::ms_animCache.m_firstLink.m_pNext->item == &b);
        M::UncompressAnimation(&a); // already uncompressed: to front
        CHECK(M::ms_animCache.m_firstLink.m_pNext->item == &a);
        M::RemoveFromUncompressedCache(&b);
        CHECK(b.GetLinkPtr() == nullptr);
        M::RemoveFromUncompressedCache(&b); // no-op

        // Eviction with a 2-entry cache: a is LRU after b re-enters.
        M::RemoveFromUncompressedCache(&a);
        M::ms_animCache.Shutdown();
        M::ms_animCache.Init(2);
        a.SetCompressed(true);
        b.SetCompressed(true);
        makeCompressed(c, "cache-c");
        M::UncompressAnimation(&a);
        M::UncompressAnimation(&b);
        M::UncompressAnimation(&c);
        CHECK(a.GetLinkPtr() == nullptr);
        CHECK(!a.IsUncompressed()); // evicted: recompressed
        CHECK(b.GetLinkPtr() != nullptr);
        CHECK(c.GetLinkPtr() != nullptr);
        a.Shutdown();
        b.Shutdown();
        c.Shutdown();
        M::ms_animCache.Shutdown();
        M::ms_animCache.Init(50);

        CAnimBlendHierarchy run;
        makeCompressed(run, "run-compressed");
        run.SetRunCompressed(true);
        M::UncompressAnimation(&run);
        CHECK_FLOAT(run.GetTotalTime(), 1.0f);
        CHECK(run.GetLinkPtr() == nullptr);
        M::UncompressAnimation(&run); // total != 0: untouched
        CHECK_FLOAT(run.GetTotalTime(), 1.0f);
        run.Shutdown();
    }

    // Association groups + Add/Blend.
    {
        ResetBlocksAndAnimations(4);
        M::RegisterAnimBlock("ped"); // block 0 for refcounts
        auto* groups = new CAnimBlendAssocGroup[2];
        M::ms_aAnimAssocGroups = groups;
        CHECK(M::GetAnimBlendAssoc(ANIM_STD_PED) == &groups[0]);
        CAnimBlendHierarchy* hierA =
            SetupHierarchy(&M::ms_aAnimations[0], "walk", 0, 2.0f);
        CAnimBlendHierarchy* hierB =
            SetupHierarchy(&M::ms_aAnimations[1], "run", 0, 4.0f);
        groups[0].m_aAssociationArray =
            new CAnimBlendStaticAssociation[2];
        groups[0].m_numAssociations = 2;
        groups[0].m_idOffset = 10;
        groups[0].m_grpId = 0;
        for (int i = 0; i < 2; ++i) {
            auto& s = groups[0].m_aAssociationArray[i];
            s.m_iNumAnimBlendNodes = 0;
            s.m_animId = static_cast<int16>(10 + i);
            s.m_animGrp = 0;
            s.m_bitsFlag = 0x20;
            s.m_pAnimBlendHierarchy = i == 0 ? hierA : hierB;
        }
        CHECK(M::GetAnimAssociation(ANIM_STD_PED,
                                    static_cast<AnimationId>(11)) ==
              &groups[0].m_aAssociationArray[1]);
        CHECK(M::GetAnimAssociation(ANIM_STD_PED, "RUN") ==
              &groups[0].m_aAssociationArray[1]);
        {
            CAnimBlendAssociation* copy = M::CreateAnimAssociation(
                ANIM_STD_PED, static_cast<AnimationId>(10));
            CHECK(copy->m_animId == 10);
            CHECK(copy->m_pAnimBlendHierarchy == hierA);
            delete copy;
        }

        FakeClump fake;
        RpClump* clump = &fake.clump;
        CAnimBlendAssociation* first = M::AddAnimation(
            clump, ANIM_STD_PED, static_cast<AnimationId>(10));
        CHECK(fake.Head() == first);
        CHECK(first->m_bitsFlag & 0x1);
        first->m_fCurrentTime = 1.0f; // half of hierA total 2
        CAnimBlendAssociation* second = M::AddAnimation(
            clump, ANIM_STD_PED, static_cast<AnimationId>(11));
        CHECK(fake.Head() == second);
        CHECK_FLOAT(second->m_fCurrentTime, 2.0f); // synced to hierB 4
        CHECK(second->m_list.pPrev == fake.data.GetList());
        CHECK(first->m_list.pPrev == &second->m_list);

        CAnimBlendAssociation* synced = M::AddAnimationAndSync(
            clump, first, ANIM_STD_PED, static_cast<AnimationId>(11));
        CHECK(fake.Head() == synced);
        CHECK_FLOAT(synced->m_fCurrentTime, 2.0f);
        fake.DeleteAssociations();

        // AddAnimation by hierarchy, sync search + flag truncation.
        CAnimBlendAssociation* h1 =
            M::AddAnimation(clump, hierA, 0x10020);
        CHECK(h1->m_bitsFlag == (0x20 | 0x4000 | 0x1));
        h1->m_fCurrentTime = 1.0f;
        CAnimBlendAssociation* h2 = M::AddAnimation(clump, hierB, 0x20);
        CHECK_FLOAT(h2->m_fCurrentTime, 2.0f);
        CHECK(fake.Head() == h2);
        fake.DeleteAssociations();

        // BlendAnimation by hierarchy: blend-out + new amount 0.
        CAnimBlendAssociation* other =
            M::AddAnimation(clump, hierA, 0);
        other->m_fBlendAmount = 0.5f;
        other->m_fBlendDelta = 0.0f;
        CAnimBlendAssociation* blended =
            M::BlendAnimation(clump, hierB, 0, 0.2f);
        CHECK(fake.Head() == blended);
        CHECK_FLOAT(other->m_fBlendDelta, -0.1f);
        CHECK(other->m_bitsFlag & 0x4);
        CHECK_FLOAT(blended->m_fBlendAmount, 0.0f);
        CHECK_FLOAT(blended->m_fBlendDelta, 0.2f);
        // Existing target: delta = d - amount*d.
        blended->m_fBlendAmount = 0.25f;
        blended->m_fCurrentTime = 1.0f;
        CAnimBlendAssociation* again =
            M::BlendAnimation(clump, hierB, 0, 0.4f);
        CHECK(again == blended);
        CHECK_FLOAT(blended->m_fBlendDelta, 0.3f);
        fake.DeleteAssociations();

        // No other association: amount 1. Amount<=0 other: -4.
        CAnimBlendAssociation* solo =
            M::BlendAnimation(clump, hierA, 0, 0.2f);
        CHECK_FLOAT(solo->m_fBlendAmount, 1.0f);
        solo->m_fBlendAmount = 0.0f;
        M::BlendAnimation(clump, hierB, 0, 0.2f);
        CHECK_FLOAT(solo->m_fBlendDelta, -4.0f);
        fake.DeleteAssociations();

        // Flag 0x10 cross-block keep-faster-delta exception.
        hierA->SetAnimBlock(2);
        hierB->SetAnimBlock(1);
        CAnimBlendAssociation* cross =
            M::AddAnimation(clump, hierA, 0x10);
        cross->m_fBlendAmount = 0.5f;
        cross->m_fBlendDelta = -1.0f;
        M::BlendAnimation(clump, hierB, 0x10, 0.2f);
        CHECK_FLOAT(cross->m_fBlendDelta, -1.0f); // kept
        CHECK(cross->m_bitsFlag & 0x4);
        fake.DeleteAssociations();
        hierA->SetAnimBlock(0);
        hierB->SetAnimBlock(0);

        // BlendAnimation by group: sign-bit blend-out condition.
        groups[0].m_aAssociationArray[0].m_bitsFlag = 0;
        groups[0].m_aAssociationArray[1].m_bitsFlag = 0;
        CAnimBlendAssociation* gOther = M::AddAnimation(
            clump, ANIM_STD_PED, static_cast<AnimationId>(10));
        gOther->m_fBlendAmount = 0.5f;
        gOther->m_bitsFlag = 0; // sign differs from static (positive)
        CAnimBlendAssociation* gNew = M::BlendAnimation(
            clump, ANIM_STD_PED, static_cast<AnimationId>(11), 0.2f);
        CHECK_FLOAT(gOther->m_fBlendDelta, -0.1f);
        CHECK(gOther->m_bitsFlag & 0x4);
        CHECK_FLOAT(gNew->m_fBlendAmount, 0.0f);
        // Found by id/group returns the same association.
        gNew->m_fBlendAmount = 0.5f;
        gNew->m_fCurrentTime = 1.0f;
        CHECK(M::BlendAnimation(clump, ANIM_STD_PED,
                                static_cast<AnimationId>(11),
                                0.4f) == gNew);
        CHECK_FLOAT(gNew->m_fBlendDelta, 0.2f);
        fake.DeleteAssociations();
        // Same sign bit: no blend-out, new amount 1.
        CAnimBlendAssociation* same = M::AddAnimation(
            clump, ANIM_STD_PED, static_cast<AnimationId>(10));
        same->m_fBlendAmount = 0.5f;
        same->m_fBlendDelta = 0.0f;
        same->m_bitsFlag = 0x8000; // sign formula gives no blend-out
        CAnimBlendAssociation* sameNew = M::BlendAnimation(
            clump, ANIM_STD_PED, static_cast<AnimationId>(11), 0.2f);
        CHECK_FLOAT(same->m_fBlendDelta, 0.0f);
        CHECK(!(same->m_bitsFlag & 0x4));
        CHECK_FLOAT(sameNew->m_fBlendAmount, 1.0f);
        fake.DeleteAssociations();

        delete[] groups;
        M::ms_aAnimAssocGroups = nullptr;
    }

    // CreateAnimAssocGroups: loaded/unloaded/already-created,
    // associated clump via model info vtable + skin strip.
    {
        ResetBlocksAndAnimations(4);
        const int32 savedCount = M::ms_numAnimAssocDefinitions;
        M::AnimAssocDefinition saved[4];
        std::memcpy(saved, M::ms_aAnimAssocDefinitions, sizeof(saved));
        auto* groups = new CAnimBlendAssocGroup[4];
        M::ms_aAnimAssocGroups = groups;
        M::ms_numAnimAssocDefinitions = 4;

        int32 grpBlock = M::RegisterAnimBlock("grpblock");
        int32 modelBlock = M::RegisterAnimBlock("modelblock");
        int32 idleBlock = M::RegisterAnimBlock("idleblock");
        SetupHierarchy(&M::ms_aAnimations[0], "walk", grpBlock, 1.0f);
        SetupHierarchy(&M::ms_aAnimations[1], "run", grpBlock, 1.0f);
        SetupHierarchy(&M::ms_aAnimations[2], "jump", modelBlock, 1.0f);
        M::ms_aAnimBlocks[grpBlock].m_animIndex = 0;
        M::ms_aAnimBlocks[grpBlock].m_numAnims = 2;
        M::ms_aAnimBlocks[grpBlock].m_loaded = true;
        M::ms_aAnimBlocks[modelBlock].m_animIndex = 2;
        M::ms_aAnimBlocks[modelBlock].m_numAnims = 1;
        M::ms_aAnimBlocks[modelBlock].m_loaded = true;
        M::ms_numAnimations = 3;

        static const char* req0[2] = {"walk", "run"};
        static const char* req1[1] = {"jump"};
        static M::AnimDescriptor desc0[2] = {{static_cast<AnimationId>(10),
                                              0x20},
                                             {static_cast<AnimationId>(11),
                                              0x10}};
        static M::AnimDescriptor desc1[1] = {{static_cast<AnimationId>(20),
                                              0x8000}};
        auto setDef = [](int i, const char* group, const char* block,
                         int32 clumpId, int32 num,
                         const char** req, M::AnimDescriptor* desc) {
            auto& d = M::ms_aAnimAssocDefinitions[i];
            std::memset(&d, 0, sizeof(d));
            std::strcpy(d.pName, group);
            std::strcpy(d.pBlockName, block);
            d.associatedClumpId = clumpId;
            d.numReqAnims = num;
            d.aReqAnims = req;
            d.aAnimDesc = desc;
        };
        setDef(0, "grp0", "grpblock", -1, 2, req0, desc0);
        setDef(1, "grp1", "modelblock", 7, 1, req1, desc1);
        setDef(2, "grp2", "idleblock", -1, 1, req1, desc1);
        setDef(3, "grp3", "grpblock", -1, 2, req0, desc0);
        groups[3].m_aAssociationArray =
            new CAnimBlendStaticAssociation[1];
        auto* presetArray = groups[3].m_aAssociationArray;
        (void)idleBlock;

        FakeClump fake;
        struct FakeModel {
            void** vtable;
            RpClump* clump;
        };
        static void* vtable[16] = {};
        vtable[11] = reinterpret_cast<void*>(
            +[](void* self) -> RpClump* {
                return static_cast<FakeModel*>(self)->clump;
            });
        FakeModel model{vtable, &fake.clump};
        StubModelInfoPtrs[7] = &model;
        skinPresent = true;
        clumpInitCalls = clumpDestroyCalls = forAllAtomicsCalls = 0;

        M::CreateAnimAssocGroups();
        CHECK(groups[0].m_grpId == 0);
        CHECK(groups[0].m_idOffset == 10);
        CHECK(groups[0].m_numAssociations == 2);
        CHECK(groups[0].m_pAnimBlock == &M::ms_aAnimBlocks[grpBlock]);
        CHECK(groups[0].GetAnimation(10)->m_bitsFlag == 0x20);
        CHECK(groups[0].GetAnimation(11)->m_bitsFlag == 0x10);
        CHECK(groups[1].m_grpId == 1);
        CHECK(groups[1].m_idOffset == 20);
        CHECK(groups[1].GetAnimation(20)->m_bitsFlag == 0x8000);
        CHECK(clumpInitCalls == 1);
        CHECK(forAllAtomicsCalls == 1);
        CHECK(lastForAllCallback ==
              reinterpret_cast<void*>(&StubAtomicRemoveAnimFromSkinCB));
        CHECK(clumpDestroyCalls == 1);
        CHECK(groups[2].m_aAssociationArray == nullptr); // not loaded
        CHECK(groups[3].m_aAssociationArray == presetArray); // skipped
        skinPresent = false;
        StubModelInfoPtrs[7] = nullptr;
        delete[] groups;
        M::ms_aAnimAssocGroups = nullptr;
        std::memcpy(M::ms_aAnimAssocDefinitions, saved, sizeof(saved));
        M::ms_numAnimAssocDefinitions = savedCount;
    }

    // LoadAnimFile ANP3 (shared keyframe block) + ANP2 reload.
    {
        ResetBlocksAndAnimations(4);
        std::vector<uint8> data;
        PutBytes(data, "ANP3", 4);
        PutInt(data, 0);
        PutFixed(data, "anpblock", 24);
        PutInt(data, 2);
        // anim 0: compressed, type3 + type4 sequences
        PutFixed(data, "walk", 24);
        PutInt(data, 2);
        PutInt(data, 2 * 10 + 16);
        PutInt(data, 1);
        PutFixed(data, "root", 24);
        PutInt(data, 3);
        PutInt(data, 2);
        PutInt(data, 1);
        for (int i = 0; i < 20; ++i)
            data.push_back(static_cast<uint8>(i));
        PutFixed(data, "spine", 24);
        PutInt(data, 4);
        PutInt(data, 1);
        PutInt(data, 2);
        for (int i = 0; i < 16; ++i)
            data.push_back(static_cast<uint8>(0x40 + i));
        // anim 1: uncompressed type1
        PutFixed(data, "run", 24);
        PutInt(data, 1);
        PutInt(data, 20);
        PutInt(data, 0);
        PutFixed(data, "root", 24);
        PutInt(data, 1);
        PutInt(data, 1);
        PutInt(data, -1);
        PutFloat(data, 0.0f);
        PutFloat(data, 0.0f);
        PutFloat(data, 0.0f);
        PutFloat(data, 1.0f);
        PutFloat(data, 1.5f);
        LoadBytes(data, true);
        CHECK(M::ms_numAnimBlocks == 1);
        CHECK(M::ms_numAnimations == 2);
        CAnimBlock& block = M::ms_aAnimBlocks[0];
        CHECK_STR(block.m_name, "anpblock");
        CHECK(block.m_loaded);
        CHECK(block.m_animIndex == 0);
        CHECK(block.m_numAnims == 2);
        CHECK(block.m_firstAssocGroup == 118);
        CAnimBlendHierarchy& h0 = M::ms_aAnimations[0];
        CHECK(h0.GetHashKey() == CKeyGen::GetUppercaseKey("walk"));
        CHECK(h0.GetAnimBlock() == 0);
        CHECK(!h0.IsUncompressed());
        CHECK(h0.GetNumSequences() == 2);
        CAnimBlendSequence* seq0 = h0.GetAnimSequence(0);
        CAnimBlendSequence* seq1 = h0.GetAnimSequence(1);
        CHECK(SeqFlags(seq0) == (0x1 | 0x4 | 0x8 | 0x10));
        CHECK(SeqFlags(seq1) == (0x1 | 0x2 | 0x4 | 0x8 | 0x10));
        CHECK(SeqKeyFrames(seq1) == SeqKeyFrames(seq0) + 20);
        CHECK(SeqKeyFrames(seq0)[19] == 19);
        CHECK(SeqKeyFrames(seq1)[0] == 0x40);
        CAnimBlendHierarchy& h1 = M::ms_aAnimations[1];
        CHECK(h1.IsUncompressed());
        CHECK_FLOAT(h1.GetTotalTime(), 1.5f);
        CHECK(SeqFlags(h1.GetAnimSequence(0)) & 0x8); // ANP3 shared block

        // RemoveAnimBlock destroys matching groups + hierarchies.
        auto* groups = new CAnimBlendAssocGroup[2];
        groups[0].m_pAnimBlock = &block;
        groups[0].m_aAssociationArray =
            new CAnimBlendStaticAssociation[1];
        groups[0].m_numAssociations = 1;
        groups[1].m_pAnimBlock = nullptr;
        M::ms_aAnimAssocGroups = groups;
        const int32 savedCount = M::ms_numAnimAssocDefinitions;
        M::ms_numAnimAssocDefinitions = 2;
        block.m_numRefs = 3;
        M::RemoveAnimBlock(0);
        CHECK(groups[0].m_aAssociationArray == nullptr);
        CHECK(groups[0].m_numAssociations == 0);
        CHECK(!block.m_loaded);
        CHECK(block.m_numRefs == 0);
        CHECK(block.m_numAnims == 2); // kept (quirk)
        CHECK(h0.GetNumSequences() == 0);
        M::ms_numAnimAssocDefinitions = savedCount;
        delete[] groups;
        M::ms_aAnimAssocGroups = nullptr;

        // ANP2 reload of the same block: range kept, own keyframes.
        std::vector<uint8> data2;
        PutBytes(data2, "ANP2", 4);
        PutInt(data2, 0);
        PutFixed(data2, "anpblock", 24);
        PutInt(data2, 1);
        PutFixed(data2, "walk2", 24);
        PutInt(data2, 1);
        PutFixed(data2, "root", 24);
        PutInt(data2, 2);
        PutInt(data2, 1);
        PutInt(data2, 5);
        for (int i = 0; i < 8; ++i)
            PutFloat(data2, i == 3 ? 1.0f : (i == 4 ? 0.25f : 0.0f));
        LoadBytes(data2, true);
        CHECK(M::ms_numAnimations == 2); // never lowered
        CHECK(block.m_numAnims == 2);
        CHECK(block.m_loaded);
        CHECK(h0.IsUncompressed());
        CHECK_FLOAT(h0.GetTotalTime(), 0.25f);
        CHECK(SeqFlags(h0.GetAnimSequence(0)) ==
              (0x1 | 0x2 | 0x10)); // no shared-block flag

        // RemoveLastAnimFile rewinds ms_numAnimations.
        M::RemoveLastAnimFile();
        CHECK(M::ms_numAnimBlocks == 0);
        CHECK(M::ms_numAnimations == 0);
        CHECK(!block.m_loaded);
        CHECK(h0.GetNumSequences() == 0);
    }

    // LoadAnimFile(const char*) + LoadAnimFiles via fake files.
    {
        ResetBlocksAndAnimations(4);
        std::vector<uint8> data;
        PutBytes(data, "ANP2", 4);
        PutInt(data, 0);
        PutFixed(data, "fileblock", 24);
        PutInt(data, 1);
        PutFixed(data, "idle", 24);
        PutInt(data, 0);
        fakeFiles["ANIM\\CUSTOM.IFP"] = data;
        streamCloseCalls = 0;
        M::LoadAnimFile("ANIM\\CUSTOM.IFP");
        CHECK(lastStreamType == 2);
        CHECK(lastStreamAccess == 1);
        CHECK_STR(lastStreamName.c_str(), "ANIM\\CUSTOM.IFP");
        CHECK(streamCloseCalls == 1);
        CHECK(M::GetAnimationBlock("fileblock") != nullptr);
        CHECK(M::ms_numAnimations == 1);

        std::vector<uint8> ped;
        PutBytes(ped, "ANP2", 4);
        PutInt(ped, 0);
        PutFixed(ped, "ped", 24);
        PutInt(ped, 1);
        PutFixed(ped, "walk", 24);
        PutInt(ped, 0);
        fakeFiles["ANIM\\PED.IFP"] = ped;
        const int32 savedCount = M::ms_numAnimAssocDefinitions;
        M::ms_numAnimAssocDefinitions = 0; // CreateAnimAssocGroups no-op
        M::LoadAnimFiles();
        CHECK_STR(lastStreamName.c_str(), "ANIM\\PED.IFP");
        CHECK(M::ms_aAnimAssocGroups != nullptr);
        delete[] M::ms_aAnimAssocGroups;
        M::ms_aAnimAssocGroups = nullptr;
        M::ms_numAnimAssocDefinitions = savedCount;
        CHECK(M::GetAnimationBlock("ped") != nullptr);
    }

    // Old IFF, compressed: KR00/KRT0/KRTS conversion + clamps,
    // zero-frame and unknown-type sequences skipped.
    {
        ResetBlocksAndAnimations(4);
        std::vector<uint8> data;
        PutChunk(data, "ANIM", {});
        std::vector<uint8> namePayload;
        PutInt(namePayload, 1);
        PutBytes(namePayload, "iffblock", 9); // size 13, aligned to 16
        PutChunk(data, "NAME", namePayload);
        std::vector<uint8> animName;
        PutBytes(animName, "iffwalk", 8);
        PutChunk(data, "ANIM", animName);
        PutChunk(data, "XXXX", {});
        std::vector<uint8> seqCount;
        PutInt(seqCount, 6);
        PutChunk(data, "SEQS", seqCount);
        auto putSeq = [&data](const char* node, int32 nFrames,
                              int32 boneTag, const char* keyType,
                              const std::vector<uint8>& keys,
                              int32 dataSize = 0x2C) {
            PutChunk(data, "SEQN", {});
            std::vector<uint8> payload;
            PutFixed(payload, node, 24);
            PutInt(payload, 0);
            PutInt(payload, nFrames);
            PutInt(payload, 0);
            PutInt(payload, 0);
            PutInt(payload, boneTag);
            payload.resize(static_cast<std::size_t>(dataSize));
            PutChunk(data, "DATA", payload);
            if (keyType)
                PutChunk(data, keyType, keys);
        };
        std::vector<uint8> kr00;
        PutFloat(kr00, 0.5f); PutFloat(kr00, -0.25f);
        PutFloat(kr00, 0.0f); PutFloat(kr00, 1.0f); PutFloat(kr00, 0.5f);
        PutFloat(kr00, 0.0f); PutFloat(kr00, 0.0f);
        PutFloat(kr00, 0.0f); PutFloat(kr00, 1.0f); PutFloat(kr00, 1.0f);
        putSeq("root", 2, 3, "KR00", kr00);
        std::vector<uint8> krt0;
        PutFloat(krt0, 9.0f); PutFloat(krt0, 0.5f);
        PutFloat(krt0, 0.0f); PutFloat(krt0, 1.0f);
        PutFloat(krt0, 33.0f); PutFloat(krt0, 0.5f);
        PutFloat(krt0, -0.5f); PutFloat(krt0, 0.25f);
        putSeq("spine", 1, -1, "KRT0", krt0);
        std::vector<uint8> krts;
        PutFloat(krts, 0.0f); PutFloat(krts, 0.0f);
        PutFloat(krts, 0.5f); PutFloat(krts, 1.0f);
        PutFloat(krts, 1.0f); PutFloat(krts, 2.0f); PutFloat(krts, 3.0f);
        PutFloat(krts, 9.0f); PutFloat(krts, 9.0f); PutFloat(krts, 9.0f);
        PutFloat(krts, 2.0f);
        putSeq("pelvis", 1, 41, "KRTS", krts);
        putSeq("empty", 0, 7, nullptr, {});
        putSeq("unknown", 2, 8, "XXXX", {});
        std::vector<uint8> last;
        PutFloat(last, 0.0f); PutFloat(last, 0.0f);
        PutFloat(last, 0.0f); PutFloat(last, 1.0f); PutFloat(last, 0.5f);
        putSeq("tail", 1, 9, "KR00", last, 40); // short DATA: no bone tag

        checkForPumpCalls = 0;
        LoadBytes(data, true);
        CHECK(checkForPumpCalls == 6);
        CHECK(M::ms_numAnimations == 1);
        CAnimBlendHierarchy& h = M::ms_aAnimations[0];
        CHECK(!h.IsUncompressed());
        CHECK(h.GetNumSequences() == 6);
        auto* f0 = reinterpret_cast<CCompressedAnimBlendKeyFrameNoTrans*>(
            SeqKeyFrames(h.GetAnimSequence(0)));
        CHECK(f0[0].m_quatRotation.x == -2048);
        CHECK(f0[0].m_quatRotation.y == 1024);
        CHECK(f0[0].m_quatRotation.w == 4096);
        CHECK(f0[0].m_fDeltaTime == 30);
        CHECK(f0[1].m_fDeltaTime == 60);
        CHECK(SeqFlags(h.GetAnimSequence(0)) & 0x10);
        auto* f1 = reinterpret_cast<CCompressedAnimBlendKeyFrame*>(
            SeqKeyFrames(h.GetAnimSequence(1)));
        CHECK(f1[0].m_quatRotation.x == 0); // |quat| > 8 clamp
        CHECK(f1[0].m_quatRotation.y == -2048);
        CHECK(f1[0].m_fDeltaTime == 15);
        CHECK(f1[0].m_vecTranslation.x == 0); // |trans| > 32 clamp
        CHECK(f1[0].m_vecTranslation.y == 512);
        CHECK(f1[0].m_vecTranslation.z == -512);
        auto* f2 = reinterpret_cast<CCompressedAnimBlendKeyFrame*>(
            SeqKeyFrames(h.GetAnimSequence(2)));
        CHECK(f2[0].m_quatRotation.z == -2048);
        CHECK(f2[0].m_fDeltaTime == 120);
        CHECK(f2[0].m_vecTranslation.x == 1024);
        CHECK(f2[0].m_vecTranslation.y == 2048);
        CHECK(f2[0].m_vecTranslation.z == 3072);
        CHECK(SeqNumFrames(h.GetAnimSequence(3)) == 0);
        CHECK(SeqNumFrames(h.GetAnimSequence(4)) == 0);
        CHECK(SeqKeyFrames(h.GetAnimSequence(4)) == nullptr);
        CHECK(SeqNumFrames(h.GetAnimSequence(5)) == 1);
        CHECK(!(SeqFlags(h.GetAnimSequence(5)) & 0x10));
    }

    // Old IFF, namesToLoad forces uncompressed.
    {
        ResetBlocksAndAnimations(4);
        std::vector<uint8> data;
        PutChunk(data, "ANIM", {});
        std::vector<uint8> namePayload;
        PutInt(namePayload, 1);
        PutBytes(namePayload, "keepblock", 10);
        PutChunk(data, "NAME", namePayload);
        std::vector<uint8> animName;
        PutBytes(animName, "keepme", 7);
        PutChunk(data, "ANIM", animName);
        PutChunk(data, "XXXX", {});
        std::vector<uint8> seqCount;
        PutInt(seqCount, 2);
        PutChunk(data, "SEQS", seqCount);
        auto putSeq = [&data](const char* node, int32 nFrames,
                              const char* keyType,
                              const std::vector<uint8>& keys) {
            PutChunk(data, "SEQN", {});
            std::vector<uint8> payload;
            PutFixed(payload, node, 24);
            PutInt(payload, 0);
            PutInt(payload, nFrames);
            PutInt(payload, 0);
            PutInt(payload, 0);
            PutInt(payload, -1);
            PutChunk(data, "DATA", payload);
            PutChunk(data, keyType, keys);
        };
        std::vector<uint8> kr00;
        PutFloat(kr00, 0.5f); PutFloat(kr00, -0.25f);
        PutFloat(kr00, 0.125f); PutFloat(kr00, 1.0f);
        PutFloat(kr00, 0.5f);
        PutFloat(kr00, 0.5f); PutFloat(kr00, -0.25f);
        PutFloat(kr00, 0.125f); PutFloat(kr00, 1.0f);
        PutFloat(kr00, 1.5f);
        putSeq("root", 2, "KR00", kr00);
        std::vector<uint8> krt0;
        PutFloat(krt0, 0.0f); PutFloat(krt0, 0.0f);
        PutFloat(krt0, 0.0f); PutFloat(krt0, 1.0f);
        PutFloat(krt0, 1.0f); PutFloat(krt0, 2.0f); PutFloat(krt0, 3.0f);
        PutFloat(krt0, 0.5f);
        putSeq("spine", 1, "KRT0", krt0);
        static const char names[2][32] = {"KEEPME", ""};
        LoadBytes(data, true, names);
        CAnimBlendHierarchy& h = M::ms_aAnimations[0];
        CHECK(h.IsUncompressed());
        CHECK_FLOAT(h.GetTotalTime(), 1.5f);
        auto* f0 = reinterpret_cast<CAnimBlendKeyFrameNoTrans*>(
            SeqKeyFrames(h.GetAnimSequence(0)));
        CHECK_FLOAT(f0[0].m_quatRotation.v[0], -0.5f);
        CHECK_FLOAT(f0[0].m_quatRotation.v[1], 0.25f);
        CHECK_FLOAT(f0[0].m_quatRotation.v[2], -0.125f);
        CHECK_FLOAT(f0[0].m_quatRotation.v[3], 1.0f);
        CHECK_FLOAT(f0[0].m_fDeltaTime, 0.5f);
        CHECK_FLOAT(f0[1].m_fDeltaTime, 1.0f); // delta-converted
        auto* f1 = reinterpret_cast<CAnimBlendKeyFrame*>(
            SeqKeyFrames(h.GetAnimSequence(1)));
        CHECK_FLOAT(f1[0].m_vecTranslation.x, 1.0f);
        CHECK_FLOAT(f1[0].m_vecTranslation.z, 3.0f);
        CHECK_FLOAT(f1[0].m_fDeltaTime, 0.5f);
    }

    // Shutdown: streaming models, hierarchies, cache, groups.
    {
        ResetBlocksAndAnimations(4);
        SetupHierarchy(&M::ms_aAnimations[0], "walk", 0, 1.0f);
        auto* seq = new CAnimBlendSequence[1];
        seq[0].SetName("root");
        seq[0].SetNumFrames(1, false, false, nullptr);
        M::ms_aAnimations[0].SetAnimSequences(seq);
        M::ms_aAnimations[0].SetNumSequences(1);
        M::ms_numAnimations = 1;
        auto* groups = new CAnimBlendAssocGroup[2];
        groups[0].m_aAssociationArray =
            new CAnimBlendStaticAssociation[1];
        groups[0].m_numAssociations = 1;
        M::ms_aAnimAssocGroups = groups;
        removedModels.clear();
        M::Shutdown();
        CHECK(removedModels.size() == 180);
        CHECK(removedModels.front() == 25575);
        CHECK(removedModels.back() == 25754);
        CHECK(M::ms_aAnimations[0].GetNumSequences() == 0);
        CHECK(M::ms_animCache.m_pStore == nullptr);
        CHECK(M::ms_aAnimAssocGroups == groups); // not nulled (quirk)
        M::ms_aAnimAssocGroups = nullptr;        // already freed
        M::ms_numAnimations = 0;
    }

    if (failures == 0)
        std::printf("test_anim_manager: PASS\n");
    return failures ? 1 : 0;
}
