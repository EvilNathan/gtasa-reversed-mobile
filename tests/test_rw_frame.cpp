// Host tests for RwFrame (baframe.cpp). No device, no game
// process. None of the RenderWare externals this TU calls are
// reversed yet (ledger: unmapped/wrapper-known), so they get
// strong recording fakes with the original mangled names.
// No libc/libm/std::/new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include "../source/game/Renderer/RwFrame.h"

#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static uint8& Pf(RwFrame* f) { return At<uint8>(f, 0x3); }
static RwFrame*& Parent(RwFrame* f) { return At<RwFrame*>(f, 0x8); }
static RwFrame*& Child(RwFrame* f) { return At<RwFrame*>(f, 0xB0); }
static RwFrame*& Next(RwFrame* f) { return At<RwFrame*>(f, 0xB8); }
static RwFrame*& Root(RwFrame* f) { return At<RwFrame*>(f, 0xC0); }
static float& Modelling(RwFrame* f, int32 i) {
    return At<float>(f, 0x20 + 4 * i);
}

// ---- recording state ----
static std::map<std::string, int> g_calls;
static void Call(const char* name) { g_calls[name]++; }
static int Calls(const char* name) { return g_calls[name]; }
static int32 g_createEntrySize, g_createBlockSize, g_createAlign;
static int32 g_createPrealloc;
static void* g_createStorage;
static bool g_failCreate;
static bool g_failAlloc;
static int32 g_allocBudget = -1; // >=0: allocs left before failure
static int32 g_staticPluginsSize;
static int32 g_registerSize;
static uint32 g_registerPluginId;
static int32 g_pluginOffsetResult = 0xD0;
static RwFrame* g_lastSyncRoot;
static void* g_lastCopyDst;
static const void* g_lastCopySrc;

// ---- engine block ----
alignas(16) static unsigned char g_engine[0x400];
extern "C" void* RwEngineInstance;
void* RwEngineInstance = g_engine;
static RwLLLink& DirtyHead() {
    return *reinterpret_cast<RwLLLink*>(g_engine + 0x168);
}
static void*& GlobalsFreeList() { return At<void*>(g_engine, 0x300); }

static std::vector<void*> g_liveEntries;
static void* FakeFreeListAlloc(RwFreeList*) {
    Call("freeListAlloc");
    if (g_failAlloc || g_allocBudget == 0)
        return nullptr;
    if (g_allocBudget > 0)
        g_allocBudget--;
    void* entry = std::malloc(0xC8);
    std::memset(entry, 0xAB, 0xC8);
    g_liveEntries.push_back(entry);
    return entry;
}
static void FakeFreeListFree(RwFreeList*, void* entry) {
    Call("freeListFree");
    for (auto it = g_liveEntries.begin(); it != g_liveEntries.end();
         ++it) {
        if (*it == entry) {
            g_liveEntries.erase(it);
            break;
        }
    }
    std::free(entry);
}
static void InstallEngineFns() {
    At<void*>(g_engine, 0x268) = (void*)&FakeFreeListAlloc;
    At<void*>(g_engine, 0x270) = (void*)&FakeFreeListFree;
}

// ---- external fakes (strong; not yet reversed) ----
void _rwPluginRegistryInitObject(const RwPluginRegistry*, void*) {
    Call("pluginInit");
}
void _rwPluginRegistryDeInitObject(const RwPluginRegistry*, void*) {
    Call("pluginDeInit");
}
void _rwPluginRegistryCopyObject(const RwPluginRegistry*, void* dst,
                                 const void* src) {
    Call("pluginCopy");
    g_lastCopyDst = dst;
    g_lastCopySrc = src;
}
void _rwPluginRegistrySetStaticPluginsSize(RwPluginRegistry*,
                                           int32 size) {
    Call("setStaticPluginsSize");
    g_staticPluginsSize = size;
}
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry*, int32 size,
                                 uint32 pluginID,
                                 RwPluginObjectConstructor,
                                 RwPluginObjectDestructor,
                                 RwPluginObjectCopy) {
    Call("addPlugin");
    g_registerSize = size;
    g_registerPluginId = pluginID;
    return 0xE0;
}
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry*,
                                       uint32) {
    Call("getPluginOffset");
    return g_pluginOffsetResult;
}
alignas(8) static unsigned char g_fakeFreeList[0x38];
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList) {
    Call("freeListCreate");
    g_createEntrySize = entrySize;
    g_createBlockSize = entriesPerBlock;
    g_createAlign = alignment;
    g_createPrealloc = numBlocksToPrealloc;
    g_createStorage = freeList;
    if (g_failCreate)
        return nullptr;
    return reinterpret_cast<RwFreeList*>(g_fakeFreeList);
}
void RwFreeListDestroy(RwFreeList*) { Call("freeListDestroy"); }
static RwMatrixTag* MatrixOp(const char* name, RwMatrixTag* m) {
    Call(name);
    return m;
}
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* m, const RwV3d*,
                               RwOpCombineType) {
    return MatrixOp("matrixTranslate", m);
}
RwMatrixTag* RwMatrixScale(RwMatrixTag* m, const RwV3d*,
                           RwOpCombineType) {
    return MatrixOp("matrixScale", m);
}
RwMatrixTag* RwMatrixTransform(RwMatrixTag* m, const RwMatrixTag*,
                               RwOpCombineType) {
    return MatrixOp("matrixTransform", m);
}
RwMatrixTag* RwMatrixRotate(RwMatrixTag* m, const RwV3d*, float,
                            RwOpCombineType) {
    return MatrixOp("matrixRotate", m);
}
RwMatrixTag* RwMatrixOrthoNormalize(RwMatrixTag* out,
                                    const RwMatrixTag*) {
    return MatrixOp("matrixOrthoNormalize", out);
}
void _rwFrameSyncHierarchyLTM(RwFrame* frame) {
    Call("syncHierarchyLTM");
    g_lastSyncRoot = frame;
}

static RwFrame* MakeFrame() {
    RwFrame* f = RwFrameCreate();
    CHECK(f != nullptr);
    return f;
}
static void CheckIdentity(RwFrame* f, int32 base) {
    CHECK(At<float>(f, base + 0x00) == 1.0f);
    CHECK(At<float>(f, base + 0x04) == 0.0f);
    CHECK(At<float>(f, base + 0x08) == 0.0f);
    CHECK(At<float>(f, base + 0x10) == 0.0f);
    CHECK(At<float>(f, base + 0x14) == 1.0f);
    CHECK(At<float>(f, base + 0x18) == 0.0f);
    CHECK(At<float>(f, base + 0x20) == 0.0f);
    CHECK(At<float>(f, base + 0x24) == 0.0f);
    CHECK(At<float>(f, base + 0x28) == 1.0f);
    CHECK(At<float>(f, base + 0x30) == 0.0f);
    CHECK(At<float>(f, base + 0x34) == 0.0f);
    CHECK(At<float>(f, base + 0x38) == 0.0f);
}

static std::vector<RwFrame*> g_seen;
static RwFrame* CollectChild(RwFrame* child, void*) {
    g_seen.push_back(child);
    return child;
}
static RwFrame* StopChild(RwFrame* child, void*) {
    g_seen.push_back(child);
    return nullptr;
}
static std::vector<RwObject*> g_seenObjects;
static RwObject* CollectObject(RwObject* object, void*) {
    g_seenObjects.push_back(object);
    return object;
}

int main() {
    InstallEngineFns();
    std::memset(g_engine + 0x300, 0, 0x10);

    // Open failure: no dirty-list init, returns null.
    g_failCreate = true;
    CHECK(_rwFrameOpen(g_engine, 0x300, 0) == nullptr);
    CHECK(GlobalsFreeList() == nullptr);
    g_failCreate = false;

    // Open with default create params (50 / 1, TERAMATI .data).
    CHECK(_rwFrameOpen(g_engine, 0x300, 0) == g_engine);
    CHECK(g_createEntrySize == 0xC8);
    CHECK(g_createBlockSize == 50);
    CHECK(g_createAlign == 4);
    CHECK(g_createPrealloc == 1);
    CHECK(g_createStorage != nullptr);
    CHECK(GlobalsFreeList() == g_fakeFreeList);
    CHECK(DirtyHead().next == &DirtyHead());
    CHECK(DirtyHead().prev == &DirtyHead());

    // Create: identity modelling+ltm, self root, empty lists,
    // pad words keep freelist garbage (0xABABABAB quirk).
    RwFrame* root = MakeFrame();
    CHECK(At<uint32>(root, 0) == 0);
    CHECK(Parent(root) == nullptr);
    CHECK(Child(root) == nullptr && Next(root) == nullptr);
    CHECK(Root(root) == root);
    CHECK(At<RwLLLink>(root, 0xA0).next == &At<RwLLLink>(root, 0xA0));
    CheckIdentity(root, 0x20);
    CheckIdentity(root, 0x60);
    CHECK(At<int32>(root, 0x2C) == 0x20003);
    CHECK(At<int32>(root, 0x6C) == 0x20003);
    CHECK(At<uint32>(root, 0x3C) == 0xABABABABu);
    CHECK(At<uint32>(root, 0x7C) == 0xABABABABu);
    CHECK(Calls("pluginInit") == 1);

    // RwFrameInit sets 0x10, _rwFrameInit does not.
    RwFrame* a = MakeFrame();
    RwFrame* b = MakeFrame();
    CHECK(RwFrameInit(a) == 1);
    CHECK(Pf(a) == 0x10);
    CHECK(_rwFrameInit(b) == b);
    CHECK(Pf(b) == 0);

    // AddChild: head insertion, root propagation, dirty marking.
    CHECK(RwFrameAddChild(root, a) == root);
    CHECK(Child(root) == a && Parent(a) == root && Root(a) == root);
    CHECK(RwFrameAddChild(root, b) == root);
    CHECK(Child(root) == b && Next(b) == a && Next(a) == nullptr);
    CHECK(RwFrameCount(root) == 3);
    CHECK(RwFrameGetRoot(a) == root);
    CHECK(RwFrameDirty(a) == 3);
    CHECK(Pf(root) & 0x3);
    CHECK(Pf(a) & 0xC);
    CHECK(DirtyHead().next == &At<RwLLLink>(root, 0x10));
    CHECK(At<RwLLLink>(root, 0x10).prev == &DirtyHead());

    // ForAllChildren order + early stop.
    g_seen.clear();
    CHECK(RwFrameForAllChildren(root, &CollectChild, nullptr) == root);
    CHECK(g_seen.size() == 2 && g_seen[0] == b && g_seen[1] == a);
    g_seen.clear();
    RwFrameForAllChildren(root, &StopChild, nullptr);
    CHECK(g_seen.size() == 1);

    // GetLTM syncs only when root privateFlags bit 0 set.
    int syncs = Calls("syncHierarchyLTM");
    CHECK((void*)RwFrameGetLTM(a) == (void*)((char*)a + 0x60));
    CHECK(Calls("syncHierarchyLTM") == syncs + 1);
    CHECK(g_lastSyncRoot == root);
    Pf(root) &= static_cast<uint8>(~0x3);
    RwFrameGetLTM(a);
    CHECK(Calls("syncHierarchyLTM") == syncs + 1);
    CHECK(RwFrameDirty(a) == 0);

    // UpdateObjects re-links root once; second call no relink.
    CHECK(RwFrameUpdateObjects(a) == a);
    CHECK(RwFrameDirty(a) == 3);
    RwLLLink* dirtyNext = DirtyHead().next;
    RwFrameUpdateObjects(b);
    CHECK(DirtyHead().next == dirtyNext);

    // Matrix mutators forward + mark dirty + return frame.
    RwV3d v{1, 2, 3};
    CHECK(RwFrameTranslate(a, &v, rwCOMBINEPOSTCONCAT) == a);
    CHECK(RwFrameScale(a, &v, rwCOMBINEREPLACE) == a);
    CHECK(RwFrameRotate(a, &v, 45.0f, rwCOMBINEPRECONCAT) == a);
    CHECK(RwFrameTransform(a, RwFrameGetLTM(a), rwCOMBINEREPLACE) == a);
    CHECK(RwFrameOrthoNormalize(a) == a);
    CHECK(Calls("matrixTranslate") == 1);
    CHECK(Calls("matrixScale") == 1);
    CHECK(Calls("matrixRotate") == 1);
    CHECK(Calls("matrixTransform") == 1);
    CHECK(Calls("matrixOrthoNormalize") == 1);

    // SetIdentity ORs flags, resets modelling only.
    Modelling(a, 0) = 9.0f;
    At<int32>(a, 0x2C) = 0x40000;
    CHECK(RwFrameSetIdentity(a) == a);
    CheckIdentity(a, 0x20);
    CHECK(At<int32>(a, 0x2C) == (0x40000 | 0x20003));

    // ForAllObjects: node is lFrame at object+0x10.
    alignas(8) static unsigned char objStorage[2][0x28];
    RwLLLink& objects = At<RwLLLink>(root, 0xA0);
    RwLLLink* node1 = &At<RwLLLink>(objStorage[0], 0x10);
    RwLLLink* node2 = &At<RwLLLink>(objStorage[1], 0x10);
    objects.next = node1; node1->prev = &objects;
    node1->next = node2;  node2->prev = node1;
    node2->next = &objects; objects.prev = node2;
    g_seenObjects.clear();
    CHECK(RwFrameForAllObjects(root, &CollectObject, nullptr) == root);
    CHECK(g_seenObjects.size() == 2);
    CHECK((void*)g_seenObjects[0] == (void*)objStorage[0]);
    CHECK((void*)g_seenObjects[1] == (void*)objStorage[1]);

    // RemoveChild: unlinks, own root, marked dirty as new root.
    CHECK(RwFrameRemoveChild(b) == b);
    CHECK(Parent(b) == nullptr && Next(b) == nullptr);
    CHECK(Child(root) == a);
    CHECK(Root(b) == b);
    CHECK(RwFrameDirty(b) == 3);
    CHECK(DirtyHead().next == &At<RwLLLink>(b, 0x10));

    // Reparent a under b: removed from root, root becomes b,
    // a's own dirty link (none) untouched, b stays dirty head.
    CHECK(RwFrameAddChild(b, a) == b);
    CHECK(Child(root) == nullptr);
    CHECK(Parent(a) == b && Root(a) == b);
    CHECK(RwFrameCount(b) == 2);

    // CloneHierarchy: reversed child order, modelling copied,
    // ltm/inDirtyListLink garbage, source roots restored.
    RwFrame* c = MakeFrame();
    RwFrameAddChild(b, c); // b children: c, a
    Modelling(a, 12) = 7.0f;
    int copies = Calls("pluginCopy");
    RwFrame* clone = RwFrameCloneHierarchy(b);
    CHECK(clone != nullptr && clone != b);
    CHECK(Root(b) == b && Root(a) == b && Root(c) == b);
    CHECK(Root(clone) == clone);
    CHECK(Pf(clone) & 0x3); // marked dirty after clone
    RwFrame* cloneChild1 = Child(clone);
    RwFrame* cloneChild2 = Next(cloneChild1);
    CHECK(Parent(cloneChild1) == clone);
    CHECK(Root(cloneChild1) == clone);
    // Source order c,a cloned head-inserted => a-clone first.
    CHECK(Modelling(cloneChild1, 12) == 7.0f);
    CHECK(Modelling(cloneChild2, 12) == 0.0f);
    CHECK(Calls("pluginCopy") == copies + 3);
    CHECK(g_lastCopySrc == b || g_lastCopySrc == a ||
          g_lastCopySrc == c);
    CHECK(At<uint32>(clone, 0x60) == 0xABABABABu); // ltm quirk
    CHECK(RwFrameCount(clone) == 3);

    // CloneAndLinkClones leaves source roots pointing at clones
    // until _rwFramePurgeClone.
    RwFrame* clone2 = _rwFrameCloneAndLinkClones(b);
    CHECK(clone2 != nullptr);
    CHECK(Root(b) == clone2);
    CHECK(_rwFramePurgeClone(b) == b);
    CHECK(Root(b) == b && Root(a) == b && Root(c) == b);
    CHECK(RwFrameDestroyHierarchy(clone2) == 1);
    CHECK(RwFrameDestroyHierarchy(clone) == 1);

    // Clone alloc failure at child: partial clone destroyed.
    // (Source must not be dirty here: the clone copies
    // privateFlags but not inDirtyListLink, so destroying a
    // partial clone of a dirty root unlinks garbage — TERAMATI
    // quirk, not exercised.)
    {
        RwLLLink& link = At<RwLLLink>(b, 0x10);
        link.next->prev = link.prev;
        link.prev->next = link.next;
        Pf(b) &= static_cast<uint8>(~0x3);
    }
    g_allocBudget = 1; // root clone ok, first child fails
    int frees = Calls("freeListFree");
    CHECK(RwFrameCloneHierarchy(b) == nullptr);
    CHECK(Calls("freeListFree") == frees + 1);
    g_allocBudget = -1;
    CHECK(Root(b) == b); // purge still ran

    // Create alloc failure.
    g_failAlloc = true;
    CHECK(RwFrameCreate() == nullptr);
    g_failAlloc = false;

    // DeInit orphans children without destroying them.
    int deInits = Calls("pluginDeInit");
    CHECK(RwFrameDeInit(b) == 1);
    CHECK(Calls("pluginDeInit") == deInits + 1);
    CHECK(Parent(a) == nullptr && Parent(c) == nullptr);
    CHECK(Child(b) == c); // child pointer kept (quirk)
    RwFrameDestroy(b); // before a/c: DeInit walks Child(b) again
    RwFrameDestroy(a);
    RwFrameDestroy(c);
    RwFrameDestroy(root);

    // DestroyHierarchy(nullptr) still returns 1.
    CHECK(RwFrameDestroyHierarchy(nullptr) == 1);
    CHECK(g_liveEntries.empty());

    // Plugin forwards.
    RwFrameSetStaticPluginsSize(13);
    CHECK(g_staticPluginsSize == 16); // rounded up to 4
    CHECK(RwFrameRegisterPlugin(8, 0x1234, nullptr, nullptr,
                                nullptr) == 0xE0);
    CHECK(g_registerSize == 8 && g_registerPluginId == 0x1234);
    CHECK(RwFrameGetPluginOffset(0x1234) == 0xD0);
    CHECK(RwFrameValidatePlugins(nullptr) == 1);

    // SetFreeListCreateParams affects next Open; Close frees.
    RwFrameSetFreeListCreateParams(64, 2);
    int destroys = Calls("freeListDestroy");
    CHECK(_rwFrameClose(g_engine, 0x300, 0) == g_engine);
    CHECK(Calls("freeListDestroy") == destroys + 1);
    CHECK(GlobalsFreeList() == nullptr);
    CHECK(_rwFrameOpen(g_engine, 0x300, 0) == g_engine);
    CHECK(g_createBlockSize == 64 && g_createPrealloc == 2);
    CHECK(_rwFrameClose(g_engine, 0x300, 0) == g_engine);
    // Close again with null free list: no destroy, still returns.
    destroys = Calls("freeListDestroy");
    CHECK(_rwFrameClose(g_engine, 0x300, 0) == g_engine);
    CHECK(Calls("freeListDestroy") == destroys);

    if (failures == 0)
        std::printf("test_rw_frame: all checks passed\n");
    return failures ? 1 : 0;
}
