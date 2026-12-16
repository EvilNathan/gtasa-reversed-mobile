// Host tests for RpHAnim (rphanim.cpp). No device, no game
// process. Externals already reversed in this tree (RtAnim,
// RwFrame TUs) get weak out-of-line fakes so the real
// definitions win at integration; the rest are strong
// recording fakes. memcpy/memset are libc.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

#include "../source/game/Animation/RpHAnim.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK((a) > (b) - 0.001f && (a) < (b) + 0.001f)

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// ---- engine table fake --------------------------------------------
static std::vector<std::string> g_log;
static void Log(const std::string& s) { g_log.push_back(s); }
static int LogCount(const std::string& prefix) {
    int n = 0;
    for (auto& e : g_log)
        if (e.rfind(prefix, 0) == 0)
            n++;
    return n;
}
static void* FakeAlloc(int64 size) {
    Log("alloc:" + std::to_string(size));
    return std::malloc(static_cast<size_t>(size));
}
static void FakeFree(void* ptr) {
    Log("free");
    std::free(ptr);
}
static void* FakeFreeListAlloc(void*) {
    Log("flAlloc");
    return std::malloc(0x40);
}
static void FakeFreeListFree(void*, void* ptr) {
    Log("flFree");
    std::free(ptr);
}
static void* g_dirtySentinel[2] = {nullptr, nullptr};
static void* g_engineTable[0x278 / 8] = {};
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engineTable;

// ---- stream fake ----------------------------------------------------
struct RwStream {
    std::vector<int32> words;
    size_t pos = 0;
};
RwStream* RwStreamReadInt32(RwStream* stream, int32* data, uint32) {
    if (stream->pos >= stream->words.size())
        return nullptr;
    *data = stream->words[stream->pos++];
    return stream;
}
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* data,
                             uint32) {
    stream->words.push_back(*data);
    return stream;
}

// ---- plugin registration fakes (strong) -----------------------------
static void* (*g_openCB)(void*, int32, int32) = nullptr;
static void* (*g_closeCB)(void*, int32, int32) = nullptr;
static void* (*g_ctorCB)(void*, int32, int32) = nullptr;
static void* (*g_dtorCB)(void*, int32, int32) = nullptr;
static void* (*g_copyCB)(void*, const void*, int32, int32) = nullptr;
static RwStream* (*g_readCB)(RwStream*, int32, void*, int32, int32) =
    nullptr;
static RwStream* (*g_writeCB)(RwStream*, int32, const void*, int32,
                              int32) = nullptr;
static int32 (*g_sizeCB)(const void*, int32, int32) = nullptr;
static int32 g_engineRegResult = 0, g_frameRegResult = 0xC8;
static int32 g_streamRegResult = 0;
int32 RwEngineRegisterPlugin(int32 size, uint32 pluginID,
                             void* (*open)(void*, int32, int32),
                             void* (*close)(void*, int32, int32)) {
    Log("engineReg:" + std::to_string(size) + ":" +
        std::to_string(pluginID));
    g_openCB = open;
    g_closeCB = close;
    return g_engineRegResult;
}
int32 RwFrameRegisterPlugin(int32 size, uint32 pluginID,
                            void* (*ctor)(void*, int32, int32),
                            void* (*dtor)(void*, int32, int32),
                            void* (*copy)(void*, const void*, int32,
                                          int32)) {
    Log("frameReg:" + std::to_string(size) + ":" +
        std::to_string(pluginID));
    g_ctorCB = ctor;
    g_dtorCB = dtor;
    g_copyCB = copy;
    return g_frameRegResult;
}
int32 RwFrameRegisterPluginStream(
    uint32 pluginID,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32, int32),
    int32 (*size)(const void*, int32, int32)) {
    Log("streamReg:" + std::to_string(pluginID));
    g_readCB = read;
    g_writeCB = write;
    g_sizeCB = size;
    return g_streamRegResult;
}
static bool g_failFreeList = false;
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                                int32 entriesPerBlock,
                                                int32 alignment,
                                                int32 preallocBlocks,
                                                RwFreeList* storage) {
    Log("flCreate:" + std::to_string(entrySize) + ":" +
        std::to_string(entriesPerBlock) + ":" +
        std::to_string(alignment) + ":" +
        std::to_string(preallocBlocks));
    return g_failFreeList ? nullptr : storage;
}
RwBool RwFreeListDestroy(RwFreeList*) {
    Log("flDestroy");
    return 1;
}

// ---- keyframe callback fakes (strong) -------------------------------
void RpHAnimKeyFrameApply(void*, void*) { Log("apply"); }
void RpHAnimKeyFrameBlend(void*, void*, void*, float) {}
void RpHAnimKeyFrameInterpolate(void*, void*, void*, float, void*) {}
void RpHAnimKeyFrameAdd(void*, void*, void*) {}
void RpHAnimKeyFrameMulRecip(void*, void*) {}
void* RpHAnimKeyFrameStreamRead(RwStream*, RtAnimAnimation*) {
    return nullptr;
}
void* RpHAnimKeyFrameStreamWrite(const RtAnimAnimation*, RwStream*) {
    return nullptr;
}
int32 RpHAnimKeyFrameStreamGetSize(const RtAnimAnimation*) { return 0; }

// ---- matrix multiply fake (strong): out = a * b ---------------------
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* out, const RwMatrixTag* a,
                              const RwMatrixTag* b) {
    RwMatrixTag r{};
    auto combine = [&](const RwV3d& v, bool translate) {
        RwV3d o{v.x * b->right.x + v.y * b->up.x + v.z * b->at.x,
                v.x * b->right.y + v.y * b->up.y + v.z * b->at.y,
                v.x * b->right.z + v.y * b->up.z + v.z * b->at.z};
        if (translate) {
            o.x += b->pos.x;
            o.y += b->pos.y;
            o.z += b->pos.z;
        }
        return o;
    };
    r.right = combine(a->right, false);
    r.up = combine(a->up, false);
    r.at = combine(a->at, false);
    r.pos = combine(a->pos, true);
    r.flags = a->flags;
    *out = r;
    return out;
}

// ---- RtAnim fakes (weak: reversed in RtAnim.cpp) --------------------
__attribute__((weak)) RwBool RtAnimRegisterInterpolationScheme(
    RtAnimInterpolatorInfo* info) {
    Log("scheme:" + std::to_string(info->typeID) + ":" +
        std::to_string(info->interpKeyFrameSize) + ":" +
        std::to_string(info->animKeyFrameSize) + ":" +
        std::to_string(info->customDataSize));
    CHECK(info->keyFrameApplyCB ==
          reinterpret_cast<RtAnimKeyFrameApplyCallBack>(
              RpHAnimKeyFrameApply));
    return 1;
}
static RtAnimInterpolator* MakeInterpolator(int32 numNodes,
                                            int32 maxSize) {
    auto* interp = static_cast<RtAnimInterpolator*>(
        std::calloc(1, 0x80 + numNodes * 0x30));
    At<int32>(interp, 0x40) = maxSize;
    At<int32>(interp, 0x44) = 0x30;
    At<void*>(interp, 0x60) =
        reinterpret_cast<void*>(RpHAnimKeyFrameApply);
    return interp;
}
__attribute__((weak)) RtAnimInterpolator* RtAnimInterpolatorCreate(
    int32 numNodes, int32 maxSize) {
    Log("interpCreate:" + std::to_string(numNodes) + ":" +
        std::to_string(maxSize));
    return MakeInterpolator(numNodes, maxSize);
}
__attribute__((weak)) RtAnimInterpolator*
RtAnimInterpolatorCreateSubInterpolator(RtAnimInterpolator* parent,
                                        int32 offset, int32 numNodes,
                                        int32 maxSize) {
    Log("interpSub:" + std::to_string(offset) + ":" +
        std::to_string(numNodes) + ":" + std::to_string(maxSize));
    (void)parent;
    return MakeInterpolator(numNodes, maxSize);
}
__attribute__((weak)) RwBool RtAnimInterpolatorDestroy(
    RtAnimInterpolator* interp) {
    Log("interpDestroy");
    std::free(interp);
    return 1;
}

// ---- RwFrame fakes (weak: reversed in RwFrame.cpp) ------------------
static std::map<RwFrame*, std::vector<RwFrame*>> g_children;
static std::map<RwFrame*, int32> g_dirty;
__attribute__((weak)) RwFrame* RwFrameUpdateObjects(RwFrame* frame) {
    Log("updateObjects");
    return frame;
}
__attribute__((weak)) RwFrame* RwFrameForAllChildren(
    RwFrame* frame, RwFrame* (*callBack)(RwFrame*, void*), void* data) {
    for (RwFrame* child : g_children[frame])
        callBack(child, data);
    return frame;
}
__attribute__((weak)) int32 RwFrameDirty(const RwFrame* frame) {
    auto it = g_dirty.find(const_cast<RwFrame*>(frame));
    return it == g_dirty.end() ? 0 : it->second;
}
__attribute__((weak)) RwMatrixTag* RwFrameGetLTM(RwFrame* frame) {
    Log("getLTM");
    return &At<RwMatrixTag>(frame, 0x60);
}

// ---- frame helpers ----------------------------------------------------
static RwFrame* MakeFrame(int32 id) {
    auto* frame = static_cast<RwFrame*>(std::calloc(1, 0xD8));
    At<int32>(frame, 0xC8) = id; // plugin slot id
    At<RwFrame*>(frame, 0xC0) = frame; // root = self
    frame->modelling.right.x = 1;
    frame->modelling.up.y = 1;
    frame->modelling.at.z = 1;
    return frame;
}
static void SetKeyFrame(RpHAnimHierarchy* h, int32 i, RtQuat q,
                        RwV3d t) {
    char* kf = reinterpret_cast<char*>(h->currentAnim) + 0x80 + i * 0x30;
    At<RtQuat>(kf, 0x10) = q;
    At<RwV3d>(kf, 0x20) = t;
}

int main() {
    g_engineTable[0x168 / 8] = g_dirtySentinel;
    g_engineTable[0x248 / 8] = reinterpret_cast<void*>(FakeAlloc);
    g_engineTable[0x250 / 8] = reinterpret_cast<void*>(FakeFree);
    g_engineTable[0x268 / 8] =
        reinterpret_cast<void*>(FakeFreeListAlloc);
    g_engineTable[0x270 / 8] =
        reinterpret_cast<void*>(FakeFreeListFree);

    // PluginAttach + Open/Close.
    RpHAnimHierarchySetFreeListCreateParams(64, 2);
    CHECK(RpHAnimPluginAttach() == 1);
    CHECK(RpHAnimAtomicGlobals.offset == 0xC8);
    CHECK(LogCount("engineReg:0:286") == 1);
    CHECK(LogCount("frameReg:16:286") == 1);
    CHECK(LogCount("streamReg:286") == 1);
    int32 instance = 0;
    CHECK(g_openCB(&instance, 0, 0) == &instance);
    CHECK(LogCount("flCreate:64:64:4:2") == 1);
    CHECK(LogCount("scheme:1:48:48:0") == 1);
    CHECK(RpHAnimAtomicGlobals.hierarchyFreeList != nullptr);
    g_failFreeList = true; // scheme still registered (quirk)
    CHECK(g_openCB(&instance, 0, 0) == nullptr);
    CHECK(LogCount("scheme:") == 2);
    g_failFreeList = false;
    g_openCB(&instance, 0, 0);
    CHECK(g_closeCB(&instance, 0, 0) == &instance);
    CHECK(LogCount("flDestroy") == 1);
    CHECK(RpHAnimAtomicGlobals.hierarchyFreeList == nullptr);
    g_openCB(&instance, 0, 0);
    g_engineRegResult = -1;
    CHECK(RpHAnimPluginAttach() == 0);
    g_engineRegResult = 0;
    g_streamRegResult = -1;
    CHECK(RpHAnimPluginAttach() == 0);
    g_streamRegResult = 0;
    RpHAnimPluginAttach();

    // Constructor / frame accessors.
    RwFrame* root = MakeFrame(999);
    CHECK(g_ctorCB(root, 0, 0) == root);
    CHECK(RpHAnimFrameGetID(root) == -1);
    CHECK(RpHAnimFrameGetHierarchy(root) == nullptr);
    CHECK(RpHAnimFrameSetID(root, 100) == 1);
    CHECK(RpHAnimFrameGetID(root) == 100);

    // Create with flags/ids, GetMatrixArray, IDGetIndex.
    uint32 nodeFlags[4] = {2, 0, 1, 0};
    int32 nodeIDs[4] = {100, 101, 102, 103};
    RpHAnimHierarchy* h = RpHAnimHierarchyCreate(
        4, nodeFlags, nodeIDs,
        static_cast<RpHAnimHierarchyFlag>(0x3000), 0x30);
    CHECK(h->numNodes == 4 && h->flags == 0x3000);
    CHECK(h->parentHierarchy == h && h->parentFrame == nullptr);
    CHECK(RpHAnimHierarchyGetMatrixArray(h) == h->pMatrixArray);
    CHECK(reinterpret_cast<uintptr_t>(h->pMatrixArray) % 16 == 0);
    for (int i = 0; i < 4; i++) {
        CHECK(h->pNodeInfo[i].nodeID == nodeIDs[i]);
        CHECK(h->pNodeInfo[i].nodeIndex == i);
        CHECK(h->pNodeInfo[i].flags == static_cast<int32>(nodeFlags[i]));
        CHECK(h->pNodeInfo[i].pFrame == nullptr);
    }
    CHECK(RpHAnimIDGetIndex(h, 102) == 2);
    CHECK(RpHAnimIDGetIndex(h, 7) == -1);
    CHECK(RpHAnimFrameSetHierarchy(root, h) == 1);
    CHECK(h->parentFrame == root);
    CHECK(RpHAnimFrameGetHierarchy(root) == h);

    // Attach over a frame tree, detach, attach one index.
    RwFrame* c1 = MakeFrame(101);
    RwFrame* c2 = MakeFrame(102);
    RwFrame* c3 = MakeFrame(103);
    g_children[root] = {c1};
    g_children[c1] = {c2, c3};
    CHECK(RpHAnimHierarchyAttach(h) == h);
    CHECK(h->pNodeInfo[0].pFrame == root);
    CHECK(h->pNodeInfo[1].pFrame == c1);
    CHECK(h->pNodeInfo[2].pFrame == c2);
    CHECK(h->pNodeInfo[3].pFrame == c3);
    RpHAnimHierarchyDetach(h);
    for (int i = 0; i < 4; i++)
        CHECK(h->pNodeInfo[i].pFrame == nullptr);
    CHECK(RpHAnimHierarchyAttachFrameIndex(h, 2) == h);
    CHECK(h->pNodeInfo[2].pFrame == c2);
    CHECK(h->pNodeInfo[1].pFrame == nullptr);
    RpHAnimHierarchyDetachFrameIndex(h, 2);
    CHECK(h->pNodeInfo[2].pFrame == nullptr);
    RpHAnimHierarchyAttach(h);

    // UpdateMatrices: push/pop parent stack, modelling+frame
    // write-back. Translations only, identity rotations.
    for (int i = 0; i < 4; i++)
        SetKeyFrame(h, i, {0, 0, 0, 1},
                    {static_cast<float>(i + 1), 0, 0});
    CHECK(RpHAnimHierarchyUpdateMatrices(h) == 1);
    CHECK_F(h->pMatrixArray[0].pos.x, 1); // root above: identity
    CHECK_F(h->pMatrixArray[1].pos.x, 3); // 2 + parent 1
    CHECK_F(h->pMatrixArray[2].pos.x, 6); // 3 + parent 3
    CHECK_F(h->pMatrixArray[3].pos.x, 4); // pop: 4 + identity
    CHECK_F(c1->modelling.pos.x, 2);      // local
    CHECK_F(At<RwMatrixTag>(c1, 0x60).pos.x, 3); // ltm = world
    CHECK((At<uint8>(c1, 0x3) & 0xC) == 8);
    CHECK(LogCount("apply") == 0); // inlined, not called

    // Quat rotation: 90 degrees about z maps right to up.
    SetKeyFrame(h, 0, {0, 0, 0.70710678f, 0.70710678f}, {0, 0, 0});
    RpHAnimHierarchyUpdateMatrices(h);
    CHECK_F(h->pMatrixArray[0].right.x, 0);
    CHECK_F(h->pMatrixArray[0].right.y, 1);
    CHECK_F(h->pMatrixArray[0].up.x, -1);
    SetKeyFrame(h, 0, {0, 0, 0, 1}, {1, 0, 0});

    // CreateFromHierarchy + Copy slot behaviour.
    RpHAnimHierarchy* copy = RpHAnimHierarchyCreateFromHierarchy(
        h, static_cast<RpHAnimHierarchyFlag>(0), 0x30);
    CHECK(copy->numNodes == 4 && copy->parentFrame == nullptr);
    CHECK(copy->pNodeInfo[3].nodeID == 103);
    CHECK(copy->pNodeInfo[3].pFrame == nullptr);
    RwFrame* dst = MakeFrame(-1);
    CHECK(g_copyCB(dst, root, 0, 0) == dst);
    CHECK(RpHAnimFrameGetID(dst) == 100);
    RpHAnimHierarchy* copied = RpHAnimFrameGetHierarchy(dst);
    CHECK(copied != nullptr && copied != h);
    CHECK(copied->parentFrame == dst);
    CHECK(copied->pNodeInfo[1].nodeID == 101);
    // Destructor on the owning frame frees and resets slot.
    int destroys = LogCount("interpDestroy");
    CHECK(g_dtorCB(dst, 0, 0) == dst);
    CHECK(RpHAnimFrameGetID(dst) == -1);
    CHECK(RpHAnimFrameGetHierarchy(dst) == nullptr);
    CHECK(LogCount("interpDestroy") == destroys + 1);
    // Destructor on a non-owning frame keeps the hierarchy.
    RwFrame* other = MakeFrame(100);
    At<RpHAnimHierarchy*>(other, 0xD0) = copy;
    copy->parentFrame = root;
    g_dtorCB(other, 0, 0);
    CHECK(RpHAnimFrameGetHierarchy(other) == nullptr);
    CHECK(LogCount("interpDestroy") == destroys + 1);
    copy->parentFrame = nullptr;
    CHECK(RpHAnimHierarchyDestroy(copy) == 0); // always 0

    // Sub-hierarchy: nodes 1..2 under node 0.
    RpHAnimHierarchy* sub = RpHAnimHierarchyCreateSubHierarchy(
        h, 1, static_cast<RpHAnimHierarchyFlag>(0x2000), 0x30);
    CHECK(sub->flags == 0x2001);
    CHECK(sub->numNodes == 2);
    CHECK(sub->rootParentOffset == 0);
    CHECK(sub->pNodeInfo == h->pNodeInfo + 1);
    CHECK(sub->pMatrixArray == h->pMatrixArray + 1);
    CHECK(sub->parentHierarchy == h);
    CHECK(sub->parentFrame == c1);
    RpHAnimHierarchy* subRoot = RpHAnimHierarchyCreateSubHierarchy(
        h, 0, static_cast<RpHAnimHierarchyFlag>(0), 0x30);
    CHECK(subRoot->numNodes == 3); // node3 is a sibling
    CHECK(subRoot->rootParentOffset == -1);
    // Copy of a sub-hierarchy leaves the dst slot untouched.
    RwFrame* subFrame = MakeFrame(5);
    At<RpHAnimHierarchy*>(subFrame, 0xD0) = sub;
    RwFrame* dst2 = MakeFrame(6);
    g_copyCB(dst2, subFrame, 0, 0);
    CHECK(RpHAnimFrameGetID(dst2) == 5);
    CHECK(RpHAnimFrameGetHierarchy(dst2) == nullptr);
    CHECK(RpHAnimHierarchyDestroy(sub) == 0);
    CHECK(RpHAnimHierarchyDestroy(subRoot) == 0);
    // Destroy clears the owning frame slot.
    CHECK(RpHAnimHierarchyDestroy(h) == 0);
    CHECK(RpHAnimFrameGetHierarchy(root) == nullptr);

    // Stream write/read/size round trip + quirks.
    uint32 flags2[2] = {2, 1};
    int32 ids2[2] = {10, 11};
    RpHAnimHierarchy* h2 = RpHAnimHierarchyCreate(
        2, flags2, ids2, static_cast<RpHAnimHierarchyFlag>(0x1000),
        0x28);
    RwFrame* frame2 = MakeFrame(10);
    RpHAnimFrameSetHierarchy(frame2, h2);
    CHECK(g_sizeCB(frame2, 0, 0) == 2 * 12 + 0x14);
    RwStream out;
    CHECK(g_writeCB(&out, 0, frame2, 0, 0) == &out);
    CHECK((out.words ==
           std::vector<int32>{0x100, 10, 2, 0x1000, 0x28, 10, 0, 2,
                              11, 1, 1}));
    RwFrame* frame3 = MakeFrame(-1);
    RwStream in = out;
    CHECK(g_readCB(&in, 0, frame3, 0, 0) == &in);
    RpHAnimHierarchy* h3 = RpHAnimFrameGetHierarchy(frame3);
    CHECK(h3 != nullptr && h3->numNodes == 2 && h3->flags == 0x1000);
    CHECK(h3->parentFrame == frame3);
    CHECK(h3->pNodeInfo[1].nodeID == 11);
    // Read adds 8 to the stored max interp keyframe size.
    CHECK(LogCount("interpCreate:2:48") >= 1);
    RpHAnimHierarchyDestroy(h3);
    // Bad version, zero nodes, empty slot.
    RwStream bad{{0x99}, 0};
    CHECK(g_readCB(&bad, 0, frame3, 0, 0) == nullptr);
    RwStream zero{{0x100, 42, 0}, 0};
    CHECK(g_readCB(&zero, 0, frame3, 0, 0) == &zero);
    CHECK(RpHAnimFrameGetID(frame3) == 42);
    CHECK(RpHAnimFrameGetHierarchy(frame3) == nullptr);
    CHECK(g_sizeCB(frame3, 0, 0) == 0xC);
    RwFrame* empty = MakeFrame(-1);
    CHECK(g_sizeCB(empty, 0, 0) == 0);
    RwStream out2;
    CHECK(g_writeCB(&out2, 0, empty, 0, 0) == &out2);
    CHECK((out2.words == std::vector<int32>{0x100, -1, 0}));
    RpHAnimHierarchyDestroy(h2);

    // NOMATRICES update: world matrices only into frame LTMs.
    RpHAnimHierarchy* h4 = RpHAnimHierarchyCreate(
        2, flags2, ids2,
        static_cast<RpHAnimHierarchyFlag>(0x2002), 0x30);
    CHECK(h4->pMatrixArray == nullptr);
    RwFrame* f4a = MakeFrame(10);
    RwFrame* f4b = MakeFrame(11);
    At<RwFrame*>(f4b, 0x8) = f4a; // parent
    g_children[f4a] = {f4b};
    RpHAnimFrameSetHierarchy(f4a, h4);
    RpHAnimHierarchyAttach(h4);
    SetKeyFrame(h4, 0, {0, 0, 0, 1}, {1, 0, 0});
    SetKeyFrame(h4, 1, {0, 0, 0, 1}, {2, 0, 0});
    CHECK(RpHAnimHierarchyUpdateMatrices(h4) == 1);
    CHECK_F(At<RwMatrixTag>(f4a, 0x60).pos.x, 1);
    CHECK_F(At<RwMatrixTag>(f4b, 0x60).pos.x, 3);
    // Root marked dirty: linked into engine list, flag bit 1.
    CHECK(g_engineTable[0x168 / 8] ==
          static_cast<char*>(static_cast<void*>(f4a)) + 0x10);
    CHECK((At<uint8>(f4a, 0x3) & 3) == 2);
    RpHAnimHierarchyDestroy(h4);

    // LOCALSPACEMATRICES: array stays local, LTM gets the
    // above-frame base multiplied in.
    RwFrame* above = MakeFrame(1);
    above->modelling.pos = {10, 0, 0};
    g_dirty[above] = 1; // force modelling chain walk
    RwFrame* f5 = MakeFrame(10);
    At<RwFrame*>(f5, 0x8) = above;
    RpHAnimHierarchy* h5 = RpHAnimHierarchyCreate(
        1, flags2, ids2,
        static_cast<RpHAnimHierarchyFlag>(0x6000), 0x30);
    RpHAnimFrameSetHierarchy(f5, h5);
    RpHAnimHierarchyAttach(h5);
    SetKeyFrame(h5, 0, {0, 0, 0, 1}, {1, 0, 0});
    RpHAnimHierarchyUpdateMatrices(h5);
    CHECK_F(h5->pMatrixArray[0].pos.x, 1);          // local
    CHECK_F(At<RwMatrixTag>(f5, 0x60).pos.x, 11);   // + base
    RpHAnimHierarchyDestroy(h5);

    if (failures == 0)
        std::printf("test_rp_hanim: all checks passed\n");
    return failures ? 1 : 0;
}
