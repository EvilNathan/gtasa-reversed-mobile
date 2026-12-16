#include "RwTkBin.h"

// batkbin.cpp reimplementation; see RwTkBin.h for
// status/labels.

// ---- externals (other TUs, mangling TERAMATI) ----------------
// bastream.cpp (RwStreamFree.h cannot be included here, see
// header); baerr.cpp not yet reversed.
RwStream* RwStreamSkip(RwStream* stream, uint32 offset); // 0x280C40
int32 _rwerror(int32 code, ...);                         // 0x27D308
void RwErrorSet(RwError* error);                         // 0x27D274

// TU global (0x89A918, .bss; set by ReadDataChunks, never
// cleared in this TU — quirk).
int ChunkError = 0; // extern "C" via RwTkBin.h declaration

static RwPluginRegEntry* FindEntry(RwPluginRegistry* registry,
                                   uint32 pluginID) {
    for (RwPluginRegEntry* entry = registry->firstRegEntry; entry;
         entry = entry->nextRegEntry) {
        if (entry->pluginID == pluginID)
            return entry;
    }
    return nullptr;
}

int32 _rwPluginRegistryAddPluginStream(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    RwPluginRegEntry* entry = FindEntry(registry, pluginID);
    if (!entry)
        return -1;
    entry->readCB = readCB;
    entry->writeCB = writeCB;
    entry->getSizeCB = getSizeCB;
    return entry->offset;
}

int32 _rwPluginRegistryAddPlgnStrmlwysCB(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB) {
    RwPluginRegEntry* entry = FindEntry(registry, pluginID);
    if (!entry)
        return -1;
    entry->alwaysCB = alwaysCB;
    return entry->offset;
}

int32 _rwPluginRegistryAddPlgnStrmRightsCB(
    RwPluginRegistry* registry, uint32 pluginID,
    RwPluginDataChunkRightsCallBack rightsCB) {
    RwPluginRegEntry* entry = FindEntry(registry, pluginID);
    if (!entry)
        return -1;
    entry->rightsCB = rightsCB;
    return entry->offset;
}

const RwPluginRegistry* _rwPluginRegistryReadDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    void* object) {
    uint32 length = 0;
    uint32 version = 0;
    if (!RwStreamFindChunk(stream, 3, &length, &version)) {
        ChunkError = 1;
        return nullptr;
    }
    // Unsigned range check, exactly as compiled (TERAMATI).
    if (((version - 0x34000) >> 2) > 0x800) {
        RwError error;
        error.pluginID = 0;
        error.errorCode = _rwerror(0x80000004);
        RwErrorSet(&error);
        return nullptr;
    }
    while (length != 0) {
        uint32 type = 0;
        uint32 chunkLength = 0;
        if (!_rwStreamReadChunkHeader(stream, &type, &chunkLength,
                                      nullptr, nullptr))
            return nullptr;
        RwPluginRegEntry* entry = FindEntry(
            const_cast<RwPluginRegistry*>(registry), type);
        if (entry && entry->readCB) {
            if (!entry->readCB(stream, static_cast<int32>(chunkLength),
                               object, entry->offset, entry->size))
                return nullptr;
        } else {
            if (!RwStreamSkip(stream, chunkLength))
                return nullptr;
        }
        // uint32 wrap on overshoot is preserved (quirk): the
        // loop only stops at exactly 0.
        length = length - chunkLength - 12;
    }
    for (RwPluginRegEntry* entry = registry->firstRegEntry; entry;
         entry = entry->nextRegEntry) {
        if (entry->alwaysCB &&
            !entry->alwaysCB(object, entry->offset, entry->size))
            return nullptr;
    }
    return registry;
}

const RwPluginRegistry* _rwPluginRegistryInvokeRights(
    const RwPluginRegistry* registry, uint32 pluginID, void* object,
    uint32 extraData) {
    RwPluginRegEntry* entry = FindEntry(
        const_cast<RwPluginRegistry*>(registry), pluginID);
    if (!entry || !entry->rightsCB)
        return nullptr;
    if (!entry->rightsCB(object, entry->offset, entry->size,
                         extraData))
        return nullptr;
    return registry;
}

int32 _rwPluginRegistryGetSize(const RwPluginRegistry* registry,
                               const void* object) {
    int32 total = 0;
    for (RwPluginRegEntry* entry = registry->firstRegEntry; entry;
         entry = entry->nextRegEntry) {
        if (!entry->getSizeCB)
            continue;
        int32 size = entry->getSizeCB(object, entry->offset,
                                      entry->size);
        if (size >= 1)
            total += size + 12;
    }
    return total;
}

const RwPluginRegistry* _rwPluginRegistryWriteDataChunks(
    const RwPluginRegistry* registry, RwStream* stream,
    const void* object) {
    // Inlined GetSize in the original; getSizeCB is called
    // again per entry below (quirk, see header).
    int32 total = _rwPluginRegistryGetSize(registry, object);
    if (!_rwStreamWriteVersionedChunkHeader(stream, 3, total,
                                            0x36003, 0xFFFF))
        return nullptr;
    for (RwPluginRegEntry* entry = registry->firstRegEntry; entry;
         entry = entry->nextRegEntry) {
        if (!entry->getSizeCB || !entry->writeCB)
            continue;
        int32 size = entry->getSizeCB(object, entry->offset,
                                      entry->size);
        if (size < 1)
            continue;
        if (!_rwStreamWriteVersionedChunkHeader(
                stream, static_cast<int32>(entry->pluginID), size,
                0x36003, 0xFFFF))
            return nullptr;
        if (!entry->writeCB(stream, size, object, entry->offset,
                            entry->size))
            return nullptr;
    }
    return registry;
}

const RwPluginRegistry* _rwPluginRegistrySkipDataChunks(
    const RwPluginRegistry* registry, RwStream* stream) {
    uint32 length = 0;
    if (!RwStreamFindChunk(stream, 3, &length, nullptr))
        return nullptr;
    while (length != 0) {
        uint32 chunkLength = 0;
        if (!_rwStreamReadChunkHeader(stream, nullptr, &chunkLength,
                                      nullptr, nullptr))
            return nullptr;
        if (!RwStreamSkip(stream, chunkLength))
            return nullptr;
        length = length - chunkLength - 12;
    }
    return registry;
}
