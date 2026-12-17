#pragma once

#include "../../core/Types.h"

// RwList — original RWMBR/SDK/src/plcore/balist.cpp (balist.h).
// All 15 ledger symbols of that TU (0x27D71C..0x27DB9C)
// reimplemented in RwList.cpp from the arm64 disassembly/DWARF
// of the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical RwSList definition (balist.h:32,
// DWARF size 0x18); Animation/RpUvAnim.h and Renderer/RtDict.h
// only forward-declare it. Engine allocation goes through the
// function pointers in the block RwEngineInstance points to:
// +0x248 malloc(size, hint), +0x250 free(ptr),
// +0x258 realloc(ptr, size, hint) (offsets TERAMATI).
//
// Quirks preserved (TERAMATI): _rwSListCreate never stores the
// hint argument into list->hint (the field stays whatever the
// malloc block held; hint is only forwarded to the engine
// malloc/realloc calls); initial capacity is 20 entries;
// growth is numAllocated + numAllocated/4 (arithmetic shift,
// no rounding bias; device A/B 20->25->31) and triggers on
// numEntries >= numAllocated, so _rwSListGetNewEntries grows
// even on an exact fit; allocation failure reports
// _rwerror(0x80000013, byteSize) via RwErrorSet with
// pluginID 0 and leaves the list untouched (Create frees the
// list struct); _rwSListDestroyEntry with index >=
// numEntries-1 just decrements numEntries (no bounds check,
// can drive it negative); _rwSListDestroyEndEntries leaves
// the list pointer in x0 (declared RwBool, cf. RtDict.cpp);
// _rwSListDestroy leaks the array when numAllocated is 0;
// _rwSListToArray frees the array and returns null for an
// empty list, otherwise hands the array to the caller and
// frees only the list struct; _rwSListReleaseArray is a
// no-op returning TRUE; _rwSListGetArray returns null for an
// empty list while _rwSListGetBegin returns the raw array.
//
// BELUM TERBUKTI: DWARF member names (children not dumped;
// offsets/size TERAMATI, names INFERENSI from balist.h),
// exact return-type spellings where the original merely
// leaves a value in x0 (Empty void, GetArray void**,
// ToArray uint8* are INFERENSI).

using RwBool = int32; // bacore.h RenderWare boolean

// balist.h:32 (DWARF size 0x18, TERAMATI).
struct RwSList {
    uint8* array;        // 0x00
    int32 numEntries;    // 0x08
    int32 numAllocated;  // 0x0C
    int32 entrySize;     // 0x10
    uint32 hint;         // 0x14 (never written by Create)
};
VALIDATE_SIZE(RwSList, 0x18);
VALIDATE_OFFSET(RwSList, array, 0x0);
VALIDATE_OFFSET(RwSList, numEntries, 0x8);
VALIDATE_OFFSET(RwSList, numAllocated, 0xC);
VALIDATE_OFFSET(RwSList, entrySize, 0x10);
VALIDATE_OFFSET(RwSList, hint, 0x14);

// --- balist.cpp API (addresses TERAMATI) -------------------------
RwSList* _rwSListCreate(int32 entrySize, uint32 hint); // 0x27D71C
void _rwSListEmpty(RwSList* list);                     // 0x27D7EC
void** _rwSListGetNewEntry(RwSList* list,
                           uint32 hint);               // 0x27D7F4
void** _rwSListGetNewEntries(RwSList* list, int32 count,
                             uint32 hint);             // 0x27D8CC
RwBool _rwSListDestroyEntry(RwSList* list,
                            int32 index);              // 0x27D9C0
RwBool _rwSListDestroyEndEntries(RwSList* list,
                                 int32 numEntries);    // 0x27DA40
void** _rwSListGetArray(RwSList* list);                // 0x27DA50
RwBool _rwSListReleaseArray(RwSList* list);            // 0x27DA68
RwBool _rwSListDestroy(RwSList* list);                 // 0x27DA70
RwBool _rwSListDestroyArray(uint8* array);             // 0x27DAD4
int32 _rwSListGetNumEntries(const RwSList* list);      // 0x27DAFC
uint8* _rwSListToArray(RwSList* list);                 // 0x27DB04
void** _rwSListGetEntry(RwSList* list, int32 index);   // 0x27DB6C
void** _rwSListGetBegin(RwSList* list);                // 0x27DB80
void** _rwSListGetEnd(RwSList* list);                  // 0x27DB88
