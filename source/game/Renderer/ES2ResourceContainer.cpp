#include "ES2ResourceContainer.h"

#include <cstdlib>

// ES2ResourceContainer, reversed from libGTASA.so arm64
// (locked SHA-256 12527bfd...). Status: reversed, NOT
// verified on device. Quirks of the original are kept and
// noted inline. External calls TERAMATI via PLT relocations:
// rand, and malloc/memcpy/free inside the inlined
// OSArray::Add / ~OSArray (Audio/OALSource.h).

// 0x265368: vptr, availableResources zeroed by its ctor,
// maxUnusedSize = (int32)parameter, curSize = 0.
ES2ResourceContainer::ES2ResourceContainer(uint32 maxUnusedSize_)
    : maxUnusedSize(static_cast<int32>(maxUnusedSize_)),
      curSize(0) {}

// 0x266998: vptr reset, numEntries = 0, free(dataPtr) if set,
// dataPtr = nullptr, numAlloced = 0 -- all inside the member
// ~OSArray. Pooled ids are not DeleteResource'd (quirk).
ES2ResourceContainer::~ES2ResourceContainer() {}

// 0x265074. Two full scans: exact size first (anywhere in
// the array), then first entry in (size, 3*size/2]. Removal
// is swap-with-last, so array order is not preserved
// (quirk). curSize drops by the removed entry's
// resourceSize, which for the second scan is larger than
// the requested size. The 3*size/2 limit wraps in uint32
// for huge sizes, as in the original (add + lsr).
uint32 ES2ResourceContainer::GetResource(uint32 size) {
    OSArray<ES2Resource>& resources = availableResources;
    if (resources.numEntries == 0)
        return 0;
    for (uint32 i = 0; i < resources.numEntries; ++i) {
        if (resources.dataPtr[i].resourceSize == size) {
            const uint32 id = resources.dataPtr[i].id;
            curSize -= static_cast<int32>(size);
            resources.dataPtr[i] =
                resources.dataPtr[resources.numEntries - 1];
            --resources.numEntries;
            return id;
        }
    }
    const uint32 limit = (size + size * 2) >> 1; // 3*size/2
    for (uint32 i = 0; i < resources.numEntries; ++i) {
        const uint32 entrySize = resources.dataPtr[i].resourceSize;
        if (entrySize > size && entrySize <= limit) {
            const uint32 id = resources.dataPtr[i].id;
            curSize -= static_cast<int32>(entrySize);
            resources.dataPtr[i] =
                resources.dataPtr[resources.numEntries - 1];
            --resources.numEntries;
            return id;
        }
    }
    return 0;
}

// 0x26515C. Threshold and budget comparisons are unsigned
// (b.ls/b.hi) even though maxUnusedSize/curSize are signed:
// maxUnusedSize/4 is a signed division first (asr with the
// negative bias), then compared as uint32: maxUnusedSize
// <= -4 makes the threshold huge (everything pooled, budget
// check never fires), while -3..0 gives threshold 0 and
// everything is deleted immediately.
// Eviction picks abs(rand()) % numEntries (INT_MIN wraps to
// 0x80000000, as the original cneg does), subtracts the
// victim's size from curSize BEFORE DeleteResource, then
// swap-removes it, re-reading numEntries/dataPtr after the
// virtual call. curSize += size happens before the array
// Add (and its possible malloc), quirk preserved.
void ES2ResourceContainer::PutResource(uint32 id, uint32 size) {
    if (static_cast<uint32>(maxUnusedSize / 4) <= size) {
        DeleteResource(id);
        return;
    }
    OSArray<ES2Resource>& resources = availableResources;
    if (resources.numEntries != 0 &&
        static_cast<uint32>(curSize + static_cast<int32>(size)) >
            static_cast<uint32>(maxUnusedSize)) {
        uint32 count;
        do {
            const int32 r = std::rand();
            const uint32 magnitude =
                r < 0 ? 0u - static_cast<uint32>(r)
                      : static_cast<uint32>(r);
            const uint32 index = magnitude % resources.numEntries;
            const ES2Resource victim = resources.dataPtr[index];
            curSize -= static_cast<int32>(victim.resourceSize);
            DeleteResource(victim.id);
            resources.dataPtr[index] =
                resources.dataPtr[resources.numEntries - 1];
            count = --resources.numEntries;
        } while (count != 0 &&
                 static_cast<uint32>(
                     curSize + static_cast<int32>(size)) >
                     static_cast<uint32>(maxUnusedSize));
    }
    curSize += static_cast<int32>(size);
    const ES2Resource entry = {size, id};
    resources.Add(entry);
}

// 0x265300. curSize is zeroed BEFORE any DeleteResource
// call (quirk: a re-entrant observer sees 0), entries are
// deleted in array order with numEntries/dataPtr re-read
// each iteration, and only numEntries is cleared at the
// end -- capacity and storage are retained for reuse.
void ES2ResourceContainer::Cleanup() {
    curSize = 0;
    for (uint32 i = 0; i < availableResources.numEntries; ++i)
        DeleteResource(availableResources.dataPtr[i].id);
    availableResources.numEntries = 0;
}
