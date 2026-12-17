#pragma once

#include "World.h" // CWorld, CPlayerInfo, CSector, CRepeatSector,
                   // CPtrListSingleLink/DoubleLink (canonical)

// WorldFree2 — the 4 game-scope symbols whose DWARF source file
// is exactly 'AndNSight/C:/Projects/GTASANew/Code/Core/World.cpp'
// in the ledger (filter on source_file_dwarf, exact match): the
// four compiler-generated __cxx_global_array_dtor bodies for
// CWorld's static arrays. Reimplemented in WorldFree2.cpp from
// the arm64 disassembly of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT verified on device. Claims are TERAMATI
// (DWARF line info / disassembly / relocations) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The 5th exact-match ledger row, _GLOBAL__sub_I_World.cpp
// (0x235BB4, size 332, scope=library), is NOT defined here: it
// is the compiler-generated static initializer, reproduced by
// defining the globals (owned by World.cpp in this repo). For
// the record, TERAMATI from its disassembly/relocations, it:
// constructs CWorld::Players[0] then Players[1]
// (CPlayerInfo::CPlayerInfo 0x4ED54C, stride 0x1D8) and
// registers the plain array dtor below with __cxa_atexit; sets
// SnookerTableMax (0xBDCB08) = (2497.7925f, -1670.3999f,
// 13.19f) and SnookerTableMin (0xBDCB14) = (2495.8525f,
// -1671.4099f, 12.9f) (float bit patterns TERAMATI); memsets
// ms_aSectors (0x38400 bytes), ms_aRepeatSectors (0x1800) and
// ms_aLodPtrLists (0x1C20) to zero, registering the .4/.6/.8
// array dtors after each; then zeroes the head pointer of
// ms_listMovingEntityPtrs (0xC18340) and of
// ms_listObjectsWithControlCode (0xC18348), registering
// CPtrListDoubleLink::~CPtrListDoubleLink (0x512054) for each
// with __cxa_atexit. Quirk: the two single lists are destroyed
// through their real destructor, the arrays only through
// Flush() calls (below).
//
// Shared globals are NOT redefined here: Players / ms_aSectors /
// ms_aRepeatSectors / ms_aLodPtrLists are defined in World.cpp;
// WorldFree2.cpp only references them through World.h.
//
// Integration note: the plain '__cxx_global_array_dtor' name is
// also emitted (as a global) by other *Free TUs in this repo
// (PadFree, ScriptFree, Effect2dFree); in the original each TU
// had its own local symbol. Dedupe/localise when linking all
// of them into one binary.

// 0x235AA8, size 44, DWARF line World.cpp:84 (the Players
// definition). Destroys only the CPlayerPedData subobject
// (+0x08, size 0xD8) of each CWorld::Players element, in
// reverse order: Players[1] (Players+0x1E0) first, then
// Players[0] (Players+0x08, tail call), via
// CPlayerPedData::~CPlayerPedData (0x4F125C). Quirk TERAMATI:
// no ~CPlayerInfo is called; pPed and the rest of the element
// are untouched. Invented name bound to the original symbol.
extern "C" void WorldFree2GlobalArrayDtor()
    asm("__cxx_global_array_dtor.WorldFree2");

// 0x235AD4, size 80, DWARF line World.cpp:101 (ms_aSectors).
// Walks CWorld::ms_aSectors[14400] (stride 0x10) from element
// 14399 down to 0; per sector it calls
// CPtrListDoubleLink::Flush (0x4F29FC) on the dummy list
// (+0x08) first, then CPtrListSingleLink::Flush (0x4F2978) on
// the building list (+0x00) — reverse member order, and Flush
// rather than a destructor (quirks TERAMATI).
extern "C" void WorldFree2GlobalArrayDtor4()
    asm("__cxx_global_array_dtor.4.WorldFree2");

// 0x235B24, size 80, DWARF line World.cpp:102
// (ms_aRepeatSectors). Walks CWorld::ms_aRepeatSectors[256]
// (stride 0x18) from element 255 down to 0; per element it
// calls CPtrListDoubleLink::Flush on m_ptrListArray[2]
// (+0x10), then [1] (+0x08), then [0] (+0x00) — reverse list
// order (TERAMATI).
extern "C" void WorldFree2GlobalArrayDtor6()
    asm("__cxx_global_array_dtor.6.WorldFree2");

// 0x235B74, size 64, DWARF line World.cpp:103
// (ms_aLodPtrLists). Walks CWorld::ms_aLodPtrLists[900]
// (stride 0x08) from element 899 down to 0, calling
// CPtrListSingleLink::Flush on each (TERAMATI).
extern "C" void WorldFree2GlobalArrayDtor8()
    asm("__cxx_global_array_dtor.8.WorldFree2");
