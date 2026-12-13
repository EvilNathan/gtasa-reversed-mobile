// Host tests for RpAnimBlend.cpp / RpAnimBlendClump.cpp. The
// RenderWare externals are stubbed with recording fakes;
// CAnimBlendClumpData / CAnimBlendAssociation / CKeyGen get
// minimal faithful stubs (association destructor unlinks, as the
// real one does) so only RpAnimBlend.cpp is linked.
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Animation/RpAnimBlend.h"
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

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// --- ClumpOffset + fake clump storage --------------------------------
struct FakeClump {
    RpClump clump;
    CAnimBlendClumpData* data;
};
int32 g_clumpOffset asm("ClumpOffset");
static_assert(offsetof(FakeClump, data) == 0x60);

// --- CAnimBlendClumpData stub (members at DWARF offsets) -------------
CAnimBlendClumpData::CAnimBlendClumpData() {
    At<ListLink*>(this, 0) = nullptr;
    At<ListLink*>(this, 8) = nullptr;
    At<int32>(this, 0x10) = 0;
    At<float*>(this, 0x18) = nullptr;
    At<AnimBlendFrameData*>(this, 0x20) = nullptr;
}
CAnimBlendClumpData::~CAnimBlendClumpData() {
    std::free(At<AnimBlendFrameData*>(this, 0x20));
}
void CAnimBlendClumpData::SetNumberOfBones(int32 numBones) {
    At<int32>(this, 0x10) = numBones;
    std::free(At<AnimBlendFrameData*>(this, 0x20));
    At<AnimBlendFrameData*>(this, 0x20) =
        numBones > 0 ? static_cast<AnimBlendFrameData*>(
                           std::calloc(numBones, sizeof(AnimBlendFrameData)))
                     : nullptr;
}
void CAnimBlendClumpData::ForAllFrames(AnimBlendFrameCallback callback,
                                       void* data) {
    AnimBlendFrameData* frames = At<AnimBlendFrameData*>(this, 0x20);
    for (int32 i = 0; i < At<int32>(this, 0x10); ++i)
        callback(&frames[i], data);
}

// --- CAnimBlendAssociation stub --------------------------------------
static int assocAlive = 0;
static float lastStartTime = -1.0f;
CAnimBlendAssociation::CAnimBlendAssociation()
    : m_list(), m_iNumAnimBlendNodes(0), m_animGrp(-1), pad0(0),
      m_pAnimBlendNodes(nullptr), m_pAnimBlendHierarchy(nullptr),
      m_fBlendAmount(0.0f), m_fBlendDelta(0.0f), m_fCurrentTime(0.0f),
      m_fSpeed(1.0f), m_fTimeStep(0.0f), m_animId(-1), m_bitsFlag(0),
      m_cbType(ABCB_NONE), pad1(0), m_cb(nullptr), m_pCBData(nullptr) {
    ++assocAlive;
}
CAnimBlendAssociation::~CAnimBlendAssociation() {
    if (m_list.pPrev)
        m_list.pPrev->pNext = m_list.pNext;
    if (m_list.pNext)
        m_list.pNext->pPrev = m_list.pPrev;
    m_list.pNext = m_list.pPrev = nullptr;
    --assocAlive;
}
void CAnimBlendAssociation::Start(float time) {
    lastStartTime = time;
    m_bitsFlag = static_cast<uint16>(m_bitsFlag | 1);
}

// --- CKeyGen stub: uppercase FNV, consistent on both sides -----------
uint32 CKeyGen::GetUppercaseKey(const char* str) {
    uint32 hash = 2166136261u;
    for (; *str; ++str) {
        char c = *str;
        if (c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 'a' + 'A');
        hash = (hash ^ static_cast<uint8>(c)) * 16777619u;
    }
    return hash;
}

// --- RenderWare stubs --------------------------------------------------
static RpAtomic* g_atomic = nullptr;
static RpSkin* g_skin = nullptr;
static int32 g_numBones = 0;
static RpHAnimHierarchy* g_hierarchy = nullptr;
static int testMatrixCalls = 0;
static int32 registerPluginReturn = 0x60;
static int32 registeredSize = 0;
static uint32 registeredId = 0;
static void* (*registeredCreate)(void*, int32, int32) = nullptr;
static void* (*registeredDestroy)(void*, int32, int32) = nullptr;
static void* (*registeredCopy)(void*, const void*, int32, int32) = nullptr;
static RtAnimInterpolatorInfo registeredInfo{};
static int registerSchemeCalls = 0;
static int32 animCreateArgs[3] = {};
static float animCreateDuration = -1.0f;
static RtAnimAnimation* animCreateReturn = nullptr;

extern "C" {
// Frame name stored in the pad at +0xA0, hierarchy id at +0xA8,
// child/next at the real DWARF offsets 0xB0/0xB8.
const char* StubGetFrameNodeName(RwFrame* frame)
    asm("_Z16GetFrameNodeNameP7RwFrame");
const char* StubGetFrameNodeName(RwFrame* frame) {
    return At<const char*>(frame, 0xA0);
}
void StubSetFrameNodeName(RwFrame* frame, const char* name)
    asm("_Z16SetFrameNodeNameP7RwFramePKc");
void StubSetFrameNodeName(RwFrame* frame, const char* name) {
    At<const char*>(frame, 0xA0) = name;
}
void StubTestMatrix(RwMatrixTag*) asm("_Z10TestMatrixP11RwMatrixTag");
void StubTestMatrix(RwMatrixTag*) { ++testMatrixCalls; }
int32 StubRpClumpRegisterPlugin(
    int32 size, uint32 pluginId, void* (*create)(void*, int32, int32),
    void* (*destroy)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32))
    asm("_Z21RpClumpRegisterPluginijPFPvS_iiES1_PFS_S_PKviiE");
int32 StubRpClumpRegisterPlugin(
    int32 size, uint32 pluginId, void* (*create)(void*, int32, int32),
    void* (*destroy)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32)) {
    registeredSize = size;
    registeredId = pluginId;
    registeredCreate = create;
    registeredDestroy = destroy;
    registeredCopy = copy;
    return registerPluginReturn;
}
void StubRtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo* info)
    asm("_Z33RtAnimRegisterInterpolationSchemeP22RtAnimInterpolatorInfo");
void StubRtAnimRegisterInterpolationScheme(RtAnimInterpolatorInfo* info) {
    registeredInfo = *info;
    ++registerSchemeCalls;
}
RtAnimAnimation* StubRtAnimAnimationCreate(int32 typeId, int32 numFrames,
                                           int32 flags, float duration)
    asm("_Z21RtAnimAnimationCreateiiif");
RtAnimAnimation* StubRtAnimAnimationCreate(int32 typeId, int32 numFrames,
                                           int32 flags, float duration) {
    animCreateArgs[0] = typeId;
    animCreateArgs[1] = numFrames;
    animCreateArgs[2] = flags;
    animCreateDuration = duration;
    return animCreateReturn;
}
void StubRpHAnimKeyFrameBlend(void*, void*, void*, float)
    asm("_Z20RpHAnimKeyFrameBlendPvS_S_f");
void StubRpHAnimKeyFrameBlend(void*, void*, void*, float) {}
void StubRpHAnimKeyFrameAdd(void*, void*, void*)
    asm("_Z18RpHAnimKeyFrameAddPvS_S_");
void StubRpHAnimKeyFrameAdd(void*, void*, void*) {}
void StubRpHAnimKeyFrameMulRecip(void*, void*)
    asm("_Z23RpHAnimKeyFrameMulRecipPvS_");
void StubRpHAnimKeyFrameMulRecip(void*, void*) {}
void* StubRpHAnimKeyFrameStreamRead(RwStream*, RtAnimAnimation*)
    asm("_Z25RpHAnimKeyFrameStreamReadP8RwStreamP15RtAnimAnimation");
void* StubRpHAnimKeyFrameStreamRead(RwStream*, RtAnimAnimation*) {
    return nullptr;
}
void* StubRpHAnimKeyFrameStreamWrite(const RtAnimAnimation*, RwStream*)
    asm("_Z26RpHAnimKeyFrameStreamWritePK15RtAnimAnimationP8RwStream");
void* StubRpHAnimKeyFrameStreamWrite(const RtAnimAnimation*, RwStream*) {
    return nullptr;
}
int32 StubRpHAnimKeyFrameStreamGetSize(const RtAnimAnimation*)
    asm("_Z28RpHAnimKeyFrameStreamGetSizePK15RtAnimAnimation");
int32 StubRpHAnimKeyFrameStreamGetSize(const RtAnimAnimation*) {
    return 0;
}
RpAtomic* StubGetFirstAtomic(RpClump*)
    asm("_Z14GetFirstAtomicP7RpClump");
RpAtomic* StubGetFirstAtomic(RpClump*) { return g_atomic; }
RpSkin* StubRpSkinGeometryGetSkin(void*) asm("RpSkinGeometryGetSkin");
RpSkin* StubRpSkinGeometryGetSkin(void*) { return g_skin; }
int32 StubRpSkinGetNumBones(RpSkin*) asm("RpSkinGetNumBones");
int32 StubRpSkinGetNumBones(RpSkin*) { return g_numBones; }
RpHAnimHierarchy* StubGetAnimHierarchyFromSkinClump(RpClump*)
    asm("_Z29GetAnimHierarchyFromSkinClumpP7RpClump");
RpHAnimHierarchy* StubGetAnimHierarchyFromSkinClump(RpClump*) {
    return g_hierarchy;
}
void StubSkinGetBonePositionsToTable(RpClump*, RwV3d* table)
    asm("_Z27SkinGetBonePositionsToTableP7RpClumpP5RwV3d");
void StubSkinGetBonePositionsToTable(RpClump*, RwV3d* table) {
    for (int i = 0; i < g_numBones; ++i)
        table[i] = RwV3d{static_cast<float>(i), i + 0.5f, -i - 0.25f};
}
int32 StubConvertPedNode2BoneTag(int32 node)
    asm("_Z22ConvertPedNode2BoneTagi");
int32 StubConvertPedNode2BoneTag(int32 node) { return 100 + node; }
const char* StubConvertBoneTag2BoneName(int32 boneTag)
    asm("_Z23ConvertBoneTag2BoneNamei");
const char* StubConvertBoneTag2BoneName(int32 boneTag) {
    if (boneTag == 7)
        return "Bip01";
    if (boneTag == 8)
        return "bip01"; // duplicate name: last match must win
    return nullptr;
}
int32 StubRpHAnimIDGetIndex(RpHAnimHierarchy*, int32 id)
    asm("_Z17RpHAnimIDGetIndexP16RpHAnimHierarchyi");
int32 StubRpHAnimIDGetIndex(RpHAnimHierarchy*, int32 id) {
    return id - 100; // inverse of the ConvertPedNode2BoneTag stub
}
int32 StubGetFrameHierarchyId(RwFrame* frame)
    asm("_ZN18CVisibilityPlugins19GetFrameHierarchyIdEP7RwFrame");
int32 StubGetFrameHierarchyId(RwFrame* frame) {
    return At<int32>(frame, 0xA8);
}
RwFrame* StubRwFrameForAllChildren(RwFrame* frame,
                                   RwFrame* (*callback)(RwFrame*, void*),
                                   void* data)
    asm("_Z21RwFrameForAllChildrenP7RwFramePFS0_S0_PvES1_");
RwFrame* StubRwFrameForAllChildren(RwFrame* frame,
                                   RwFrame* (*callback)(RwFrame*, void*),
                                   void* data) {
    for (RwFrame* child = At<RwFrame*>(frame, 0xB0); child;
         child = At<RwFrame*>(child, 0xB8))
        callback(child, data);
    return frame;
}
} // extern "C"

static RwFrame* MakeFrame(const char* name, RwV3d pos, int32 hierarchyId) {
    auto* frame = new RwFrame{};
    At<const char*>(frame, 0xA0) = name;
    At<int32>(frame, 0xA8) = hierarchyId;
    frame->modelling.pos = pos;
    return frame;
}
static void AddChild(RwFrame* parent, RwFrame* child) {
    At<RwFrame*>(child, 0xB8) = At<RwFrame*>(parent, 0xB0);
    At<RwFrame*>(parent, 0xB0) = child;
}

static CAnimBlendHierarchy* MakeHierarchy(uint32 hashKey) {
    auto* hierarchy = static_cast<CAnimBlendHierarchy*>(
        std::calloc(1, sizeof(CAnimBlendHierarchy)));
    At<uint32>(hierarchy, 0) = hashKey;
    return hierarchy;
}
static CAnimBlendAssociation* MakeAssoc(CAnimBlendHierarchy* hierarchy,
                                        int16 animId) {
    auto* association = new CAnimBlendAssociation;
    association->m_pAnimBlendHierarchy = hierarchy;
    association->m_animId = animId;
    return association;
}

int main() {
    g_clumpOffset = 0x60;

    // PluginAttach success + registered scheme.
    CHECK(RpAnimBlendPluginAttach() == 1);
    CHECK(g_clumpOffset == 0x60);
    CHECK(registeredSize == 8 && registeredId == 0x0253F2FB);
    CHECK(registerSchemeCalls == 1);
    CHECK(registeredInfo.typeID == 0x0253F2FB);
    CHECK(registeredInfo.interpKeyFrameSize == 0x1C);
    CHECK(registeredInfo.animKeyFrameSize == 0x30);
    CHECK(registeredInfo.customDataSize == 0);
    CHECK(registeredInfo.keyFrameApplyCB == RtAnimBlendKeyFrameApply);
    CHECK(registeredInfo.keyFrameInterpolateCB ==
          RpAnimBlendKeyFrameInterpolate);
    CHECK(registeredInfo.keyFrameBlendCB != nullptr);
    CHECK(registeredInfo.keyFrameStreamGetSizeCB != nullptr);
    // PluginAttach failure: negative offset, no scheme registered.
    registerPluginReturn = -1;
    CHECK(RpAnimBlendPluginAttach() == 0);
    CHECK(registerSchemeCalls == 1);
    registerPluginReturn = 0x60;
    g_clumpOffset = 0x60;

    // Plugin create/copy callbacks.
    FakeClump fake{};
    fake.data = reinterpret_cast<CAnimBlendClumpData*>(0x1234);
    CHECK(registeredCreate(&fake, 0x60, 8) == &fake);
    CHECK(fake.data == nullptr);
    CHECK(registeredCopy(&fake, &fake, 0x60, 8) == nullptr);

    // Frame name round-trip.
    RwFrame* named = MakeFrame(nullptr, RwV3d{}, 0);
    char nameBuf[] = "Root";
    CHECK(RpAnimBlendFrameSetName(named, nameBuf) == named);
    CHECK(std::strcmp(RpAnimBlendFrameGetName(named), "Root") == 0);

    // KeyFrameApply: identity, 90-degree Z rotation, out-of-range.
    RwMatrixTag matrix{};
    matrix.pad1 = 0xAB;
    RpHAnimBlendInterpFrame keyFrame{RtQuat{0, 0, 0, 1}, RwV3d{1, 2, 3}};
    RtAnimBlendKeyFrameApply(&matrix, &keyFrame);
    CHECK(Near(matrix.right.x, 1) && Near(matrix.up.y, 1) &&
          Near(matrix.at.z, 1) && matrix.flags == 3);
    CHECK(Near(matrix.pos.x, 1) && Near(matrix.pos.z, 3));
    CHECK(matrix.pad1 == 0xAB); // pads untouched
    const float s = 0.70710678f;
    keyFrame.q = RtQuat{0, 0, s, s};
    RtAnimBlendKeyFrameApply(&matrix, &keyFrame);
    CHECK(Near(matrix.right.x, 0) && Near(matrix.right.y, 1));
    CHECK(Near(matrix.up.x, -1) && Near(matrix.up.y, 0));
    keyFrame.q = RtQuat{2, 0, 0, 1}; // outside [-1.01, 1.01]
    RtAnimBlendKeyFrameApply(&matrix, &keyFrame);
    CHECK(keyFrame.q.x == 0 && keyFrame.q.w == 0); // zeroed in place
    CHECK(Near(matrix.right.x, 1) && Near(matrix.up.y, 1));
    CHECK(testMatrixCalls == 3);

    // KeyFrameInterpolate always writes identity.
    RpHAnimBlendInterpFrame out{RtQuat{9, 9, 9, 9}, RwV3d{9, 9, 9}};
    RpAnimBlendKeyFrameInterpolate(&out, &keyFrame, &keyFrame, 0.5f,
                                   nullptr);
    CHECK(out.q.x == 0 && out.q.w == 1 && out.t.x == 0 && out.t.z == 0);

    // CreateAnimationForHierarchy.
    CHECK(RpAnimBlendCreateAnimationForHierarchy(nullptr) == nullptr);
    RpHAnimHierarchy hanim{};
    hanim.numNodes = 21;
    RtAnimAnimation animation{};
    animCreateReturn = &animation;
    CHECK(RpAnimBlendCreateAnimationForHierarchy(&hanim) == &animation);
    CHECK(animation.numFrames == 42);
    CHECK(animCreateArgs[0] == 0x0253F2FB && animCreateArgs[1] == 0 &&
          animCreateArgs[2] == 0 && animCreateDuration == 0.0f);
    animCreateReturn = nullptr;
    CHECK(RpAnimBlendCreateAnimationForHierarchy(&hanim) == nullptr);

    // Non-skinned ClumpInit: root excluded, children counted/filled
    // depth-first (child list is head-inserted by AddChild).
    FakeClump clump{};
    RwFrame* root = MakeFrame("root", RwV3d{0, 0, 0}, 0);
    RwFrame* childA = MakeFrame("Spine", RwV3d{1, 0, 0}, 2);
    RwFrame* childB = MakeFrame("Head", RwV3d{0, 2, 0}, 0);
    RwFrame* grandChild = MakeFrame("spine", RwV3d{0, 0, 3}, 1);
    AddChild(root, childA);
    AddChild(root, childB); // order: childB, childA
    AddChild(childA, grandChild);
    clump.clump.frame = root;
    g_atomic = nullptr;
    g_skin = nullptr;
    CHECK(!RpAnimBlendClumpIsInitialized(&clump.clump)); // no data yet
    RpAnimBlendClumpInit(&clump.clump);
    CHECK(RpAnimBlendClumpIsInitialized(&clump.clump));
    CHECK(clump.data->GetNumberOfBones() == 3);
    AnimBlendFrameData* frames = clump.data->GetFrameDataArray();
    CHECK(frames[0].pFrame == childB && frames[1].pFrame == childA &&
          frames[2].pFrame == grandChild);
    CHECK(frames[0].Flags == 8 && frames[1].Flags == 0);
    CHECK(frames[0].boneTag == -1 && Near(frames[0].posn.y, 2));
    CHECK(Near(frames[2].posn.z, 3));

    // FindFrame / hash key: case-insensitive, last match wins.
    CHECK(RpAnimBlendClumpFindFrame(&clump.clump, "SPINE") == &frames[2]);
    CHECK(RpAnimBlendClumpFindFrame(&clump.clump, "head") == &frames[0]);
    CHECK(RpAnimBlendClumpFindFrame(&clump.clump, "nope") == nullptr);
    CHECK(RpAnimBlendClumpFindFrameFromHashKey(
              &clump.clump, CKeyGen::GetUppercaseKey("spine")) ==
          &frames[2]);
    CHECK(RpAnimBlendClumpFindBone(&clump.clump, 0xFFFFFFFFu) ==
          &frames[2]); // boneTag -1, last wins

    // FillFrameArray non-skinned: indexed by hierarchy id.
    AnimBlendFrameData* array[4] = {};
    RpAnimBlendClumpFillFrameArray(&clump.clump, array);
    CHECK(array[0] == &frames[0] && array[1] == &frames[2] &&
          array[2] == &frames[1] && array[3] == nullptr);

    // Associations on the non-skinned clump.
    CAnimBlendHierarchy* hierA = MakeHierarchy(
        CKeyGen::GetUppercaseKey("walk"));
    CAnimBlendHierarchy* hierB = MakeHierarchy(
        CKeyGen::GetUppercaseKey("run"));
    auto* assoc1 = MakeAssoc(hierA, 5);
    auto* assoc2 = MakeAssoc(hierB, -2);
    auto* assoc3 = MakeAssoc(hierA, 7);
    CHECK(RpAnimBlendClumpAddAssociation(&clump.clump, assoc1, 0x10,
                                         0.25f, 0.5f) == assoc1);
    CHECK(Near(lastStartTime, 0.25f) && Near(assoc1->m_fBlendAmount, 0.5f));
    CHECK(assoc1->m_bitsFlag == (0x10 | 1)); // partial + playing
    RpAnimBlendClumpAddAssociation(&clump.clump, assoc2, 0, 0.0f, 0.9f);
    RpAnimBlendClumpAddAssociation(&clump.clump, assoc3, 0, 0.0f, 0.7f);
    // List order: assoc3, assoc2, assoc1.
    CHECK(RpAnimBlendClumpGetNumAssociations(&clump.clump) == 3);
    CHECK(RpAnimBlendClumpGetNumPartialAssociations(&clump.clump) == 1);
    CHECK(RpAnimBlendClumpGetNumNonPartialAssociations(&clump.clump) == 2);
    CHECK(RpAnimBlendClumpGetAssociation(&clump.clump, "WALK") == assoc3);
    CHECK(RpAnimBlendClumpGetAssociation(&clump.clump, 5u) == assoc1);
    CHECK(RpAnimBlendClumpGetAssociation(&clump.clump, 0xFFFFFFFEu) ==
          assoc2); // sign-extended animId
    CHECK(RpAnimBlendClumpGetAssociation(&clump.clump, true, hierB) ==
          assoc2); // bool ignored
    CHECK(RpAnimBlendClumpGetAssociation(&clump.clump, false, hierB) ==
          assoc2);
    CAnimBlendAssociation* second = nullptr;
    float secondBlend = -1.0f;
    CHECK(RpAnimBlendClumpGetMainAssociation(&clump.clump, &second,
                                             &secondBlend) == assoc2);
    CHECK(second == assoc3 && Near(secondBlend, 0.7f));
    CHECK(RpAnimBlendClumpGetMainAssociation(&clump.clump, nullptr,
                                             nullptr) == assoc2);
    CHECK(RpAnimBlendClumpGetMainPartialAssociation(&clump.clump) ==
          assoc1);
    CHECK(RpAnimBlendClumpGetMainAssociation_N(&clump.clump, 0) == assoc3);
    CHECK(RpAnimBlendClumpGetMainAssociation_N(&clump.clump, 1) == assoc2);
    CHECK(RpAnimBlendClumpGetMainAssociation_N(&clump.clump, 2) == nullptr);
    CHECK(RpAnimBlendClumpGetMainPartialAssociation_N(&clump.clump, 0) ==
          assoc1);
    CHECK(RpAnimBlendClumpGetFirstAssociation(&clump.clump, 0x10) ==
          assoc1);
    CHECK(RpAnimBlendClumpGetFirstAssociation(&clump.clump, 0) == nullptr);
    CHECK(RpAnimBlendGetNextAssociation(assoc3) == assoc2);
    CHECK(RpAnimBlendGetNextAssociation(assoc1) == nullptr);
    CHECK(RpAnimBlendGetNextAssociation(assoc3, 0x10) == assoc1);
    CHECK(RpAnimBlendGetNextAssociation(assoc1, 0x10) == nullptr);

    RpAnimBlendClumpSetBlendDeltas(&clump.clump, 0x10, -0.5f);
    CHECK(Near(assoc1->m_fBlendDelta, -0.5f) &&
          Near(assoc2->m_fBlendDelta, 0.0f));
    RpAnimBlendClumpSetBlendDeltas(&clump.clump, 0, 0.25f);
    CHECK(Near(assoc2->m_fBlendDelta, 0.25f));
    RpAnimBlendClumpPauseAllAnimations(&clump.clump);
    CHECK((assoc1->m_bitsFlag & 1) == 0 && (assoc3->m_bitsFlag & 1) == 0);
    RpAnimBlendClumpUnPauseAllAnimations(&clump.clump);
    CHECK((assoc1->m_bitsFlag & 1) == 1);

    // Extract + Give round-trip.
    CAnimBlendAssociation* extracted =
        RpAnimBlendClumpExtractAssociations(&clump.clump);
    CHECK(extracted == assoc3 && extracted->m_list.pPrev == nullptr);
    CHECK(RpAnimBlendClumpGetNumAssociations(&clump.clump) == 0);
    RpAnimBlendClumpGiveAssociations(&clump.clump, extracted);
    CHECK(RpAnimBlendClumpGetNumAssociations(&clump.clump) == 3);
    CHECK(RpAnimBlendClumpGetMainAssociation_N(&clump.clump, 0) == assoc3);

    // Remove by flags, then remove-all (dtor unlinks, head clears).
    RpAnimBlendClumpRemoveAssociations(&clump.clump, 0x10);
    CHECK(assocAlive == 2);
    CHECK(RpAnimBlendClumpGetNumAssociations(&clump.clump) == 2);
    RpAnimBlendClumpRemoveAllAssociations(&clump.clump);
    CHECK(assocAlive == 0);
    CHECK(RpAnimBlendClumpGetNumAssociations(&clump.clump) == 0);
    CHECK(RpAnimBlendClumpGetMainAssociation(&clump.clump, &second,
                                             &secondBlend) == nullptr);
    CHECK(second == nullptr && secondBlend == 0.0f);

    // Plugin destroy: removes associations + data, nulls the slot.
    auto* assoc4 = MakeAssoc(hierA, 1);
    RpAnimBlendClumpAddAssociation(&clump.clump, assoc4, 0, 0.0f, 1.0f);
    CHECK(registeredDestroy(&clump, 0, 8) == &clump);
    CHECK(clump.data == nullptr && assocAlive == 0);
    CHECK(registeredDestroy(&clump, 0, 8) == &clump); // no data: no-op

    // Skinned ClumpInit + find + fill array.
    FakeClump skinClump{};
    RpAtomic atomic{};
    atomic.geometry = reinterpret_cast<void*>(0x9999);
    g_atomic = &atomic;
    g_skin = reinterpret_cast<RpSkin*>(0x7777);
    g_numBones = 20;
    RpHAnimNodeInfo nodeInfo[20]{};
    for (int i = 0; i < 20; ++i)
        nodeInfo[i].nodeID = (i == 3) ? 7 : (i == 5) ? 8 : 1000 + i;
    alignas(8) static char interpStorage[sizeof(RtAnimInterpolator) +
                                         20 * 0x1C];
    auto* interp = reinterpret_cast<RtAnimInterpolator*>(interpStorage);
    interp->currentInterpKeyFrameSize = 0x1C;
    RpHAnimHierarchy skinHierarchy{};
    skinHierarchy.numNodes = 20;
    skinHierarchy.pNodeInfo = nodeInfo;
    skinHierarchy.currentAnim = interp;
    g_hierarchy = &skinHierarchy;
    RpAnimBlendClumpInit(&skinClump.clump);
    CHECK(skinClump.data->GetNumberOfBones() == 20);
    AnimBlendFrameData* skinFrames =
        skinClump.data->GetFrameDataArray();
    CHECK(skinFrames[0].Flags == 8 && skinFrames[1].Flags == 0);
    CHECK(skinFrames[3].boneTag == 7);
    CHECK(reinterpret_cast<char*>(skinFrames[3].pStdKeyFrame) ==
          interpStorage + sizeof(RtAnimInterpolator) + 3 * 0x1C);
    CHECK(Near(skinFrames[3].posn.x, 3.0f) &&
          Near(skinFrames[3].posn.y, 3.5f));
    CHECK(RpAnimBlendClumpFindFrame(&skinClump.clump, "BIP01") ==
          &skinFrames[5]); // last match wins
    CHECK(RpAnimBlendClumpFindFrameFromHashKey(
              &skinClump.clump, CKeyGen::GetUppercaseKey("bip01")) ==
          &skinFrames[5]);
    CHECK(RpAnimBlendClumpFindBone(&skinClump.clump, 7) == &skinFrames[3]);
    AnimBlendFrameData* skinArray[19] = {};
    skinArray[0] = &skinFrames[19];
    RpAnimBlendClumpFillFrameArray(&skinClump.clump, skinArray);
    CHECK(skinArray[0] == &skinFrames[19]); // untouched
    CHECK(skinArray[1] == &skinFrames[1] && skinArray[18] == &skinFrames[18]);
    CHECK(registeredDestroy(&skinClump, 0, 8) == &skinClump);
    CHECK(skinClump.data == nullptr);

    std::free(hierA);
    std::free(hierB);
    if (failures == 0)
        std::printf("test_rp_anim_blend: PASS\n");
    return failures ? 1 : 0;
}
