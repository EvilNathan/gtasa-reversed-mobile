// RpHAnim — see RpHAnim.h. Reimplemented from the arm64
// disassembly of the locked target at 0x254B18..0x256440
// (RWMBR/SDK/plugin/hanim/rphanim.cpp, 27 ledger symbols).
// Status: reversed, NOT yet verified on device.
//
// Engine function pointers (TERAMATI offsets into the block
// pointed to by RwEngineInstance): +0x168 dirty-list head,
// +0x248 alloc, +0x250 free, +0x268 freeListAlloc,
// +0x270 freeListFree. No allocation result is null-checked
// before use except in HAnimOpen (and there the interpolation
// scheme is registered even when the free list fails) and
// HAnimRead (which zeroes the hierarchy before checking it);
// both quirks are preserved by construction.

#include "RpHAnim.h"

#include <cstring>
#include <vector>

// Not-yet-reversed RenderWare externals (TERAMATI calls;
// unmapped/wrapper-known in the ledger), plus the keyframe
// callbacks from the neighbouring TU of the same plugin.
using RwPluginObjectConstructor = void* (*)(void*, int32, int32);
using RwPluginObjectDestructor = void* (*)(void*, int32, int32);
using RwPluginObjectCopy = void* (*)(void*, const void*, int32, int32);
using RwPluginStreamRead = RwStream* (*)(RwStream*, int32, void*,
                                         int32, int32);
using RwPluginStreamWrite = RwStream* (*)(RwStream*, int32,
                                          const void*, int32, int32);
using RwPluginStreamSize = int32 (*)(const void*, int32, int32);
using RwFrameCallBack = RwFrame* (*)(RwFrame*, void*);

int32 RwEngineRegisterPlugin(int32 size, uint32 pluginID,
                             RwPluginObjectConstructor openCB,
                             RwPluginObjectDestructor closeCB);
int32 RwFrameRegisterPlugin(int32 size, uint32 pluginID,
                            RwPluginObjectConstructor constructCB,
                            RwPluginObjectDestructor destructCB,
                            RwPluginObjectCopy copyCB);
int32 RwFrameRegisterPluginStream(uint32 pluginID,
                                  RwPluginStreamRead readCB,
                                  RwPluginStreamWrite writeCB,
                                  RwPluginStreamSize sizeCB);
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                                int32 entriesPerBlock,
                                                int32 alignment,
                                                int32 preallocBlocks,
                                                RwFreeList* storage);
RwBool RwFreeListDestroy(RwFreeList* freeList);
RwStream* RwStreamReadInt32(RwStream* stream, int32* data,
                            uint32 length);
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* data,
                             uint32 length);
RwFrame* RwFrameUpdateObjects(RwFrame* frame);
RwFrame* RwFrameForAllChildren(RwFrame* frame, RwFrameCallBack callBack,
                               void* data);
int32 RwFrameDirty(const RwFrame* frame);
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* out, const RwMatrixTag* a,
                              const RwMatrixTag* b);
void RpHAnimKeyFrameApply(void* matrix, void* keyFrame);
void RpHAnimKeyFrameBlend(void* out, void* in1, void* in2, float alpha);
void RpHAnimKeyFrameInterpolate(void* out, void* in1, void* in2,
                                float time, void* customData);
void RpHAnimKeyFrameAdd(void* out, void* in1, void* in2);
void RpHAnimKeyFrameMulRecip(void* out, void* in);
void* RpHAnimKeyFrameStreamRead(RwStream* stream,
                                RtAnimAnimation* animation);
void* RpHAnimKeyFrameStreamWrite(const RtAnimAnimation* animation,
                                 RwStream* stream);
int32 RpHAnimKeyFrameStreamGetSize(const RtAnimAnimation* animation);

extern "C" void* RwEngineInstance; // 0x89A358

RpHAnimGlobals RpHAnimAtomicGlobals; // 0x8944B0
alignas(8) static uint8 hierarchyFreeListSpace[0x38]
    asm("_ZL25_rpHAnimHierarchyFreeList"); // 0x8944C0
static int32 _rpHAnimHierarchyFreeListBlockSize
    asm("_ZL34_rpHAnimHierarchyFreeListBlockSize") = 128; // 0x8521D4
static int32 _rpHAnimHierarchyFreeListPreallocBlocks
    asm("_ZL39_rpHAnimHierarchyFreeListPreallocBlocks") = 1; // 0x8521D8

namespace {

template <typename T>
T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& At(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Frame plugin slot (TERAMATI layout).
struct FrameSlot {
    int32 id;                    // 0x00
    uint32 pad0;                 // 0x04
    RpHAnimHierarchy* hierarchy; // 0x08
};
FrameSlot& Slot(void* frame) {
    return At<FrameSlot>(frame, RpHAnimAtomicGlobals.offset);
}

// RwFrame fields by offset (see header).
uint8& PrivateFlags(RwFrame* frame) { return At<uint8>(frame, 0x3); }
RwFrame* Parent(RwFrame* frame) { return At<RwFrame*>(frame, 0x8); }
RwMatrixTag& Ltm(RwFrame* frame) {
    return At<RwMatrixTag>(frame, 0x60);
}
RwFrame* Root(RwFrame* frame) { return At<RwFrame*>(frame, 0xC0); }

void* EngineAlloc(int64 size) {
    using Fn = void* (*)(int64);
    return At<Fn>(RwEngineInstance, 0x248)(size);
}
void EngineFree(void* ptr) {
    using Fn = void (*)(void*);
    At<Fn>(RwEngineInstance, 0x250)(ptr);
}
RpHAnimHierarchy* FreeListAlloc() {
    using Fn = RpHAnimHierarchy* (*)(RwFreeList*);
    return At<Fn>(RwEngineInstance, 0x268)(
        RpHAnimAtomicGlobals.hierarchyFreeList);
}
void FreeListFree(RpHAnimHierarchy* hierarchy) {
    using Fn = void (*)(RwFreeList*, RpHAnimHierarchy*);
    At<Fn>(RwEngineInstance, 0x270)(
        RpHAnimAtomicGlobals.hierarchyFreeList, hierarchy);
}

// Shared allocation tail of Create / CreateFromHierarchy /
// HAnimCopy (TERAMATI): interpolator, flags/numNodes,
// parentFrame = null, matrix array (unless NOMATRICES),
// node info array, parentHierarchy = self. rootParentOffset
// is left untouched (free-list garbage; quirk).
RpHAnimHierarchy* AllocHierarchy(int32 numNodes, int32 flags,
                                 int32 maxInterpKeyFrameSize) {
    RpHAnimHierarchy* hierarchy = FreeListAlloc();
    hierarchy->currentAnim =
        RtAnimInterpolatorCreate(numNodes, maxInterpKeyFrameSize);
    hierarchy->flags = flags;
    hierarchy->numNodes = numNodes;
    hierarchy->parentFrame = nullptr;
    if (flags & rpHANIMHIERARCHY_NOMATRICES) {
        hierarchy->pMatrixArray = nullptr;
        hierarchy->pMatrixArrayUnaligned = nullptr;
    } else {
        void* raw = EngineAlloc(static_cast<int64>(numNodes) * 0x40 +
                                0xF);
        hierarchy->pMatrixArrayUnaligned = raw;
        hierarchy->pMatrixArray = reinterpret_cast<RwMatrixTag*>(
            (reinterpret_cast<uintptr_t>(raw) + 0xF) &
            ~static_cast<uintptr_t>(0xF));
    }
    hierarchy->pNodeInfo = static_cast<RpHAnimNodeInfo*>(
        EngineAlloc(static_cast<int64>(numNodes) * 0x18));
    hierarchy->parentHierarchy = hierarchy;
    return hierarchy;
}

// Shared free tail of Destroy / HAnimDestructor (TERAMATI).
// The caller decides whether a sub-hierarchy reaches here.
void FreeHierarchy(RpHAnimHierarchy* hierarchy) {
    RwFrame* parentFrame = hierarchy->parentFrame;
    if (!(hierarchy->flags & rpHANIMHIERARCHY_SUBHIERARCHY)) {
        if (!(hierarchy->flags & rpHANIMHIERARCHY_NOMATRICES))
            EngineFree(hierarchy->pMatrixArrayUnaligned);
        EngineFree(hierarchy->pNodeInfo);
    }
    RtAnimInterpolatorDestroy(hierarchy->currentAnim);
    FreeListFree(hierarchy);
    if (parentFrame)
        Slot(parentFrame).hierarchy = nullptr;
}

void CopyNodeInfo(RpHAnimHierarchy* dst, const RpHAnimHierarchy* src) {
    for (int32 i = 0; i < dst->numNodes; i++) {
        dst->pNodeInfo[i].pFrame = nullptr;
        dst->pNodeInfo[i].flags = src->pNodeInfo[i].flags;
        dst->pNodeInfo[i].nodeIndex = src->pNodeInfo[i].nodeIndex;
        dst->pNodeInfo[i].nodeID = src->pNodeInfo[i].nodeID;
    }
}

} // namespace

void RpHAnimHierarchySetFreeListCreateParams(int32 blockSize,
                                             int32 preallocBlocks) {
    _rpHAnimHierarchyFreeListBlockSize = blockSize;
    _rpHAnimHierarchyFreeListPreallocBlocks = preallocBlocks;
}

static void* HAnimOpen(void* instance, int32, int32) {
    RwFreeList* freeList = RwFreeListCreateAndPreallocateSpace(
        0x40, _rpHAnimHierarchyFreeListBlockSize, 4,
        _rpHAnimHierarchyFreeListPreallocBlocks,
        reinterpret_cast<RwFreeList*>(hierarchyFreeListSpace));
    RpHAnimAtomicGlobals.hierarchyFreeList = freeList;
    RtAnimInterpolatorInfo info{};
    info.typeID = 1;
    info.interpKeyFrameSize = 0x30;
    info.animKeyFrameSize = 0x30;
    info.keyFrameApplyCB = RpHAnimKeyFrameApply;
    info.keyFrameBlendCB = RpHAnimKeyFrameBlend;
    info.keyFrameInterpolateCB = RpHAnimKeyFrameInterpolate;
    info.keyFrameAddCB = RpHAnimKeyFrameAdd;
    info.keyFrameMulRecipCB = RpHAnimKeyFrameMulRecip;
    info.keyFrameStreamReadCB =
        reinterpret_cast<RtAnimKeyFrameStreamReadCallBack>(
            RpHAnimKeyFrameStreamRead);
    info.keyFrameStreamWriteCB =
        reinterpret_cast<RtAnimKeyFrameStreamWriteCallBack>(
            RpHAnimKeyFrameStreamWrite);
    info.keyFrameStreamGetSizeCB = RpHAnimKeyFrameStreamGetSize;
    info.customDataSize = 0;
    RtAnimRegisterInterpolationScheme(&info);
    return freeList ? instance : nullptr;
}

static void* HAnimClose(void* instance, int32, int32) {
    if (RpHAnimAtomicGlobals.hierarchyFreeList) {
        RwFreeListDestroy(RpHAnimAtomicGlobals.hierarchyFreeList);
        RpHAnimAtomicGlobals.hierarchyFreeList = nullptr;
    }
    return instance;
}

static void* HAnimConstructor(void* object, int32, int32) {
    Slot(object).hierarchy = nullptr;
    Slot(object).id = -1;
    return object;
}

static void* HAnimDestructor(void* object, int32, int32) {
    RpHAnimHierarchy* hierarchy = Slot(object).hierarchy;
    if (hierarchy) {
        for (int32 i = 0; i < hierarchy->numNodes; i++)
            hierarchy->pNodeInfo[i].pFrame = nullptr;
        // Only the owning frame frees the hierarchy; any other
        // frame just drops its slot (quirk, TERAMATI).
        if (hierarchy->parentFrame == object)
            FreeHierarchy(hierarchy);
        Slot(object).hierarchy = nullptr;
    }
    Slot(object).id = -1;
    return object;
}

static void* HAnimCopy(void* dst, const void* src, int32, int32) {
    Slot(dst).id = Slot(const_cast<void*>(src)).id;
    RpHAnimHierarchy* srcHierarchy =
        Slot(const_cast<void*>(src)).hierarchy;
    // Null / sub-hierarchy: the destination slot is left
    // untouched (quirk, TERAMATI).
    if (srcHierarchy &&
        !(srcHierarchy->flags & rpHANIMHIERARCHY_SUBHIERARCHY)) {
        RpHAnimHierarchy* hierarchy = AllocHierarchy(
            srcHierarchy->numNodes, srcHierarchy->flags,
            At<int32>(srcHierarchy->currentAnim, 0x40));
        CopyNodeInfo(hierarchy, srcHierarchy);
        Slot(dst).hierarchy = hierarchy;
        hierarchy->parentFrame = static_cast<RwFrame*>(dst);
    }
    return dst;
}

static RwStream* HAnimRead(RwStream* stream, int32, void* object,
                           int32, int32) {
    int32 version;
    if (!RwStreamReadInt32(stream, &version, 4) || version != 0x100)
        return nullptr;
    if (!RwStreamReadInt32(stream, &Slot(object).id, 4))
        return nullptr;
    int32 numNodes;
    if (!RwStreamReadInt32(stream, &numNodes, 4))
        return nullptr;
    if (numNodes < 1)
        return stream; // no hierarchy created (quirk)
    int32 flags, maxInterpKeyFrameSize;
    if (!RwStreamReadInt32(stream, &flags, 4))
        return nullptr;
    if (!RwStreamReadInt32(stream, &maxInterpKeyFrameSize, 4))
        return nullptr;
    maxInterpKeyFrameSize += 8; // asymmetry vs HAnimWrite
    RpHAnimHierarchy* hierarchy = FreeListAlloc();
    std::memset(hierarchy, 0, sizeof(*hierarchy)); // before check
    if (!hierarchy)
        return nullptr;
    hierarchy->currentAnim =
        RtAnimInterpolatorCreate(numNodes, maxInterpKeyFrameSize);
    hierarchy->parentFrame = static_cast<RwFrame*>(object);
    hierarchy->parentHierarchy = hierarchy;
    hierarchy->flags = flags;
    hierarchy->numNodes = numNodes;
    if (flags & rpHANIMHIERARCHY_NOMATRICES) {
        hierarchy->pMatrixArray = nullptr;
        hierarchy->pMatrixArrayUnaligned = nullptr;
    } else {
        void* raw = EngineAlloc(static_cast<int64>(numNodes) * 0x40 +
                                0xF);
        std::memset(raw, 0,
                    static_cast<size_t>(numNodes) * 0x40 + 0xF);
        hierarchy->pMatrixArrayUnaligned = raw;
        hierarchy->pMatrixArray = reinterpret_cast<RwMatrixTag*>(
            (reinterpret_cast<uintptr_t>(raw) + 0xF) &
            ~static_cast<uintptr_t>(0xF));
    }
    hierarchy->pNodeInfo = static_cast<RpHAnimNodeInfo*>(
        EngineAlloc(static_cast<int64>(numNodes) * 0x18));
    std::memset(hierarchy->pNodeInfo, 0,
                static_cast<size_t>(numNodes) * 0x18);
    for (int32 i = 0; i < numNodes; i++) {
        RpHAnimNodeInfo& node = hierarchy->pNodeInfo[i];
        if (!RwStreamReadInt32(stream, &node.nodeID, 4) ||
            !RwStreamReadInt32(stream, &node.nodeIndex, 4) ||
            !RwStreamReadInt32(stream, &node.flags, 4))
            return nullptr; // hierarchy leaks (quirk)
        node.pFrame = nullptr;
    }
    Slot(object).hierarchy = hierarchy;
    return stream;
}

static RwStream* HAnimWrite(RwStream* stream, int32, const void* object,
                            int32, int32) {
    int32 version = 0x100;
    if (!RwStreamWriteInt32(stream, &version, 4))
        return nullptr;
    const FrameSlot& slot = Slot(const_cast<void*>(object));
    if (!RwStreamWriteInt32(stream, &slot.id, 4))
        return nullptr;
    RpHAnimHierarchy* hierarchy = slot.hierarchy;
    if (!hierarchy ||
        (hierarchy->flags & rpHANIMHIERARCHY_SUBHIERARCHY)) {
        int32 zero = 0;
        return RwStreamWriteInt32(stream, &zero, 4) ? stream : nullptr;
    }
    if (!RwStreamWriteInt32(stream, &hierarchy->numNodes, 4) ||
        !RwStreamWriteInt32(stream, &hierarchy->flags, 4) ||
        !RwStreamWriteInt32(
            stream, &At<int32>(hierarchy->currentAnim, 0x40), 4))
        return nullptr;
    for (int32 i = 0; i < hierarchy->numNodes; i++) {
        const RpHAnimNodeInfo& node = hierarchy->pNodeInfo[i];
        if (!RwStreamWriteInt32(stream, &node.nodeID, 4) ||
            !RwStreamWriteInt32(stream, &node.nodeIndex, 4) ||
            !RwStreamWriteInt32(stream, &node.flags, 4))
            return nullptr;
    }
    return stream;
}

static int32 HAnimSize(const void* object, int32, int32) {
    const FrameSlot& slot = Slot(const_cast<void*>(object));
    int32 size = slot.id == -1 ? 0 : 0xC;
    RpHAnimHierarchy* hierarchy = slot.hierarchy;
    if (hierarchy &&
        !(hierarchy->flags & rpHANIMHIERARCHY_SUBHIERARCHY))
        size = hierarchy->numNodes * 0xC + 0x14;
    return size;
}

RwBool RpHAnimPluginAttach() {
    if (RwEngineRegisterPlugin(0, 0x11E, HAnimOpen, HAnimClose) < 0)
        return 0;
    int32 offset = RwFrameRegisterPlugin(0x10, 0x11E, HAnimConstructor,
                                         HAnimDestructor, HAnimCopy);
    RpHAnimAtomicGlobals.offset = offset;
    int32 stream = RwFrameRegisterPluginStream(0x11E, HAnimRead,
                                               HAnimWrite, HAnimSize);
    return (static_cast<uint32>(offset | stream) >> 31) ^ 1;
}

RpHAnimHierarchy* RpHAnimHierarchyCreate(
    int32 numNodes, uint32* nodeFlags, int32* nodeIDs,
    RpHAnimHierarchyFlag flags, int32 maxInterpKeyFrameSize) {
    RpHAnimHierarchy* hierarchy =
        AllocHierarchy(numNodes, flags, maxInterpKeyFrameSize);
    for (int32 i = 0; i < numNodes; i++) {
        RpHAnimNodeInfo& node = hierarchy->pNodeInfo[i];
        node.pFrame = nullptr;
        if (nodeIDs)
            node.nodeID = nodeIDs[i];
        node.nodeIndex = i;
        if (nodeFlags)
            node.flags = static_cast<int32>(nodeFlags[i]);
        // nodeID / flags stay free-list garbage when the
        // matching array is null (quirk, TERAMATI).
    }
    return hierarchy;
}

RwBool RpHAnimHierarchyDestroy(RpHAnimHierarchy* hierarchy) {
    FreeHierarchy(hierarchy);
    return 0;
}

RpHAnimHierarchy* RpHAnimHierarchyCreateSubHierarchy(
    RpHAnimHierarchy* hierarchy, int32 startNode,
    RpHAnimHierarchyFlag flags, int32 maxInterpKeyFrameSize) {
    // Subtree size from the push/pop node flags (TERAMATI
    // walk; reads past the array on malformed flags).
    int32 numNodes = 1;
    int32 startFlags = hierarchy->pNodeInfo[startNode].flags;
    if (!(startFlags & 1)) {
        int32 depth = 1;
        const RpHAnimNodeInfo* node =
            &hierarchy->pNodeInfo[startNode + 1];
        do {
            numNodes++;
            int32 nodeFlags = node->flags;
            node++;
            depth += ((nodeFlags >> 1) & 1) - (nodeFlags & 1);
        } while (depth != 0);
    }
    RpHAnimHierarchy* sub = FreeListAlloc();
    sub->flags = flags | rpHANIMHIERARCHY_SUBHIERARCHY;
    sub->numNodes = numNodes;
    sub->currentAnim = RtAnimInterpolatorCreateSubInterpolator(
        hierarchy->currentAnim, startNode, numNodes,
        maxInterpKeyFrameSize);
    // Parent node index of startNode via the same push/pop
    // flags over the preceding nodes; -1 when none.
    int32 rootParentOffset = -1;
    if (startNode > 0) {
        std::vector<int32> stack;
        for (int32 i = 0; i < startNode; i++) {
            int32 nodeFlags = hierarchy->pNodeInfo[i].flags;
            if (nodeFlags & 2)
                stack.push_back(rootParentOffset);
            if (nodeFlags & 1) {
                rootParentOffset = stack.back();
                stack.pop_back();
            } else {
                rootParentOffset = i;
            }
        }
    }
    sub->rootParentOffset = rootParentOffset;
    sub->parentFrame = hierarchy->pNodeInfo[startNode].pFrame;
    sub->pMatrixArray = hierarchy->pMatrixArray + startNode;
    sub->pMatrixArrayUnaligned = nullptr;
    sub->parentHierarchy = hierarchy;
    sub->pNodeInfo = hierarchy->pNodeInfo + startNode;
    return sub;
}

RpHAnimHierarchy* RpHAnimHierarchyCreateFromHierarchy(
    RpHAnimHierarchy* hierarchy, RpHAnimHierarchyFlag flags,
    int32 maxInterpKeyFrameSize) {
    RpHAnimHierarchy* copy = AllocHierarchy(hierarchy->numNodes, flags,
                                            maxInterpKeyFrameSize);
    CopyNodeInfo(copy, hierarchy);
    return copy;
}

static RwFrame* HAnimFramesLinkToHierarchy(RwFrame* frame, void* data) {
    auto* hierarchy = static_cast<RpHAnimHierarchy*>(data);
    for (int32 i = 0; i < hierarchy->numNodes; i++) {
        if (Slot(frame).id == hierarchy->pNodeInfo[i].nodeID)
            hierarchy->pNodeInfo[i].pFrame = frame;
    }
    RwFrameUpdateObjects(frame);
    RwFrameForAllChildren(frame, HAnimFramesLinkToHierarchy, hierarchy);
    return frame;
}

RpHAnimHierarchy* RpHAnimHierarchyAttach(RpHAnimHierarchy* hierarchy) {
    RwFrame* parentFrame = hierarchy->parentFrame;
    for (int32 i = 0; i < hierarchy->numNodes; i++) {
        if (Slot(parentFrame).id == hierarchy->pNodeInfo[i].nodeID)
            hierarchy->pNodeInfo[i].pFrame = parentFrame;
    }
    RwFrameUpdateObjects(parentFrame);
    RwFrameForAllChildren(parentFrame, HAnimFramesLinkToHierarchy,
                          hierarchy);
    return hierarchy;
}

void RpHAnimHierarchyDetach(RpHAnimHierarchy* hierarchy) {
    for (int32 i = 0; i < hierarchy->numNodes; i++)
        hierarchy->pNodeInfo[i].pFrame = nullptr;
}

namespace {
// Stack block passed to HAnimFrameLinkToHierarchy (TERAMATI).
struct FrameLinkData {
    RpHAnimHierarchy* hierarchy;
    int32 nodeID;
};
} // namespace

static RwFrame* HAnimFrameLinkToHierarchy(RwFrame* frame, void* data) {
    auto* link = static_cast<FrameLinkData*>(data);
    if (Slot(frame).id == link->nodeID) {
        RpHAnimHierarchy* hierarchy = link->hierarchy;
        for (int32 i = 0; i < hierarchy->numNodes; i++) {
            if (hierarchy->pNodeInfo[i].nodeID == link->nodeID)
                hierarchy->pNodeInfo[i].pFrame = frame;
        }
    }
    RwFrameUpdateObjects(frame);
    RwFrameForAllChildren(frame, HAnimFrameLinkToHierarchy, link);
    return frame;
}

RpHAnimHierarchy* RpHAnimHierarchyAttachFrameIndex(
    RpHAnimHierarchy* hierarchy, int32 nodeIndex) {
    FrameLinkData link{hierarchy,
                       hierarchy->pNodeInfo[nodeIndex].nodeID};
    RwFrame* parentFrame = hierarchy->parentFrame;
    if (Slot(parentFrame).id == link.nodeID) {
        for (int32 i = 0; i < hierarchy->numNodes; i++) {
            if (hierarchy->pNodeInfo[i].nodeID == link.nodeID)
                hierarchy->pNodeInfo[i].pFrame = parentFrame;
        }
    }
    RwFrameUpdateObjects(parentFrame);
    RwFrameForAllChildren(parentFrame, HAnimFrameLinkToHierarchy,
                          &link);
    return hierarchy;
}

void RpHAnimHierarchyDetachFrameIndex(RpHAnimHierarchy* hierarchy,
                                      int32 nodeIndex) {
    hierarchy->pNodeInfo[nodeIndex].pFrame = nullptr;
}

RwMatrixTag* RpHAnimHierarchyGetMatrixArray(
    RpHAnimHierarchy* hierarchy) {
    return hierarchy->pMatrixArray;
}

RwBool RpHAnimFrameSetHierarchy(RwFrame* frame,
                                RpHAnimHierarchy* hierarchy) {
    if (Slot(frame).hierarchy)
        Slot(frame).hierarchy->parentFrame = nullptr;
    Slot(frame).hierarchy = hierarchy;
    if (hierarchy)
        hierarchy->parentFrame = frame;
    return 1;
}

RpHAnimHierarchy* RpHAnimFrameGetHierarchy(RwFrame* frame) {
    return Slot(frame).hierarchy;
}

RwBool RpHAnimFrameSetID(RwFrame* frame, int32 id) {
    Slot(frame).id = id;
    return 1;
}

int32 RpHAnimFrameGetID(RwFrame* frame) { return Slot(frame).id; }

int32 RpHAnimIDGetIndex(RpHAnimHierarchy* hierarchy, int32 id) {
    for (int32 i = 0; i < hierarchy->numNodes; i++) {
        if (hierarchy->pNodeInfo[i].nodeID == id)
            return i;
    }
    return -1;
}

namespace {

void Identity(RwMatrixTag& matrix, uint32 flags) {
    matrix = RwMatrixTag{};
    matrix.right.x = 1.0f;
    matrix.up.y = 1.0f;
    matrix.at.z = 1.0f;
    matrix.flags = flags;
}

// Inlined RpHAnimKeyFrameApply (TERAMATI formula): interp
// keyframe quat at +0x10, translation at +0x20.
void ApplyKeyFrame(RwMatrixTag& matrix, const char* keyFrame) {
    const RtQuat& q = At<RtQuat>(keyFrame, 0x10);
    float xx = q.x * q.x, yy = q.y * q.y, zz = q.z * q.z;
    float xy = q.x * q.y, xz = q.x * q.z, yz = q.y * q.z;
    float xw = q.x * q.w, yw = q.y * q.w, zw = q.z * q.w;
    matrix.right = {1.0f - 2.0f * (yy + zz), 2.0f * (xy + zw),
                    2.0f * (xz - yw)};
    matrix.flags = 3;
    matrix.up = {2.0f * (xy - zw), 1.0f - 2.0f * (xx + zz),
                 2.0f * (yz + xw)};
    matrix.pad1 = 0;
    matrix.at = {2.0f * (xz + yw), 2.0f * (yz - xw),
                 1.0f - 2.0f * (xx + yy)};
    matrix.pad2 = 0;
    matrix.pos = At<RwV3d>(keyFrame, 0x20);
    matrix.pad3 = 0;
}

// Parent-space matrix of a frame chain (TERAMATI): LTM when
// clean, else modelling matrices multiplied up the ancestors.
void ChainMatrix(RwFrame* frame, RwMatrixTag& out) {
    if (RwFrameDirty(frame) == 0) {
        out = *RwFrameGetLTM(frame);
        return;
    }
    out = frame->modelling;
    for (RwFrame* ancestor = Parent(frame); ancestor;
         ancestor = Parent(ancestor)) {
        RwMatrixTag copy = out;
        RwMatrixMultiply(&out, &copy, &ancestor->modelling);
    }
}

// Matrix above parentFrame (TERAMATI); identity (flags -1)
// when there is no frame above it.
void AboveFrameMatrix(RwFrame* parentFrame, RwMatrixTag& out) {
    if (!parentFrame || !Parent(parentFrame)) {
        Identity(out, 0xFFFFFFFFu);
        return;
    }
    ChainMatrix(Parent(parentFrame), out);
}

// Inlined dirty-root marking (TERAMATI): link the hierarchy
// root into the engine dirty list, root privateFlags |= 2
// (not 3, and the frame itself is not marked; quirk).
void MarkRootDirty(RpHAnimHierarchy* hierarchy) {
    RwFrame* root = Root(hierarchy->parentFrame);
    if ((PrivateFlags(root) & 3) == 0) {
        void* head = At<void*>(RwEngineInstance, 0x168);
        At<void*>(root, 0x10) = head;
        At<void*>(root, 0x18) =
            static_cast<char*>(RwEngineInstance) + 0x168;
        At<void*>(head, 0x8) = reinterpret_cast<char*>(root) + 0x10;
        At<void*>(RwEngineInstance, 0x168) =
            reinterpret_cast<char*>(root) + 0x10;
        PrivateFlags(root) |= 2;
    }
}

// Frame write-back shared by both UpdateMatrices loops.
void WriteFrame(RwFrame* frame, int32 flags, const RwMatrixTag& local,
                const RwMatrixTag& world,
                const RwMatrixTag* localSpaceBase) {
    if (!frame)
        return;
    if (flags & rpHANIMHIERARCHY_UPDATEMODELLINGMATRICES)
        frame->modelling = local;
    if (flags & rpHANIMHIERARCHY_UPDATEFRAMEMATRICES) {
        if (localSpaceBase)
            RwMatrixMultiply(&Ltm(frame), &world, localSpaceBase);
        else
            Ltm(frame) = world;
        PrivateFlags(frame) =
            static_cast<uint8>((PrivateFlags(frame) & ~0xC) | 8);
    } else if (flags & rpHANIMHIERARCHY_UPDATEMODELLINGMATRICES) {
        RwFrameUpdateObjects(frame);
    }
}

} // namespace

RwBool RpHAnimHierarchyUpdateMatrices(RpHAnimHierarchy* hierarchy) {
    int32 flags = hierarchy->flags;
    RwMatrixTag parentBuf; // frame-space base / parent matrix
    if (flags & rpHANIMHIERARCHY_NOMATRICES) {
        RwFrame* parent = Parent(hierarchy->parentFrame);
        if (parent)
            ChainMatrix(parent, parentBuf);
        else
            Identity(parentBuf, 0xFFFFFFFFu);
        if (flags & rpHANIMHIERARCHY_UPDATEFRAMEMATRICES)
            MarkRootDirty(hierarchy);
        if (hierarchy->numNodes < 1)
            return 1;
        auto applyCB = At<RtAnimKeyFrameApplyCallBack>(
            hierarchy->currentAnim, 0x60);
        int32 stride = At<int32>(hierarchy->currentAnim, 0x44);
        char* keyFrame =
            reinterpret_cast<char*>(hierarchy->currentAnim) + 0x80;
        RwMatrixTag local, world;
        Identity(local, 0);
        Identity(world, 0);
        std::vector<RwMatrixTag> stack;
        for (int32 i = 0; i < hierarchy->numNodes; i++) {
            local.flags |= 0x20003;
            world.flags |= 0x20003;
            if (applyCB ==
                reinterpret_cast<RtAnimKeyFrameApplyCallBack>(
                    RpHAnimKeyFrameApply))
                ApplyKeyFrame(local, keyFrame);
            else
                applyCB(&local, keyFrame);
            RwMatrixMultiply(&world, &local, &parentBuf);
            WriteFrame(hierarchy->pNodeInfo[i].pFrame, flags, local,
                       world, nullptr);
            switch (hierarchy->pNodeInfo[i].flags & 3) {
            case 2:
                stack.push_back(parentBuf);
                parentBuf = world;
                break;
            case 0:
                parentBuf = world;
                break;
            case 1:
                parentBuf = stack.back();
                stack.pop_back();
                break;
            default: // 3: keep current parent (quirk)
                break;
            }
            keyFrame += stride;
        }
        return 1;
    }

    RwMatrixTag localParent;
    const RwMatrixTag* parent;
    const RwMatrixTag* localSpaceBase = nullptr;
    if ((flags & rpHANIMHIERARCHY_SUBHIERARCHY) &&
        hierarchy->rootParentOffset != -1) {
        parent = &hierarchy->parentHierarchy
                      ->pMatrixArray[hierarchy->rootParentOffset];
        if ((flags & 0x6000) == 0x6000) {
            AboveFrameMatrix(hierarchy->parentHierarchy->parentFrame,
                             parentBuf);
            localSpaceBase = &parentBuf;
        }
    } else if (flags & rpHANIMHIERARCHY_LOCALSPACEMATRICES) {
        Identity(localParent, 0xFFFFFFFFu);
        parent = &localParent;
        if (flags & rpHANIMHIERARCHY_UPDATEFRAMEMATRICES) {
            AboveFrameMatrix(hierarchy->parentFrame, parentBuf);
            localSpaceBase = &parentBuf;
        }
    } else {
        AboveFrameMatrix(hierarchy->parentFrame, parentBuf);
        parent = &parentBuf;
    }
    if (flags & rpHANIMHIERARCHY_UPDATEFRAMEMATRICES)
        MarkRootDirty(hierarchy);
    if (hierarchy->numNodes < 1)
        return 1;
    auto applyCB =
        At<RtAnimKeyFrameApplyCallBack>(hierarchy->currentAnim, 0x60);
    int32 stride = At<int32>(hierarchy->currentAnim, 0x44);
    char* keyFrame =
        reinterpret_cast<char*>(hierarchy->currentAnim) + 0x80;
    RwMatrixTag local;
    Identity(local, 0);
    std::vector<const RwMatrixTag*> stack;
    for (int32 i = 0; i < hierarchy->numNodes; i++) {
        local.flags |= 0x20003;
        if (applyCB == reinterpret_cast<RtAnimKeyFrameApplyCallBack>(
                           RpHAnimKeyFrameApply))
            ApplyKeyFrame(local, keyFrame);
        else
            applyCB(&local, keyFrame);
        RwMatrixTag& matrix = hierarchy->pMatrixArray[i];
        RwMatrixMultiply(&matrix, &local, parent);
        WriteFrame(hierarchy->pNodeInfo[i].pFrame, flags, local, matrix,
                   localSpaceBase);
        switch (hierarchy->pNodeInfo[i].flags & 3) {
        case 2:
            stack.push_back(parent);
            parent = &matrix;
            break;
        case 0:
            parent = &matrix;
            break;
        case 1:
            parent = stack.back();
            stack.pop_back();
            break;
        default: // 3: keep current parent (quirk)
            break;
        }
        keyFrame += stride;
    }
    return 1;
}
