#pragma once

#include "../Animation/RpUvAnim.h" // RtDictSchema + entry callbacks
                                   // (canonical, rtdict.h:200),
                                   // RwStream, RwBool, RwSList fwd

// RWMBR/SDK/tool/dict/rtdict.cpp free functions (18 ledger
// symbols, 0x28AE00..0x28B724) reimplemented in RtDict.cpp from
// the arm64 disassembly + DWARF of the locked target. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// RtDictSchema (0x60) and its callback typedefs come from
// Animation/RpUvAnim.h; do not redefine them here. RwSList
// (balist.h:32, size 0x18) stays incomplete: this TU only holds
// pointers and walks the void** array its accessors return.
//
// Quirks preserved (TERAMATI): hint flags differ per call site
// (SchemaInit creates the dictionaries list with
// dictChunkType|0x40000, every other list/entry creation uses
// dictChunkType|0x30000); RtDictAddEntry writes through the
// _rwSListGetNewEntry result with no null check and ignores the
// addRefCB result; RtDictRemoveEntry copies
// *_rwSListGetEntry(entries, numEntries) -- one past the last
// entry, unlike RtDictSchemaRemoveDict/RtDictDestroy which use
// numEntries-1 -- into the removed slot before
// _rwSListDestroyEndEntries(entries, 1); _rtDictSchemaInitDict
// destroys the entries list but neither frees the dict nor
// clears dict->entries when appending to the schema fails;
// RtDictSchemaStreamReadDict returns the compatibility
// callback's entry pointer as the RtDict* when the stream
// version is below schema->compatibilityVersion, and drops the
// read entry's reference (destroyCB) right after adding it;
// RtDictStreamWrite returns null when the computed size wraps
// to 0; RtDictSchemaForAllDictionaries returns TRUE even when
// the callback stops the walk early; no null checks on the
// schema/dict arguments anywhere.
//
// Integration conflicts (do not edit those files from here):
// - Animation/RpUvAnim.cpp declares RtDictSchemaInit /
//   RtDictSchemaDestruct returning void; the originals return
//   RtDictSchema* / RwBool (TERAMATI x0). Same mangling.
// - Core/Streaming.cpp declares RtDictSchemaStreamReadDict
//   returning void* and _rpUVAnimDictSchema as an RtDictSchema*
//   pointer; the symbol is the schema object itself. Same
//   mangling for the function.
// - tests/collision_stubs.cpp weak-stubs RtDictDestroy,
//   RtDictSchemaSetCurrentDict and RtDictSchemaStreamReadDict;
//   the strong definitions in RtDict.cpp win.
//
// BELUM TERBUKTI: DWARF member names of RtDict (children not
// dumped; offsets/size TERAMATI), exact return-type spellings
// where the original merely leaves an argument in x0
// (SetCurrentDict void is INFERENSI), RwSList internals.

// rtdict.h:183 (DWARF size 0x10, TERAMATI; member names
// INFERENSI). Completes the forward declaration in RpUvAnim.h.
struct RtDict {
    RtDictSchema* schema; // 0x00
    RwSList* entries;     // 0x08
};
VALIDATE_SIZE(RtDict, 0x10);
VALIDATE_OFFSET(RtDict, schema, 0x0);
VALIDATE_OFFSET(RtDict, entries, 0x8);

// --- rtdict.cpp API (addresses TERAMATI) -------------------------
RtDictSchema* RtDictSchemaInit(RtDictSchema* schema); // 0x28AE00
RwBool RtDictSchemaDestruct(RtDictSchema* schema);    // 0x28AE44
RtDict* RtDictSchemaCreateDict(RtDictSchema* schema); // 0x28AE60
RtDict* _rtDictSchemaInitDict(RtDictSchema* schema,
                              RtDict* dict);          // 0x28AF20
RtDictSchema* RtDictSchemaAddDict(RtDictSchema* schema,
                                  RtDict* dict);      // 0x28AF88
RtDictSchema* RtDictSchemaRemoveDict(RtDictSchema* schema,
                                     RtDict* dict);   // 0x28AFCC
RtDict* RtDictSchemaGetCurrentDict(RtDictSchema* schema);
                                                      // 0x28B064
void RtDictSchemaSetCurrentDict(RtDictSchema* schema,
                                RtDict* dict);        // 0x28B06C
RwBool _rtDictDestruct(RtDict* dict);                 // 0x28B074
RtDict* RtDictAddEntry(RtDict* dict, void* entry);    // 0x28B0E0
void* RtDictFindNamedEntry(RtDict* dict,
                           const char* name);         // 0x28B128
const RtDict* RtDictForAllEntries(
    const RtDict* dict, void* (*callBack)(void*, void*),
    void* data);                                      // 0x28B1BC
RtDict* RtDictRemoveEntry(RtDict* dict, void* entry); // 0x28B228
RwBool RtDictDestroy(RtDict* dict);                   // 0x28B2D0
uint32 RtDictStreamGetSize(const RtDict* dict);       // 0x28B3D4
RtDict* RtDictSchemaStreamReadDict(RtDictSchema* schema,
                                   RwStream* stream); // 0x28B444
const RtDict* RtDictStreamWrite(const RtDict* dict,
                                RwStream* stream);    // 0x28B560
RwBool RtDictSchemaForAllDictionaries(
    RtDictSchema* schema,
    RtDict* (*callBack)(RtDict*, void*), void* data); // 0x28B6C0
