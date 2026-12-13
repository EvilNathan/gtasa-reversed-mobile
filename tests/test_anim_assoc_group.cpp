// Host tests for CAnimBlendAssocGroup + strcmpIgnoringDigits.
// Everything it calls into (CAnimManager, CModelInfo, RenderWare
// clump helpers, CKeyGen) is stubbed here with recording fakes;
// hierarchies are raw storage with the hash key written at its
// DWARF offset 0, and the static/dynamic association classes are
// stubbed at their real mangled names, so only
// AnimBlendAssocGroup.cpp is linked.
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Animation/AnimBlendAssocGroup.h"
#include "../source/game/Core/KeyGen.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// --- CKeyGen stub: uppercase FNV-1a (only self-consistency and
// case-insensitivity matter here) --------------------------------
uint32 CKeyGen::GetUppercaseKey(const char* str) {
    uint32 hash = 2166136261u;
    for (; *str; ++str) {
        char c = *str;
        if (c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 0x20);
        hash = (hash ^ static_cast<uint8>(c)) * 16777619u;
    }
    return hash;
}

// --- association stubs -------------------------------------------
static int staticCtorCalls = 0, staticDtorCalls = 0;
static int staticInitCalls = 0;
static RpClump* lastInitClump = nullptr;
static CAnimBlendHierarchy* lastInitHierarchy = nullptr;
static int dtorOrder[16];
static int dtorOrderCount = 0;
static char dummySequences;

CAnimBlendStaticAssociation::CAnimBlendStaticAssociation()
    : m_iNumAnimBlendNodes(0), m_animId(-1), m_animGrp(-1),
      m_bitsFlag(0), m_pAnimBlendSequences(nullptr),
      m_pAnimBlendHierarchy(nullptr) {
    ++staticCtorCalls;
}
CAnimBlendStaticAssociation::~CAnimBlendStaticAssociation() {
    ++staticDtorCalls;
    if (dtorOrderCount < 16)
        dtorOrder[dtorOrderCount++] = m_animId;
}
void CAnimBlendStaticAssociation::Init(RpClump* clump,
                                       CAnimBlendHierarchy* hierarchy) {
    ++staticInitCalls;
    lastInitClump = clump;
    lastInitHierarchy = hierarchy;
    m_pAnimBlendHierarchy = hierarchy;
    m_pAnimBlendSequences =
        clump ? reinterpret_cast<CAnimBlendSequence**>(&dummySequences)
              : nullptr;
}

CAnimBlendAssociation::~CAnimBlendAssociation() {}

static int assocCopyCtorCalls = 0;
static CAnimBlendStaticAssociation* lastCopySource = nullptr;
CAnimBlendAssociation::CAnimBlendAssociation(
    CAnimBlendStaticAssociation& other) {
    ++assocCopyCtorCalls;
    lastCopySource = &other;
    std::memset(static_cast<char*>(static_cast<void*>(this)) + 8, 0,
                sizeof(*this) - 8);
}

// --- external stubs ----------------------------------------------
static CAnimBlock testBlock;
static int getBlockCalls = 0;
static const char* lastBlockName = nullptr;
static int uncompressCalls = 0;
static CAnimBlendHierarchy* lastUncompressed = nullptr;

// Raw hierarchy storage behind the ms_aAnimations symbol.
alignas(8) static char hierarchyStorage[0x28 * 8];
static CAnimBlendHierarchy* Hier(int i) {
    return reinterpret_cast<CAnimBlendHierarchy*>(hierarchyStorage +
                                                  i * 0x28);
}
static void SetHierHash(int i, const char* name) {
    At<uint32>(Hier(i), 0) = CKeyGen::GetUppercaseKey(name);
}

struct FakeModelInfo {
    void** vtable;
    RpClump* clump;
};
static int createClumpCalls = 0;
static RpClump* FakeCreateClump(void* self) {
    ++createClumpCalls;
    return static_cast<FakeModelInfo*>(self)->clump;
}
static void* fakeVtable[16];
static FakeModelInfo fakeModels[8];
static void SetupModel(int i, RpClump* clump) {
    for (int s = 0; s < 16; ++s)
        fakeVtable[s] = nullptr;
    fakeVtable[11] = reinterpret_cast<void*>(&FakeCreateClump);
    fakeModels[i].vtable = fakeVtable;
    fakeModels[i].clump = clump;
}

// Model lookup tables filled per test.
static uint32 hashModelKeys[8];
static void* hashModels[8];
static int hashModelCount = 0;
static const char* nameModelKeys[8];
static void* nameModels[8];
static int nameModelCount = 0;
static const char* animNameKeys[8];
static CAnimBlendHierarchy* animNameValues[8];
static int animNameCount = 0;

static int clumpInitCalls = 0, clumpDestroyCalls = 0;
static int forAllAtomicsCalls = 0;
static void* lastCallback = nullptr;
static bool skinPresent = false;
static char fakeAtomic[0x40];
static char fakeGeometry[0x10];
static bool atomicPresent = true;

extern "C" {
CAnimBlock* StubGetAnimationBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
CAnimBlock* StubGetAnimationBlock(const char* name) {
    ++getBlockCalls;
    lastBlockName = name;
    return &testBlock;
}
CAnimBlendHierarchy* StubGetAnimation(const char* name,
                                      const CAnimBlock*)
    asm("_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
CAnimBlendHierarchy* StubGetAnimation(const char* name,
                                      const CAnimBlock*) {
    for (int i = 0; i < animNameCount; ++i)
        if (std::strcmp(name, animNameKeys[i]) == 0)
            return animNameValues[i];
    return nullptr;
}
void StubUncompress(CAnimBlendHierarchy* hierarchy)
    asm("_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy");
void StubUncompress(CAnimBlendHierarchy* hierarchy) {
    ++uncompressCalls;
    lastUncompressed = hierarchy;
}
extern char StubMsAnimations[] asm("_ZN12CAnimManager14ms_aAnimationsE");
char StubMsAnimations[0x28 * 8] __attribute__((aligned(8)));
void* StubGetModelInfoFromHashKey(uint32 hashKey, int32*)
    asm("_ZN10CModelInfo23GetModelInfoFromHashKeyEjPi");
void* StubGetModelInfoFromHashKey(uint32 hashKey, int32*) {
    for (int i = 0; i < hashModelCount; ++i)
        if (hashModelKeys[i] == hashKey)
            return hashModels[i];
    return nullptr;
}
void* StubGetModelInfo(const char* name, int32*)
    asm("_ZN10CModelInfo12GetModelInfoEPKcPi");
void* StubGetModelInfo(const char* name, int32*) {
    for (int i = 0; i < nameModelCount; ++i)
        if (std::strcmp(name, nameModelKeys[i]) == 0)
            return nameModels[i];
    return nullptr;
}
extern int32 StubLastPositionSearched
    asm("_ZN10CModelInfo23ms_lastPositionSearchedE");
int32 StubLastPositionSearched = -7;
void StubRpAnimBlendClumpInit(RpClump*)
    asm("_Z20RpAnimBlendClumpInitP7RpClump");
void StubRpAnimBlendClumpInit(RpClump*) { ++clumpInitCalls; }
void* StubGetFirstAtomic(RpClump*) asm("_Z14GetFirstAtomicP7RpClump");
void* StubGetFirstAtomic(RpClump*) {
    At<void*>(fakeAtomic, 0x30) = fakeGeometry;
    return atomicPresent ? fakeAtomic : nullptr;
}
void* StubRpSkinGeometryGetSkin(void*) asm("RpSkinGeometryGetSkin");
void* StubRpSkinGeometryGetSkin(void* geometry) {
    CHECK(geometry == fakeGeometry);
    return skinPresent ? fakeGeometry : nullptr;
}
RpClump* StubRpClumpForAllAtomics(RpClump*, void* callback, void*)
    asm("_Z20RpClumpForAllAtomicsP7RpClumpPFP8RpAtomicS2_PvES3_");
RpClump* StubRpClumpForAllAtomics(RpClump* clump, void* callback,
                                  void*) {
    ++forAllAtomicsCalls;
    lastCallback = callback;
    return clump;
}
void* StubAtomicRemoveAnimFromSkinCB(void*, void*)
    asm("_Z26AtomicRemoveAnimFromSkinCBP8RpAtomicPv");
void* StubAtomicRemoveAnimFromSkinCB(void* atomic, void*) {
    return atomic;
}
void StubRpClumpDestroy(RpClump*) asm("_Z14RpClumpDestroyP7RpClump");
void StubRpClumpDestroy(RpClump*) { ++clumpDestroyCalls; }
} // extern "C"

static void ResetStubs() {
    staticCtorCalls = staticDtorCalls = staticInitCalls = 0;
    dtorOrderCount = 0;
    getBlockCalls = uncompressCalls = 0;
    createClumpCalls = clumpInitCalls = clumpDestroyCalls = 0;
    forAllAtomicsCalls = 0;
    lastCallback = nullptr;
    skinPresent = false;
    atomicPresent = true;
    hashModelCount = nameModelCount = animNameCount = 0;
    assocCopyCtorCalls = 0;
    lastCopySource = nullptr;
    std::memset(&testBlock, 0, sizeof(testBlock));
    std::memset(hierarchyStorage, 0, sizeof(hierarchyStorage));
    std::memcpy(StubMsAnimations, hierarchyStorage,
                sizeof(hierarchyStorage));
}
static void SyncHierarchies() {
    std::memcpy(StubMsAnimations, hierarchyStorage,
                sizeof(hierarchyStorage));
}

int main() {
    // ctor + inline accessors
    {
        CAnimBlendAssocGroup group;
        CHECK(group.m_pAnimBlock == nullptr);
        CHECK(group.m_aAssociationArray == nullptr);
        CHECK(group.m_numAssociations == 0);
        CHECK(group.m_idOffset == 0);
        CHECK(group.m_grpId == -1);
        CHECK(!group.IsCreated());
        group.SetGroupId(5);
        group.SetIdOffset(100);
        CHECK(group.GetGroupId() == 5);
        CHECK(group.GetIdOffset() == 100);
        CHECK(group.GetNumAnimations() == 0);
        CHECK(group.GetAnimBlock() == nullptr);
        // Destroy with no array leaves the count untouched (quirk)
        group.m_numAssociations = 7;
        group.DestroyAssociations();
        CHECK(group.m_numAssociations == 7);
    }

    // strcmpIgnoringDigits
    CHECK(strcmpIgnoringDigits("", ""));
    CHECK(strcmpIgnoringDigits("Walk", "wALK"));
    CHECK(strcmpIgnoringDigits("a12", "a34")); // digit pairs differ
    CHECK(strcmpIgnoringDigits("a1", "a"));
    CHECK(strcmpIgnoringDigits("a", "a22"));
    CHECK(strcmpIgnoringDigits("run2", "RUN9"));
    CHECK(!strcmpIgnoringDigits("a1b", "ab")); // digit vs letter
    CHECK(!strcmpIgnoringDigits("ab", "a1b"));
    CHECK(!strcmpIgnoringDigits("walk", "run"));
    CHECK(!strcmpIgnoringDigits("walk1", "walkx"));
    CHECK(!strcmpIgnoringDigits("", "a"));

    // CreateAssociations(blockName)
    ResetStubs();
    {
        testBlock.m_animIndex = 2;
        testBlock.m_numAnims = 3;
        SetHierHash(2, "idle");
        SetHierHash(3, "walk");
        SetHierHash(4, "run");
        SyncHierarchies();
        char clumpA[8], clumpB[8], clumpC[8];
        SetupModel(0, reinterpret_cast<RpClump*>(clumpA));
        SetupModel(1, reinterpret_cast<RpClump*>(clumpB));
        SetupModel(2, reinterpret_cast<RpClump*>(clumpC));
        hashModelKeys[0] = CKeyGen::GetUppercaseKey("idle");
        hashModels[0] = &fakeModels[0];
        hashModelKeys[1] = CKeyGen::GetUppercaseKey("walk");
        hashModels[1] = &fakeModels[1];
        hashModelKeys[2] = CKeyGen::GetUppercaseKey("run");
        hashModels[2] = &fakeModels[2];
        hashModelCount = 3;
        skinPresent = true;

        CAnimBlendAssocGroup group;
        group.SetIdOffset(100);
        group.SetGroupId(9);
        group.CreateAssociations("ped");
        CHECK(getBlockCalls == 1);
        CHECK(std::strcmp(lastBlockName, "ped") == 0);
        CHECK(group.GetAnimBlock() == &testBlock);
        CHECK(group.m_numAssociations == 3);
        CHECK(staticCtorCalls == 3);
        CHECK(staticInitCalls == 3);
        CHECK(createClumpCalls == 3);
        CHECK(clumpInitCalls == 3);
        CHECK(clumpDestroyCalls == 3);
        CHECK(forAllAtomicsCalls == 3); // skin present
        CHECK(lastCallback ==
              reinterpret_cast<void*>(&StubAtomicRemoveAnimFromSkinCB));
        for (int i = 0; i < 3; ++i) {
            CHECK(group.m_aAssociationArray[i].m_animId == 100 + i);
            CHECK(group.m_aAssociationArray[i].m_animGrp == 9);
        }

        // lookups
        CHECK(group.GetAnimation("RUN") ==
              &group.m_aAssociationArray[2]);
        CHECK(group.GetAnimation("swim") == nullptr);
        CHECK(group.GetAnimation(101u) == &group.m_aAssociationArray[1]);
        CHECK(group.GetAnimationId("idle") == 100u);
        CHECK(group.GetAnimationId("swim") == 0xFFFFFFFFu);

        // CopyAnimation by name and id; uncompress before copy
        CAnimBlendAssociation* copy = group.CopyAnimation("idle");
        CHECK(copy != nullptr);
        CHECK(uncompressCalls == 1);
        CHECK(lastUncompressed ==
              reinterpret_cast<CAnimBlendHierarchy*>(StubMsAnimations +
                                                     2 * 0x28));
        CHECK(assocCopyCtorCalls == 1);
        CHECK(lastCopySource == &group.m_aAssociationArray[0]);
        std::free(copy);
        CHECK(group.CopyAnimation("swim") == nullptr);
        copy = group.CopyAnimation(102u);
        CHECK(copy != nullptr);
        CHECK(lastCopySource == &group.m_aAssociationArray[2]);
        std::free(copy);

        // Destroy: reverse-order dtors, then null/0; idempotent
        group.DestroyAssociations();
        CHECK(staticDtorCalls == 3);
        CHECK(dtorOrderCount == 3);
        CHECK(dtorOrder[0] == 102 && dtorOrder[1] == 101 &&
              dtorOrder[2] == 100);
        CHECK(group.m_aAssociationArray == nullptr);
        CHECK(group.m_numAssociations == 0);
        CHECK(group.m_grpId == 9); // not reset (quirk)
        group.DestroyAssociations();
        CHECK(staticDtorCalls == 3);
    }

    // Missing model: slot stays default but gets id/group
    // (a name lookup over it would deref a null hierarchy in
    // the original too, so none is done here).
    ResetStubs();
    {
        testBlock.m_animIndex = 0;
        testBlock.m_numAnims = 1;
        SetHierHash(0, "idle");
        SyncHierarchies();
        CAnimBlendAssocGroup group;
        group.SetIdOffset(4);
        group.SetGroupId(6);
        group.CreateAssociations("ped");
        CHECK(group.m_numAssociations == 1);
        CHECK(staticInitCalls == 0);
        CHECK(group.m_aAssociationArray[0].m_pAnimBlendHierarchy ==
              nullptr);
        CHECK(group.m_aAssociationArray[0].m_animId == 4);
        CHECK(group.m_aAssociationArray[0].m_animGrp == 6);
    }

    // CreateAssociations(block, animNames, modelNames, stride):
    // last match wins, unmatched/missing skipped + compacted
    ResetStubs();
    {
        testBlock.m_animIndex = 0;
        testBlock.m_numAnims = 3;
        SetHierHash(0, "idle");
        SetHierHash(1, "walk");
        SetHierHash(2, "run");
        SyncHierarchies();
        // stride 8 buffers; "idle" appears at 0 and 2 (last wins),
        // "walk" at 1; "run" absent.
        char animNames[24] = {};
        std::strcpy(animNames + 0, "idle");
        std::strcpy(animNames + 8, "walk");
        std::strcpy(animNames + 16, "IDLE");
        char modelNames[24] = {};
        std::strcpy(modelNames + 0, "modelA");
        std::strcpy(modelNames + 8, "modelB");
        std::strcpy(modelNames + 16, "modelC");
        char clump[8];
        SetupModel(0, reinterpret_cast<RpClump*>(clump));
        nameModelKeys[0] = "modelC"; // only last-match model exists
        nameModels[0] = &fakeModels[0];
        nameModelCount = 1;
        StubLastPositionSearched = 42;

        CAnimBlendAssocGroup group;
        group.SetIdOffset(10);
        group.SetGroupId(3);
        group.CreateAssociations("ped", animNames, modelNames, 8);
        // idle -> found=2 -> modelC ok; walk -> modelB missing,
        // skipped; run -> no match, skipped.
        CHECK(group.m_numAssociations == 1);
        CHECK(staticInitCalls == 1);
        CHECK(group.m_aAssociationArray[0].m_animId == 10);
        CHECK(group.m_aAssociationArray[0].m_animGrp == 3);
        CHECK(StubLastPositionSearched == 0); // reset before lookup

        // null modelNameData delegates to one-arg overload
        ResetStubs();
        testBlock.m_numAnims = 0;
        CAnimBlendAssocGroup group2;
        group2.CreateAssociations("ped", animNames, nullptr, 8);
        CHECK(getBlockCalls == 1);
        CHECK(group2.m_numAssociations == 0);
    }

    // CreateAssociations(block, clump) + InitEmptyAssociations
    ResetStubs();
    {
        testBlock.m_animIndex = 1;
        testBlock.m_numAnims = 2;
        SetHierHash(1, "idle");
        SetHierHash(2, "walk");
        SyncHierarchies();
        char clumpBuf[8];
        RpClump* clump = reinterpret_cast<RpClump*>(clumpBuf);
        CAnimBlendAssocGroup group;
        group.SetIdOffset(50);
        group.CreateAssociations("ped", clump);
        CHECK(group.m_numAssociations == 2);
        CHECK(staticInitCalls == 2);
        CHECK(lastInitClump == clump);
        CHECK(clumpDestroyCalls == 0); // caller's clump kept
        CHECK(group.m_aAssociationArray[1].m_animId == 51);

        // InitEmpty only re-inits slots without a sequence array
        group.m_aAssociationArray[0].m_pAnimBlendSequences = nullptr;
        staticInitCalls = 0;
        group.InitEmptyAssociations(clump);
        CHECK(staticInitCalls == 1);
        CHECK(lastInitHierarchy ==
              group.m_aAssociationArray[0].m_pAnimBlendHierarchy);
    }

    // CreateAssociations(block, clump, names, numAnims)
    ResetStubs();
    {
        testBlock.m_numAnims = 99; // ignored for sizing
        animNameKeys[0] = "idle";
        animNameValues[0] = Hier(0);
        animNameKeys[1] = "ghost";
        animNameValues[1] = nullptr; // unchecked null hierarchy
        animNameCount = 2;
        const char* names[3] = {"idle", "", "ghost"};
        char clumpBuf[8];
        CAnimBlendAssocGroup group;
        group.SetIdOffset(7);
        group.SetGroupId(2);
        group.CreateAssociations(
            "ped", reinterpret_cast<RpClump*>(clumpBuf), names, 3);
        CHECK(group.m_numAssociations == 3);
        CHECK(staticCtorCalls == 3);
        CHECK(staticInitCalls == 2); // empty name skipped
        CHECK(group.m_aAssociationArray[0].m_animId == 7);
        CHECK(group.m_aAssociationArray[1].m_animId == -1);
        CHECK(group.m_aAssociationArray[2].m_animId == 9);
        CHECK(group.m_aAssociationArray[2].m_pAnimBlendHierarchy ==
              nullptr);
        for (int i = 0; i < 3; ++i)
            CHECK(group.m_aAssociationArray[i].m_animGrp == 2);
    }

    // destructor frees the array
    ResetStubs();
    {
        testBlock.m_numAnims = 2;
        SyncHierarchies();
        {
            CAnimBlendAssocGroup group;
            group.CreateAssociations("ped");
            CHECK(staticCtorCalls == 2);
        }
        CHECK(staticDtorCalls == 2);
    }

    if (failures == 0)
        std::printf("test_anim_assoc_group: PASS\n");
    return failures ? 1 : 0;
}
