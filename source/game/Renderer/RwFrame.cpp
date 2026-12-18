// RwFrame.cpp — see RwFrame.h. Bodies from the arm64
// disassembly of RWMBR/SDK/src/baframe.cpp in the locked
// target (0x26F4E8..0x270488). Status: reversed, NOT verified.

#include "RwFrame.h"

// File-static forward declarations (moved from RwFrame.h;
// definitions below in this TU).
static RwFrame* rwFrameCloneRecurse(RwFrame* frame,
                                    RwFrame* root);     // 0x26F698
static void rwSetHierarchyRoot(RwFrame* frame,
                               RwFrame* root);          // 0x26F85C
static void rwFrameDestroyRecurse(RwFrame* frame);      // 0x26FD80

#if defined(__GNUC__) && !defined(__clang__)
#define RWFRAME_NOINLINE __attribute__((noinline, noclone))
#else
#define RWFRAME_NOINLINE __attribute__((noinline))
#endif

// --- externals (not yet reversed; exact original mangling) ---
extern "C" void* RwEngineInstance; // 0x89A358

void _rwPluginRegistryInitObject(const RwPluginRegistry* registry,
                                 void* object);
void _rwPluginRegistryDeInitObject(const RwPluginRegistry* registry,
                                   void* object);
void _rwPluginRegistryCopyObject(const RwPluginRegistry* registry,
                                 void* dst, const void* src);
void _rwPluginRegistrySetStaticPluginsSize(RwPluginRegistry* registry,
                                           int32 size);
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry* registry,
                                 int32 size, uint32 pluginID,
                                 RwPluginObjectConstructor constructCB,
                                 RwPluginObjectDestructor destructCB,
                                 RwPluginObjectCopy copyCB);
int32 _rwPluginRegistryGetPluginOffset(
    const RwPluginRegistry* registry, uint32 pluginID);
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPrealloc, RwFreeList* freeList);
void RwFreeListDestroy(RwFreeList* freeList);
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* matrix,
                               const RwV3d* translation,
                               RwOpCombineType combineOp);
RwMatrixTag* RwMatrixScale(RwMatrixTag* matrix, const RwV3d* scale,
                           RwOpCombineType combineOp);
RwMatrixTag* RwMatrixTransform(RwMatrixTag* matrix,
                               const RwMatrixTag* transform,
                               RwOpCombineType combineOp);
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix, const RwV3d* axis,
                            float angle, RwOpCombineType combineOp);
RwMatrixTag* RwMatrixOrthoNormalize(RwMatrixTag* matrixOut,
                                    const RwMatrixTag* matrixIn);
void _rwFrameSyncHierarchyLTM(RwFrame* frame);

// --- module state (TERAMATI addresses/initial values) ---
namespace {
struct PluginRegistryStorage { // RwPluginRegistry, size 0x20
    int32 sizeOfStruct;
    int32 origSizeOfStruct;
    int32 maxSizeOfStruct;
    int32 staticAlloc;
    void* firstRegEntry;
    void* lastRegEntry;
};
VALIDATE_SIZE(PluginRegistryStorage, 0x20);
struct RwModuleInfo { // split into .0/.1 in the binary
    int32 globalsOffset;
    int32 numInstances;
};
struct FrameGlobals {
    RwFreeList* frameFreeList; // 0x00
};
// Mirror of the DWARF RwFrame layout, pinning the offsets the
// accessors below use (ClothesBuilder.h keeps RwFrame opaque).
struct RwFrameLayout {
    RwObject object;          // 0x00
    RwLLLink inDirtyListLink; // 0x10
    uint8 modelling[0x40];    // 0x20 (RwMatrixTag)
    uint8 ltm[0x40];          // 0x60 (RwMatrixTag)
    RwLLLink objectList;      // 0xA0 (RwLinkList)
    RwFrame* child;           // 0xB0
    RwFrame* next;            // 0xB8
    RwFrame* root;            // 0xC0
};
VALIDATE_SIZE(RwFrameLayout, 0xC8);
VALIDATE_OFFSET(RwFrameLayout, inDirtyListLink, 0x10);
VALIDATE_OFFSET(RwFrameLayout, modelling, 0x20);
VALIDATE_OFFSET(RwFrameLayout, ltm, 0x60);
VALIDATE_OFFSET(RwFrameLayout, objectList, 0xA0);
VALIDATE_OFFSET(RwFrameLayout, child, 0xB0);
VALIDATE_OFFSET(RwFrameLayout, next, 0xB8);
VALIDATE_OFFSET(RwFrameLayout, root, 0xC0);
} // namespace
// Global (unmangled) in the binary, 0x85A628: RwBinFrame.cpp
// references it as extern "C"; a TU-static definition would leave
// that reference to resolve against libGTASA.so at runtime.
extern "C" { PluginRegistryStorage frameTKList = {0xC8, 0xC8, 0, 0,
                                                nullptr, nullptr}; }
static int32 _rwFrameFreeListBlockSize = 50;
static int32 _rwFrameFreeListPreallocBlocks = 1;
alignas(8) static unsigned char frameFreeListStorage[0x38];
static RwModuleInfo frameModule;

// --- offset field access (layout in RwFrame.h) ---
template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
static const T& At(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

static RwPluginRegistry* FrameRegistry() {
    return reinterpret_cast<RwPluginRegistry*>(&frameTKList);
}
static char* Engine() {
    return static_cast<char*>(RwEngineInstance);
}
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(Engine() + offset);
}
using FreeListAllocFn = void* (*)(RwFreeList* freeList);
using FreeListFreeFn = void (*)(RwFreeList* freeList, void* entry);
static FrameGlobals* ModuleGlobals() {
    return reinterpret_cast<FrameGlobals*>(Engine() +
                                           frameModule.globalsOffset);
}
static RwLLLink& DirtyListLink() { // engine + 0x168
    return *reinterpret_cast<RwLLLink*>(Engine() + 0x168);
}

static uint8& PrivateFlags(RwFrame* f) { return At<uint8>(f, 0x3); }
static RwFrame*& Parent(RwFrame* f) { return At<RwFrame*>(f, 0x8); }
static RwLLLink& InDirtyListLink(RwFrame* f) {
    return At<RwLLLink>(f, 0x10);
}
static RwMatrixTag* Modelling(RwFrame* f) {
    return reinterpret_cast<RwMatrixTag*>(static_cast<char*>(
        static_cast<void*>(f)) + 0x20);
}
static RwMatrixTag* Ltm(RwFrame* f) {
    return reinterpret_cast<RwMatrixTag*>(static_cast<char*>(
        static_cast<void*>(f)) + 0x60);
}
static RwLLLink& ObjectList(RwFrame* f) { return At<RwLLLink>(f, 0xA0); }
static RwFrame*& Child(RwFrame* f) { return At<RwFrame*>(f, 0xB0); }
static RwFrame*& Next(RwFrame* f) { return At<RwFrame*>(f, 0xB8); }
static RwFrame*& Root(RwFrame* f) { return At<RwFrame*>(f, 0xC0); }

// RwMatrixTag identity. Only the words the original writes are
// touched; the pad words (+0x1C/+0x2C/+0x3C) keep their old
// value (TERAMATI quirk). flagsWord is assigned, or ORed when
// orFlags (RwFrameSetIdentity).
static void MatrixSetIdentity(RwMatrixTag* matrix, bool orFlags) {
    float* m = reinterpret_cast<float*>(matrix);
    int32& flags = At<int32>(matrix, 0xC);
    m[0] = 1.0f;  // right.x
    m[1] = 0.0f;  // right.y
    m[2] = 0.0f;  // right.z
    flags = orFlags ? (flags | 0x20003) : 0x20003;
    m[4] = 0.0f;  // up.x
    m[5] = 1.0f;  // up.y
    m[6] = 0.0f;  // up.z
    m[8] = 0.0f;  // at.x
    m[9] = 0.0f;  // at.y
    m[10] = 1.0f; // at.z
    m[12] = 0.0f; // pos.x
    m[13] = 0.0f; // pos.y
    m[14] = 0.0f; // pos.z
}

// Inlined RwFrameUpdateObjects body (mark dirty).
static RwFrame* MarkDirty(RwFrame* frame) {
    RwFrame* root = Root(frame);
    if (!(PrivateFlags(root) & 0x3)) {
        RwLLLink& link = InDirtyListLink(root);
        RwLLLink& head = DirtyListLink();
        link.next = head.next;
        link.prev = &head;
        head.next->prev = &link;
        head.next = &link;
    }
    PrivateFlags(root) |= 0x3;
    PrivateFlags(frame) |= 0xC;
    return frame;
}

// Unlink from the dirty list if linked; own link and flags are
// left as-is (TERAMATI).
static void UnlinkDirty(RwFrame* frame) {
    if (PrivateFlags(frame) & 0x3) {
        RwLLLink& link = InDirtyListLink(frame);
        link.next->prev = link.prev;
        link.prev->next = link.next;
    }
}

// Inlined remove-from-parent (assumes a parent exists).
static void RemoveFromParent(RwFrame* frame) {
    RwFrame** slot = &Child(Parent(frame));
    while (*slot != frame)
        slot = &Next(*slot);
    *slot = Next(frame);
    Parent(frame) = nullptr;
    Next(frame) = nullptr;
    rwSetHierarchyRoot(frame, frame);
    MarkDirty(frame);
}

// Shared _rwFrameInit body (also inlined in RwFrameCreate).
static void FrameInitFields(RwFrame* frame) {
    At<uint32>(frame, 0x0) = 0; // object type/subType/flags/privateFlags
    Parent(frame) = nullptr;
    MatrixSetIdentity(Modelling(frame), false);
    MatrixSetIdentity(Ltm(frame), false);
    RwLLLink& objects = ObjectList(frame);
    objects.next = &objects;
    objects.prev = &objects;
    Child(frame) = nullptr;
    Next(frame) = nullptr;
    Root(frame) = frame;
    _rwPluginRegistryInitObject(FrameRegistry(), frame);
}

void RwFrameSetFreeListCreateParams(int32 blockSize,
                                    int32 numBlocksToPrealloc) {
    _rwFrameFreeListBlockSize = blockSize;
    _rwFrameFreeListPreallocBlocks = numBlocksToPrealloc;
}

void* _rwFrameOpen(void* instance, int32 offset, int32 /*size*/) {
    frameModule.globalsOffset = offset;
    ModuleGlobals()->frameFreeList =
        RwFreeListCreateAndPreallocateSpace(
            frameTKList.sizeOfStruct, _rwFrameFreeListBlockSize, 4,
            _rwFrameFreeListPreallocBlocks,
            reinterpret_cast<RwFreeList*>(frameFreeListStorage));
    if (!ModuleGlobals()->frameFreeList)
        return nullptr;
    RwLLLink& dirty = DirtyListLink();
    dirty.next = &dirty;
    dirty.prev = &dirty;
    frameModule.numInstances++;
    return instance;
}

void* _rwFrameClose(void* instance, int32 /*offset*/,
                    int32 /*size*/) {
    if (ModuleGlobals()->frameFreeList) {
        RwFreeListDestroy(ModuleGlobals()->frameFreeList);
        ModuleGlobals()->frameFreeList = nullptr;
    }
    frameModule.numInstances--;
    return instance;
}

RwFrame* _rwFrameCloneAndLinkClones(RwFrame* frame) {
    RwFrame* clone = rwFrameCloneRecurse(frame, nullptr);
    if (clone) {
        PrivateFlags(clone) &= static_cast<uint8>(~0x3);
        MarkDirty(clone);
    }
    return clone;
}

static RWFRAME_NOINLINE RwFrame* rwFrameCloneRecurse(RwFrame* frame,
                                                     RwFrame* root) {
    RwFrame* clone = static_cast<RwFrame*>(
        EngineFn<FreeListAllocFn>(0x268)(
            ModuleGlobals()->frameFreeList));
    if (!clone)
        return nullptr;
    if (!root)
        root = clone;
    // Object header bytes only; pad, inDirtyListLink and ltm
    // keep their freelist contents (TERAMATI quirk).
    At<uint8>(clone, 0x0) = At<uint8>(frame, 0x0);
    At<uint8>(clone, 0x1) = At<uint8>(frame, 0x1);
    At<uint8>(clone, 0x2) = At<uint8>(frame, 0x2);
    PrivateFlags(clone) = PrivateFlags(frame);
    Parent(clone) = nullptr;
    for (int32 i = 0; i < 0x40; i += 8) // modelling only
        At<uint64>(clone, 0x20 + i) = At<uint64>(frame, 0x20 + i);
    RwLLLink& objects = ObjectList(clone);
    objects.next = &objects;
    objects.prev = &objects;
    Child(clone) = nullptr;
    Next(clone) = nullptr;
    Root(clone) = root;
    Root(frame) = clone; // temporary link, purged by the caller
    for (RwFrame* child = Child(frame); child; child = Next(child)) {
        RwFrame* childClone = rwFrameCloneRecurse(child, root);
        if (!childClone) {
            rwFrameDestroyRecurse(clone);
            return nullptr;
        }
        Next(childClone) = Child(clone);
        Child(clone) = childClone;
        Parent(childClone) = clone;
    }
    _rwPluginRegistryInitObject(FrameRegistry(), clone);
    _rwPluginRegistryCopyObject(FrameRegistry(), clone, frame);
    return clone;
}

RwFrame* RwFrameUpdateObjects(RwFrame* frame) {
    return MarkDirty(frame);
}

RwFrame* _rwFramePurgeClone(RwFrame* frame) {
    RwFrame* parent = Parent(frame);
    rwSetHierarchyRoot(frame, parent ? Root(parent) : frame);
    return frame;
}

static RWFRAME_NOINLINE void rwSetHierarchyRoot(RwFrame* frame,
                                                RwFrame* root) {
    Root(frame) = root;
    for (RwFrame* child = Child(frame); child; child = Next(child))
        rwSetHierarchyRoot(child, root);
}

RwFrame* RwFrameCloneHierarchy(RwFrame* frame) {
    RwFrame* clone = rwFrameCloneRecurse(frame, nullptr);
    if (clone) {
        PrivateFlags(clone) &= static_cast<uint8>(~0x3);
        MarkDirty(clone);
    }
    _rwFramePurgeClone(frame);
    return clone;
}

int32 RwFrameDirty(const RwFrame* frame) {
    return At<uint8>(At<RwFrame*>(frame, 0xC0), 0x3) & 0x3;
}

RwFrame* _rwFrameInit(RwFrame* frame) {
    FrameInitFields(frame);
    return frame;
}

RwFrame* RwFrameCreate() {
    RwFrame* frame = static_cast<RwFrame*>(
        EngineFn<FreeListAllocFn>(0x268)(
            ModuleGlobals()->frameFreeList));
    if (frame)
        FrameInitFields(frame);
    return frame;
}

RwBool RwFrameInit(RwFrame* frame) {
    FrameInitFields(frame);
    PrivateFlags(frame) |= 0x10;
    return 1;
}

void _rwFrameDeInit(RwFrame* frame) {
    _rwPluginRegistryDeInitObject(FrameRegistry(), frame);
    if (Parent(frame))
        RemoveFromParent(frame);
    UnlinkDirty(frame);
    for (RwFrame* child = Child(frame); child; child = Next(child))
        Parent(child) = nullptr;
}

RwFrame* RwFrameRemoveChild(RwFrame* child) {
    RemoveFromParent(child);
    return child;
}

RwBool RwFrameDestroy(RwFrame* frame) {
    _rwFrameDeInit(frame);
    EngineFn<FreeListFreeFn>(0x270)(ModuleGlobals()->frameFreeList,
                                    frame);
    return 1;
}

RwBool RwFrameDeInit(RwFrame* frame) {
    _rwFrameDeInit(frame);
    return 1;
}

RwBool RwFrameDestroyHierarchy(RwFrame* frame) {
    rwFrameDestroyRecurse(frame);
    return 1;
}

static RWFRAME_NOINLINE void rwFrameDestroyRecurse(RwFrame* frame) {
    if (!frame)
        return;
    for (RwFrame* child = Child(frame); child;) {
        RwFrame* next = Next(child);
        rwFrameDestroyRecurse(child);
        child = next;
    }
    _rwPluginRegistryDeInitObject(FrameRegistry(), frame);
    UnlinkDirty(frame);
    EngineFn<FreeListFreeFn>(0x270)(ModuleGlobals()->frameFreeList,
                                    frame);
}

RwMatrixTag* RwFrameGetLTM(RwFrame* frame) {
    RwFrame* root = Root(frame);
    if (PrivateFlags(root) & 0x1)
        _rwFrameSyncHierarchyLTM(root);
    return Ltm(frame);
}

RwFrame* RwFrameGetRoot(const RwFrame* frame) {
    return At<RwFrame*>(frame, 0xC0);
}

RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child) {
    if (Parent(child))
        RemoveFromParent(child);
    Next(child) = Child(parent);
    Child(parent) = child;
    Parent(child) = parent;
    rwSetHierarchyRoot(child, Root(parent));
    if (PrivateFlags(child) & 0x3) {
        UnlinkDirty(child);
        PrivateFlags(child) &= static_cast<uint8>(~0x3);
    }
    MarkDirty(child);
    return parent;
}

RwFrame* RwFrameForAllChildren(RwFrame* frame,
                               RwFrameCallBack callBack, void* data) {
    for (RwFrame* child = Child(frame); child;) {
        RwFrame* next = Next(child);
        if (!callBack(child, data))
            break;
        child = next;
    }
    return frame;
}

int32 RwFrameCount(RwFrame* frame) {
    int32 count = 1;
    for (RwFrame* child = Child(frame); child; child = Next(child))
        count += RwFrameCount(child);
    return count;
}

RwFrame* RwFrameTranslate(RwFrame* frame, const RwV3d* translation,
                          RwOpCombineType combineOp) {
    RwMatrixTranslate(Modelling(frame), translation, combineOp);
    return MarkDirty(frame);
}

RwFrame* RwFrameScale(RwFrame* frame, const RwV3d* scale,
                      RwOpCombineType combineOp) {
    RwMatrixScale(Modelling(frame), scale, combineOp);
    return MarkDirty(frame);
}

RwFrame* RwFrameTransform(RwFrame* frame,
                          const RwMatrixTag* transform,
                          RwOpCombineType combineOp) {
    RwMatrixTransform(Modelling(frame), transform, combineOp);
    return MarkDirty(frame);
}

RwFrame* RwFrameRotate(RwFrame* frame, const RwV3d* axis, float angle,
                       RwOpCombineType combineOp) {
    RwMatrixRotate(Modelling(frame), axis, angle, combineOp);
    return MarkDirty(frame);
}

RwFrame* RwFrameSetIdentity(RwFrame* frame) {
    MatrixSetIdentity(Modelling(frame), true);
    return MarkDirty(frame);
}

RwFrame* RwFrameOrthoNormalize(RwFrame* frame) {
    RwMatrixTag* modelling = Modelling(frame);
    RwMatrixOrthoNormalize(modelling, modelling);
    return MarkDirty(frame);
}

RwFrame* RwFrameForAllObjects(RwFrame* frame,
                              RwObjectCallBack callBack, void* data) {
    RwLLLink* head = &ObjectList(frame);
    for (RwLLLink* node = head->next; node != head;) {
        RwLLLink* next = node->next;
        // Node is RwObjectHasFrame::lFrame at +0x10.
        RwObject* object = reinterpret_cast<RwObject*>(
            reinterpret_cast<char*>(node) - 0x10);
        if (!callBack(object, data))
            break;
        node = next;
    }
    return frame;
}

void RwFrameSetStaticPluginsSize(int32 size) {
    _rwPluginRegistrySetStaticPluginsSize(FrameRegistry(),
                                          (size + 3) & ~3);
}

int32 RwFrameRegisterPlugin(int32 size, uint32 pluginID,
                            RwPluginObjectConstructor constructCB,
                            RwPluginObjectDestructor destructCB,
                            RwPluginObjectCopy copyCB) {
    return _rwPluginRegistryAddPlugin(FrameRegistry(), size, pluginID,
                                      constructCB, destructCB, copyCB);
}

int32 RwFrameGetPluginOffset(uint32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(FrameRegistry(), pluginID);
}

RwBool RwFrameValidatePlugins(const RwFrame* /*frame*/) {
    return 1;
}
