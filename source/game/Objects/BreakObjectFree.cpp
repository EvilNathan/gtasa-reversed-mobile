// The 8 free functions of Objects/BreakObject.cpp,
// reimplemented from the arm64 disassembly at
// 0x539370..0x539844 of the locked target build (see
// BreakObjectFree.h). Status: reversed, NOT yet verified on
// device.
#include "BreakObjectFree.h"

#include <cstddef>
#include <cstring>
#include <new>

// Not-yet-reversed RenderWare externals (TERAMATI PLT calls /
// relocations; addresses are the locked build's). RwStreamRead
// returns RwUInt32 in this build's DWARF, not RwStream* as
// some other TUs declare it; RwTextureDestroy returns RwBool
// (ProcObjects.cpp declares it void) — mangling is identical
// either way, results are ignored here as in the original.
uint32 RwStreamRead(RwStream* stream, void* data, uint32 length);
                                                            // 0x28091C
RwStream* RwStreamWrite(RwStream* stream, const void* data,
                        uint32 length);                     // 0x280A84
RwTexture* RwTextureRead(const char* name, const char* mask);
                                                            // 0x2742C8
RwBool RwTextureDestroy(RwTexture* texture);                // 0x273E2C
int32 RpGeometryRegisterPlugin(
    int32 size, uint32 pluginId,
    void* (*constructor)(void*, int32, int32),
    void* (*destructor)(void*, int32, int32),
    void* (*copy)(void*, const void*, int32, int32));       // 0x2BCF24
int32 RpGeometryRegisterPluginStream(
    uint32 pluginId,
    RwStream* (*read)(RwStream*, int32, void*, int32, int32),
    RwStream* (*write)(RwStream*, int32, const void*, int32,
                       int32),
    int32 (*getSize)(const void*, int32, int32));           // 0x2BCF5C

// .bss in the original: zero until PluginAttach stores the
// registered offset.
int32 g_BreakablePlugin;

// The plugin slot: object + g_BreakablePlugin, sign-extended
// (ldrsw in the original). No guard here; ctor/dtor check
// >= 1 themselves, the rest dereference unchecked.
static BreakInfo_t** Slot(const void* object) {
    return reinterpret_cast<BreakInfo_t**>(
        const_cast<char*>(static_cast<const char*>(object)) +
        g_BreakablePlugin);
}

// 0x539370.
void* BreakableConstructor(void* object, int32, int32) {
    if (g_BreakablePlugin >= 1)
        *Slot(object) = nullptr;
    return object;
}

// 0x53938C. numGroups / pTexture reload per iteration as in
// the original (a destroy callback mutating them is seen).
void* BreakableDestructor(void* object, int32, int32) {
    if (g_BreakablePlugin >= 1) {
        if (BreakInfo_t* info = *Slot(object)) {
            for (int64 i = 0; i < info->numGroups; ++i) {
                if (RwTexture* texture = info->pTexture[i])
                    RwTextureDestroy(texture);
            }
            // operator delete, not delete[] (quirk, see header).
            ::operator delete(info);
        }
    }
    return object;
}

// 0x539408. Counts are reloaded for every write as in the
// original; lengths are 32-bit products.
RwStream* BreakableStreamWrite(RwStream* stream, int32,
                               const void* object, int32, int32) {
    BreakInfo_t** slot = Slot(object);
    RwStreamWrite(stream, slot, 8);
    if (BreakInfo_t* info = *slot) {
        RwStreamWrite(stream, info, 0x60);
        RwStreamWrite(stream, info->verts,
                      static_cast<uint32>(info->numVerts) * 12);
        RwStreamWrite(stream, info->texCoords,
                      static_cast<uint32>(info->numVerts) * 8);
        RwStreamWrite(stream, info->preLitCols,
                      static_cast<uint32>(info->numVerts) * 4);
        RwStreamWrite(stream, info->vtxIndices,
                      static_cast<uint32>(info->numTris) * 6);
        RwStreamWrite(stream, info->groupId,
                      static_cast<uint32>(info->numTris) * 2);
        RwStreamWrite(stream, info->texNames,
                      static_cast<uint32>(info->numGroups) * 32);
        RwStreamWrite(stream, info->texMaskNames,
                      static_cast<uint32>(info->numGroups) * 32);
        RwStreamWrite(stream, info->matCols,
                      static_cast<uint32>(info->numGroups) * 12);
    }
    return stream;
}

// 0x539508: empty in this build.
void SwapEndianness(BreakInfo_t*) {}

// 0x53950C.
RwStream* BreakableStreamRead(RwStream* stream, int32,
                              void* object, int32, int32) {
    BreakInfo_t** slot = Slot(object);
    // Only 4 of the slot's 8 bytes (quirk, see header).
    RwStreamRead(stream, slot, 4);
    if (*slot) {
        // 32-bit-layout header as stored in the stream; only
        // version and the three counts are read back out.
        struct {
            uint32 version;   // 0x00
            uint16 numVerts;  // 0x04
            uint8 pad06[0xE];
            uint16 numTris;   // 0x14
            uint8 pad16[0xA];
            uint16 numGroups; // 0x20
            uint8 pad22[0x12];
        } header;
        VALIDATE_SIZE(decltype(header), 0x34);
        VALIDATE_OFFSET(decltype(header), numTris, 0x14);
        VALIDATE_OFFSET(decltype(header), numGroups, 0x20);
        RwStreamRead(stream, &header, 0x34);

        const uint32 numVerts = header.numVerts;
        const uint32 numTris = header.numTris;
        const uint32 numGroups = header.numGroups;
        // One block: header struct, then the arrays in read
        // order, pTexture last. Offsets past vtxIndices are
        // 32-bit in the original (counts are uint16, so the
        // total cannot actually wrap).
        const std::size_t vertsOff = 0x60;
        const std::size_t texCoordsOff = vertsOff + numVerts * 12;
        const std::size_t preLitColsOff = texCoordsOff + numVerts * 8;
        const std::size_t vtxIndicesOff = preLitColsOff + numVerts * 4;
        const std::size_t groupIdOff = vtxIndicesOff + numTris * 6;
        const std::size_t texNamesOff = groupIdOff + numTris * 2;
        const std::size_t texMaskNamesOff = texNamesOff + numGroups * 32;
        const std::size_t matColsOff = texMaskNamesOff + numGroups * 32;
        const std::size_t pTextureOff = matColsOff + numGroups * 12;
        char* block = static_cast<char*>(
            ::operator new[](pTextureOff + numGroups * 8));

        BreakInfo_t* info = reinterpret_cast<BreakInfo_t*>(block);
        *slot = info;
        info->version = header.version;
        info->numVerts = header.numVerts;
        info->numTris = header.numTris;
        info->numGroups = header.numGroups;

        info->verts = reinterpret_cast<float*>(block + vertsOff);
        RwStreamRead(stream, info->verts, numVerts * 12);
        info->texCoords =
            reinterpret_cast<float*>(block + texCoordsOff);
        RwStreamRead(stream, info->texCoords, numVerts * 8);
        info->preLitCols = reinterpret_cast<uint8*>(block + preLitColsOff);
        RwStreamRead(stream, info->preLitCols, numVerts * 4);
        info->vtxIndices =
            reinterpret_cast<uint16*>(block + vtxIndicesOff);
        RwStreamRead(stream, info->vtxIndices, numTris * 6);
        info->groupId = reinterpret_cast<uint16*>(block + groupIdOff);
        RwStreamRead(stream, info->groupId, numTris * 2);
        info->texNames =
            reinterpret_cast<Name32_t*>(block + texNamesOff);
        RwStreamRead(stream, info->texNames, numGroups * 32);
        info->texMaskNames =
            reinterpret_cast<Name32_t*>(block + texMaskNamesOff);
        RwStreamRead(stream, info->texMaskNames, numGroups * 32);
        info->matCols = reinterpret_cast<float*>(block + matColsOff);
        RwStreamRead(stream, info->matCols, numGroups * 12);
        info->pTexture =
            reinterpret_cast<RwTexture**>(block + pTextureOff);

        for (int64 i = 0; i < info->numGroups; ++i) {
            const char* mask = info->texMaskNames[i];
            info->pTexture[i] = RwTextureRead(
                info->texNames[i], mask[0] ? mask : nullptr);
        }
    }
    return stream;
}

// 0x539764.
int32 BreakableStreamGetSize(const void* object, int32, int32) {
    return *Slot(object) ? 0x60 : 4;
}

// 0x539788. RpAtomic+0x30 is the geometry pointer (layout
// TERAMATI in RpAnimBlend.h; view kept local to avoid pulling
// that header's RpAtomic definition into this TU).
void BreakableTransfer(RpAtomic* src, RpAtomic* dst) {
    struct RpAtomicGeometryView {
        uint8 pad00[0x30];
        void* geometry; // 0x30
    };
    VALIDATE_OFFSET(RpAtomicGeometryView, geometry, 0x30);
    void* srcGeometry =
        reinterpret_cast<RpAtomicGeometryView*>(src)->geometry;
    void* dstGeometry =
        reinterpret_cast<RpAtomicGeometryView*>(dst)->geometry;
    *Slot(dstGeometry) = *Slot(srcGeometry);
}

// 0x5397A8.
RwBool BreakablePluginAttach() {
    g_BreakablePlugin = RpGeometryRegisterPlugin(
        8, 0x0253F2FD, BreakableConstructor, BreakableDestructor,
        nullptr);
    if (g_BreakablePlugin == -1)
        return 0;
    if (RpGeometryRegisterPluginStream(0x0253F2FD,
                                       BreakableStreamRead,
                                       BreakableStreamWrite,
                                       BreakableStreamGetSize) < 0) {
        g_BreakablePlugin = -1;
        return 0;
    }
    return g_BreakablePlugin != -1;
}
