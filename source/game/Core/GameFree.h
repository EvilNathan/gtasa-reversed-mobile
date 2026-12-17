#pragma once

#include "../../core/Types.h"

// GameFree — the 4 free functions of the original Core/Game.cpp
// not yet reversed (ledger source_file_dwarf='Core/Game.cpp',
// status != reversed; the 22 CGame symbols of that TU are in
// Game.cpp), reimplemented in GameFree.cpp from the arm64
// disassembly of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified; note the jniLibs copy in samptest currently hashes
// differently, the merged_jni_libs copy matches). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The original TU's file-static counter gNumMemMoved (int32,
// Game.cpp:2142, 0xBC2470, symbol _ZL12gNumMemMoved) is defined
// in GameFree.cpp under its original symbol. Game.cpp carries
// its own anonymous-namespace copy for ProcessTidyUpMemory's
// reset; the counter is only ever incremented (here) and reset
// (there), never read in either TU (TERAMATI), but integration
// should still merge them into one. Game.cpp also declares
// TidyUpModelInfo2 as an external asm-labelled function and
// tests/collision_stubs.cpp weak-stubs it; this header's
// declaration supersedes both (coordinator's dedupe, not done
// here).

class CColModel;   // Collision/ColModel.h (canonical)
class CEntity;     // Core/Entity.h (canonical)
struct RpGeometry; // Peds/ClothesBuilder.h (canonical layout)

// 0x4D673C, size 84. DWARF Game.cpp:2146, return bool. Inlined
// into MoveColModelMemory at Game.cpp:2209/2211/2213/2215/2217/
// 2220 (TERAMATI DWARF inline records). Null *ptr: false, no
// call, counter untouched. Otherwise gNumMemMoved++ (before the
// call), *ptr is handed to CMemoryMgr::MoveMemory (0x6F7C90,
// identity in this build) and reloaded for the compare: same
// pointer back means false and *ptr untouched; anything else
// (including nullptr — quirk kept) is stored and true returned.
bool MoveMem(void** ptr);

// 0x4D6790, size 512. DWARF Game.cpp:2168, return bool.
// Parameter name INFERENSI from use: when true, the first actual
// move returns true immediately; when false everything is moved
// and the result is always false (quirk: the tail is
// `return MoveMem(&planeArray) && stopAfterFirstMove`).
// No m_pColData: false, no calls.
// Multiple-alloc (m_useSingleAlloc clear): MoveMem on the
// sphere, line/disk, box, triangle-vertex and triangle arrays
// in that order (0x08, 0x18, 0x10, 0x20, 0x28 — note lines
// before boxes), then the triangle-plane array.
// Single-alloc: the whole CCollisionData block is moved with a
// bare CMemoryMgr::MoveMemory (no gNumMemMoved++ — quirk), the
// five inner pointers are rebased by the sign-extended 32-bit
// delta in 0x08/0x10/0x18/0x20/0x28 order (nulls stay null),
// and if a plane array exists its link item
// (CCollisionData::GetLinkPtr, 0x3A4584) is pointed at the new
// block. The plane array itself then goes through MoveMem as
// above unless an earlier move already returned.
bool MoveColModelMemory(CColModel& model, bool stopAfterFirstMove);

// 0x4D6990, size 120. DWARF Game.cpp:2228, return RpGeometry*.
// Inlined into TidyUpModelInfo2 at Game.cpp:2269 (TERAMATI).
// Bare CMemoryMgr::MoveMemory on the geometry (no null check,
// no gNumMemMoved++): same pointer back returns nullptr.
// Otherwise triangles (0x38), preLitLum (0x40) and texCoords[0]
// / texCoords[1] only (0x48/0x50; texCoords[2..7] are NOT
// rebased — quirk kept) are shifted by the sign-extended 32-bit
// delta when non-null, morphTarget->parentGeom (0xA0, unchecked
// dereference) is set to the new geometry, which is returned.
RpGeometry* MoveGeometryMemory(RpGeometry* geometry);

// 0x4D6A08, size 236. DWARF Game.cpp:2258, return bool.
// Parameter name INFERENSI, same convention as above.
// Looks up CModelInfo::ms_modelInfoPtrs[entity->m_nModelIndex]
// (0xB666E0, int16 index sign-extended, no bounds/null check on
// the entry), calls virtual AsAtomicModelInfoPtr (vtable slot
// 2): null, or m_numRefs > 1, returns false without moving
// anything. Otherwise the model atomic's geometry
// (m_pRwObject +0x40, geometry +0x30; both dereferenced
// unchecked) goes through MoveGeometryMemory: unmoved returns
// false. On a move the model atomic gets the new geometry, and
// the entity's atomic (m_pRwObject +0x20) is updated only when
// it held the same geometry as the model atomic — a different
// entity geometry is left stale (quirk kept). The return value
// is the bool argument, so a successful move with false still
// returns false.
bool TidyUpModelInfo2(CEntity* entity, bool stopAfterFirstMove);
