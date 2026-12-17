#pragma once

#include "RpSkin.h" // RpAtomic / RpSkin / RpHAnimHierarchy /
                    // RwMatrixWeights / RwV3d / SkinGlobals /
                    // RwMatrixTag (fwd) layouts (canonical)

// X86MatBl — original RWMBR/SDK/plugin/skin2/mbr/x86matbl.cpp
// (3 ledger functions, 0x25CAF8..0x25D3D8), reimplemented in
// X86MatBl.cpp from the arm64 disassembly + DWARF of the locked
// target (libGTASA.so SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts (TERAMATI, canonical headers): RpAtomic 0xA8 (frame
// 0x08), RpHAnimHierarchy 0x40 (flags 0x00, numNodes 0x04,
// pMatrixArray 0x08, pNodeInfo 0x18; node stride 0x18, pFrame
// 0x10), SkinGlobals 0x70 (matrixCache.aligned 0x10),
// RwMatrixTag 0x40 (right 0x00, up 0x10, at 0x20, pos 0x30;
// complete definition in Maths/Quaternion.h, whose RwV3d
// collides with ClothesBuilder.h's, so it stays forward-
// declared here and is reached by byte offset in the .cpp),
// RwMatrixWeights 0x10 (w0..w3), RwV3d 0x0C.
//
// Both Prepare functions return RwMatrixTag* (DWARF type
// "RwMatrix *", decl lines 132 / 247): the aligned matrix
// cache, or nullptr when hierarchy is null. Hierarchy flag
// bits tested (values TERAMATI; names from Animation/
// RpHAnim.h): 0x0002 rpHANIMHIERARCHY_NOMATRICES first, then
// 0x4000 rpHANIMHIERARCHY_LOCALSPACEMATRICES.
//
// Quirks (TERAMATI, kept as-is):
// - Prepare*: only hierarchy is null-checked. With a hierarchy,
//   _rpSkinGlobals.matrixCache.aligned is loaded and
//   RpSkinGetSkinToBoneMatrices(skin) is called before flags
//   are read, even when numNodes < 1 (then nothing is written
//   and aligned is still returned). atomic/skin are never
//   checked. numNodes and the matrix/node pointers are
//   re-read every iteration, so a callee mutating them
//   affects the loop.
// - PrepareAtomicMatrix: NOMATRICES multiplies
//   invBone[i] * LTM(node[i].pFrame), then by the inverse of
//   LTM(atomic->frame); LOCALSPACE is just
//   invBone[i] * pMatrixArray[i] (atomic untouched); the
//   default is invBone[i] * pMatrixArray[i] then by that same
//   inverse atomic LTM. The inverse is computed once, before
//   the loop, in the two branches that use it.
// - PrepareAtomicMatrixWorldSpace mirrors it without the
//   inverse: NOMATRICES is invBone[i] * LTM(node[i].pFrame),
//   LOCALSPACE is invBone[i] * pMatrixArray[i] then by
//   LTM(atomic->frame) (fetched once), default is just
//   invBone[i] * pMatrixArray[i].
// - GenericMatrixBlend (DWARF decl line 329): per vertex, up
//   to four influences in order. An influence is skipped —
//   and all later influences of that vertex with it — when
//   the weight's signed bit pattern is < 1, i.e. w <= +0.0f,
//   any negative (incl. -0.0f and negative NaN), but not a
//   positive NaN or the smallest denormal (bits == 1). So a
//   zero w1 silently drops a positive w2/w3, and a bad w0
//   leaves dst/dstNormals completely untouched. Influence 0
//   assigns, later ones accumulate. Positions include the
//   matrix pos row, normals do not; normals are only touched
//   when the normals pointer is non-null (dstNormals is then
//   dereferenced unchecked). Bone index bytes are unsigned,
//   little-endian order. dst advances by the uint32 stride
//   (zero-extended) per vertex; weights/indices/verts/normals
//   advance even for skipped vertices. numVertices < 1 does
//   nothing.
//
// CONFLICTS / DEDUPE for the coordinator:
// - SkinMBR.cpp and tests/test_skin_mbr.cpp declare
//   _rpSkinPrepareAtomicMatrix as returning void; DWARF and
//   the disassembly (x0 = aligned / nullptr) give
//   RwMatrixTag*. The mangled symbol matches; those
//   declarations should be replaced by an include of this
//   header. Their _rpSkinGenericMatrixBlend declaration is
//   already compatible.
// - RwMatrixMultiply / RwMatrixInvert are declared in
//   Renderer/RwMatrix.h and RwFrameGetLTM in Renderer/
//   RwFrame.h; RwMatrix.h cannot be included next to
//   RpSkin.h (duplicate RwV3d via Maths/Quaternion.h), so
//   X86MatBl.cpp declares the three externals itself with
//   the exact original mangling.
// - tests/collision_stubs.cpp may weak-stub these names; the
//   strong definitions here win where linked.
//
// BELUM TERBUKTI: the original parameter names (ledger/DWARF
// types only) and whether the source spelled the weight test
// as a float comparison the compiler turned into the bit
// test — the bit-pattern behaviour above is what the binary
// does either way.

RwMatrixTag* _rpSkinPrepareAtomicMatrix(
    RpAtomic* atomic, RpSkin* skin,
    RpHAnimHierarchy* hierarchy); // 0x25CAF8
RwMatrixTag* _rpSkinPrepareAtomicMatrixWorldSpace(
    RpAtomic* atomic, RpSkin* skin,
    RpHAnimHierarchy* hierarchy); // 0x25CC7C
void _rpSkinGenericMatrixBlend(int32 numVertices,
                               const RwMatrixWeights* weights,
                               const uint32* indices,
                               const RwMatrixTag* matrices,
                               uint8* dst, const RwV3d* verts,
                               uint8* dstNormals,
                               const RwV3d* normals,
                               uint32 stride); // 0x25CDD0
