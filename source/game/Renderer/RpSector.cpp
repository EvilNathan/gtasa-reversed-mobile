// RpSector.cpp — RWMBR/SDK/world/basector.cpp in the
// original. All 12 ledger symbols (0x2C5970..0x2C5ABC) from
// the arm64 disassembly/DWARF of the locked target. Status:
// reversed, NOT yet verified on device. TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI (see RpSector.h for
// layouts, quirks and integration conflicts).

#include "RpSector.h"

// RwPluginRegistry (plcore/batkreg.h, size 0x20, DWARF;
// completed here because RwTexture.h, which defines it,
// cannot be included next to RwWorldObj.h — dedupe at
// integration).
struct RwPluginRegEntry;
struct RwPluginRegistry {
    int32 sizeOfStruct;     // 0x00
    int32 origSizeOfStruct; // 0x04
    int32 maxSizeOfStruct;  // 0x08
    int32 staticAlloc;      // 0x0C
    RwPluginRegEntry* firstRegEntry; // 0x10
    RwPluginRegEntry* lastRegEntry;  // 0x18
};
VALIDATE_SIZE(RwPluginRegistry, 0x20);
VALIDATE_OFFSET(RwPluginRegistry, firstRegEntry, 0x10);

// sectorTKList (basector.cpp, 0x85BF70; initial .data bytes
// TERAMATI: {0xE8, 0xE8}, rest zero).
extern "C" {
RwPluginRegistry sectorTKList = {0xE8, 0xE8, 0, 0, nullptr,
                                 nullptr};
}

namespace {

// sectorModule (0x89B1B4/.0 globalsOffset, 0x89B1B8/.1
// numInstances, TERAMATI split symbols). Neither Open nor
// Close stores globalsOffset (quirk, TERAMATI).
RwModuleInfo sectorModule;

using PluginCtor = void* (*)(void*, int32, int32);
using PluginDtor = void* (*)(void*, int32, int32);
using PluginCopy = void* (*)(void*, const void*, int32, int32);
using PluginStreamRead = RwStream* (*)(RwStream*, int32, void*,
                                       int32, int32);
using PluginStreamWrite = RwStream* (*)(RwStream*, int32,
                                        const void*, int32,
                                        int32);
using PluginStreamSize = int32 (*)(const void*, int32, int32);
using SectorRenderCallBack = RpWorldSector* (*)(RpWorldSector*);

} // namespace

// ---- externals (owning TUs not reversed yet unless noted;
// return types INFERENSI from the call sites, mangling
// TERAMATI) --------------------------------------------------
// _rpMeshHeaderForAllMeshes: bamesh.cpp, reversed in flight
// (Renderer/RwMesh.cpp). The _rwPluginRegistry* set:
// plcore/batkreg.cpp + batkbin.cpp, not yet reversed.
RpMeshHeader* _rpMeshHeaderForAllMeshes(
    RpMeshHeader* meshHeader,
    RpMesh* (*callBack)(RpMesh*, RpMeshHeader*, void*),
    void* data);
int32 _rwPluginRegistryAddPlugin(RwPluginRegistry*, int32,
                                 uint32, PluginCtor, PluginDtor,
                                 PluginCopy);
int32 _rwPluginRegistryAddPluginStream(RwPluginRegistry*,
                                       uint32, PluginStreamRead,
                                       PluginStreamWrite,
                                       PluginStreamSize);
int32 _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry*, uint32, int32 (*)(void*, int32, int32));
int32 _rwPluginRegistryAddPlgnStrmRightsCB(
    RwPluginRegistry*, uint32,
    int32 (*)(void*, int32, int32, uint32));
int32 _rwPluginRegistryGetPluginOffset(const RwPluginRegistry*,
                                       uint32);

// 0x2C5970 — offset/size ignored, globalsOffset never
// stored (quirk); returns instance unchanged.
void* _rpSectorOpen(void* instance, int32, int32) {
    sectorModule.numInstances++;
    return instance;
}

// 0x2C5984 — decrements even if never opened (quirk).
void* _rpSectorClose(void* instance, int32, int32) {
    sectorModule.numInstances--;
    return instance;
}

// 0x2C5998
int32 RpWorldSectorGetNumVertices(const RpWorldSector* sector) {
    return sector->numVertices;
}

// 0x2C59A0
int32 RpWorldSectorGetNumPolygons(const RpWorldSector* sector) {
    return sector->numPolygons;
}

// 0x2C59A8 — tail-calls the current world's renderCallBack
// (RwEngineInstance+0x08, +0x98) with no null check on the
// world or the callback (quirk).
RpWorldSector* RpWorldSectorRender(RpWorldSector* sector) {
    RpWorld* currentWorld = *reinterpret_cast<RpWorld**>(
        static_cast<char*>(RwEngineInstance) + 0x08);
    return reinterpret_cast<SectorRenderCallBack>(
        currentWorld->renderCallBack)(sector);
}

// 0x2C59C0 — null mesh returns nullptr without calling;
// otherwise the mesh-header result collapses to
// sector-or-nullptr (quirk).
RpWorldSector* RpWorldSectorForAllMeshes(
    const RpWorldSector* sector,
    RpMesh* (*callBack)(RpMesh*, RpMeshHeader*, void*),
    void* data) {
    if (!sector->mesh)
        return nullptr;
    if (!_rpMeshHeaderForAllMeshes(sector->mesh, callBack, data))
        return nullptr;
    return const_cast<RpWorldSector*>(sector);
}

// 0x2C59F4
int32 RpWorldSectorRegisterPlugin(int32 size, uint32 pluginID,
                                  PluginCtor constructCB,
                                  PluginDtor destructCB,
                                  PluginCopy copyCB) {
    return _rwPluginRegistryAddPlugin(&sectorTKList, size,
                                      pluginID, constructCB,
                                      destructCB, copyCB);
}

// 0x2C5A2C
int32 RpWorldSectorRegisterPluginStream(
    uint32 pluginID, PluginStreamRead readCB,
    PluginStreamWrite writeCB, PluginStreamSize getSizeCB) {
    return _rwPluginRegistryAddPluginStream(
        &sectorTKList, pluginID, readCB, writeCB, getSizeCB);
}

// 0x2C5A5C
int32 RpWorldSectorSetStreamAlwaysCallBack(
    uint32 pluginID, int32 (*alwaysCB)(void*, int32, int32)) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(&sectorTKList,
                                              pluginID, alwaysCB);
}

// 0x2C5A7C
int32 RpWorldSectorSetStreamRightsCallBack(
    uint32 pluginID,
    int32 (*rightsCB)(void*, int32, int32, uint32)) {
    return _rwPluginRegistryAddPlgnStrmRightsCB(
        &sectorTKList, pluginID, rightsCB);
}

// 0x2C5A9C
int32 RpWorldSectorGetPluginOffset(uint32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(&sectorTKList,
                                            pluginID);
}

// 0x2C5AB4 — argument ignored, always 1 (quirk).
RwBool RpWorldSectorValidatePlugins(const RpWorldSector*) {
    return 1;
}
