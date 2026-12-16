// RwStreamFree — RWMBR/SDK/src/plcore/bastream.cpp, see
// RwStreamFree.h for layouts, statics and quirks. Status:
// reversed, NOT yet verified on device.
#include "RwStreamFree.h"

#include <cstring>

// Externals (other TUs, mangling TERAMATI via PLT).
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);

// TU statics (addresses TERAMATI via nm/DWARF).
static int32 _rwStreamFreeListBlockSize = 16;      // 0x85AC64
static int32 _rwStreamFreeListPreallocBlocks = 1;  // 0x85AC68
static RwFreeList _rwStreamFreeList;               // 0x89A8D8
static RwModuleInfo streamModule;                  // 0x89A910

namespace {

// RwGlobals fields by TERAMATI offset (full layout in
// RwDevice.h, not includable here — see RwStreamFree.h).
char* Engine() { return static_cast<char*>(RwEngineInstance); }
RwFileFunctions& FileFuncs() {
    return *reinterpret_cast<RwFileFunctions*>(Engine() + 0x178);
}
RwMemoryFunctions& MemoryFuncs() {
    return *reinterpret_cast<RwMemoryFunctions*>(Engine() + 0x248);
}
using MemoryAllocFn = void* (*)(RwFreeList* freeList);
using MemoryFreeFn = RwFreeList* (*)(RwFreeList* freeList,
                                     void* entry);
MemoryAllocFn MemoryAlloc() {
    return *reinterpret_cast<MemoryAllocFn*>(Engine() + 0x268);
}
MemoryFreeFn MemoryFree() {
    return *reinterpret_cast<MemoryFreeFn*>(Engine() + 0x270);
}
RwFreeList*& StreamFreeListSlot() {
    return *reinterpret_cast<RwFreeList**>(
        Engine() + streamModule.globalsOffset);
}

void SetError(int32 pluginID, int32 errorCode) {
    RwError error;
    error.pluginID = pluginID;
    error.errorCode = _rwerror(errorCode);
    RwErrorSet(&error);
}
void SetErrorArg(int32 pluginID, int32 errorCode, uint32 arg) {
    RwError error;
    error.pluginID = pluginID;
    error.errorCode = _rwerror(errorCode, arg);
    RwErrorSet(&error);
}

} // namespace

void RwStreamSetFreeListCreateParams(int32 blockSize,
                                     int32 numBlocksToPrealloc) {
    _rwStreamFreeListBlockSize = blockSize;
    _rwStreamFreeListPreallocBlocks = numBlocksToPrealloc;
}

void* _rwStreamModuleOpen(void* instance, int32 offset,
                          int32 /*size*/) {
    streamModule.globalsOffset = offset;
    RwFreeList* freeList = RwFreeListCreateAndPreallocateSpace(
        0x40, _rwStreamFreeListBlockSize, 4,
        _rwStreamFreeListPreallocBlocks, &_rwStreamFreeList);
    StreamFreeListSlot() = freeList;
    if (!freeList)
        return nullptr;
    ++streamModule.numInstances;
    return instance;
}

void* _rwStreamModuleClose(void* instance, int32 /*offset*/,
                           int32 /*size*/) {
    if (StreamFreeListSlot())
        RwFreeListDestroy(StreamFreeListSlot());
    --streamModule.numInstances;
    return instance;
}

RwStream* _rwStreamInitialize(RwStream* stream, RwBool rwOwned,
                              RwStreamType type,
                              RwStreamAccessType accessType,
                              const void* pData) {
    if (!stream)
        return nullptr;
    // Stored before any validation (quirk); position is
    // never touched by this TU.
    stream->type = type;
    stream->accessType = accessType;
    stream->rwOwned = rwOwned;
    switch (type) {
    case rwSTREAMFILE:
        if (FileFuncs().rwftell(const_cast<void*>(pData)) == -1)
            return nullptr; // no error set (quirk)
        stream->Type.file.constfpFile = pData;
        return stream;
    case rwSTREAMFILENAME: {
        const char* mode;
        switch (accessType) {
        case rwSTREAMREAD:
            mode = "rb";
            break;
        case rwSTREAMWRITE:
            mode = "wb";
            break;
        case rwSTREAMAPPEND:
            mode = "ab";
            break;
        default:
            SetError(0, 0xD);
            return nullptr;
        }
        void* fp = FileFuncs().rwfopen(
            static_cast<const char*>(pData), mode);
        if (!fp)
            return nullptr; // no error set (quirk)
        stream->Type.file.fpFile = fp;
        return stream;
    }
    case rwSTREAMMEMORY: {
        const RwMemory* memory =
            static_cast<const RwMemory*>(pData);
        switch (accessType) {
        case rwSTREAMREAD:
            stream->Type.memory.position = 0;
            stream->Type.memory.nSize = memory->length;
            stream->Type.memory.memBlock = memory->start;
            return stream;
        case rwSTREAMWRITE:
            // pData ignored entirely (quirk).
            stream->Type.memory.position = 0;
            stream->Type.memory.nSize = 0;
            stream->Type.memory.memBlock = nullptr;
            return stream;
        case rwSTREAMAPPEND:
            stream->Type.memory.position = memory->length;
            stream->Type.memory.nSize = memory->length;
            stream->Type.memory.memBlock = memory->start;
            return stream;
        default:
            SetError(0, 0xD);
            return nullptr;
        }
    }
    case rwSTREAMCUSTOM:
        stream->Type.custom =
            *static_cast<const RwStreamCustom*>(pData);
        return stream;
    default:
        SetError(0, 0xE);
        return nullptr;
    }
}

uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length) {
    switch (stream->type) {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME: {
        void* fp = stream->Type.file.fpFile;
        uint32 nBytesRead = static_cast<uint32>(
            FileFuncs().rwfread(buffer, 1, length, fp));
        if (nBytesRead != length) {
            if (FileFuncs().rwfeof(fp))
                SetError(0, 5);
            else
                SetError(0, static_cast<int32>(0x8000001Au));
        }
        return nBytesRead;
    }
    case rwSTREAMMEMORY: {
        RwStreamMemory& memory = stream->Type.memory;
        uint32 available = memory.nSize - memory.position;
        if (available < length) {
            SetError(1, 5); // pluginID 1 here only (quirk)
            length = available;
        }
        std::memcpy(buffer, memory.memBlock + memory.position,
                    length);
        memory.position += length;
        return length;
    }
    case rwSTREAMCUSTOM:
        return stream->Type.custom.sfnread(
            stream->Type.custom.data, buffer, length);
    default:
        SetError(0, 0xE);
        return 0;
    }
}

RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length) {
    switch (stream->type) {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME: {
        uint32 nBytesWritten = static_cast<uint32>(
            FileFuncs().rwfwrite(buffer, 1, length,
                                 stream->Type.file.fpFile));
        if (nBytesWritten != length) {
            SetError(0, static_cast<int32>(0x8000001Cu));
            return nullptr;
        }
        return stream;
    }
    case rwSTREAMMEMORY: {
        RwStreamMemory& memory = stream->Type.memory;
        uint8* memBlock = memory.memBlock;
        uint32 nSize;
        if (!memBlock) {
            memBlock = static_cast<uint8*>(
                MemoryFuncs().rwmalloc(0x200));
            memory.memBlock = memBlock;
            if (!memBlock) {
                SetErrorArg(0, static_cast<int32>(0x80000013u),
                            0x200);
                return nullptr;
            }
            nSize = 0x200;
            memory.nSize = nSize;
        } else {
            nSize = memory.nSize;
        }
        if (nSize - memory.position < length) {
            uint32 grow = length > 0x200 ? length : 0x200;
            uint32 newSize = nSize + grow;
            uint8* pData = static_cast<uint8*>(
                MemoryFuncs().rwrealloc(memBlock, newSize));
            if (!pData) {
                // Growth amount, not new size (quirk).
                SetErrorArg(0, static_cast<int32>(0x80000013u),
                            newSize - nSize);
                return nullptr;
            }
            memBlock = pData;
            memory.memBlock = pData;
            memory.nSize = newSize;
        }
        std::memcpy(memBlock + memory.position, buffer, length);
        memory.position += length;
        return stream;
    }
    case rwSTREAMCUSTOM:
        return stream->Type.custom.sfnwrite(
                   stream->Type.custom.data, buffer, length)
                   ? stream
                   : nullptr;
    default:
        SetError(0, 0xE);
        return nullptr;
    }
}

RwStream* RwStreamSkip(RwStream* stream, uint32 offset) {
    if (!offset)
        return stream; // type not validated (quirk)
    switch (stream->type) {
    case rwSTREAMFILE:
    case rwSTREAMFILENAME: {
        void* fp = stream->Type.file.fpFile;
        if (!FileFuncs().rwfseek(fp, static_cast<long>(offset),
                                 1)) // SEEK_CUR
            return stream;
        if (FileFuncs().rwfeof(fp))
            SetError(0, 5);
        // feof clear: null with no error (quirk).
        return nullptr;
    }
    case rwSTREAMMEMORY: {
        RwStreamMemory& memory = stream->Type.memory;
        uint32 newPosition = memory.position + offset;
        if (newPosition <= memory.nSize) {
            memory.position = newPosition;
            return stream;
        }
        memory.position = memory.nSize;
        SetError(0, 5);
        return nullptr;
    }
    case rwSTREAMCUSTOM:
        return stream->Type.custom.sfnskip(
                   stream->Type.custom.data, offset)
                   ? stream
                   : nullptr;
    default:
        SetError(0, 0xE);
        return nullptr;
    }
}

RwBool RwStreamClose(RwStream* stream, void* pData) {
    RwBool result;
    switch (stream->type) {
    case rwSTREAMFILE:
        result = 1; // never fclosed (quirk)
        break;
    case rwSTREAMFILENAME:
        result = FileFuncs().rwfclose(stream->Type.file.fpFile) == 0;
        break;
    case rwSTREAMMEMORY:
        result = 1;
        if (pData && stream->accessType != rwSTREAMREAD) {
            RwMemory* memory = static_cast<RwMemory*>(pData);
            memory->start = stream->Type.memory.memBlock;
            // position, not nSize (quirk).
            memory->length = stream->Type.memory.position;
        }
        break;
    case rwSTREAMCUSTOM:
        if (stream->Type.custom.sfnclose)
            stream->Type.custom.sfnclose(
                stream->Type.custom.data); // return ignored
        result = 1;
        break;
    default:
        SetError(0, 0xE);
        return 0; // rwOwned stream not freed (quirk)
    }
    if (stream->rwOwned)
        MemoryFree()(StreamFreeListSlot(), stream);
    return result;
}

RwStream* RwStreamOpen(RwStreamType type,
                       RwStreamAccessType accessType,
                       const void* pData) {
    RwStream* stream =
        static_cast<RwStream*>(MemoryAlloc()(StreamFreeListSlot()));
    if (!_rwStreamInitialize(stream, 1, type, accessType, pData)) {
        // Frees nullptr too when allocation failed (quirk).
        MemoryFree()(StreamFreeListSlot(), stream);
        return nullptr;
    }
    return stream;
}
