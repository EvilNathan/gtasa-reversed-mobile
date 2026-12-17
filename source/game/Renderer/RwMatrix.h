#pragma once

#include "../Maths/Quaternion.h" // canonical RwMatrixTag (0x40) /
                                  // RwV3d (0x0C) layouts, reused

// RwMatrix — original RWMBR/SDK/src/plcore/bamatrix.cpp
// (bamatrix.h). All 26 ledger symbols of that TU
// (0x27DBA0..0x27F2C0) reimplemented in RwMatrix.cpp from the
// arm64 disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts: RwMatrixTag/RwV3d come from Maths/Quaternion.h
// (right 0x00, flags 0x0C, up 0x10, pad1 0x1C, at 0x20,
// pad2 0x2C, pos 0x30, pad3 0x3C; size 0x40, TERAMATI).
// Do not include Peds/ClothesBuilder.h or Renderer/RwFrame.h
// next to this header until deduped at integration:
// ClothesBuilder.h carries its own RwV3d definition and
// RwFrame.h its own RwOpCombineType definition (values agree).
// Maths/Matrix.h already declares RwMatrixUpdate /
// RwMatrixDestroy compatibly; ModelInfo/PedWeaponTimeModelInfo.h
// and VehicleModelInfo.h forward-declare RwOpCombineType and
// declare RwMatrixInvert / RwMatrixTransform compatibly.
//
// flags bits (TERAMATI): 0x1 orthonormal, 0x2 unitary
// (INFERENSI names; Optimize sets/clears them from the normal /
// orthogonal errors), 0x20000 identity type. The module
// globals block at RwEngineInstance + matrixModule.globalsOffset
// holds { RwFreeList* matrixFreeList; int32 optimizations;
// pad; multFn; RwMatrixTolerance tolerances; } (offsets
// 0x00/0x08/0x10/0x18 TERAMATI, field names INFERENSI).
// _rwMatrixFreeListBlockSize = 256, _rwMatrixFreeListPreallocBlocks
// = 1, default tolerances {0.01f, 0.01f, 0.01f} (TERAMATI .data /
// .rodata). Engine function pointers (TERAMATI offsets):
// +0x268 freeListAlloc, +0x270 freeListFree.
//
// Quirks preserved (TERAMATI): RwMatrixRotate returns the
// matrix even when the inner combine fails and returns null;
// identity init (Create, Scale/Translate REPLACE) leaves
// pad1/pad2/pad3 untouched (Create and Scale/Translate
// REPLACE alike; device A/B 2026-12-17 disproved an earlier
// pad1-zeroing transcription); Scale REPLACE nets
// flags &= ~0x20003 while Translate REPLACE nets
// flags = (flags | 0x3) & ~0x20000; the combine paths of
// RotateOneMinusCosineSine / Transform copy the uninitialised
// pad words of the stack result into the matrix; generic
// invert writes the right row before reading the rest of the
// source (out == in corrupts) and uses invDet = 1/det,
// or 1 when det is exactly 0.0f bits (-0.0f gives -inf);
// invalid combine type
// reports _rwerror(0x80000003, "Invalid combination type")
// via RwErrorSet and returns null; RwMatrixOptimize only
// rewrites flags, never the vectors; QueryRotate centre is
// MatrixInvertGeneric(I - M) applied to pos, and I - M is
// singular for a pure rotation (det 0, invDet 1), so the
// centre is the adjugate applied to pos, not a true centre.
//
// BELUM TERBUKTI: exact source spellings of the module-globals
// field names and of the tolerance field names (order
// normal/orthogonal/identity is TERAMATI from Optimize).

using RwBool = int32; // RenderWare boolean

struct RwFreeList; // bamemory.h, size 0x38 (Renderer/RpMatFx.h)
struct RwError;    // baerr.h, size 0x08 (Renderer/RwTexture.h)

// RwOpCombineType (bamatrix.h). Values TERAMATI: 0 replace,
// 1 preconcat (transform applied first), 2 postconcat.
enum RwOpCombineType : int32 {
    rwCOMBINEREPLACE = 0,
    rwCOMBINEPRECONCAT = 1,
    rwCOMBINEPOSTCONCAT = 2,
};

// RwMatrixTolerance (bamatrix.h:214, size 0x0C, TERAMATI DWARF;
// field order TERAMATI from RwMatrixOptimize, names INFERENSI).
struct RwMatrixTolerance {
    float normal;     // 0x00
    float orthogonal; // 0x04
    float identity;   // 0x08
};
VALIDATE_SIZE(RwMatrixTolerance, 0xC);
VALIDATE_OFFSET(RwMatrixTolerance, normal, 0x0);
VALIDATE_OFFSET(RwMatrixTolerance, orthogonal, 0x4);
VALIDATE_OFFSET(RwMatrixTolerance, identity, 0x8);

using RwMatrixMultFn = void (*)(RwMatrixTag* dst,
                                const RwMatrixTag* src1,
                                const RwMatrixTag* src2);

// File-static in the original TU (mangled _ZL...); declared
// static here so the mangling matches exactly.
static void MatrixMultiply(RwMatrixTag* dst,
                           const RwMatrixTag* src1,
                           const RwMatrixTag* src2); // 0x27DBD4
static void MatrixInvertGeneric(RwMatrixTag* dst,
                                const RwMatrixTag* src); // 0x27E8FC

RwBool _rwMatrixSetMultFn(RwMatrixMultFn multFn); // 0x27DBA0
RwBool _rwMatrixSetOptimizations(int32 optimizations); // 0x27DDA0
float _rwMatrixDeterminant(const RwMatrixTag* matrix); // 0x27DDC8
float _rwMatrixOrthogonalError(const RwMatrixTag* matrix); // 0x27DE08
float _rwMatrixNormalError(const RwMatrixTag* matrix); // 0x27DE54
float _rwMatrixIdentityError(const RwMatrixTag* matrix); // 0x27DEB0
void* _rwMatrixClose(void* instance, int32 offset,
                     int32 size); // 0x27DF20
void RwMatrixSetFreeListCreateParams(int32 blockSize,
                                     int32 numBlocksToPrealloc); // 0x27DF88
void* _rwMatrixOpen(void* instance, int32 offset,
                    int32 size); // 0x27DF9C
RwBool RwEngineSetMatrixTolerances(
    const RwMatrixTolerance* tolerances); // 0x27E064
RwBool RwEngineGetMatrixTolerances(
    RwMatrixTolerance* tolerances); // 0x27E094
RwMatrixTag* RwMatrixOptimize(
    RwMatrixTag* matrix,
    const RwMatrixTolerance* tolerances); // 0x27E0C8
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix); // 0x27E218
RwMatrixTag* RwMatrixMultiply(RwMatrixTag* dst,
                              const RwMatrixTag* src1,
                              const RwMatrixTag* src2); // 0x27E230
RwMatrixTag* RwMatrixOrthoNormalize(
    RwMatrixTag* matrixOut,
    const RwMatrixTag* matrixIn); // 0x27E280
RwMatrixTag* RwMatrixRotateOneMinusCosineSine(
    RwMatrixTag* matrix, const RwV3d* axis,
    float oneMinusCosine, float sine,
    RwOpCombineType combineOp); // 0x27E574
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix,
                            const RwV3d* axis, float angle,
                            RwOpCombineType combineOp); // 0x27E710
RwMatrixTag* RwMatrixInvert(RwMatrixTag* matrixOut,
                            const RwMatrixTag* matrixIn); // 0x27E7C8
RwMatrixTag* RwMatrixScale(RwMatrixTag* matrix,
                           const RwV3d* scale,
                           RwOpCombineType combineOp); // 0x27EA9C
RwMatrixTag* RwMatrixTranslate(RwMatrixTag* matrix,
                               const RwV3d* translation,
                               RwOpCombineType combineOp); // 0x27EC8C
RwMatrixTag* RwMatrixTransform(RwMatrixTag* matrix,
                               const RwMatrixTag* transform,
                               RwOpCombineType combineOp); // 0x27EDE0
RwMatrixTag* RwMatrixQueryRotate(const RwMatrixTag* matrix,
                                 RwV3d* axis, float* angle,
                                 RwV3d* centre); // 0x27EF00
RwBool RwMatrixDestroy(RwMatrixTag* matrix); // 0x27F220
RwMatrixTag* RwMatrixCreate(); // 0x27F260
