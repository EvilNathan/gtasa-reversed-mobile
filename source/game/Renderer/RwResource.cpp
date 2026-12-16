#include "RwResource.h"

// baresour.cpp reimplementation; see RwResource.h for
// status/labels.

// ---- externals (other TUs, mangling TERAMATI) --------------------
int32 _rwerror(int32 code, ...);   // 0x27D308
void RwErrorSet(RwError* error);   // 0x27D274

// resourcesModule (baresour.cpp:56, 0x89A8D0, BSS zero-init).
ResourcesModuleInfo resourcesModule = {0, 0};

namespace {

RwGlobals* Engine() {
    return static_cast<RwGlobals*>(RwEngineInstance);
}

rwResources& Res() {
    return reinterpret_cast<rwResourcesGlobals*>(
               static_cast<char*>(RwEngineInstance) +
               resourcesModule.globalsOffset)
        ->res;
}

// Wrap like the original 32-bit registers instead of invoking
// signed-overflow UB on hostile sizes.
int32 AddWrap(int32 a, int32 b) {
    return static_cast<int32>(static_cast<uint32>(a) +
                              static_cast<uint32>(b));
}

// Shared destroy body (inlined at every call site in the
// original; TERAMATI): notify, clear owner ref, unlink and
// charge currentSize only when link.next is non-null, then
// engine-free the entry.
void DestroyEntry(RwResEntry* entry) {
    if (entry->destroyNotify)
        entry->destroyNotify(entry);
    if (entry->ownerRef)
        *entry->ownerRef = nullptr;
    if (entry->link.next) {
        entry->link.prev->next = entry->link.next;
        entry->link.next->prev = entry->link.prev;
        Res().currentSize = AddWrap(Res().currentSize, -entry->size);
    }
    Engine()->memoryFuncs.rwfree(entry);
}

// Tail entry of a list, or nullptr when the list is empty.
RwResEntry* TailEntry(RwLinkList* list) {
    RwLLLink* tail = list->link.prev;
    return tail == &list->link
               ? nullptr
               : reinterpret_cast<RwResEntry*>(tail);
}

void SetError(int32 errorCode, int64 arg) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(errorCode, arg);
    RwErrorSet(&error);
}

} // namespace

void* _rwResourcesOpen(void* instance, int32 offset, int32 /*size*/) {
    resourcesModule.globalsOffset = offset;
    rwResources* res = &Res();
    res->entriesA.link.next = &res->entriesA.link;
    res->entriesA.link.prev = &res->entriesA.link;
    res->entriesB.link.next = &res->entriesB.link;
    res->entriesB.link.prev = &res->entriesB.link;
    res->freeEntries = &res->entriesB;
    res->usedEntries = &res->entriesA;
    res->maxSize = static_cast<int32>(Engine()->resArenaInitSize);
    res->currentSize = 0;
    res->reusageSize = 0;
    if (!res)
        return nullptr;
    resourcesModule.numInstances++;
    return instance;
}

void* _rwResourcesClose(void* instance, int32 /*offset*/,
                        int32 /*size*/) {
    RwResourcesEmptyArena();
    resourcesModule.numInstances--;
    return instance;
}

RwBool RwResourcesEmptyArena() {
    rwResources& res = Res();
    // Splice entriesB behind entriesA's tail and walk until the
    // entriesB head; prev pointers are left stale (TERAMATI).
    res.entriesA.link.prev->next = res.entriesB.link.next;
    RwLLLink* sentinel = &res.entriesB.link;
    RwLLLink* link = res.entriesA.link.next;
    while (link != sentinel) {
        RwResEntry* entry = reinterpret_cast<RwResEntry*>(link);
        RwLLLink* next = entry->link.next; // saved before notify
        DestroyEntry(entry);
        link = next;
    }
    res.entriesA.link.next = &res.entriesA.link;
    res.entriesA.link.prev = &res.entriesA.link;
    res.entriesB.link.next = &res.entriesB.link;
    res.entriesB.link.prev = &res.entriesB.link;
    res.reusageSize = 0;
    return 1;
}

RwBool RwResourcesFreeResEntry(RwResEntry* entry) {
    DestroyEntry(entry);
    return 1;
}

void _rwResourcesPurge() {
    rwResources& res = Res();
    RwLinkList* freeList = res.freeEntries;
    RwLinkList* usedList = res.usedEntries;
    if (freeList->link.next != &freeList->link) {
        if (usedList->link.next == &usedList->link) {
            usedList->link.next = freeList->link.next;
            freeList->link.next->prev = &usedList->link;
            usedList->link.prev = freeList->link.prev;
            freeList->link.prev->next = &usedList->link;
        } else {
            usedList->link.prev->next = freeList->link.next;
            freeList->link.next->prev = usedList->link.prev;
            freeList->link.prev->next = &usedList->link;
            usedList->link.prev = freeList->link.prev;
        }
        freeList->link.next = &freeList->link;
        freeList->link.prev = &freeList->link;
    }
    res.freeEntries = usedList;
    res.usedEntries = freeList;
    res.reusageSize = 0;
}

RwResEntry* RwResourcesAllocateResEntry(
    void* owner, RwResEntry** resEntryPtr, int32 size,
    RwResEntryDestroyNotify destroyNotify) {
    rwResources& res = Res();
    while (AddWrap(res.currentSize, size) > res.maxSize) {
        RwResEntry* victim = TailEntry(res.freeEntries);
        if (!victim) {
            victim = TailEntry(res.usedEntries);
            if (!victim) {
                if (resEntryPtr)
                    *resEntryPtr = nullptr;
                SetError(0xC, size);
                return nullptr;
            }
            res.reusageSize = AddWrap(res.reusageSize, victim->size);
        }
        DestroyEntry(victim);
    }
    int64 byteSize = static_cast<int64>(size) + 0x30;
    RwResEntry* entry = static_cast<RwResEntry*>(
        Engine()->memoryFuncs.rwmalloc(
            static_cast<unsigned long>(byteSize)));
    if (!entry) {
        SetError(static_cast<int32>(0x80000013u), byteSize);
        return nullptr;
    }
    RwLinkList* usedList = res.usedEntries;
    entry->link.next = usedList->link.next;
    entry->link.prev = &usedList->link;
    usedList->link.next->prev = &entry->link;
    usedList->link.next = &entry->link;
    entry->size = size;
    entry->owner = owner;
    entry->ownerRef = resEntryPtr;
    entry->destroyNotify = destroyNotify;
    res.currentSize = AddWrap(res.currentSize, size);
    if (resEntryPtr)
        *resEntryPtr = entry;
    return entry;
}

RwBool RwResourcesSetArenaSize(uint32 size) {
    if (resourcesModule.numInstances == 0) {
        Engine()->resArenaInitSize = size;
        return 1;
    }
    rwResources& res = Res();
    res.maxSize = static_cast<int32>(size);
    while (res.currentSize > res.maxSize) {
        RwResEntry* victim = TailEntry(res.freeEntries);
        if (!victim)
            victim = TailEntry(res.usedEntries);
        if (!victim)
            return 0;
        DestroyEntry(victim);
    }
    return 1;
}

int32 RwResourcesGetArenaSize() { return Res().maxSize; }

int32 RwResourcesGetArenaUsage() {
    rwResources& res = Res();
    int32 usage = res.reusageSize;
    for (RwLLLink* link = res.usedEntries->link.next;
         link != &res.usedEntries->link; link = link->next)
        usage = AddWrap(
            usage, reinterpret_cast<RwResEntry*>(link)->size);
    return usage;
}
