// RwMatList.cpp — see RwMatList.h. Bodies from the arm64
// disassembly of RWMBR/SDK/world/bamatlst.cpp in the locked
// target (0x2BECC0..0x2BF67C). Status: reversed, NOT verified.

#include "RwMatList.h"

// --- externals (exact original mangling, TERAMATI via
// PLT/GOT relocations; RpMaterial* reversed in RpMaterial.cpp,
// stream functions declared here as in RtAnim.cpp/RpHAnim.cpp) -
extern "C" void* RwEngineInstance; // 0x89A358
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
RwStream* RwStreamReadInt32(RwStream* stream, int32* data,
                            uint32 length);
RwStream* RwStreamWriteInt32(RwStream* stream, const int32* data,
                             uint32 length);
RwStream* _rwStreamWriteVersionedChunkHeader(RwStream* stream,
                                             int32 type,
                                             int32 size,
                                             uint32 version,
                                             uint32 buildNum);
void RwErrorSet(RwError* error);
int32 _rwerror(int32 code, ...);

namespace {

template <typename Fn>
Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
using MallocFn = void* (*)(uint64 size);
using FreeFn = void (*)(void* ptr);
using ReallocFn = void* (*)(void* ptr, uint64 size);

void* EngineMalloc(uint64 size) {
    return EngineFn<MallocFn>(0x248)(size);
}
void EngineFree(void* ptr) { EngineFn<FreeFn>(0x250)(ptr); }
void* EngineRealloc(void* ptr, uint64 size) {
    return EngineFn<ReallocFn>(0x258)(ptr, size);
}

// Allocation-failure report (TERAMATI identical sequence):
// pluginID 0, errorCode from _rwerror(0x80000013, byteSize).
void ReportAllocFailure(int64 byteSize) {
    RwError error = {0, _rwerror(static_cast<int32>(0x80000013u),
                                 byteSize)};
    RwErrorSet(&error);
}
void ReportVersionError() {
    RwError error = {0, _rwerror(static_cast<int32>(0x80000004u))};
    RwErrorSet(&error);
}
bool VersionOk(uint32 version) {
    return ((version - 0x34000u) >> 2) <= 0x800u;
}

// First-occurrence test shared by StreamGetSize/StreamWrite
// (TERAMATI backwards scan; index 0 is always unique).
bool IsFirstOccurrence(const RpMaterialList* matList, int32 index) {
    for (int32 i = index - 1; i >= 0; i--)
        if (matList->materials[i] == matList->materials[index])
            return false;
    return true;
}

// Stream size computation inlined into both StreamGetSize and
// StreamWrite (TERAMATI): numMaterials*4 + 0x10 plus, per
// distinct material, its stream size + 0xC chunk header.
int32 StreamSize(const RpMaterialList* matList) {
    int32 size = matList->numMaterials * 4 + 0x10;
    for (int32 i = 0; i < matList->numMaterials; i++)
        if (IsFirstOccurrence(matList, i))
            size += RpMaterialStreamGetSize(matList->materials[i]) +
                    0xC;
    return size;
}

} // namespace

// 0x2BECC0
RpMaterialList* _rpMaterialListDeinitialize(RpMaterialList* matList) {
    if (matList->materials) {
        for (int32 i = 0; i < matList->numMaterials; i++) {
            RpMaterialDestroy(matList->materials[i]);
            matList->materials[i] = nullptr;
        }
        EngineFree(matList->materials);
        matList->materials = nullptr;
    }
    // One 8-byte store zeroes numMaterials and space (quirk:
    // also when materials was already null).
    matList->numMaterials = 0;
    matList->space = 0;
    return matList;
}

// 0x2BED34
RpMaterialList* _rpMaterialListInitialize(RpMaterialList* matList) {
    matList->materials = nullptr;
    matList->numMaterials = 0;
    matList->space = 0;
    return matList;
}

// 0x2BED3C (tail call; 32-bit count << 3, TERAMATI)
RpMaterial** _rpMaterialListAlloc(uint32 numMaterials) {
    return static_cast<RpMaterial**>(
        EngineMalloc(static_cast<uint32>(numMaterials << 3)));
}

// 0x2BED54
RpMaterialList* _rpMaterialListCopy(RpMaterialList* dstMatList,
                                    const RpMaterialList* srcMatList) {
    dstMatList->numMaterials = srcMatList->numMaterials;
    dstMatList->materials = nullptr;
    dstMatList->space = srcMatList->space;
    if (!srcMatList->materials)
        return dstMatList; // counts copied, no array (quirk)
    dstMatList->materials = static_cast<RpMaterial**>(EngineMalloc(
        static_cast<uint32>(srcMatList->space << 3)));
    if (!dstMatList->materials) {
        ReportAllocFailure(static_cast<int64>(dstMatList->space)
                           << 3);
        return nullptr; // counts left set (quirk)
    }
    int32 i = 0;
    for (; i < dstMatList->numMaterials; i++) {
        dstMatList->materials[i] = srcMatList->materials[i];
        RpMaterial* material = dstMatList->materials[i];
        material->refCount = static_cast<int16>(
            static_cast<uint16>(material->refCount) + 1);
    }
    for (; i < dstMatList->space; i++)
        dstMatList->materials[i] = nullptr;
    return dstMatList;
}

// 0x2BEE94 (no bounds check, TERAMATI)
RpMaterial* _rpMaterialListGetMaterial(const RpMaterialList* matList,
                                       int32 matIndex) {
    return matList->materials[matIndex];
}

// 0x2BEEA0
RpMaterialList* _rpMaterialListSetSize(RpMaterialList* matList,
                                       int32 size) {
    if (matList->space >= size)
        return matList;
    const int64 byteSize = static_cast<int64>(size) << 3;
    void* materials =
        matList->materials
            ? EngineRealloc(matList->materials,
                            static_cast<uint64>(byteSize))
            : EngineMalloc(static_cast<uint64>(byteSize));
    if (!materials) {
        ReportAllocFailure(byteSize);
        return nullptr; // list untouched (quirk)
    }
    matList->materials = static_cast<RpMaterial**>(materials);
    matList->space = size;
    return matList;
}

// 0x2BEF40
int32 _rpMaterialListAppendMaterial(RpMaterialList* matList,
                                    RpMaterial* material) {
    if (matList->space <= matList->numMaterials) {
        const uint32 newSpace =
            static_cast<uint32>(matList->space + 20);
        const uint64 byteSize = static_cast<uint64>(newSpace) << 3;
        void* materials =
            matList->materials
                ? EngineRealloc(matList->materials, byteSize)
                : EngineMalloc(static_cast<uint32>(newSpace << 3));
        if (!materials) {
            ReportAllocFailure(static_cast<int64>(byteSize));
            return -1; // list untouched (quirk)
        }
        matList->materials = static_cast<RpMaterial**>(materials);
        matList->space = static_cast<int32>(newSpace);
    }
    const int32 index = matList->numMaterials;
    matList->materials[index] = material;
    material->refCount = static_cast<int16>(
        static_cast<uint16>(material->refCount) + 1);
    matList->numMaterials = index + 1;
    return index;
}

// 0x2BF024 (backwards scan: last match wins; returns
// numMaterials - 1 when numMaterials <= 0, quirk)
int32 _rpMaterialListFindMaterialIndex(const RpMaterialList* matList,
                                       const RpMaterial* material) {
    for (int32 i = matList->numMaterials - 1; i >= 0; i--)
        if (matList->materials[i] == material)
            return i;
    return matList->numMaterials <= 0 ? matList->numMaterials - 1
                                      : -1;
}

// 0x2BF05C
int32 _rpMaterialListStreamGetSize(const RpMaterialList* matList) {
    return StreamSize(matList);
}

// 0x2BF100
const RpMaterialList* _rpMaterialListStreamWrite(
    const RpMaterialList* matList, RwStream* stream) {
    if (!_rwStreamWriteVersionedChunkHeader(
            stream, 8, StreamSize(matList), 0x36003, 0xFFFF))
        return nullptr;
    if (!_rwStreamWriteVersionedChunkHeader(
            stream, 1, matList->numMaterials * 4 + 4, 0x36003,
            0xFFFF))
        return nullptr;
    if (!RwStreamWriteInt32(stream, &matList->numMaterials, 4))
        return nullptr;
    // Wire index per entry: previous index of the same
    // material, or -1 for a first occurrence (TERAMATI
    // backwards scan, last previous match wins).
    for (int32 i = 0; i < matList->numMaterials; i++) {
        int32 index = -1;
        for (int32 j = i - 1; j >= 0; j--) {
            if (matList->materials[j] == matList->materials[i]) {
                index = j;
                break;
            }
        }
        if (!RwStreamWriteInt32(stream, &index, 4))
            return nullptr;
    }
    for (int32 i = 0; i < matList->numMaterials; i++) {
        if (IsFirstOccurrence(matList, i) &&
            !RpMaterialStreamWrite(matList->materials[i], stream))
            return nullptr;
    }
    return matList;
}

// 0x2BF32C
RpMaterialList* _rpMaterialListStreamRead(RwStream* stream,
                                          RpMaterialList* matList) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr; // list untouched (quirk)
    if (!VersionOk(version)) {
        ReportVersionError();
        return nullptr; // list untouched (quirk)
    }
    int32 numMaterials;
    if (!RwStreamReadInt32(stream, &numMaterials, 4))
        return nullptr; // list untouched (quirk)
    _rpMaterialListInitialize(matList);
    if (numMaterials == 0)
        return matList;
    if (numMaterials >= 1) {
        const int64 byteSize = static_cast<int64>(numMaterials) << 3;
        matList->materials = static_cast<RpMaterial**>(
            EngineMalloc(static_cast<uint64>(byteSize)));
        if (!matList->materials) {
            ReportAllocFailure(byteSize);
            _rpMaterialListDeinitialize(matList);
            return nullptr;
        }
        matList->space = numMaterials;
    }
    // Negative count reaches here with no array (quirk); the
    // index allocation result is never checked (TERAMATI).
    int32* indices = static_cast<int32*>(EngineMalloc(
        static_cast<uint64>(static_cast<int64>(numMaterials) << 2)));
    if (!RwStreamReadInt32(
            stream, indices,
            static_cast<uint32>(numMaterials << 2))) {
        EngineFree(indices);
        _rpMaterialListDeinitialize(matList);
        return nullptr;
    }
    for (int32 i = 0; i < numMaterials; i++) {
        RpMaterial* material;
        const int32 index = indices[i];
        if (index >= 0) {
            material = matList->materials[index];
            material->refCount = static_cast<int16>(
                static_cast<uint16>(material->refCount) + 1);
        } else {
            if (!RwStreamFindChunk(stream, 7, nullptr, &version)) {
                EngineFree(indices);
                _rpMaterialListDeinitialize(matList);
                return nullptr;
            }
            if (!VersionOk(version)) {
                ReportVersionError();
                EngineFree(indices);
                _rpMaterialListDeinitialize(matList);
                return nullptr;
            }
            material = RpMaterialStreamRead(stream);
            if (!material) {
                EngineFree(indices);
                _rpMaterialListDeinitialize(matList);
                return nullptr;
            }
        }
        _rpMaterialListAppendMaterial(matList, material);
        RpMaterialDestroy(material);
    }
    EngineFree(indices);
    return matList;
}
