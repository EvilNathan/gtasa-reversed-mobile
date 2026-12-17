// RwBinMatrix.cpp — see RwBinMatrix.h. Bodies from the arm64
// disassembly of RWMBR/SDK/src/plcore/babinmtx.cpp in the locked
// target (0x27CDC8..0x27D1F8). Status: reversed, NOT verified.

#include "RwBinMatrix.h"

// ---- externals (other TUs, mangling TERAMATI) --------------------
// Already reversed: RwMatrixOrthoNormalize/RwMatrixCreate
// (RwMatrix.cpp, declared in RwMatrix.h), the RwMem*/chunk
// helpers (RwBinary.cpp). Stream/error bodies live elsewhere.
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamWrite(RwStream* stream, const void* buffer,
                        uint32 length);
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
RwStream* RwStreamSkip(RwStream* stream, uint32 length);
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

namespace {
// RwError (baerr.h, size 0x08; canonical in RwTexture.h, which
// is not included next to RwMatrix.h — see RwBinMatrix.h).
struct RwErrorStorage {
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwErrorStorage, 0x8);
VALIDATE_OFFSET(RwErrorStorage, errorCode, 0x4);

void SetError(int32 errorCode) {
    RwErrorStorage error;
    error.pluginID = 0;
    error.errorCode = errorCode;
    RwErrorSet(reinterpret_cast<RwError*>(&error));
}
RwStream* WriteChunkHeader(RwStream* stream, int32 type,
                           int32 size) {
    return _rwStreamWriteVersionedChunkHeader(stream, type, size,
                                              0x36003, 0xFFFF);
}
void ConvertToStream(rwStreamMatrix& chunk) {
    RwMemRealToFloat32(&chunk.right, 0xC);
    RwMemRealToFloat32(&chunk.up, 0xC);
    RwMemRealToFloat32(&chunk.at, 0xC);
    RwMemRealToFloat32(&chunk.pos, 0xC);
}
void ConvertFromStream(rwStreamMatrix& chunk) {
    RwMemNative32(&chunk, 0x34);
    RwMemFloat32ToReal(&chunk.right, 0xC);
    RwMemFloat32ToReal(&chunk.up, 0xC);
    RwMemFloat32ToReal(&chunk.at, 0xC);
    RwMemFloat32ToReal(&chunk.pos, 0xC);
}
} // namespace

uint32 RwMatrixStreamGetSize(const RwMatrixTag* /*matrix*/) {
    return 0x40;
}

const RwMatrixTag* RwMatrixStreamWrite(const RwMatrixTag* matrix,
                                       RwStream* stream) {
    RwMatrixTag copy;
    copy.flags = 0;
    if ((~matrix->flags & 3u) == 0)
        RwMatrixOrthoNormalize(&copy, matrix);
    else
        copy = *matrix;
    if (!WriteChunkHeader(stream, 0xD, 0x40) ||
        !WriteChunkHeader(stream, 1, 0x34)) {
        SetError(_rwerror(0x8000001C));
        return nullptr;
    }
    rwStreamMatrix chunk;
    chunk.right = copy.right;
    chunk.up = copy.up;
    chunk.at = copy.at;
    chunk.pos = copy.pos;
    chunk.type = static_cast<int32>(copy.flags & 3u);
    ConvertToStream(chunk);
    RwMemLittleEndian32(&chunk, 0x34);
    if (!RwStreamWrite(stream, &chunk, 0x34)) {
        SetError(_rwerror(0x8000001C));
        return nullptr;
    }
    return matrix;
}

RwMatrixChunkInfo* RwMatrixChunkInfoRead(RwStream* stream,
                                         rwStreamMatrix* matrix,
                                         int32* size) {
    uint32 length;
    if (!RwStreamFindChunk(stream, 1, &length, nullptr)) {
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    *matrix = rwStreamMatrix{};
    if (RwStreamRead(stream, matrix, 0x34) != 0x34) {
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    *size = static_cast<int32>(length + 0xC);
    RwStreamSkip(stream, length - 0x34); // result ignored (quirk)
    ConvertFromStream(*matrix);
    return matrix;
}

RwMatrixTag* RwMatrixStreamRead(RwStream* stream,
                                RwMatrixTag* matrix) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version)) {
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    if (((version - 0x34000u) >> 2) > 0x800u) {
        SetError(_rwerror(0x80000004));
        return nullptr;
    }
    rwStreamMatrix chunk{};
    // Reads length bytes into the 0x34 record, as the original
    // does (longer chunk overruns it — quirk, see header).
    if (RwStreamRead(stream, &chunk, length) != length) {
        SetError(_rwerror(0x8000001A));
        return nullptr;
    }
    ConvertFromStream(chunk);
    if (!matrix) {
        matrix = RwMatrixCreate();
        if (!matrix)
            return nullptr; // no error set here (quirk)
    }
    matrix->right = chunk.right;
    matrix->up = chunk.up;
    matrix->at = chunk.at;
    matrix->pos = chunk.pos;
    matrix->flags = static_cast<uint32>(chunk.type) & 3u;
    if (matrix->flags == 3)
        RwMatrixOrthoNormalize(matrix, matrix); // result ignored
    return matrix;
}
