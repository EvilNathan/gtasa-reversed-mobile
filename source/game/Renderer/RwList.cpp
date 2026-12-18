// RwList — see RwList.h. Reimplemented from the arm64
// disassembly of the locked target at 0x27D71C..0x27DB9C
// (RWMBR/SDK/src/plcore/balist.cpp, 15 ledger symbols).
// Status: reversed, NOT yet verified on device.

#include "RwList.h"

#include <cstring>

// baerr.h:39 (DWARF size 0x08); TU-local copy, canonical
// definition is in Renderer/RwTexture.h (dedupe at integration).
struct RwError {
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwError, 0x8);
VALIDATE_OFFSET(RwError, errorCode, 0x4);

// Not-yet-reversed RenderWare externals (TERAMATI calls;
// unmapped in the ledger, baerr.cpp).
int32 _rwerror(int32 code, ...);
void RwErrorSet(RwError* error);

extern "C" void* RwEngineInstance; // 0x89A358

namespace {

template <typename Fn>
Fn EngineFn(int32 offset) {
    return *reinterpret_cast<Fn*>(static_cast<char*>(RwEngineInstance) +
                                  offset);
}
using MallocFn = void* (*)(uint32 size, uint32 hint);
using FreeFn = void (*)(void* ptr);
using ReallocFn = void* (*)(void* ptr, uint32 size, uint32 hint);

void* EngineMalloc(uint32 size, uint32 hint) {
    return EngineFn<MallocFn>(0x248)(size, hint);
}
void EngineFree(void* ptr) { EngineFn<FreeFn>(0x250)(ptr); }
void* EngineRealloc(void* ptr, uint32 size, uint32 hint) {
    return EngineFn<ReallocFn>(0x258)(ptr, size, hint);
}

// Allocation-failure report shared by Create/GetNewEntry(s)
// (TERAMATI identical sequence): pluginID 0, errorCode from
// _rwerror(0x80000013, byteSize).
void ReportAllocFailure(int32 byteSize) {
    RwError error;
    error.pluginID = 0;
    error.errorCode = _rwerror(static_cast<int32>(0x80000013u), byteSize);
    RwErrorSet(&error);
}

// Growth step (TERAMATI 0x27D820: add w10, w9, #3; cmp w9, #0;
// csel w10, w10, w9, lt; add w9, w9, w10, asr #2): alloc +
// extra + ((alloc >= 0 ? alloc + 3 : alloc) >> 2), i.e. a
// ceil(alloc/4) step for positive alloc -- 20 -> 25 -> 32,
// not the 31 an alloc>>2 or truncating alloc/4 would give.
int32 GrownCapacity(int32 numAllocated, int32 extra) {
    const int32 biased =
        numAllocated >= 0 ? numAllocated + 3 : numAllocated;
    return numAllocated + extra + (biased >> 2);
}

} // namespace

// 0x27D71C
RwSList* _rwSListCreate(int32 entrySize, uint32 hint) {
    auto* list = static_cast<RwSList*>(EngineMalloc(0x18, hint));
    if (!list) {
        ReportAllocFailure(0x18);
        return nullptr;
    }
    list->numEntries = 0;
    list->numAllocated = 20;
    list->entrySize = entrySize;
    // list->hint deliberately not stored (TERAMATI).
    list->array = static_cast<uint8*>(
        EngineMalloc(static_cast<uint32>(entrySize * 20), hint));
    if (!list->array) {
        ReportAllocFailure(list->numAllocated * list->entrySize);
        EngineFree(list);
        return nullptr;
    }
    return list;
}

// 0x27D7EC
void _rwSListEmpty(RwSList* list) { list->numEntries = 0; }

// 0x27D7F4
void** _rwSListGetNewEntry(RwSList* list, uint32 hint) {
    uint8* array = list->array;
    if (list->numEntries >= list->numAllocated) {
        const int32 newAllocated = GrownCapacity(list->numAllocated, 0);
        array = static_cast<uint8*>(EngineRealloc(
            array,
            static_cast<uint32>(list->entrySize * newAllocated), hint));
        if (!array) {
            ReportAllocFailure(newAllocated * list->entrySize);
            return nullptr;
        }
        list->array = array;
        list->numAllocated = newAllocated;
    }
    void** entry = reinterpret_cast<void**>(
        array + list->entrySize * list->numEntries);
    ++list->numEntries;
    return entry;
}

// 0x27D8CC
void** _rwSListGetNewEntries(RwSList* list, int32 count, uint32 hint) {
    uint8* array = list->array;
    if (list->numEntries + count >= list->numAllocated) {
        const int32 newAllocated =
            GrownCapacity(list->numAllocated, count);
        array = static_cast<uint8*>(EngineRealloc(
            array,
            static_cast<uint32>(list->entrySize * newAllocated), hint));
        if (!array) {
            ReportAllocFailure(newAllocated * list->entrySize);
            return nullptr;
        }
        list->array = array;
        list->numAllocated = newAllocated;
    }
    void** entries = reinterpret_cast<void**>(
        array + list->entrySize * list->numEntries);
    list->numEntries += count;
    return entries;
}

// 0x27D9C0
RwBool _rwSListDestroyEntry(RwSList* list, int32 index) {
    if (list->numEntries - index >= 2) {
        uint8* dst = list->array + list->entrySize * index;
        int32 remaining = list->numEntries + 1 - index;
        do {
            std::memcpy(dst, dst + list->entrySize,
                        static_cast<size_t>(list->entrySize));
            dst += list->entrySize;
            --remaining;
        } while (remaining > 2);
    }
    --list->numEntries;
    return 1;
}

// 0x27DA40 — x0 (the list pointer) is left untouched in the
// original; the RwBool declaration follows RtDict.cpp.
RwBool _rwSListDestroyEndEntries(RwSList* list, int32 numEntries) {
    list->numEntries -= numEntries;
    return static_cast<RwBool>(
        reinterpret_cast<uintptr_t>(list) & 0xFFFFFFFFu);
}

// 0x27DA50
void** _rwSListGetArray(RwSList* list) {
    if (!list->numEntries)
        return nullptr;
    return reinterpret_cast<void**>(list->array);
}

// 0x27DA68
RwBool _rwSListReleaseArray(RwSList*) { return 1; }

// 0x27DA70
RwBool _rwSListDestroy(RwSList* list) {
    if (list->array && list->numAllocated) {
        EngineFree(list->array);
        list->array = nullptr;
        list->numAllocated = 0;
    }
    EngineFree(list);
    return 1;
}

// 0x27DAD4
RwBool _rwSListDestroyArray(uint8* array) {
    EngineFree(array);
    return 1;
}

// 0x27DAFC
int32 _rwSListGetNumEntries(const RwSList* list) {
    return list->numEntries;
}

// 0x27DB04
uint8* _rwSListToArray(RwSList* list) {
    uint8* array = list->array;
    if (!list->numEntries && array) {
        EngineFree(array);
        array = nullptr;
        list->array = nullptr;
    }
    EngineFree(list);
    return array;
}

// 0x27DB6C
void** _rwSListGetEntry(RwSList* list, int32 index) {
    return reinterpret_cast<void**>(list->array +
                                    list->entrySize * index);
}

// 0x27DB80
void** _rwSListGetBegin(RwSList* list) {
    return reinterpret_cast<void**>(list->array);
}

// 0x27DB88
void** _rwSListGetEnd(RwSList* list) {
    return reinterpret_cast<void**>(list->array +
                                    list->entrySize * list->numEntries);
}
