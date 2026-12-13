// Host tests for AnimBlendUpdate.cpp (+ ScratchPadMemcpy).
// Standalone main; build with AnimBlendUpdate.cpp + Quaternion.cpp.
// Node/association/clump-data methods and the RenderWare externals
// are recording fakes so the callback/update logic is tested in
// isolation (the real node math has its own test).
#include <cmath>
#include <cstdio>
#include <cstring>
#include <unordered_map>
#include <vector>

#include "../source/game/Animation/AnimBlendUpdate.h"
#include "../source/game/Maths/Matrix.h"

// The callbacks are static in the original (_ZL symbols).
void FrameUpdateCallBackCompressedSkinned(AnimBlendFrameData*, void*)
    asm("_ZL36FrameUpdateCallBackCompressedSkinnedP18AnimBlendFrameDataPv");
void FrameUpdateCallBackCompressedNonSkinned(AnimBlendFrameData*, void*)
    asm("_ZL39FrameUpdateCallBackCompressedNonSkinnedP18AnimBlendFrameDataPv");
void FrameUpdateCallBackSkinned(AnimBlendFrameData*, void*)
    asm("_ZL26FrameUpdateCallBackSkinnedP18AnimBlendFrameDataPv");
void FrameUpdateCallBackNonSkinned(AnimBlendFrameData*, void*)
    asm("_ZL29FrameUpdateCallBackNonSkinnedP18AnimBlendFrameDataPv");
void FrameUpdateCallBackOffscreen(AnimBlendFrameData*, void*)
    asm("_ZL28FrameUpdateCallBackOffscreenP18AnimBlendFrameDataPv");
void FrameUpdateCallBackWithVelocityExtractionSkinned(AnimBlendFrameData*,
                                                      void*)
    asm("_ZL48FrameUpdateCallBackWithVelocityExtractionSkinnedP18AnimBlendFrameDataPv");

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_NEAR(a, b) CHECK(std::fabs((a) - (b)) < 1e-5f)

template <typename T>
static T& At(void* p, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// --- fakes ------------------------------------------------------------
struct FakeNode {
    CVector trans{};
    CVector current{};
    CVector end{};
    CQuaternion quat{};
    bool looped = false;
    float lastBlend = -1.0f;
    int updateCalls = 0;
    int compressedCalls = 0;
    std::vector<float> findKeyFrameTimes;
};
static std::unordered_map<void*, FakeNode> g_nodes;
static std::unordered_map<void*, bool> g_updateBlendResult;
static int g_uncompressCalls = 0;
static int g_matrixUpdateCalls = 0;
static int g_frameUpdateObjectsCalls = 0;
static RwFrame* g_frameUpdateObjectsArg = nullptr;
static RpAtomic* g_firstAtomic = nullptr;
static void* g_skin = nullptr;
static bool g_isInitialized = false;
static int g_defaultCallbackCalls = 0;

static bool FakeUpdate(CAnimBlendNode* node, CVector& trans,
                       CQuaternion& quat, float blend, bool compressed) {
    FakeNode& fake = g_nodes[node];
    fake.lastBlend = blend;
    ++fake.updateCalls;
    if (compressed)
        ++fake.compressedCalls;
    trans = fake.trans;
    quat = fake.quat;
    return fake.looped;
}
bool CAnimBlendNode::Update(CVector& t, CQuaternion& q, float b) {
    return FakeUpdate(this, t, q, b, false);
}
bool CAnimBlendNode::UpdateCompressed(CVector& t, CQuaternion& q, float b) {
    return FakeUpdate(this, t, q, b, true);
}
void CAnimBlendNode::GetCurrentTranslation(CVector& t, float b) {
    g_nodes[this].lastBlend = b;
    t = g_nodes[this].current;
}
void CAnimBlendNode::GetCurrentTranslationCompressed(CVector& t, float b) {
    GetCurrentTranslation(t, b);
}
void CAnimBlendNode::GetEndTranslation(CVector& t, float b) {
    g_nodes[this].lastBlend = b;
    t = g_nodes[this].end;
}
void CAnimBlendNode::GetEndTranslationCompressed(CVector& t, float b) {
    GetEndTranslation(t, b);
}
bool CAnimBlendNode::FindKeyFrame(float time) {
    g_nodes[this].findKeyFrameTimes.push_back(time);
    return true;
}

bool CAnimBlendAssociation::UpdateBlend(float) {
    auto it = g_updateBlendResult.find(this);
    return it == g_updateBlendResult.end() ? true : it->second;
}
CAnimBlendNode* CAnimBlendAssociation::GetNode(int32 index) {
    return m_pAnimBlendNodes + index;
}
void CAnimBlendAssociation::SetFinishCallback(
    CAnimBlendAssocationCallback callback, void* data) {
    m_cbType = ABCB_FINISH;
    m_cb = callback;
    m_pCBData = data;
}

void CAnimBlendClumpData::ForAllFrames(AnimBlendFrameCallback callback,
                                       void* data) {
    AnimBlendFrameData* frames = GetFrameDataArray();
    for (int32 i = 0; i < GetNumberOfBones(); ++i)
        callback(&frames[i], data);
}

void StubUncompress(CAnimBlendHierarchy*)
    asm("_ZN12CAnimManager19UncompressAnimationEP19CAnimBlendHierarchy");
void StubUncompress(CAnimBlendHierarchy*) { ++g_uncompressCalls; }
RpAtomic* StubGetFirstAtomic(RpClump*)
    asm("_Z14GetFirstAtomicP7RpClump");
RpAtomic* StubGetFirstAtomic(RpClump*) { return g_firstAtomic; }
void* StubRpSkinGeometryGetSkin(void*) asm("RpSkinGeometryGetSkin");
void* StubRpSkinGeometryGetSkin(void*) { return g_skin; }
void StubRwFrameUpdateObjects(RwFrame*)
    asm("_Z20RwFrameUpdateObjectsP7RwFrame");
void StubRwFrameUpdateObjects(RwFrame* frame) {
    ++g_frameUpdateObjectsCalls;
    g_frameUpdateObjectsArg = frame;
}
void StubDefaultAnimCB(CAnimBlendAssociation*, void*)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void StubDefaultAnimCB(CAnimBlendAssociation*, void*) {
    ++g_defaultCallbackCalls;
}
bool RpAnimBlendClumpIsInitialized(RpClump*) { return g_isInitialized; }
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) {
    ++g_matrixUpdateCalls;
    return matrix;
}
int32 g_clumpOffset asm("ClumpOffset");

// --- object builders (layout buffers, DWARF offsets) ------------------
struct SeqBuf {
    uint32 hash = 0;
    uint16 flags = 0x3; // rotation + translation
    int16 num = 2;
    uint8* frames = nullptr;
};
struct HierBuf {
    alignas(8) uint8 buf[0x28] = {};
    CAnimBlendHierarchy* p() {
        return reinterpret_cast<CAnimBlendHierarchy*>(buf);
    }
    void Set(CAnimBlendSequence* sequences, float totalTime) {
        At<CAnimBlendSequence*>(buf, 0x8) = sequences;
        At<float>(buf, 0x18) = totalTime;
    }
};
struct AssocBuf {
    alignas(8) uint8 buf[0x60] = {};
    CAnimBlendAssociation* p() {
        return reinterpret_cast<CAnimBlendAssociation*>(buf);
    }
    AssocBuf() {
        p()->m_list = {};
        p()->m_pAnimBlendNodes = nullptr;
        p()->m_pAnimBlendHierarchy = nullptr;
        p()->m_fBlendAmount = 0.0f;
        p()->m_fBlendDelta = 0.0f;
        p()->m_fCurrentTime = 0.0f;
        p()->m_fSpeed = 1.0f;
        p()->m_fTimeStep = 0.0f;
        p()->m_bitsFlag = 0;
        p()->m_cbType = ABCB_NONE;
        p()->m_cb = nullptr;
        p()->m_pCBData = nullptr;
    }
};
struct ClumpDataBuf {
    alignas(8) uint8 buf[0x28] = {};
    CAnimBlendClumpData* p() {
        return reinterpret_cast<CAnimBlendClumpData*>(buf);
    }
    void Set(ListLink* first, int32 numBones, float* velocity,
             AnimBlendFrameData* frames) {
        At<ListLink*>(buf, 0x0) = first;
        At<ListLink*>(buf, 0x8) = nullptr;
        At<int32>(buf, 0x10) = numBones;
        At<float*>(buf, 0x18) = velocity;
        At<AnimBlendFrameData*>(buf, 0x20) = frames;
    }
};
struct FakeClump {
    RpClump clump{};
    CAnimBlendClumpData* data = nullptr;
};
static_assert(offsetof(FakeClump, data) == 0x60, "");

static void Reset() {
    g_nodes.clear();
    g_updateBlendResult.clear();
    g_uncompressCalls = 0;
    g_matrixUpdateCalls = 0;
    g_frameUpdateObjectsCalls = 0;
    g_frameUpdateObjectsArg = nullptr;
    g_firstAtomic = nullptr;
    g_skin = nullptr;
    g_isInitialized = false;
    g_defaultCallbackCalls = 0;
}

// Point gpAnimBlendClump at `data` via the empty-list early return.
static void SetGp(ClumpDataBuf& data) {
    FakeClump clump;
    clump.data = data.p();
    data.Set(nullptr, 0, At<float*>(data.buf, 0x18), nullptr);
    RpAnimBlendClumpUpdateAnimations(&clump.clump, 0.0f, true);
}

static AnimBlendFrameData MakeFrame(int8 flags, RwV3d posn) {
    AnimBlendFrameData frame{};
    frame.Flags = flags;
    frame.posn = posn;
    frame.pFrame = nullptr;
    frame.boneTag = 0;
    return frame;
}

int main() {
    g_clumpOffset = 0x60;

    // Skinned normal: sign flip, partialBlend, double blend scale.
    {
        Reset();
        SeqBuf seqA, seqB;
        AssocBuf assocA, assocB;
        assocA.p()->m_bitsFlag = 0x10; // partial
        assocA.p()->m_fBlendAmount = 0.25f;
        assocB.p()->m_fBlendAmount = 0.5f;
        CAnimBlendNode nodesA[2], nodesB[2];
        nodesA[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seqA);
        nodesA[0].m_pAssociation = assocA.p();
        nodesB[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seqB);
        nodesB[0].m_pAssociation = assocB.p();
        g_nodes[&nodesA[0]].trans = {1, 2, 3};
        g_nodes[&nodesA[0]].quat = {0, 0, 0, 1};
        g_nodes[&nodesB[0]].trans = {2, 0, 0};
        g_nodes[&nodesB[0]].quat = {0, 0, 0, -1};
        AnimBlendUpdateData data;
        data.includePartial = 1;
        data.apAnimBlendNodeArrays[0] = nodesA;
        data.apAnimBlendNodeArrays[1] = nodesB;
        RpHAnimBlendInterpFrame interp{};
        AnimBlendFrameData frame = MakeFrame(0, {10, 20, 30});
        frame.pStdKeyFrame = &interp;
        FrameUpdateCallBackSkinned(&frame, &data);
        CHECK_NEAR(g_nodes[&nodesA[0]].lastBlend, 0.75f);
        CHECK_NEAR(interp.q.w, 1.0f); // -1 flipped, not cancelled
        CHECK_NEAR(interp.t.x, 4.75f);
        CHECK_NEAR(interp.t.y, 6.5f);
        CHECK_NEAR(interp.t.z, 9.75f);
        CHECK(data.apAnimBlendNodeArrays[0] == nodesA + 1);
        CHECK(data.apAnimBlendNodeArrays[1] == nodesB + 1);
    }

    // Compressed skinned normal: no sign flip, norm 0 -> w = 1.
    {
        Reset();
        SeqBuf seq;
        AssocBuf assoc;
        assoc.p()->m_fBlendAmount = 1.0f;
        CAnimBlendNode nodes[2];
        nodes[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodes[0].m_pAssociation = assoc.p();
        CAnimBlendNode nodes2[2];
        nodes2[0] = nodes[0];
        g_nodes[&nodes[0]].quat = {0, 0, 0, 1};
        g_nodes[&nodes2[0]].quat = {0, 0, 0, -1};
        AnimBlendUpdateData data;
        data.apAnimBlendNodeArrays[0] = nodes;
        data.apAnimBlendNodeArrays[1] = nodes2;
        RpHAnimBlendInterpFrame interp{};
        AnimBlendFrameData frame = MakeFrame(0, {0, 0, 0});
        frame.pStdKeyFrame = &interp;
        FrameUpdateCallBackCompressedSkinned(&frame, &data);
        CHECK(g_nodes[&nodes[0]].compressedCalls == 1);
        CHECK_NEAR(interp.q.w, 1.0f);
        CHECK_NEAR(interp.q.x, 0.0f);
    }

    // Rotation/translation skip flags still update and advance.
    {
        Reset();
        SeqBuf seq;
        AssocBuf assoc;
        CAnimBlendNode nodes[2];
        nodes[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodes[0].m_pAssociation = assoc.p();
        g_nodes[&nodes[0]].trans = {9, 9, 9};
        g_nodes[&nodes[0]].quat = {1, 0, 0, 0};
        AnimBlendUpdateData data;
        data.apAnimBlendNodeArrays[0] = nodes;
        RpHAnimBlendInterpFrame interp{};
        interp.q = {7, 8, 9, 10};
        interp.t = {1, 2, 3};
        AnimBlendFrameData frame = MakeFrame(0x2 | 0x4, {0, 0, 0});
        frame.pStdKeyFrame = &interp;
        FrameUpdateCallBackSkinned(&frame, &data);
        CHECK(g_nodes[&nodes[0]].updateCalls == 1);
        CHECK(interp.q.x == 7 && interp.t.x == 1);
        CHECK(data.apAnimBlendNodeArrays[0] == nodes + 1);
    }

    // Non-skinned normal: identity + quat Get, translation formula,
    // and the tempTrans.y quaternion-x quirk.
    {
        Reset();
        SeqBuf seq;
        AssocBuf assoc;
        assoc.p()->m_fBlendAmount = 0.5f;
        CAnimBlendNode nodes[2];
        nodes[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodes[0].m_pAssociation = assoc.p();
        g_nodes[&nodes[0]].trans = {0, 0.6f, 0};
        g_nodes[&nodes[0]].quat = {10, 0, 0, 0.8f}; // x ignored (quirk)
        AnimBlendUpdateData data;
        data.apAnimBlendNodeArrays[0] = nodes;
        RwFrame rwFrame{};
        rwFrame.modelling.flags = 0x10;
        rwFrame.modelling.pos = {99, 99, 99};
        AnimBlendFrameData frame = MakeFrame(0, {2, 4, 6});
        frame.pFrame = &rwFrame;
        FrameUpdateCallBackNonSkinned(&frame, &data);
        // q = (0.6, 0, 0, 0.8): right.x = 1, up.y = at.z = 1 - 2*0.36
        CHECK_NEAR(rwFrame.modelling.right.x, 1.0f);
        CHECK_NEAR(rwFrame.modelling.up.y, 0.28f);
        CHECK_NEAR(rwFrame.modelling.at.z, 0.28f);
        CHECK(rwFrame.modelling.flags == (0x10 | 0x20003));
        CHECK_NEAR(rwFrame.modelling.pos.x, 1.0f);
        CHECK_NEAR(rwFrame.modelling.pos.y, 2.6f);
        CHECK_NEAR(rwFrame.modelling.pos.z, 3.0f);
        CHECK(g_matrixUpdateCalls == 1);
    }

    // Non-skinned normal with no nodes: identity, pos = posn.
    {
        Reset();
        AnimBlendUpdateData data;
        RwFrame rwFrame{};
        AnimBlendFrameData frame = MakeFrame(0, {1, 2, 3});
        frame.pFrame = &rwFrame;
        FrameUpdateCallBackCompressedNonSkinned(&frame, &data);
        CHECK_NEAR(rwFrame.modelling.right.x, 1.0f);
        CHECK_NEAR(rwFrame.modelling.up.y, 1.0f);
        CHECK_NEAR(rwFrame.modelling.pos.x, 1.0f);
        CHECK_NEAR(rwFrame.modelling.pos.z, 3.0f);
        CHECK(g_matrixUpdateCalls == 1);
    }

    // Full velocity (compressed skinned): xyz extraction + loop end.
    {
        Reset();
        float velocity[3] = {0, 0, 0};
        ClumpDataBuf clumpData;
        At<float*>(clumpData.buf, 0x18) = velocity;
        SetGp(clumpData);
        SeqBuf seq;
        AssocBuf assoc;
        assoc.p()->m_bitsFlag = 0x40;
        CAnimBlendNode nodes[2];
        nodes[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodes[0].m_pAssociation = assoc.p();
        FakeNode& fake = g_nodes[&nodes[0]];
        fake.current = {1, 1, 1};
        fake.trans = {3, 2, 1};
        fake.end = {10, 20, 30};
        fake.looped = true;
        fake.quat = {0, 0, 0, 2};
        AnimBlendUpdateData data;
        data.apAnimBlendNodeArrays[0] = nodes;
        RpHAnimBlendInterpFrame interp{};
        AnimBlendFrameData frame = MakeFrame(0x8, {100, 100, 100});
        frame.pStdKeyFrame = &interp;
        FrameUpdateCallBackCompressedSkinned(&frame, &data);
        CHECK_NEAR(velocity[0], 12.0f);
        CHECK_NEAR(velocity[1], 21.0f);
        CHECK_NEAR(velocity[2], 30.0f);
        CHECK_NEAR(interp.t.x, 100.0f);
        CHECK_NEAR(interp.q.w, 1.0f);

        // Flag 0x4: no translation/velocity write.
        velocity[0] = velocity[1] = velocity[2] = -5;
        interp.t = {1, 2, 3};
        data.apAnimBlendNodeArrays[0] = nodes;
        frame.Flags = 0x8 | 0x4;
        FrameUpdateCallBackCompressedSkinned(&frame, &data);
        CHECK(velocity[0] == -5 && interp.t.x == 1);
    }

    // Partial velocity skinned: x/y extraction, z clamp branches.
    for (float transZ : {-1.0f, -0.6f, 0.0f}) {
        Reset();
        float velocity[3] = {0, 0, 7};
        ClumpDataBuf clumpData;
        At<float*>(clumpData.buf, 0x18) = velocity;
        SetGp(clumpData);
        SeqBuf seq;
        AssocBuf assoc;
        assoc.p()->m_bitsFlag = 0x40 | 0x80;
        CAnimBlendNode nodes[2];
        nodes[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodes[0].m_pAssociation = assoc.p();
        FakeNode& fake = g_nodes[&nodes[0]];
        fake.current = {1, 2, 99};
        fake.trans = {3, 5, transZ};
        fake.end = {10, 20, 30};
        fake.looped = true;
        fake.quat = {0, 0, 0, 1};
        AnimBlendUpdateData data;
        data.apAnimBlendNodeArrays[0] = nodes;
        RpHAnimBlendInterpFrame interp{};
        AnimBlendFrameData frame = MakeFrame(0x8, {10, 20, 30});
        frame.pStdKeyFrame = &interp;
        FrameUpdateCallBackWithVelocityExtractionSkinned(&frame, &data);
        CHECK_NEAR(velocity[0], 12.0f);
        CHECK_NEAR(velocity[1], 23.0f);
        CHECK(velocity[2] == 7); // z untouched
        CHECK_NEAR(interp.t.x, 10.0f);
        CHECK_NEAR(interp.t.y, 20.0f);
        const float expectedZ =
            transZ < -0.8f ? transZ
                           : (transZ >= -0.4f ? transZ + 30.0f : 14.4f);
        CHECK_NEAR(interp.t.z, expectedZ);
    }

    // Partial velocity without 0x80: x not extracted. With 0x2000:
    // translation not accumulated at all.
    {
        Reset();
        float velocity[3] = {9, 9, 9};
        ClumpDataBuf clumpData;
        At<float*>(clumpData.buf, 0x18) = velocity;
        SetGp(clumpData);
        SeqBuf seq;
        AssocBuf assoc;
        assoc.p()->m_bitsFlag = 0x40; // no 0x80
        CAnimBlendNode nodes[2];
        nodes[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodes[0].m_pAssociation = assoc.p();
        FakeNode& fake = g_nodes[&nodes[0]];
        fake.current = {1, 2, 0};
        fake.trans = {3, 5, 0};
        fake.end = {10, 20, 0};
        fake.looped = true;
        fake.quat = {0, 0, 0, 1};
        AnimBlendUpdateData data;
        data.apAnimBlendNodeArrays[0] = nodes;
        RpHAnimBlendInterpFrame interp{};
        AnimBlendFrameData frame = MakeFrame(0x8, {10, 20, 30});
        frame.pStdKeyFrame = &interp;
        FrameUpdateCallBackWithVelocityExtractionSkinned(&frame, &data);
        CHECK_NEAR(velocity[0], 0.0f);
        CHECK_NEAR(velocity[1], 23.0f);
        CHECK_NEAR(interp.t.x, 13.0f); // vec.x - 0 + posn.x

        assoc.p()->m_bitsFlag = 0x40 | 0x80 | 0x2000;
        velocity[0] = velocity[1] = 9;
        data.apAnimBlendNodeArrays[0] = nodes;
        FrameUpdateCallBackWithVelocityExtractionSkinned(&frame, &data);
        CHECK_NEAR(velocity[0], 0.0f);
        CHECK_NEAR(velocity[1], 0.0f);
        CHECK_NEAR(interp.t.x, 10.0f);
        CHECK_NEAR(interp.t.z, 30.0f);
    }

    // Partial velocity non-skinned: pos has no posn added.
    {
        Reset();
        float velocity[3] = {0, 0, 7};
        ClumpDataBuf clumpData;
        At<float*>(clumpData.buf, 0x18) = velocity;
        SetGp(clumpData);
        SeqBuf seq;
        AssocBuf assoc;
        assoc.p()->m_bitsFlag = 0x40 | 0x80;
        CAnimBlendNode nodes[2];
        nodes[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodes[0].m_pAssociation = assoc.p();
        FakeNode& fake = g_nodes[&nodes[0]];
        fake.current = {1, 2, 3};
        fake.trans = {3, 5, 7};
        fake.end = {10, 20, 30};
        fake.looped = true;
        fake.quat = {0, 0, 0, 1};
        AnimBlendUpdateData data;
        data.apAnimBlendNodeArrays[0] = nodes;
        RwFrame rwFrame{};
        AnimBlendFrameData frame = MakeFrame(0x8, {100, 100, 100});
        frame.pFrame = &rwFrame;
        FrameUpdateCallBackNonSkinned(&frame, &data);
        CHECK_NEAR(velocity[0], 12.0f);
        CHECK_NEAR(velocity[1], 23.0f);
        CHECK(velocity[2] == 7);
        CHECK_NEAR(rwFrame.modelling.pos.x, 0.0f);
        CHECK_NEAR(rwFrame.modelling.pos.y, 0.0f);
        CHECK_NEAR(rwFrame.modelling.pos.z, 7.0f);
        CHECK(g_matrixUpdateCalls == 1);
    }

    // Partial-blend mask 0x410 only in skinned velocity paths.
    {
        Reset();
        float velocity[3] = {0, 0, 0};
        ClumpDataBuf clumpData;
        At<float*>(clumpData.buf, 0x18) = velocity;
        SetGp(clumpData);
        SeqBuf seq;
        AssocBuf assoc;
        assoc.p()->m_bitsFlag = 0x10 | 0x400 | 0x40;
        assoc.p()->m_fBlendAmount = 0.5f;
        CAnimBlendNode nodes[2];
        nodes[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodes[0].m_pAssociation = assoc.p();
        g_nodes[&nodes[0]].quat = {0, 0, 0, 1};
        AnimBlendUpdateData data;
        data.includePartial = 1;
        data.apAnimBlendNodeArrays[0] = nodes;
        RpHAnimBlendInterpFrame interp{};
        AnimBlendFrameData frame = MakeFrame(0x8 | 0x10, {0, 0, 0});
        frame.pStdKeyFrame = &interp;
        FrameUpdateCallBackSkinned(&frame, &data); // full velocity
        CHECK_NEAR(g_nodes[&nodes[0]].lastBlend, 1.0f);
        data.apAnimBlendNodeArrays[0] = nodes;
        FrameUpdateCallBackCompressedSkinned(&frame, &data);
        CHECK_NEAR(g_nodes[&nodes[0]].lastBlend, 0.5f);
    }

    // Offscreen: only the velocity frame runs.
    {
        Reset();
        float velocity[3] = {0, 0, 0};
        ClumpDataBuf clumpData;
        At<float*>(clumpData.buf, 0x18) = velocity;
        SetGp(clumpData);
        SeqBuf seq;
        AssocBuf assoc;
        assoc.p()->m_bitsFlag = 0x40 | 0x80;
        CAnimBlendNode nodes[2];
        nodes[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodes[0].m_pAssociation = assoc.p();
        g_nodes[&nodes[0]].quat = {0, 0, 0, 1};
        AnimBlendUpdateData data;
        data.apAnimBlendNodeArrays[0] = nodes;
        RpHAnimBlendInterpFrame interp{};
        AnimBlendFrameData frame = MakeFrame(0, {0, 0, 0});
        frame.pStdKeyFrame = &interp;
        FrameUpdateCallBackOffscreen(&frame, &data);
        CHECK(g_nodes[&nodes[0]].updateCalls == 0);
        CHECK(data.apAnimBlendNodeArrays[0] == nodes); // not advanced
        frame.Flags = 0x8;
        FrameUpdateCallBackOffscreen(&frame, &data);
        CHECK(g_nodes[&nodes[0]].updateCalls == 1);
        CHECK(data.apAnimBlendNodeArrays[0] == nodes + 1);
    }

    // UpdateAnimations: sync time steps, resync, on-screen flags.
    {
        Reset();
        SeqBuf seqSync, seqPartial;
        HierBuf hierSync, hierPartial;
        hierSync.Set(reinterpret_cast<CAnimBlendSequence*>(&seqSync), 4);
        hierPartial.Set(
            reinterpret_cast<CAnimBlendSequence*>(&seqPartial), 8);
        AssocBuf assocSync, assocPartial;
        CAnimBlendNode nodesSync[1], nodesPartial[1];
        nodesSync[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seqSync);
        nodesSync[0].m_pAssociation = assocSync.p();
        nodesPartial[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seqPartial);
        nodesPartial[0].m_pAssociation = assocPartial.p();
        g_nodes[&nodesSync[0]].quat = {0, 0, 0, 1};
        g_nodes[&nodesPartial[0]].quat = {0, 0, 0, 1};
        assocSync.p()->m_pAnimBlendNodes = nodesSync;
        assocSync.p()->m_pAnimBlendHierarchy = hierSync.p();
        assocSync.p()->m_bitsFlag = 0x1 | 0x20;
        assocSync.p()->m_fBlendAmount = 0.5f;
        assocSync.p()->m_fSpeed = 2.0f;
        assocSync.p()->m_fCurrentTime = 0.0f;
        assocPartial.p()->m_pAnimBlendNodes = nodesPartial;
        assocPartial.p()->m_pAnimBlendHierarchy = hierPartial.p();
        assocPartial.p()->m_bitsFlag = 0x1 | 0x10;
        assocPartial.p()->m_fBlendAmount = 0.25f;
        assocPartial.p()->m_fSpeed = 4.0f;
        assocPartial.p()->m_fCurrentTime = 0.0f;
        assocSync.p()->m_list.pNext = &assocPartial.p()->m_list;
        RpHAnimBlendInterpFrame interp{};
        AnimBlendFrameData frames[1] = {MakeFrame(0x20, {0, 0, 0})};
        frames[0].pStdKeyFrame = &interp;
        ClumpDataBuf clumpData;
        clumpData.Set(&assocSync.p()->m_list, 1, nullptr, frames);
        FakeClump clump;
        clump.data = clumpData.p();
        RwFrame rootFrame{};
        clump.clump.frame = &rootFrame;
        RpAtomic atomic{};
        atomic.geometry = reinterpret_cast<void*>(0x1234);
        g_firstAtomic = &atomic;
        g_skin = reinterpret_cast<void*>(0x5678);
        RpAnimBlendClumpUpdateAnimations(&clump.clump, 0.5f, true);
        CHECK(g_uncompressCalls == 2);
        CHECK(g_nodes[&nodesSync[0]].findKeyFrameTimes.size() == 1);
        CHECK(g_nodes[&nodesPartial[0]].findKeyFrameTimes.size() == 1);
        CHECK_NEAR(g_nodes[&nodesSync[0]].lastBlend, 0.75f);
        CHECK_NEAR(assocSync.p()->m_fTimeStep, 1.0f);
        CHECK_NEAR(assocPartial.p()->m_fTimeStep, 2.0f);
        CHECK_NEAR(assocSync.p()->m_fCurrentTime, 1.0f);
        CHECK_NEAR(assocPartial.p()->m_fCurrentTime, 2.0f);
        CHECK(static_cast<uint8>(frames[0].Flags) == 0x80);
        CHECK(g_frameUpdateObjectsCalls == 1);
        CHECK(g_frameUpdateObjectsArg == &rootFrame);
    }

    // UpdateAnimations offscreen: no node update, flag 0x20 set,
    // time still advances.
    {
        Reset();
        SeqBuf seq;
        HierBuf hier;
        hier.Set(reinterpret_cast<CAnimBlendSequence*>(&seq), 4);
        AssocBuf assoc;
        CAnimBlendNode nodes[1];
        nodes[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodes[0].m_pAssociation = assoc.p();
        assoc.p()->m_pAnimBlendNodes = nodes;
        assoc.p()->m_pAnimBlendHierarchy = hier.p();
        assoc.p()->m_bitsFlag = 0x1;
        assoc.p()->m_fSpeed = 1.0f;
        RpHAnimBlendInterpFrame interp{};
        AnimBlendFrameData frames[1] = {MakeFrame(0, {0, 0, 0})};
        frames[0].pStdKeyFrame = &interp;
        ClumpDataBuf clumpData;
        clumpData.Set(&assoc.p()->m_list, 1, nullptr, frames);
        FakeClump clump;
        clump.data = clumpData.p();
        RpAnimBlendClumpUpdateAnimations(&clump.clump, 0.5f, false);
        CHECK(g_nodes[&nodes[0]].updateCalls == 0);
        CHECK(static_cast<uint8>(frames[0].Flags) == (0x80 | 0x20));
        CHECK_NEAR(assoc.p()->m_fCurrentTime, 0.5f);
        CHECK(g_frameUpdateObjectsCalls == 1);
    }

    // Compressed selection + UpdateBlend-false exclusion.
    {
        Reset();
        SeqBuf seq;
        HierBuf hier;
        hier.Set(reinterpret_cast<CAnimBlendSequence*>(&seq), 4);
        AssocBuf assocDead, assocLive;
        CAnimBlendNode nodesDead[1], nodesLive[1];
        nodesDead[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodesDead[0].m_pAssociation = assocDead.p();
        nodesLive[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodesLive[0].m_pAssociation = assocLive.p();
        g_nodes[&nodesLive[0]].quat = {0, 0, 0, 1};
        for (AssocBuf* a : {&assocDead, &assocLive}) {
            a->p()->m_pAnimBlendHierarchy = hier.p();
            a->p()->m_bitsFlag = 0;
        }
        assocDead.p()->m_pAnimBlendNodes = nodesDead;
        assocLive.p()->m_pAnimBlendNodes = nodesLive;
        assocDead.p()->m_list.pNext = &assocLive.p()->m_list;
        g_updateBlendResult[assocDead.p()] = false;
        RwFrame rwFrame{};
        AnimBlendFrameData frames[1] = {MakeFrame(0x40, {0, 0, 0})};
        frames[0].pFrame = &rwFrame;
        ClumpDataBuf clumpData;
        clumpData.Set(&assocDead.p()->m_list, 1, nullptr, frames);
        FakeClump clump;
        clump.data = clumpData.p();
        RpAnimBlendClumpUpdateAnimations(&clump.clump, 0.5f, true);
        CHECK(g_uncompressCalls == 1); // dead assoc skipped
        CHECK(g_nodes[&nodesDead[0]].updateCalls == 0);
        CHECK(g_nodes[&nodesLive[0]].compressedCalls == 1);
        CHECK(static_cast<uint8>(frames[0].Flags) == (0x40 | 0x80));
    }

    // Finish / repeat / already-past-end time handling.
    {
        Reset();
        SeqBuf seq;
        HierBuf hier;
        hier.Set(reinterpret_cast<CAnimBlendSequence*>(&seq), 4);
        AssocBuf assoc;
        CAnimBlendNode nodes[1];
        nodes[0].m_pSequence =
            reinterpret_cast<CAnimBlendSequence*>(&seq);
        nodes[0].m_pAssociation = assoc.p();
        g_nodes[&nodes[0]].quat = {0, 0, 0, 1};
        assoc.p()->m_pAnimBlendNodes = nodes;
        assoc.p()->m_pAnimBlendHierarchy = hier.p();
        assoc.p()->m_fSpeed = 1.0f;
        static int finishCalls = 0;
        finishCalls = 0;
        assoc.p()->m_bitsFlag = 0x1 | 0x8;
        assoc.p()->m_fCurrentTime = 3.9f;
        assoc.p()->m_cbType = ABCB_FINISH;
        assoc.p()->m_cb = [](CAnimBlendAssociation*, void*) {
            ++finishCalls;
        };
        RpHAnimBlendInterpFrame interp{};
        AnimBlendFrameData frames[1] = {MakeFrame(0, {0, 0, 0})};
        frames[0].pStdKeyFrame = &interp;
        ClumpDataBuf clumpData;
        clumpData.Set(&assoc.p()->m_list, 1, nullptr, frames);
        FakeClump clump;
        clump.data = clumpData.p();
        RpAtomic atomic{};
        g_firstAtomic = &atomic;
        g_skin = reinterpret_cast<void*>(0x1);
        RpAnimBlendClumpUpdateAnimations(&clump.clump, 0.5f, true);
        CHECK_NEAR(assoc.p()->m_fCurrentTime, 4.0f);
        CHECK(assoc.p()->m_bitsFlag & 0x4);
        CHECK_NEAR(assoc.p()->m_fBlendDelta, -1.0f);
        CHECK(finishCalls == 1);
        CHECK(assoc.p()->m_cbType == ABCB_FINISH); // default restored
        CHECK(assoc.p()->m_cb ==
              reinterpret_cast<CAnimBlendAssocationCallback>(
                  &StubDefaultAnimCB));

        assoc.p()->m_bitsFlag = 0x1 | 0x2; // repeat wraps once
        assoc.p()->m_fCurrentTime = 3.9f;
        assoc.p()->m_cbType = ABCB_NONE;
        RpAnimBlendClumpUpdateAnimations(&clump.clump, 0.5f, true);
        CHECK_NEAR(assoc.p()->m_fCurrentTime, 0.4f);

        assoc.p()->m_bitsFlag = 0x1; // already past end: stop
        assoc.p()->m_fCurrentTime = 5.0f;
        RpAnimBlendClumpUpdateAnimations(&clump.clump, 0.5f, true);
        CHECK(!(assoc.p()->m_bitsFlag & 0x1));
        CHECK_NEAR(assoc.p()->m_fCurrentTime, 5.0f);
    }

    // At most 11 node arrays reach the frames.
    {
        Reset();
        SeqBuf seq;
        HierBuf hier;
        hier.Set(reinterpret_cast<CAnimBlendSequence*>(&seq), 4);
        AssocBuf assocs[12];
        CAnimBlendNode nodes[12][1];
        for (int i = 0; i < 12; ++i) {
            nodes[i][0].m_pSequence =
                reinterpret_cast<CAnimBlendSequence*>(&seq);
            nodes[i][0].m_pAssociation = assocs[i].p();
            g_nodes[&nodes[i][0]].quat = {0, 0, 0, 1};
            assocs[i].p()->m_pAnimBlendNodes = nodes[i];
            assocs[i].p()->m_pAnimBlendHierarchy = hier.p();
            if (i < 11)
                assocs[i].p()->m_list.pNext = &assocs[i + 1].p()->m_list;
        }
        RpHAnimBlendInterpFrame interp{};
        AnimBlendFrameData frames[1] = {MakeFrame(0, {0, 0, 0})};
        frames[0].pStdKeyFrame = &interp;
        ClumpDataBuf clumpData;
        clumpData.Set(&assocs[0].p()->m_list, 1, nullptr, frames);
        FakeClump clump;
        clump.data = clumpData.p();
        RpAtomic atomic{};
        g_firstAtomic = &atomic;
        g_skin = reinterpret_cast<void*>(0x1);
        RpAnimBlendClumpUpdateAnimations(&clump.clump, 0.5f, true);
        int total = 0;
        for (int i = 0; i < 12; ++i)
            total += g_nodes[&nodes[i][0]].updateCalls;
        CHECK(total == 11);
        CHECK(g_uncompressCalls == 12);
    }

    // GetFirstAssociation + ScratchPadMemcpy.
    {
        Reset();
        AssocBuf assoc;
        ClumpDataBuf clumpData;
        clumpData.Set(&assoc.p()->m_list, 0, nullptr, nullptr);
        FakeClump clump;
        clump.data = clumpData.p();
        CHECK(RpAnimBlendClumpGetFirstAssociation(&clump.clump) ==
              nullptr);
        g_isInitialized = true;
        CHECK(RpAnimBlendClumpGetFirstAssociation(&clump.clump) ==
              assoc.p());
        clumpData.Set(nullptr, 0, nullptr, nullptr);
        CHECK(RpAnimBlendClumpGetFirstAssociation(&clump.clump) ==
              nullptr);

        char src[] = "scratch";
        char dst[16] = {};
        ScratchPadMemcpy(dst, src, sizeof(src));
        CHECK(std::strcmp(dst, "scratch") == 0);
    }

    if (failures == 0)
        std::printf("all tests passed\n");
    return failures ? 1 : 0;
}
