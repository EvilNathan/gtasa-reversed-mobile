// RtAnim — see RtAnim.h. Reimplemented from the arm64
// disassembly of the locked target at 0x287D24..0x289034
// (RWMBR/SDK/tool/anim/rtanim.cpp, 31 ledger symbols including
// the file-local AnimOpen/AnimClose).
// Status: reversed, NOT yet verified on device.
//
// Engine function pointers (TERAMATI offsets into the block
// pointed to by RwEngineInstance): +0x248 alloc, +0x250 free.
// Neither AnimationCreate nor InterpolatorCreate null-checks
// the allocation before writing through it (quirk, preserved
// by construction); MakeDelta's null check sits after the
// inlined create has already written (dead check, preserved).

#include "RtAnim.h"

#include <cstring>

enum RwStreamType : int32;
enum RwStreamAccessType : int32;

// Not-yet-reversed RenderWare externals (TERAMATI calls;
// unmapped/wrapper-known in the ledger).
int32 RwEngineRegisterPlugin(int32 size, uint32 pluginID,
                             void* (*open)(void*, int32, int32),
                             void* (*close)(void*, int32, int32));
RwFreeList* RwFreeListCreateAndPreallocateSpace(int32 entrySize,
                                                int32 entriesPerBlock,
                                                int32 alignment,
                                                int32 preallocBlocks,
                                                RwFreeList* storage);
RwBool RwFreeListDestroy(RwFreeList* freeList);
RwStream* RwStreamOpen(RwStreamType type, RwStreamAccessType access,
                       const void* data);
RwBool RwStreamClose(RwStream* stream, void* data);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
RwStream* RwStreamReadInt32(RwStream* stream, int32* data,
                            uint32 length);
RwStream* RwStreamReadReal(RwStream* stream, float* data,
                           uint32 length);
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* data,
                             uint32 length);
RwStream* RwStreamWriteReal(RwStream* stream, const float* data,
                            uint32 length);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 length,
                                             uint32 version,
                                             uint32 buildNum);

extern "C" void* RwEngineInstance; // 0x89A358

uint8 RunUVAnim;                                 // 0x89AA88
RwFreeList* RtAnimAnimationFreeList;             // 0x89AA90
// Storage for the incomplete-typed extern in the header.
alignas(8) uint8 animFreeListSpace[0x38]
    asm("RtAnimAnimationFreeListSpace"); // 0x89AA98
int32 RtAnimInterpolatorInfoBlockNumEntries;     // 0x89AAD0
RtAnimInterpolatorInfo RtAnimInterpolatorInfoBlock[16]; // 0x89AAD8

static int32 _rtAnimAnimationFreeListBlockSize
    asm("_ZL33_rtAnimAnimationFreeListBlockSize") = 128; // 0x85AC74
static int32 _rtAnimAnimationFreeListPreallocBlocks
    asm("_ZL38_rtAnimAnimationFreeListPreallocBlocks") = 1; // 0x85AC78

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

// Interpolator field accessors (offsets in RtAnim.h).
RtAnimAnimation*& CurAnim(RtAnimInterpolator* i) {
    return At<RtAnimAnimation*>(i, 0x00);
}
float& CurTime(RtAnimInterpolator* i) { return At<float>(i, 0x08); }
void*& NextFrame(RtAnimInterpolator* i) {
    return At<void*>(i, 0x10);
}
RtAnimCallBack& AnimCB(RtAnimInterpolator* i) {
    return At<RtAnimCallBack>(i, 0x18);
}
void*& AnimCBData(RtAnimInterpolator* i) {
    return At<void*>(i, 0x20);
}
float& AnimCBTime(RtAnimInterpolator* i) {
    return At<float>(i, 0x28);
}
RtAnimCallBack& LoopCB(RtAnimInterpolator* i) {
    return At<RtAnimCallBack>(i, 0x30);
}
void*& LoopCBData(RtAnimInterpolator* i) {
    return At<void*>(i, 0x38);
}
int32& MaxInterpSize(RtAnimInterpolator* i) {
    return At<int32>(i, 0x40);
}
int32& CurInterpSize(RtAnimInterpolator* i) {
    return At<int32>(i, 0x44);
}
int32& CurAnimSize(RtAnimInterpolator* i) {
    return At<int32>(i, 0x48);
}
int32& NumNodes(RtAnimInterpolator* i) {
    return At<int32>(i, 0x4C);
}
int32& IsSub(RtAnimInterpolator* i) { return At<int32>(i, 0x50); }
int32& OffsetInParent(RtAnimInterpolator* i) {
    return At<int32>(i, 0x54);
}
RtAnimInterpolator*& Parent(RtAnimInterpolator* i) {
    return At<RtAnimInterpolator*>(i, 0x58);
}
RtAnimKeyFrameApplyCallBack& ApplyCB(RtAnimInterpolator* i) {
    return At<RtAnimKeyFrameApplyCallBack>(i, 0x60);
}
RtAnimKeyFrameBlendCallBack& BlendCB(RtAnimInterpolator* i) {
    return At<RtAnimKeyFrameBlendCallBack>(i, 0x68);
}
RtAnimKeyFrameInterpolateCallBack& InterpolateCB(
    RtAnimInterpolator* i) {
    return At<RtAnimKeyFrameInterpolateCallBack>(i, 0x70);
}
RtAnimKeyFrameAddCallBack& AddCB(RtAnimInterpolator* i) {
    return At<RtAnimKeyFrameAddCallBack>(i, 0x78);
}
char* Frames(RtAnimInterpolator* i) {
    return reinterpret_cast<char*>(i) + 0x80;
}
char* FrameAt(RtAnimInterpolator* i, int32 index) {
    return Frames(i) +
           static_cast<int64>(CurInterpSize(i)) * index;
}
float FrameTime(const void* animFrame) {
    return At<float>(animFrame, 0x08);
}

void* EngineAlloc(int64 size) {
    using Fn = void* (*)(int64);
    return At<Fn>(RwEngineInstance, 0x248)(size);
}
RwBool EngineFree(void* ptr) {
    using Fn = RwBool (*)(void*);
    return At<Fn>(RwEngineInstance, 0x250)(ptr);
}

// The inlined RtAnimGetInterpolatorInfo search (TERAMATI in
// AnimationCreate / AnimationStreamRead / SetKeyFrameCallBacks).
RtAnimInterpolatorInfo* FindInfo(int32 typeID) {
    int32 num = RtAnimInterpolatorInfoBlockNumEntries;
    if (num < 1)
        return nullptr;
    for (int32 i = 0; i < num; i++)
        if (RtAnimInterpolatorInfoBlock[i].typeID == typeID)
            return &RtAnimInterpolatorInfoBlock[i];
    return nullptr;
}

// Shared InterpolatorCreate / CreateSubInterpolator / MakeDelta
// inlined body. The 32-bit product is sign-extended (TERAMATI).
RtAnimInterpolator* CreateInterpolator(int32 numNodes,
                                       int32 maxInterpSize,
                                       int32 isSub,
                                       int32 offsetInParent,
                                       RtAnimInterpolator* parent) {
    auto* interp = static_cast<RtAnimInterpolator*>(EngineAlloc(
        static_cast<int32>(numNodes * maxInterpSize) + 0x80));
    CurAnim(interp) = nullptr;
    CurTime(interp) = 0.0f;
    NextFrame(interp) = nullptr;
    AnimCB(interp) = nullptr;
    AnimCBData(interp) = nullptr;
    AnimCBTime(interp) = -1.0f;
    LoopCB(interp) = nullptr;
    LoopCBData(interp) = nullptr;
    MaxInterpSize(interp) = maxInterpSize;
    CurInterpSize(interp) = maxInterpSize;
    CurAnimSize(interp) = -1;
    NumNodes(interp) = numNodes;
    IsSub(interp) = isSub;
    OffsetInParent(interp) = offsetInParent;
    Parent(interp) = parent ? parent : interp;
    ApplyCB(interp) = nullptr;
    BlendCB(interp) = nullptr;
    InterpolateCB(interp) = nullptr;
    AddCB(interp) = nullptr;
    return interp;
}

void FireAnimCB(RtAnimInterpolator* interp) {
    if (AnimCB(interp) &&
        !AnimCB(interp)(interp, AnimCBData(interp)))
        AnimCB(interp) = nullptr; // null return unregisters
}
void FireLoopCB(RtAnimInterpolator* interp) {
    if (LoopCB(interp) &&
        !LoopCB(interp)(interp, LoopCBData(interp)))
        LoopCB(interp) = nullptr;
}

} // namespace

// 0x287D24
void Set360UVAnimHack(bool enable) {
    RunUVAnim = static_cast<uint8>(enable) & 1;
}

// 0x287D38
void RtAnimAnimationFreeListCreateParams(int32 blockSize,
                                         int32 preallocBlocks) {
    _rtAnimAnimationFreeListBlockSize = blockSize;
    _rtAnimAnimationFreeListPreallocBlocks = preallocBlocks;
}

// 0x287D80 (file-local)
static void* AnimOpen(void* object, int32, int32) {
    RtAnimAnimationFreeList = RwFreeListCreateAndPreallocateSpace(
        0x28, _rtAnimAnimationFreeListBlockSize, 4,
        _rtAnimAnimationFreeListPreallocBlocks,
        &RtAnimAnimationFreeListSpace);
    return RtAnimAnimationFreeList ? object : nullptr;
}

// 0x287DD8 (file-local)
static void* AnimClose(void* object, int32, int32) {
    RtAnimInterpolatorInfoBlockNumEntries = 0;
    if (RtAnimAnimationFreeList) {
        RwFreeListDestroy(RtAnimAnimationFreeList);
        RtAnimAnimationFreeList = nullptr;
    }
    return object;
}

// 0x287D4C
RwBool RtAnimInitialize() {
    return RwEngineRegisterPlugin(0, 0x1B7, AnimOpen, AnimClose) > 0
               ? 1
               : 0;
}

// 0x287E1C
RwBool RtAnimRegisterInterpolationScheme(
    RtAnimInterpolatorInfo* info) {
    int32 num = RtAnimInterpolatorInfoBlockNumEntries;
    if (num > 15)
        return 0;
    for (int32 i = 0; i < num; i++)
        if (RtAnimInterpolatorInfoBlock[i].typeID == info->typeID)
            return 0;
    std::memcpy(&RtAnimInterpolatorInfoBlock[num], info,
                sizeof(RtAnimInterpolatorInfo));
    RtAnimInterpolatorInfoBlockNumEntries = num + 1;
    return 1;
}

// 0x287EB0
RtAnimInterpolatorInfo* RtAnimGetInterpolatorInfo(int32 typeID) {
    return FindInfo(typeID);
}

// 0x287F04
RtAnimAnimation* RtAnimAnimationCreate(int32 typeID, int32 numFrames,
                                       int32 flags, float duration) {
    RtAnimInterpolatorInfo* info = FindInfo(typeID);
    if (!info)
        return nullptr;
    auto* animation = static_cast<RtAnimAnimation*>(EngineAlloc(
        static_cast<int64>(info->animKeyFrameSize) * numFrames +
        info->customDataSize + 0x28));
    animation->duration = duration;
    animation->numFrames = numFrames;
    animation->flags = flags;
    animation->interpInfo = info;
    animation->pFrames = reinterpret_cast<char*>(animation) + 0x28;
    animation->customData =
        info->customDataSize >= 1
            ? static_cast<char*>(animation->pFrames) +
                  static_cast<int64>(info->animKeyFrameSize) *
                      numFrames
            : nullptr;
    return animation;
}

// 0x287FE8
RwBool RtAnimAnimationDestroy(RtAnimAnimation* animation) {
    EngineFree(animation);
    return 1;
}

// 0x288010. Stream type 2 / access 1 (INFERENSI filename/read).
RtAnimAnimation* RtAnimAnimationRead(const char* filename) {
    RwStream* stream = RwStreamOpen(static_cast<RwStreamType>(2),
                                    static_cast<RwStreamAccessType>(1),
                                    filename);
    if (!stream)
        return nullptr;
    if (!RwStreamFindChunk(stream, 0x1B, nullptr, nullptr))
        return nullptr; // stream leaked on this path (quirk)
    RtAnimAnimation* animation = RtAnimAnimationStreamRead(stream);
    RwStreamClose(stream, nullptr);
    return animation;
}

// 0x288080. The info block is searched twice (once here, once
// in the inlined AnimationCreate) and the stream-read callback
// comes from the first hit, not animation->interpInfo; its
// result is ignored (quirks, TERAMATI).
RtAnimAnimation* RtAnimAnimationStreamRead(RwStream* stream) {
    int32 version;
    if (!RwStreamReadInt32(stream, &version, 4) || version != 0x100)
        return nullptr;
    int32 typeID;
    if (!RwStreamReadInt32(stream, &typeID, 4))
        return nullptr;
    RtAnimInterpolatorInfo* info = FindInfo(typeID);
    if (!info)
        return nullptr;
    int32 numFrames, flags;
    float duration;
    if (!RwStreamReadInt32(stream, &numFrames, 4) ||
        !RwStreamReadInt32(stream, &flags, 4) ||
        !RwStreamReadReal(stream, &duration, 4))
        return nullptr;
    RtAnimAnimation* animation =
        RtAnimAnimationCreate(typeID, numFrames, flags, duration);
    if (!animation)
        return nullptr;
    info->keyFrameStreamReadCB(stream, animation);
    return animation;
}

// 0x28824C. StreamWrite/Close results ignored; success is 1
// whenever the stream opened (quirk). Access 2 = write
// (INFERENSI).
RwBool RtAnimAnimationWrite(const RtAnimAnimation* animation,
                            const char* filename) {
    RwStream* stream = RwStreamOpen(static_cast<RwStreamType>(2),
                                    static_cast<RwStreamAccessType>(2),
                                    filename);
    if (!stream)
        return 0;
    RtAnimAnimationStreamWrite(animation, stream);
    RwStreamClose(stream, nullptr);
    return 1;
}

// 0x2882A0. Chunk-header and stream-write callback results
// ignored (quirk); version 0x36003, build 0xFFFF (TERAMATI).
RwBool RtAnimAnimationStreamWrite(const RtAnimAnimation* animation,
                                  RwStream* stream) {
    int32 version = 0x100;
    auto* info =
        static_cast<RtAnimInterpolatorInfo*>(animation->interpInfo);
    _rwStreamWriteVersionedChunkHeader(
        stream, 0x1B, info->keyFrameStreamGetSizeCB(animation) + 0x14,
        0x36003, 0xFFFF);
    if (!RwStreamWriteInt32(stream, &version, 4) ||
        !RwStreamWriteInt32(stream, &info->typeID, 4) ||
        !RwStreamWriteInt32(stream, &animation->numFrames, 4) ||
        !RwStreamWriteInt32(stream, &animation->flags, 4) ||
        !RwStreamWriteReal(stream, &animation->duration, 4))
        return 0;
    info->keyFrameStreamWriteCB(animation, stream);
    return 1;
}

// 0x288374
int32 RtAnimAnimationStreamGetSize(
    const RtAnimAnimation* animation) {
    auto* info =
        static_cast<RtAnimInterpolatorInfo*>(animation->interpInfo);
    return info->keyFrameStreamGetSizeCB(animation) + 0x14;
}

// 0x288394. Counts frames from the second until one whose
// prev-frame pointer is the first frame (TERAMATI shape).
int32 RtAnimAnimationGetNumNodes(const RtAnimAnimation* animation) {
    char* frames = static_cast<char*>(animation->pFrames);
    if (At<void*>(frames, 0) == frames)
        return 0;
    auto* info =
        static_cast<RtAnimInterpolatorInfo*>(animation->interpInfo);
    int32 count = 0;
    char* frame = frames + info->animKeyFrameSize;
    void* prev;
    do {
        prev = At<void*>(frame, 0);
        count++;
        frame += info->animKeyFrameSize;
    } while (prev != frames);
    return count;
}

// 0x2883D8
RtAnimInterpolator* RtAnimInterpolatorCreate(
    int32 numNodes, int32 maxInterpKeyFrameSize) {
    return CreateInterpolator(numNodes, maxInterpKeyFrameSize, 0, 0,
                              nullptr);
}

// 0x28844C. Tail-call: returns whatever engine free returns.
RwBool RtAnimInterpolatorDestroy(RtAnimInterpolator* interpolator) {
    return EngineFree(interpolator);
}

// 0x288460
RwBool RtAnimInterpolatorSetCurrentAnim(
    RtAnimInterpolator* interpolator, RtAnimAnimation* animation) {
    CurAnim(interpolator) = animation;
    CurTime(interpolator) = 0.0f;
    auto* info =
        static_cast<RtAnimInterpolatorInfo*>(animation->interpInfo);
    CurInterpSize(interpolator) = info->interpKeyFrameSize;
    CurAnimSize(interpolator) = info->animKeyFrameSize;
    ApplyCB(interpolator) = info->keyFrameApplyCB;
    BlendCB(interpolator) = info->keyFrameBlendCB;
    InterpolateCB(interpolator) = info->keyFrameInterpolateCB;
    AddCB(interpolator) = info->keyFrameAddCB;
    int32 numNodes = NumNodes(interpolator);
    char* animFrames = static_cast<char*>(animation->pFrames);
    if (numNodes >= 1) {
        for (int32 i = 0; i < NumNodes(interpolator); i++) {
            InterpolateCB(interpolator)(
                FrameAt(interpolator, i),
                animFrames + static_cast<int64>(CurAnimSize(
                                 interpolator)) *
                                 i,
                animFrames + static_cast<int64>(CurAnimSize(
                                 interpolator)) *
                                 (NumNodes(interpolator) + i),
                0.0f, animation->customData);
        }
    }
    if (RunUVAnim && numNodes >= 1) {
        char* prev = animFrames;
        char* next = animFrames + static_cast<int64>(CurAnimSize(
                                      interpolator)) *
                                      numNodes;
        for (int32 i = 0; i < NumNodes(interpolator); i++) {
            char* frame = FrameAt(interpolator, i);
            At<void*>(frame, 0) = prev;
            At<void*>(frame, 8) = next;
            prev += CurAnimSize(interpolator);
            next += CurAnimSize(interpolator);
        }
    }
    NextFrame(interpolator) =
        animFrames + static_cast<int64>(numNodes * CurAnimSize(
                                            interpolator)) *
                         2;
    return 1;
}

// 0x288588. Copies apply/blend/interpolate/add only (no
// mulRecip slot in the interpolator, TERAMATI).
RwBool RtAnimInterpolatorSetKeyFrameCallBacks(
    RtAnimInterpolator* interpolator, int32 typeID) {
    RtAnimInterpolatorInfo* info = FindInfo(typeID);
    if (!info)
        return 0;
    ApplyCB(interpolator) = info->keyFrameApplyCB;
    BlendCB(interpolator) = info->keyFrameBlendCB;
    InterpolateCB(interpolator) = info->keyFrameInterpolateCB;
    AddCB(interpolator) = info->keyFrameAddCB;
    return 1;
}

// 0x288608
void RtAnimInterpolatorSetAnimLoopCallBack(
    RtAnimInterpolator* interpolator, RtAnimCallBack callBack,
    void* data) {
    LoopCB(interpolator) = callBack;
    LoopCBData(interpolator) = data;
}

// 0x288610
void RtAnimInterpolatorSetAnimCallBack(
    RtAnimInterpolator* interpolator, RtAnimCallBack callBack,
    float time, void* data) {
    AnimCBTime(interpolator) = time;
    AnimCB(interpolator) = callBack;
    AnimCBData(interpolator) = data;
}

// 0x28861C. Size from dst's fields only (TERAMATI).
RwBool RtAnimInterpolatorCopy(RtAnimInterpolator* dst,
                              RtAnimInterpolator* src) {
    std::memcpy(Frames(dst), Frames(src),
                static_cast<int64>(NumNodes(dst)) *
                    CurInterpSize(dst));
    return 1;
}

// 0x288648
RwBool RtAnimInterpolatorSubAnimTime(
    RtAnimInterpolator* interpolator, float deltaTime) {
    float oldTime = CurTime(interpolator);
    float cbTime = AnimCBTime(interpolator);
    float newTime = oldTime - deltaTime;
    bool crossed = oldTime > cbTime && newTime <= cbTime;
    CurTime(interpolator) = newTime;
    if (newTime < 0.0f) {
        float duration = CurAnim(interpolator)->duration;
        do {
            newTime += duration;
        } while (newTime < 0.0f);
        CurTime(interpolator) = newTime;
        RtAnimInterpolatorSetCurrentAnim(interpolator,
                                        CurAnim(interpolator));
        RtAnimInterpolatorAddAnimTime(interpolator, newTime);
        if (crossed || CurTime(interpolator) < cbTime)
            FireAnimCB(interpolator);
        // The original reads the loop flag uninitialised on the
        // not-crossed path (TERAMATI: w20 never written there);
        // looped=true after a wrap is INFERENSI.
        FireLoopCB(interpolator);
        return 1;
    }
    int32 remaining = NumNodes(interpolator);
    if (remaining != 0) {
        char* frame = Frames(interpolator);
        do {
            void* prev = At<void*>(frame, 0);
            while (CurTime(interpolator) < FrameTime(prev)) {
                At<void*>(frame, 8) = prev;
                prev = At<void*>(prev, 0);
                At<void*>(frame, 0) = prev;
            }
            InterpolateCB(interpolator)(
                frame, At<void*>(frame, 0), At<void*>(frame, 8),
                CurTime(interpolator),
                CurAnim(interpolator)->customData);
            frame += CurInterpSize(interpolator);
        } while (--remaining != 0);
    }
    NextFrame(interpolator) = nullptr;
    if (crossed)
        FireAnimCB(interpolator);
    return 1;
}

// 0x2887B4. Without RunUVAnim the interpolated frames are not
// touched at all (quirk, TERAMATI); the UV path advances
// pNextFrame through the anim frames and then interpolates.
RwBool RtAnimInterpolatorAddAnimTime(
    RtAnimInterpolator* interpolator, float deltaTime) {
    if (!(deltaTime > 0.0f))
        return 1; // delta <= 0 or NaN (TERAMATI fcmp/b.le)
    RtAnimAnimation* animation = CurAnim(interpolator);
    float oldTime = CurTime(interpolator);
    float cbTime = AnimCBTime(interpolator);
    int32 numNodes = NumNodes(interpolator);
    float duration = animation->duration;
    float newTime = oldTime + deltaTime;
    bool crossed = oldTime < cbTime && newTime >= cbTime;
    CurTime(interpolator) = newTime;
    bool looped = false;
    if (newTime > duration) {
        looped = true;
        do {
            newTime -= duration;
            crossed = crossed || newTime >= cbTime;
        } while (newTime > duration);
        CurTime(interpolator) = newTime;
        RtAnimInterpolatorSetCurrentAnim(interpolator, animation);
        CurTime(interpolator) = newTime;
    }
    if (!NextFrame(interpolator)) {
        RtAnimInterpolatorSetCurrentAnim(interpolator, animation);
        CurTime(interpolator) = newTime;
    }
    if (RunUVAnim) {
        char* end = static_cast<char*>(animation->pFrames) +
                    static_cast<int64>(CurAnimSize(interpolator)) *
                        animation->numFrames;
        char* next = static_cast<char*>(NextFrame(interpolator));
        if (reinterpret_cast<uintptr_t>(next) <
            reinterpret_cast<uintptr_t>(end)) { // unsigned, TERAMATI
            void* frame = At<void*>(next, 0);
            if (FrameTime(frame) <= newTime) {
                int32 index = 0;
                for (;;) {
                    char* interpFrame;
                    do {
                        interpFrame = FrameAt(interpolator, index);
                        // csinc quirk: wraps to 1, not 0.
                        index = index + 1 >= numNodes ? 1
                                                      : index + 1;
                    } while (At<void*>(interpFrame, 8) != frame);
                    At<void*>(interpFrame, 0) = frame;
                    At<void*>(interpFrame, 8) = next;
                    next += CurAnimSize(interpolator);
                    NextFrame(interpolator) = next;
                    if (reinterpret_cast<uintptr_t>(next) >=
                        reinterpret_cast<uintptr_t>(end))
                        break;
                    frame = At<void*>(next, 0);
                    if (FrameTime(frame) > CurTime(interpolator))
                        break;
                }
            }
        }
        if (numNodes >= 1) {
            char* frame = Frames(interpolator);
            int32 remaining = numNodes;
            do {
                InterpolateCB(interpolator)(
                    frame, At<void*>(frame, 0),
                    At<void*>(frame, 8), CurTime(interpolator),
                    CurAnim(interpolator)->customData);
                frame += CurInterpSize(interpolator);
            } while (--remaining != 0);
        }
    }
    if (crossed)
        FireAnimCB(interpolator);
    if (looped)
        FireLoopCB(interpolator);
    return 1;
}

// 0x2889AC
RwBool RtAnimInterpolatorSetCurrentTime(
    RtAnimInterpolator* interpolator, float time) {
    float delta = time - CurTime(interpolator);
    if (delta >= 0.0f)
        RtAnimInterpolatorAddAnimTime(interpolator, delta);
    else
        RtAnimInterpolatorSubAnimTime(interpolator, -delta);
    return 1;
}

// 0x2889E0
RwBool RtAnimAnimationMakeDelta(RtAnimAnimation* animation,
                                int32 numNodes, float time) {
    auto* info =
        static_cast<RtAnimInterpolatorInfo*>(animation->interpInfo);
    RtAnimInterpolator* interpolator = CreateInterpolator(
        numNodes, info->interpKeyFrameSize, 0, 0, nullptr);
    if (!interpolator)
        return 0; // dead check: create already wrote (quirk)
    RtAnimInterpolatorSetCurrentAnim(interpolator, animation);
    RtAnimInterpolatorSetCurrentTime(interpolator, time);
    if (numNodes >= 1) {
        char* base = static_cast<char*>(animation->pFrames);
        char* interpFrame = Frames(interpolator);
        for (int32 i = 0; i < numNodes; i++) {
            char* frame = base;
            char* nodeFrame = base;
            for (;;) {
                info->keyFrameMulRecipCB(frame, interpFrame);
                if (FrameTime(nodeFrame) == animation->duration)
                    break;
                // Walk to the frame whose prev pointer is frame.
                char* search = nodeFrame;
                do {
                    search += CurAnimSize(interpolator);
                } while (At<void*>(search, 0) != frame);
                frame = search;
                nodeFrame = search;
            }
            base += CurAnimSize(interpolator);
            interpFrame += CurInterpSize(interpolator);
        }
    }
    EngineFree(interpolator);
    return 1;
}

// 0x288B84
RwBool RtAnimInterpolatorBlend(RtAnimInterpolator* dst,
                               RtAnimInterpolator* src1,
                               RtAnimInterpolator* src2, float alpha) {
    for (int32 i = 0; i < NumNodes(dst); i++)
        BlendCB(dst)(FrameAt(dst, i), FrameAt(src1, i),
                     FrameAt(src2, i), alpha);
    return 1;
}

// 0x288C24
RwBool RtAnimInterpolatorAddTogether(RtAnimInterpolator* dst,
                                     RtAnimInterpolator* src1,
                                     RtAnimInterpolator* src2) {
    for (int32 i = 0; i < NumNodes(dst); i++)
        AddCB(dst)(FrameAt(dst, i), FrameAt(src1, i),
                   FrameAt(src2, i));
    return 1;
}

// 0x288CB4. maxInterpKeyFrameSize -1 inherits the parent's.
RtAnimInterpolator* RtAnimInterpolatorCreateSubInterpolator(
    RtAnimInterpolator* parent, int32 offsetInParent,
    int32 numNodes, int32 maxInterpKeyFrameSize) {
    if (maxInterpKeyFrameSize == -1)
        maxInterpKeyFrameSize = MaxInterpSize(parent);
    return CreateInterpolator(numNodes, maxInterpKeyFrameSize, 1,
                              offsetInParent, parent);
}

// 0x288D4C
RwBool RtAnimInterpolatorBlendSubInterpolator(
    RtAnimInterpolator* dst, RtAnimInterpolator* src1,
    RtAnimInterpolator* src2, float alpha) {
    if (IsSub(dst)) {
        if (NumNodes(dst) >= 1) {
            int32 dstOffset = OffsetInParent(dst);
            int32 src1Shift = dstOffset - OffsetInParent(src1);
            int32 src2Shift = dstOffset - OffsetInParent(src2);
            for (int32 i = 0;; i++) {
                BlendCB(dst)(FrameAt(dst, i),
                             FrameAt(src1, src1Shift + i),
                             FrameAt(src2, src2Shift + i), alpha);
                if (dstOffset + i + 1 >=
                    OffsetInParent(dst) + NumNodes(dst))
                    break;
            }
        }
        return 1;
    }
    // Exactly one source is assumed sub (quirk): the other's
    // frames are copied around the blended range.
    RtAnimInterpolator* sub = IsSub(src1) ? src1 : src2;
    RtAnimInterpolator* whole = IsSub(src1) ? src2 : src1;
    int32 offset = OffsetInParent(sub);
    std::memcpy(Frames(dst), Frames(whole),
                static_cast<int64>(offset) * CurInterpSize(dst));
    int32 end = offset;
    if (NumNodes(sub) >= 1) {
        for (int32 i = offset;; i++) {
            BlendCB(dst)(FrameAt(dst, i), FrameAt(src1,
                                                 IsSub(src1)
                                                     ? i - offset
                                                     : i),
                         FrameAt(src2, IsSub(src1) ? i : i - offset),
                         alpha);
            if (i + 1 >= offset + NumNodes(sub))
                break;
        }
        end = offset + NumNodes(sub);
    } else {
        end = offset + NumNodes(sub);
    }
    std::memcpy(FrameAt(dst, end), FrameAt(whole, end),
                static_cast<int32>((NumNodes(dst) - end) *
                                   CurInterpSize(dst)));
    return 1;
}

// 0x288F7C. Indexing is asymmetric (TERAMATI): dst starts at
// src2's offset unless dst is sub, src1 is always shifted by
// src2's offset, src2 is unshifted.
RwBool RtAnimInterpolatorAddSubInterpolator(
    RtAnimInterpolator* dst, RtAnimInterpolator* src1,
    RtAnimInterpolator* src2) {
    int32 dstStart = IsSub(dst) ? 0 : OffsetInParent(src2);
    for (int32 i = 0; i < NumNodes(dst); i++)
        AddCB(dst)(FrameAt(dst, dstStart + i),
                   FrameAt(src1, i + OffsetInParent(src2)),
                   FrameAt(src2, i));
    return 1;
}
