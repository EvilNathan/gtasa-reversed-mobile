// RwBinFrame.cpp — see RwBinFrame.h. Bodies from the arm64
// disassembly of RWMBR/SDK/src/babinfrm.cpp in the locked
// target (0x26B888..0x26BF94). Status: reversed, NOT verified.

#include "RwBinFrame.h"

// File-static forward declarations (moved from RwBinFrame.h;
// definitions below in this TU).
static void rwFrameListMakeBreadthFirst(RwFrame*** frameList,
                                        RwFrame* frame); // 0x26B97C

#if defined(__GNUC__) && !defined(__clang__)
#define RWBINFRAME_NOINLINE __attribute__((noinline, noclone))
#else
#define RWBINFRAME_NOINLINE __attribute__((noinline))
#endif

// ---- externals (other TUs, mangling TERAMATI) --------------------
// Already reversed: RwFrameCount/RwFrameCreate/RwFrameAddChild
// (RwFrame.cpp), _rwMatrixNormalError/_rwMatrixOrthogonalError/
// _rwMatrixDeterminant (RwMatrix.cpp).
int32 RwFrameCount(RwFrame* frame);
RwFrame* RwFrameCreate();
RwFrame* RwFrameAddChild(RwFrame* parent, RwFrame* child);
float _rwMatrixNormalError(const RwMatrixTag* matrix);
float _rwMatrixOrthogonalError(const RwMatrixTag* matrix);
float _rwMatrixDeterminant(const RwMatrixTag* matrix);
// Not yet reversed (stream/plugin-registry/mem/error).
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum);
void* RwMemNative32(void* mem, uint32 size);
void* RwMemLittleEndian32(void* mem, uint32 size);
void* RwMemRealToFloat32(void* mem, uint32 size);
void* RwMemFloat32ToReal(void* mem, uint32 size);
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);
RwBool _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB);
RwBool _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB);
int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void* object);
RwStream* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* object);
RwStream* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream, void* object);

namespace {
// RwError (baerr.h, size 0x08; canonical in RwTexture.h, which
// cannot be included next to RwClump.h — see RwBinFrame.h).
struct RwErrorStorage {
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwErrorStorage, 0x8);
VALIDATE_OFFSET(RwErrorStorage, errorCode, 0x4);
} // namespace

// ---- engine function table (offsets TERAMATI, names INFERENSI) --
template <typename Fn>
static Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(static_cast<char*>(RwEngineInstance) +
                                  offset);
}
using MallocFn = void* (*)(uint64 size);
using FreeFn = void (*)(void* ptr);

template <typename T>
static T& At(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
static const T& At(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// RwFrame fields this TU touches (layout in RwBinFrame.h).
static RwFrame* Parent(const RwFrame* f) { return At<RwFrame*>(f, 0x8); }
static RwFrame* Child(RwFrame* f) { return At<RwFrame*>(f, 0xB0); }
static RwFrame* Next(RwFrame* f) { return At<RwFrame*>(f, 0xB8); }
static RwMatrixTag* Modelling(RwFrame* f) {
    return reinterpret_cast<RwMatrixTag*>(static_cast<char*>(
        static_cast<void*>(f)) + 0x20);
}
static int32& ModellingFlags(RwFrame* f) { return At<int32>(f, 0x2C); }

static void SetError(int32 errorCode) {
    RwErrorStorage error;
    error.pluginID = 0;
    error.errorCode = errorCode;
    RwErrorSet(reinterpret_cast<RwError*>(&error));
}
static RwStream* WriteChunkHeader(RwStream* stream, int32 type,
                                  int32 size) {
    return _rwStreamWriteVersionedChunkHeader(stream, type, size,
                                              0x36003, 0xFFFF);
}
// Inlined _rwFrameListStreamGetSize body (also the size
// StreamWrite puts in its outer chunk header).
static int32 FrameListStreamSize(const rwFrameList* frameList) {
    int32 size = ((frameList->numFrames * 0x38) | 4) + 0xC;
    for (int32 i = 0; i < frameList->numFrames; ++i)
        size += _rwPluginRegistryGetSize(&frameTKList,
                                         frameList->frames[i]) +
                0xC;
    return size;
}

// ---- plugin stream registration -----------------------------------
RwBool RwFrameRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    return _rwPluginRegistryAddPluginStream(&frameTKList, pluginID,
                                            readCB, writeCB, getSizeCB);
}

RwBool RwFrameSetStreamAlwaysCallBack(
    uint32 pluginID, RwPluginDataChunkAlwaysCallBack alwaysCB) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(&frameTKList, pluginID,
                                              alwaysCB);
}

// ---- frame list -----------------------------------------------------
rwFrameList* _rwFrameListInitialize(rwFrameList* frameList,
                                    RwFrame* frame) {
    int32 numFrames = RwFrameCount(frame);
    int64 size = static_cast<int64>(numFrames) * 8;
    RwFrame** frames = static_cast<RwFrame**>(
        EngineFn<MallocFn>(0x248)(static_cast<uint64>(size)));
    if (!frames) {
        SetError(_rwerror(0x80000013, size));
        return nullptr;
    }
    RwFrame** cursor = frames;
    rwFrameListMakeBreadthFirst(&cursor, frame);
    frameList->numFrames = numFrames;
    frameList->frames = frames;
    return frameList;
}

// Despite the name: emit frame, recurse into next sibling, then
// descend to child and repeat (TERAMATI order).
static RWBINFRAME_NOINLINE void
rwFrameListMakeBreadthFirst(RwFrame*** frameList, RwFrame* frame) {
    while (frame) {
        *(*frameList)++ = frame;
        rwFrameListMakeBreadthFirst(frameList, Next(frame));
        frame = Child(frame);
    }
}

RwBool _rwFrameListFindFrame(const rwFrameList* frameList,
                             const RwFrame* frame, int32* index) {
    for (int32 i = 0; i < frameList->numFrames; ++i) {
        if (frameList->frames[i] == frame) {
            *index = i;
            return 1;
        }
    }
    return 0;
}

rwFrameList* _rwFrameListDeinitialize(rwFrameList* frameList) {
    if (frameList->numFrames) {
        EngineFn<FreeFn>(0x250)(frameList->frames);
        frameList->frames = nullptr;
    }
    return frameList; // numFrames deliberately kept (quirk)
}

int32 _rwFrameListStreamGetSize(const rwFrameList* frameList) {
    return FrameListStreamSize(frameList);
}

const rwFrameList* _rwFrameListStreamWrite(
    const rwFrameList* frameList, RwStream* stream) {
    if (!WriteChunkHeader(stream, 0xE, FrameListStreamSize(frameList)))
        return nullptr;
    if (!WriteChunkHeader(stream, 1,
                          (frameList->numFrames * 0x38) | 4))
        return nullptr;
    int32 numFrames = frameList->numFrames;
    RwMemLittleEndian32(&numFrames, 4);
    if (!RwStreamWrite(stream, &numFrames, 4))
        return nullptr;
    for (int32 i = 0; i < frameList->numFrames; ++i) {
        RwFrame* frame = frameList->frames[i];
        rwFrameChunkInfo chunk;
        chunk.right = At<RwV3d>(frame, 0x20);
        chunk.up = At<RwV3d>(frame, 0x30);
        chunk.at = At<RwV3d>(frame, 0x40);
        chunk.pos = At<RwV3d>(frame, 0x50);
        RwFrame* parent = Parent(frame);
        if (!parent) {
            chunk.parentIndex = -1;
        } else if (!_rwFrameListFindFrame(frameList, parent,
                                          &chunk.parentIndex)) {
            return nullptr; // parent outside the list
        }
        RwMemRealToFloat32(&chunk.right, 0xC);
        RwMemRealToFloat32(&chunk.up, 0xC);
        RwMemRealToFloat32(&chunk.at, 0xC);
        RwMemRealToFloat32(&chunk.pos, 0xC);
        chunk.matrixFlags = ModellingFlags(frame);
        RwMemLittleEndian32(&chunk, 0x38);
        if (!RwStreamWrite(stream, &chunk, 0x38))
            return nullptr;
    }
    for (int32 i = 0; i < frameList->numFrames; ++i) {
        if (!_rwPluginRegistryWriteDataChunks(&frameTKList, stream,
                                              frameList->frames[i]))
            return nullptr;
    }
    return frameList;
}

rwFrameList* _rwFrameListStreamRead(RwStream* stream,
                                    rwFrameList* frameList) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    if (((version - 0x34000u) >> 2) > 0x800u) {
        SetError(_rwerror(0x80000004));
        return nullptr;
    }
    int32 numFrames;
    if (RwStreamRead(stream, &numFrames, 4) != 4)
        return nullptr;
    RwMemNative32(&numFrames, 4);
    frameList->numFrames = numFrames;
    int64 size = static_cast<int64>(numFrames) * 8;
    frameList->frames = static_cast<RwFrame**>(
        EngineFn<MallocFn>(0x248)(static_cast<uint64>(size)));
    if (!frameList->frames) {
        SetError(_rwerror(0x80000013, size));
        return nullptr;
    }
    for (int32 i = 0; i < numFrames; ++i) {
        rwFrameChunkInfo chunk;
        if (RwStreamRead(stream, &chunk, 0x38) != 0x38) {
            // Created frames leak; frames pointer left dangling.
            EngineFn<FreeFn>(0x250)(frameList->frames);
            return nullptr;
        }
        RwMemNative32(&chunk, 0x38);
        RwMemFloat32ToReal(&chunk.right, 0xC);
        RwMemFloat32ToReal(&chunk.up, 0xC);
        RwMemFloat32ToReal(&chunk.at, 0xC);
        RwMemFloat32ToReal(&chunk.pos, 0xC);
        RwFrame* frame = RwFrameCreate();
        if (!frame) {
            EngineFn<FreeFn>(0x250)(frameList->frames);
            return nullptr;
        }
        At<RwV3d>(frame, 0x20) = chunk.right;
        At<RwV3d>(frame, 0x30) = chunk.up;
        At<RwV3d>(frame, 0x40) = chunk.at;
        At<RwV3d>(frame, 0x50) = chunk.pos;
        // Streamed matrixFlags ignored; keep the identity bits
        // only for a near-orthonormal modelling matrix.
        int32 mask = static_cast<int32>(0xFFFDFFFCu);
        if (!(_rwMatrixNormalError(Modelling(frame)) > 0.01f) &&
            !(_rwMatrixOrthogonalError(Modelling(frame)) > 0.01f) &&
            !(_rwMatrixDeterminant(Modelling(frame)) < 0.99f))
            mask = static_cast<int32>(0xFFFDFFFFu);
        ModellingFlags(frame) &= mask;
        frameList->frames[i] = frame;
        if (chunk.parentIndex >= 0) // no bounds check (quirk)
            RwFrameAddChild(frameList->frames[chunk.parentIndex],
                            frame);
    }
    for (int32 i = 0; i < numFrames; ++i) {
        if (!_rwPluginRegistryReadDataChunks(&frameTKList, stream,
                                             frameList->frames[i]))
            return nullptr; // everything leaks (quirk)
    }
    return frameList;
}
