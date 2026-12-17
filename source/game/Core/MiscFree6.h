#pragma once

#include "Clock.h"     // canonical CClock statics (reused)
#include "Placeable.h" // canonical CVector/CPlaceable/CMatrix

// MiscFree6 — 6 remaining class-less ledger rows from six
// original TUs, reimplemented from arm64 disassembly/DWARF of
// the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy read). Status: reversed,
// NOT verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. DWARF has no formal-parameter
// DIEs for these, so parameter names are INFERENSI; signatures
// and return types are TERAMATI (mangled names + DW_AT_type).
//
// Integration: Vehicles/Boat.h already declares
// GetBoatAtomicObjectCB identically; TaskAllocatorKillOnFoot.cpp
// carries a file-static inlined copy of TaskIsFighting;
// Renderer/Coronas.cpp carries a file-static inlined copy of
// FadeVectorLocation. Dedupe is the coordinator's call.

struct RwObject; // RenderWare; only flags byte +0x02 touched
                 // (full layout in Peds/ClothesBuilder.h, which
                 // cannot be included with Placeable.h: both
                 // define RwV3d)

// 0x668DAC, size 64, decl taskallocator.cpp:153, bool.
// True for types 0x3FC..0x405 selected by mask 0x35D (offsets
// 0,2,3,4,6,8,9: 1020,1022,1023,1024,1026,1028,1029), plus
// 0x44D (1101) and 0x5DE (1502); false otherwise, including
// negative types (unsigned range test, TERAMATI).
bool TaskIsFighting(int32 type);

// 0x6813F4, size 16, decl Bike.cpp:123, RwObject*.
// If flags byte (+0x02, name INFERENSI) has bit 2 set, stores
// object through data (*(RwObject**)data = object); otherwise
// data is untouched. Always returns object unchanged. No null
// check: object is dereferenced unconditionally, data only on
// the flagged path (TERAMATI).
RwObject* GetBikeAtomicObjectCB(RwObject* object, void* data);

// 0x68CC08, size 16, decl boat.cpp:104, RwObject*.
// Byte-for-byte the same body as GetBikeAtomicObjectCB.
RwObject* GetBoatAtomicObjectCB(RwObject* object, void* data);

// 0x69089C, size 4, decl cranes.cpp:1241, void.
// Bare `ret` (same stubbed-out cranes TU as CCranes, see
// Vehicles/Cranes.h): neither argument is read, nothing is
// written, null data is harmless (TERAMATI). Why stubbed is
// BELUM TERBUKTI.
void CranesLoad(uint8* data, uint32 size);

// 0x6C68F0, size 104, decl Placeable.h via Coronas.cpp:1596,
// float. 2D distance from TheCamera (0xBBA8D0, GOT reloc
// TERAMATI; position = m_pMat->tx/ty when a matrix is
// allocated, else m_transform.m_translate.x/y, canonical
// CPlaceable layout) to (pos.x, pos.y); pos.z and camera z are
// ignored. Returns 1 when dist >= range + 100, 0 when
// dist <= range, else (dist - range) / 100 (constant 100.0f at
// 0x738F6C, TERAMATI). NaN dist falls through to the division
// and returns NaN (fcmp/b.ge/b.le order, TERAMATI).
float FadeVectorLocation(CVector pos, float range);

// 0x6C7844, size 192, decl clock.h via Coronas.cpp:2268,
// float. t = CClock::ms_nGameClockHours*60 +
// ms_nGameClockMinutes + ms_nGameClockSeconds/60.0f (GOT
// relocs to 0xBBBC1A/0xBBBC1B/0xBBBC1C, TERAMATI; canonical
// CClock statics reused). Piecewise: t < 360 (06:00) -> 1;
// t < 420 (07:00) -> (420 - t)/60; t < 1200 (20:00) -> 0;
// t < 1260 (21:00) -> (1260 - t)/(-60) + 1 (negative divisor
// -60.0f at 0x73E760 kept verbatim, TERAMATI quirk);
// t >= 1260 -> 1. Boundaries are exact: 360 gives 1 via the
// dawn ramp, 420/1200 give 0, 1260 gives 1.
float GetDayNightBalance();
