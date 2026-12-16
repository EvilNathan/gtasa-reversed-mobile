#pragma once

#include "FileLoader.h" // canonical CFileLoader + RpAtomic/RpClump fwd
#include "SerializedColTriangle.h"      // CSerializedColTriangle
#include "SerializedColTrianglePlane.h" // CSerializedColTrianglePlane,
                                        // CompressedVector
// ColModel.h (via SerializedColTriangle.h): CColModel, CColTriangle,
// CollisionVector (= CVector); ColPrimitives.h: CColSphere/CColBox/
// CColLine. All reused, none redefined here.

// FileLoaderFree — the 12 free functions of the original
// Core/FileLoader.cpp not yet reversed (ledger scope=game,
// source_file_dwarf='Core/FileLoader.cpp', status != reversed),
// reimplemented in FileLoaderFree.cpp from the arm64 disassembly
// of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims
// are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (coordinator's call, not done here):
//  - FileLoader.cpp already carries a file-static copy of
//    ClumpAtomicCloneAndAttach (0x4D06D0) and a plain declaration
//    of GetNameAndDamage; drop the copy / include this header
//    there. The static copy and the asm-labelled definition in
//    FileLoaderFree.cpp do not collide at link time (local vs
//    global binding, same _ZL name).
//  - SwapEndianness<T> is also declared in PathFind.h /
//    AEMP3TrackLoader.h and defined inline in AnimManager.h;
//    this is the same template, only the 7 FileLoader.cpp
//    instantiations below are defined in FileLoaderFree.cpp.

class CColModelSection; // layout BELUM TERBUKTI (see ColModel.h);
                        // only its name is needed for the
                        // SwapEndianness instantiation mangling

// 0x4D022C, size 312, decl FileLoader.cpp:238 (DWARF).
// Strips a trailing "_dam" (damaged=true) or "_l0"/"_L0"
// (damaged=false) suffix, else copies the whole name
// (damaged=false). Quirks kept (TERAMATI): no length check, so
// names shorter than 4 chars are indexed before the buffer;
// the "_dam" test is case-sensitive but the 'l' test is
// (c | 0x20) == 'l' (matches exactly 'L' and 'l'); the
// length is truncated to int32 before indexing.
void GetNameAndDamage(const char* name, char* outName,
                      bool& damaged);

// ClumpAtomicCloneAndAttach (0x4D06D0, size 76) is file-static
// in the original (_ZL25ClumpAtomicCloneAndAttachP8RpAtomicPv)
// and defined in FileLoaderFree.cpp only, with an asm label
// carrying the _ZL mangling but global binding (repo
// convention) so the host test can extern it. It clones the
// atomic, sets the clone's frame to the child frame at
// atomic->frame+0xC0, adds the clone to the clump in `data`,
// and returns the original atomic (all TERAMATI; "child" name
// INFERENSI). No null checks.

// SwapEndianness<T> instantiations 0x4D1ED4..0x4D1EEC, 4 bytes
// each: a single `ret` (TERAMATI) — this little-endian build
// swaps nothing, whatever T is. Defined for exactly:
// CColSphere, CColBox, CColLine, CColTriangle,
// CSerializedColTriangle, CSerializedColTrianglePlane,
// CColModelSection.
template <typename T>
void SwapEndianness(T* p);

// 0x4D1EF0, size 4: single `ret` (TERAMATI), model untouched.
void SwapModelEndianness(CColModel& model);

// 0x4D1F64, size 264, decl FileLoader.cpp:1898 (DWARF return
// CollisionVector*). mallocs count CollisionVector (12 bytes
// each) and converts each CompressedVector (3x int16, 6 bytes)
// scaling by 1/128 (0.0078125f, TERAMATI bit pattern in both
// the vector and scalar paths). Quirks kept: malloc is called
// unconditionally with sign-extended count*12 (count < 1 still
// allocates / requests a huge block when negative), neither
// the input nor the malloc result is null-checked, and the
// input array is neither modified nor freed.
CollisionVector* TranslationCollisionVectorFixup(
    CompressedVector* vectors, int32 count);

// 0x4D2674, size 268, decl FileLoader.cpp:1909. Same as above
// with scale 1/4096 (0.000244140625f, TERAMATI).
CollisionVector* NormalCollisionVectorFixup(
    CompressedVector* vectors, int32 count);

// Layout pins for the structs these functions touch (canonical
// headers pin them too; repeated here so this TU fails loudly
// if a canonical layout ever drifts).
VALIDATE_SIZE(CompressedVector, 0x6);
VALIDATE_OFFSET(CompressedVector, x, 0x0);
VALIDATE_OFFSET(CompressedVector, y, 0x2);
VALIDATE_OFFSET(CompressedVector, z, 0x4);
VALIDATE_SIZE(CollisionVector, 0xC);
VALIDATE_OFFSET(CollisionVector, x, 0x0);
VALIDATE_OFFSET(CollisionVector, y, 0x4);
VALIDATE_OFFSET(CollisionVector, z, 0x8);
VALIDATE_SIZE(CColSphere, 0x14);
VALIDATE_SIZE(CColBox, 0x1C);
VALIDATE_SIZE(CColLine, 0x20);
VALIDATE_SIZE(CColTriangle, 0x10);
VALIDATE_SIZE(CSerializedColTriangle, 0x8);
VALIDATE_SIZE(CSerializedColTrianglePlane, 0xA);
VALIDATE_SIZE(CColModel, 0x38);
