#include "RwTkReg.h"

#include <cstddef>
#include <cstring>

// batkreg.cpp reimplementation; see RwTkReg.h for
// status/labels.

// File statics (forward declarations; definitions below).
static void rwDestroyEntry(void* entry, void* data);
static void* PluginDefaultConstructor(void* object, int32 offset,
                                      int32 size);
static void* PluginDefaultDestructor(void* object, int32 offset,
                                     int32 size);
static void* PluginDefaultCopy(void* dst, const void* src,
                               int32 offset, int32 size);

// ---- externals (other TUs, mangling TERAMATI) ----------------
RwFreeList* RwFreeListCreateAndPreallocateSpace(
    int32 entrySize, int32 entriesPerBlock, int32 alignment,
    int32 numBlocksToPreallocate,
    RwFreeList* inPlaceSpaceForFreeListStruct);      // 0x27F4A8
RwBool RwFreeListDestroy(RwFreeList* freeList);      // 0x27F4AC
void* _rwFreeListAllocReal(RwFreeList* freeList);    // 0x27F584
RwFreeList* RwFreeListForAllUsed(
    RwFreeList* freeList, void (*fpCallBack)(void*, void*),
    void* pData);                                    // 0x27F99C
int32 _rwGetNumEngineInstances();                    // 0x26E800
int32 _rwerror(int32 code, ...);                     // 0x27D308
void RwErrorSet(RwError* error);                     // 0x27D274

// ---- TU statics (initial values TERAMATI) --------------------
// _rwPluginRegFreeListBlockSize 0x85AC6C,
// _rwPluginRegListPreallocBlocks 0x85AC70,
// toolkitRegEntriesSpace 0x89A920 (0x38 RwFreeList storage,
// opaque here because RwFreeList is only fwd-declared via
// RwTexture.h), toolkitRegEntries 0x89A958,
// numRegToolkits 0x89A960, toolkitNonFLRegList 0x89A968.
static int32 _rwPluginRegFreeListBlockSize = 64;
static int32 _rwPluginRegListPreallocBlocks = 1;
alignas(8) static char toolkitRegEntriesSpace[0x38];
static RwFreeList* toolkitRegEntries = nullptr;
static int32 numRegToolkits = 0;
static RwPluginRegistry** toolkitNonFLRegList = nullptr;

// Engine function slots in RwGlobals (TERAMATI offsets).
using EngineMallocFn = void* (*)(std::size_t size);
using EngineFreeFn = void (*)(void* ptr);
using EngineFreeListAllocFn = void* (*)(RwFreeList* freeList);
using EngineFreeListFreeFn = RwFreeList* (*)(RwFreeList* freeList,
                                             void* entry);
template <typename Fn>
static Fn EngineSlot(int32 offset) {
    return *reinterpret_cast<Fn*>(
        static_cast<char*>(RwEngineInstance) + offset);
}
static bool UsingFreeLists() {
    return EngineSlot<EngineFreeListAllocFn>(0x268) ==
           &_rwFreeListAllocReal;
}
// Inlined error report (TERAMATI at both sites): pluginID is
// stored 0, errorCode is the _rwerror result (quirk).
static void SetPluginError() {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(0x80000017);
    RwErrorSet(&error);
}

void RwPluginRegistrySetFreeListCreateParams(int32 blockSize,
                                             int32 preallocBlocks) {
    _rwPluginRegFreeListBlockSize = blockSize;
    _rwPluginRegListPreallocBlocks = preallocBlocks;
}

RwBool _rwPluginRegistryOpen() {
    toolkitRegEntries = RwFreeListCreateAndPreallocateSpace(
        0x70, _rwPluginRegFreeListBlockSize, 8,
        _rwPluginRegListPreallocBlocks,
        reinterpret_cast<RwFreeList*>(toolkitRegEntriesSpace));
    if (!toolkitRegEntries)
        return 0;
    numRegToolkits = 0;
    return 1;
}

// Resets the parent registry the first time one of its
// entries is destroyed (firstRegEntry still set), then hands
// the entry to the engine freeListFree with data as the list.
static void rwDestroyEntry(void* entryPtr, void* data) {
    auto* entry = static_cast<RwPluginRegEntry*>(entryPtr);
    RwPluginRegistry* registry = entry->parentRegistry;
    if (registry->firstRegEntry) {
        registry->sizeOfStruct = registry->origSizeOfStruct;
        registry->firstRegEntry = nullptr;
        registry->lastRegEntry = nullptr;
    }
    EngineSlot<EngineFreeListFreeFn>(0x270)(
        static_cast<RwFreeList*>(data), entry);
}

RwBool _rwPluginRegistryClose() {
    if (!toolkitRegEntries)
        return 1;
    RwFreeListForAllUsed(toolkitRegEntries, rwDestroyEntry,
                         toolkitRegEntries);
    if (!UsingFreeLists()) {
        // Entries were heap-allocated outside the free list
        // blocks, so ForAllUsed saw none of them; walk the
        // tracked registries and free each entry chain.
        RwPluginRegistry** list = toolkitNonFLRegList;
        if (numRegToolkits != 0) {
            for (int32 i = 0;; ++i) {
                RwPluginRegistry* registry = list[i];
                RwPluginRegEntry* entry = registry->firstRegEntry;
                if (entry) {
                    RwPluginRegistry* parent = nullptr;
                    while (entry) {
                        parent = entry->parentRegistry;
                        RwPluginRegEntry* next = entry->nextRegEntry;
                        EngineSlot<EngineFreeListFreeFn>(0x270)(
                            nullptr, entry);
                        entry = next;
                    }
                    if (parent && parent->firstRegEntry) {
                        parent->sizeOfStruct =
                            parent->origSizeOfStruct;
                        parent->firstRegEntry = nullptr;
                        parent->lastRegEntry = nullptr;
                    }
                }
                // Reloaded each iteration in the original;
                // the comparison is unsigned.
                if (static_cast<uint32>(i + 1) >=
                    static_cast<uint32>(numRegToolkits))
                    break;
                list = toolkitNonFLRegList;
            }
            list = toolkitNonFLRegList;
        }
        if (list) {
            EngineSlot<EngineFreeFn>(0x250)(list);
            toolkitNonFLRegList = nullptr;
        }
    }
    RwFreeListDestroy(toolkitRegEntries);
    toolkitRegEntries = nullptr;
    return 1;
}

RwBool _rwPluginRegistrySetStaticPluginsSize(
    RwPluginRegistry* registry, int32 size) {
    if (registry->sizeOfStruct != registry->origSizeOfStruct)
        return 0;
    if (registry->maxSizeOfStruct < 1 ||
        registry->maxSizeOfStruct > size)
        registry->maxSizeOfStruct = registry->sizeOfStruct + size;
    registry->staticAlloc = 1;
    return 1;
}

int32 _rwPluginRegistryGetPluginOffset(
    const RwPluginRegistry* registry, uint32 pluginID) {
    for (RwPluginRegEntry* entry = registry->firstRegEntry; entry;
         entry = entry->nextRegEntry) {
        if (entry->pluginID == pluginID)
            return entry->offset;
    }
    return -1;
}

int32 _rwPluginRegistryAddPlugin(
    RwPluginRegistry* registry, int32 size, uint32 pluginID,
    RwPluginObjectConstructor constructCB,
    RwPluginObjectDestructor destructCB,
    RwPluginObjectCopy copyCB) {
    if (!toolkitRegEntries)
        return -1;
    if (_rwGetNumEngineInstances() != 0) {
        SetPluginError();
        return -1;
    }
    if (!UsingFreeLists()) {
        // Track the registry for Close; happens before the
        // duplicate/size checks (quirk). The malloc result
        // is not checked (quirk).
        int32 i = 0;
        for (; i < numRegToolkits; ++i) {
            if (toolkitNonFLRegList[i] == registry)
                break;
        }
        if (i == numRegToolkits) {
            auto** newList = static_cast<RwPluginRegistry**>(
                EngineSlot<EngineMallocFn>(0x248)(
                    static_cast<std::size_t>(numRegToolkits + 1) *
                    sizeof(RwPluginRegistry*)));
            if (toolkitNonFLRegList) {
                std::memcpy(newList, toolkitNonFLRegList,
                            static_cast<std::size_t>(numRegToolkits) *
                                sizeof(RwPluginRegistry*));
                EngineSlot<EngineFreeFn>(0x250)(toolkitNonFLRegList);
                toolkitNonFLRegList = nullptr;
                newList[numRegToolkits] = registry;
            } else {
                // Index 0 regardless of numRegToolkits (the
                // original zeroes its index register here).
                newList[0] = registry;
            }
            toolkitNonFLRegList = newList;
            ++numRegToolkits;
        }
    }
    for (RwPluginRegEntry* entry = registry->firstRegEntry; entry;
         entry = entry->nextRegEntry) {
        if (entry->pluginID == pluginID) {
            SetPluginError();
            return entry->offset;
        }
    }
    int32 newSize = registry->sizeOfStruct + ((size + 7) & ~7);
    if (registry->maxSizeOfStruct != 0 &&
        newSize > registry->maxSizeOfStruct)
        return -1;
    auto* entry = static_cast<RwPluginRegEntry*>(
        EngineSlot<EngineFreeListAllocFn>(0x268)(toolkitRegEntries));
    if (!entry)
        return -1;
    entry->offset = registry->sizeOfStruct;
    registry->sizeOfStruct = newSize;
    entry->size = size;
    entry->pluginID = pluginID;
    // pad0C deliberately untouched (quirk).
    entry->readCB = nullptr;
    entry->writeCB = nullptr;
    entry->getSizeCB = nullptr;
    entry->alwaysCB = nullptr;
    entry->rightsCB = nullptr;
    entry->constructCB =
        constructCB ? constructCB : PluginDefaultConstructor;
    entry->destructCB =
        destructCB ? destructCB : PluginDefaultDestructor;
    entry->copyCB = copyCB ? copyCB : PluginDefaultCopy;
    entry->errStrCB = nullptr;
    entry->nextRegEntry = nullptr;
    entry->prevRegEntry = nullptr;
    entry->parentRegistry = registry;
    if (registry->firstRegEntry) {
        registry->lastRegEntry->nextRegEntry = entry;
        entry->prevRegEntry = registry->lastRegEntry;
    } else {
        registry->firstRegEntry = entry;
    }
    registry->lastRegEntry = entry;
    return entry->offset;
}

static void* PluginDefaultConstructor(void* object, int32, int32) {
    return object;
}

static void* PluginDefaultDestructor(void* object, int32, int32) {
    return object;
}

static void* PluginDefaultCopy(void* dst, const void*, int32, int32) {
    return dst;
}

const RwPluginRegistry* _rwPluginRegistryInitObject(
    const RwPluginRegistry* registry, void* object) {
    for (RwPluginRegEntry* entry = registry->firstRegEntry; entry;
         entry = entry->nextRegEntry) {
        if (!entry->constructCB(object, entry->offset, entry->size)) {
            // Unwind the entries before the failing one.
            for (RwPluginRegEntry* prev = entry->prevRegEntry; prev;
                 prev = prev->prevRegEntry)
                prev->destructCB(object, prev->offset, prev->size);
            return nullptr;
        }
    }
    return registry;
}

const RwPluginRegistry* _rwPluginRegistryDeInitObject(
    const RwPluginRegistry* registry, void* object) {
    for (RwPluginRegEntry* entry = registry->lastRegEntry; entry;
         entry = entry->prevRegEntry)
        entry->destructCB(object, entry->offset, entry->size);
    return registry;
}

const RwPluginRegistry* _rwPluginRegistryCopyObject(
    const RwPluginRegistry* registry, void* dst, const void* src) {
    for (RwPluginRegEntry* entry = registry->firstRegEntry; entry;
         entry = entry->nextRegEntry)
        entry->copyCB(dst, src, entry->offset, entry->size);
    return registry;
}
