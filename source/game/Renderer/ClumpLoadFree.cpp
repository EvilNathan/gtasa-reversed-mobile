#include "ClumpLoadFree.h"

#include <cstring>

#include "../Core/MemoryMgr.h" // CMemoryMgr::Malloc/Free

// Declared locally (see the header): identical signatures to
// RwBinary.h / RwStreamFree.h, which cannot be included here.
RwBool RwStreamFindChunk(RwStream* stream, uint32 type,
                         uint32* length, uint32* version);
uint32 RwStreamRead(RwStream* stream, void* buffer, uint32 length);
RwStream* RwStreamSkip(RwStream* stream, uint32 offset);

// Stream word at +0x10 (Type.memory.position) saved by Read1 /
// diffed by Read2 (TERAMATI offset/width).
static uint32& StreamWord(RwStream* stream) {
    return *reinterpret_cast<uint32*>(
        reinterpret_cast<char*>(stream) + 0x10);
}

// ---- file statics (TERAMATI addresses) ---------------------------
static RpClumpChunkInfo gClumpInfo;   // 0xD27E70
static rwFrameList gFrameList;        // 0xD27E80
static rpGeometryList gGeomList;      // 0xD27E90
static uint32 streamPosition;         // 0xD27EA0
static int32 numberGeometrys = 0;     // 0x88F5F0 (.data)

// Inlined at every cleanup site in the original: destroys the
// non-null geometries and frees the array, but only when
// numGeoms != 0 (a negative count frees without destroying);
// always zeroes numGeoms. The array pointer is left dangling.
static void GeometryListDeinitialize(rpGeometryList* list) {
    if (list->numGeoms != 0) {
        for (int32 i = 0; i < list->numGeoms; i++)
            if (list->geometries[i])
                RpGeometryDestroy(list->geometries[i]);
        CMemoryMgr::Free(list->geometries);
    }
    list->numGeoms = 0;
}

// 0x6F4648
bool RpClumpStreamReadAtomics(RwStream* /*stream*/,
                              RpAtomic* (* /*callback*/)(RpAtomic*)) {
    return true;
}

// 0x6F4904
static RpAtomic* ClumpAtomicGtaStreamRead(RwStream* stream,
                                          rwFrameList* frameList,
                                          rpGeometryList* geometryList) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    rpAtomicChunkInfo info;
    if (RwStreamRead(stream, &info, length) != length)
        return nullptr;
    RpAtomic* atomic = RpAtomicCreate();
    if (!atomic)
        return nullptr;
    atomic->pad00[2] = static_cast<uint8>(info.flags); // object.flags
    if (frameList->numFrames != 0)
        RpAtomicSetFrame(atomic, frameList->frames[info.frameIndex]);
    if (geometryList->numGeoms != 0) {
        RpAtomicSetGeometry(
            atomic, geometryList->geometries[info.geometryIndex], 0);
        return atomic;
    }
    if (!RwStreamFindChunk(stream, 0xF, nullptr, &version)) {
        RpAtomicDestroy(atomic);
        return nullptr;
    }
    RpGeometry* geometry = RpGeometryStreamRead(stream);
    if (!geometry) {
        RpAtomicDestroy(atomic);
        return nullptr;
    }
    RpAtomicSetGeometry(atomic, geometry, 0);
    RpGeometryDestroy(geometry);
    return atomic;
}

// 0x6F4650
RpClump* RpClumpGtaStreamRead(RwStream* stream) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return nullptr;
    RpClumpChunkInfo clumpInfo;
    if (RwStreamRead(stream, &clumpInfo, sizeof(clumpInfo)) !=
        sizeof(clumpInfo))
        return nullptr;
    RpClump* clump = RpClumpCreate();
    if (!clump)
        return nullptr;
    if (!RwStreamFindChunk(stream, 0xE, nullptr, &version))
        return nullptr; // clump leaked (quirk)
    rwFrameList frameList;
    if (!_rwFrameListStreamRead(stream, &frameList)) {
        RpClumpDestroy(clump);
        return nullptr;
    }
    rpGeometryList geometryList;
    if (!RwStreamFindChunk(stream, 0x1A, nullptr, &version))
        goto failFrame;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        goto failFrame; // geometries not yet allocated
    if (RwStreamRead(stream, &geometryList.numGeoms, 4) != 4)
        goto failFrame;
    if (geometryList.numGeoms < 1) {
        geometryList.geometries = nullptr;
    } else {
        geometryList.geometries = static_cast<RpGeometry**>(
            CMemoryMgr::Malloc(static_cast<int64>(geometryList.numGeoms) *
                               sizeof(void*)));
        if (!geometryList.geometries)
            goto failFrame;
        for (int32 i = 0; i < geometryList.numGeoms; i++) {
            if (!RwStreamFindChunk(stream, 0xF, nullptr, &version))
                goto failFrame; // array + read geometries leaked
            geometryList.geometries[i] = RpGeometryStreamRead(stream);
            if (!geometryList.geometries[i])
                goto failFrame; // array + read geometries leaked
        }
    }
    clump->object.parent = frameList.frames[0];
    for (int32 i = 0; i < clumpInfo.numAtomics; i++) {
        RpAtomic* atomic = nullptr;
        if (RwStreamFindChunk(stream, 0x14, nullptr, &version))
            atomic =
                ClumpAtomicGtaStreamRead(stream, &frameList,
                                         &geometryList);
        if (!atomic) {
            GeometryListDeinitialize(&geometryList);
            _rwFrameListDeinitialize(&frameList);
            RpClumpDestroy(clump);
            return nullptr;
        }
        RpClumpAddAtomic(clump, atomic);
    }
    GeometryListDeinitialize(&geometryList);
    _rwFrameListDeinitialize(&frameList);
    return clump;
failFrame:
    _rwFrameListDeinitialize(&frameList);
    RpClumpDestroy(clump);
    return nullptr;
}

// 0x6F4A10
bool RpClumpGtaStreamRead1(RwStream* stream) {
    uint32 length;
    uint32 version;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        return false;
    if (RwStreamRead(stream, &gClumpInfo, sizeof(gClumpInfo)) !=
        sizeof(gClumpInfo))
        return false;
    if (!RwStreamFindChunk(stream, 0xE, nullptr, &version))
        return false;
    if (!_rwFrameListStreamRead(stream, &gFrameList))
        return false;
    if (!RwStreamFindChunk(stream, 0x1A, nullptr, &version))
        goto failFrame;
    numberGeometrys = 0;
    if (!RwStreamFindChunk(stream, 1, &length, &version))
        goto failFrame;
    int32 numGeoms;
    if (RwStreamRead(stream, &numGeoms, 4) != 4)
        goto failFrame;
    numberGeometrys = numGeoms / 2;
    gGeomList.numGeoms = numGeoms;
    if (gGeomList.numGeoms < 1) {
        gGeomList.geometries = nullptr;
    } else {
        gGeomList.geometries = static_cast<RpGeometry**>(
            CMemoryMgr::Malloc(static_cast<int64>(gGeomList.numGeoms) *
                               sizeof(void*)));
        if (!gGeomList.geometries)
            goto failFrame; // counts left set (quirk)
        std::memset(gGeomList.geometries, 0,
                    gGeomList.numGeoms * sizeof(void*));
    }
    for (int32 i = 0; i < numberGeometrys; i++) {
        if (!RwStreamFindChunk(stream, 0xF, nullptr, &version))
            goto failFrame; // geometries leaked for CancelStream
        gGeomList.geometries[i] = RpGeometryStreamRead(stream);
        if (!gGeomList.geometries[i])
            goto failFrame; // geometries leaked for CancelStream
    }
    streamPosition = StreamWord(stream);
    return true;
failFrame:
    _rwFrameListDeinitialize(&gFrameList);
    return false;
}

// 0x6F4BBC
RpClump* RpClumpGtaStreamRead2(RwStream* stream) {
    RpClump* clump = RpClumpCreate();
    if (!clump)
        return nullptr; // globals untouched (quirk)
    RwStreamSkip(stream, streamPosition - StreamWord(stream));
    for (int32 i = numberGeometrys; i < gGeomList.numGeoms; i++) {
        uint32 version;
        if (!RwStreamFindChunk(stream, 0xF, nullptr, &version) ||
            !(gGeomList.geometries[i] = RpGeometryStreamRead(stream))) {
            GeometryListDeinitialize(&gGeomList);
            _rwFrameListDeinitialize(&gFrameList);
            RpClumpDestroy(clump);
            return nullptr;
        }
    }
    clump->object.parent = gFrameList.frames[0];
    for (int32 i = 0; i < gClumpInfo.numAtomics; i++) {
        uint32 version;
        RpAtomic* atomic = nullptr;
        if (RwStreamFindChunk(stream, 0x14, nullptr, &version))
            atomic =
                ClumpAtomicGtaStreamRead(stream, &gFrameList, &gGeomList);
        if (!atomic) {
            GeometryListDeinitialize(&gGeomList);
            _rwFrameListDeinitialize(&gFrameList);
            RpClumpDestroy(clump);
            return nullptr;
        }
        RpClumpAddAtomic(clump, atomic);
    }
    GeometryListDeinitialize(&gGeomList);
    _rwFrameListDeinitialize(&gFrameList);
    return clump;
}

// 0x6F4E38
void RpClumpGtaCancelStream() {
    GeometryListDeinitialize(&gGeomList);
    _rwFrameListDeinitialize(&gFrameList);
    gFrameList.numFrames = 0;
}
