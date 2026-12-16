#include "RwBinary.h"

#include <cstring>

// babinary.cpp reimplementation; see RwBinary.h for status/labels.

// ---- externals (other TUs, mangling TERAMATI) --------------------
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwStream* RwStreamSkip(RwStream* stream, uint32 length);
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);

namespace {

void SetError(int32 pluginID, int32 errorCode) {
    RwError error;
    error.pluginID = pluginID;
    error.errorCode = _rwerror(errorCode);
    RwErrorSet(&error);
}

// Library-ID decode shared by the three header readers (inlined
// in the original; TERAMATI bit math).
void DecodeVersion(uint32 libraryID, uint32* version,
                   uint32* buildNum) {
    if (libraryID >> 16) {
        if (version)
            *version = (((libraryID >> 14) & 0x3FF00u) + 0x30000u) |
                       ((libraryID >> 16) & 0x3Fu);
        if (buildNum)
            *buildNum = libraryID & 0xFFFFu;
    } else {
        if (version)
            *version = libraryID << 8;
        if (buildNum)
            *buildNum = 0;
    }
}

} // namespace

RwBool _rwStreamReadChunkHeader(RwStream* stream, uint32* type,
                                uint32* length, uint32* version,
                                uint32* buildNum) {
    uint32 header[3];
    if (RwStreamRead(stream, header, 0xC) != 0xC) {
        SetError(1, static_cast<int32>(0x8000001Au));
        return 0;
    }
    if (type)
        *type = header[0];
    if (length)
        *length = header[1];
    DecodeVersion(header[2], version, buildNum);
    return 1;
}

void* RwMemNative32(void* mem, uint32 /*size*/) { return mem; }
void* RwMemLittleEndian32(void* mem, uint32 /*size*/) { return mem; }
void* RwMemLittleEndian16(void* mem, uint32 /*size*/) { return mem; }
void* RwMemNative16(void* mem, uint32 /*size*/) { return mem; }
void* RwMemRealToFloat32(void* mem, uint32 /*size*/) { return mem; }
void* RwMemFloat32ToReal(void* mem, uint32 /*size*/) { return mem; }

RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type, int32 size,
                                             uint32 version,
                                             uint32 buildNum) {
    uint32 header[3];
    header[0] = static_cast<uint32>(type);
    header[1] = static_cast<uint32>(size);
    // TERAMATI: ((0x40000000 + (version << 14)) & 0xFFC00000) |
    // ((version & 0x3F) << 16) | (buildNum & 0xFFFF).
    header[2] = ((0x40000000u + (version << 14)) & 0xFFC00000u) |
                ((version & 0x3Fu) << 16) | (buildNum & 0xFFFFu);
    return RwStreamWrite(stream, header, 0xC);
}

RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version) {
    for (;;) {
        uint32 chunkType, chunkLength, chunkVersion;
        if (!_rwStreamReadChunkHeader(stream, &chunkType,
                                      &chunkLength, &chunkVersion,
                                      nullptr))
            return 0;
        // Quirk: unknown container-ish types abort the scan.
        if (chunkType != type && chunkType != 0x2Bu &&
            chunkType > 0x14u)
            return 0;
        if (chunkType == type) {
            if ((chunkVersion >> 14) <= 0xCu) {
                SetError(0, static_cast<int32>(0x80000004u));
                return 0;
            }
            if (length)
                *length = chunkLength;
            if (version)
                *version = chunkVersion < 0x36003u ? chunkVersion
                                                   : 0x36003u;
            return 1;
        }
        if (!RwStreamSkip(stream, chunkLength))
            return 0;
    }
}

RwStream* RwStreamWriteReal(RwStream* stream, const float* reals,
                            uint32 length) {
    const uint8* src = reinterpret_cast<const uint8*>(reals);
    while (length) {
        uint32 piece = length < 0x100u ? length : 0x100u;
        uint8 buffer[0x100];
        std::memcpy(buffer, src, piece);
        if (!RwStreamWrite(stream, buffer, piece))
            return nullptr;
        src += piece;
        length -= piece;
    }
    return stream;
}

RwStream* RwStreamWriteInt32(RwStream* stream, const int32* ints,
                             uint32 length) {
    RwStreamWrite(stream, ints, length); // result ignored (quirk)
    return stream;
}

RwStream* RwStreamWriteInt16(RwStream* stream, const int16* ints,
                             uint32 length) {
    RwStreamWrite(stream, ints, length); // result ignored (quirk)
    return stream;
}

namespace {
// Shared body of the three readers (identical in the original
// apart from the pointee type; TERAMATI).
RwStream* ReadTyped(RwStream* stream, void* data, uint32 length) {
    if (!RwStreamRead(stream, data, length)) {
        SetError(0, static_cast<int32>(0x8000001Au));
        return nullptr;
    }
    return stream;
}
} // namespace

RwStream* RwStreamReadInt16(RwStream* stream, int16* ints,
                            uint32 length) {
    return ReadTyped(stream, ints, length);
}

RwStream* RwStreamReadReal(RwStream* stream, float* reals,
                           uint32 length) {
    return ReadTyped(stream, reals, length);
}

RwStream* RwStreamReadInt32(RwStream* stream, int32* ints,
                            uint32 length) {
    return ReadTyped(stream, ints, length);
}

RwStream* RwStreamReadChunkHeaderInfo(RwStream* stream,
                                      RwChunkHeaderInfo* info) {
    // isComplex table for chunk types 5..0x1A at 0x713630
    // (TERAMATI rodata); every other type is 0.
    static const RwBool kIsComplex[0x16] = {
        1, 1, 1, 1, 1, 1, 1, 0, 0, 1, 1,
        1, 0, 1, 0, 1, 0, 0, 0, 0, 0, 1,
    };
    uint32 type, length;
    if (!_rwStreamReadChunkHeader(stream, &type, &length,
                                  &info->version, &info->buildNum))
        return nullptr;
    info->type = type;
    info->length = length;
    info->isComplex =
        (type - 5u <= 0x15u) ? kIsComplex[type - 5u] : 0;
    return stream;
}
