#pragma once

#include "../Maths/Quaternion.h" // canonical RwV3d (0x0C) /
                                  // RwMatrixTag (0x40), reused

// RwVector — original RWMBR/SDK/src/plcore/bavector.cpp
// (bavector.h). All 18 ledger symbols of that TU
// (0x28196C..0x2826E4) reimplemented in RwVector.cpp from the
// arm64 disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly/nm of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layouts: RwV3d/RwMatrixTag come from Maths/Quaternion.h.
// RwV2d below is the batypes.h layout (size 0x08,
// DWARF); Renderer/RwCamera.h and Renderer/GrassRenderer.h
// carry identical local copies — do not include them next to
// this header until deduped at integration. ModelInfo
// headers declare RwV3dTransformPoints compatibly.
//
// Module state (TERAMATI): vectorModule {globalsOffset,
// numInstances} at 0x89A970 (split .0/.1 in the binary); the
// globals block at RwEngineInstance + globalsOffset holds
// { uint32* sqrtTable; uint32* invSqrtTable; multPointFn;
// multPointsFn; multVectorFn; multVectorsFn; } (offsets
// 0x00/0x08/0x10/0x18/0x20/0x28, field names INFERENSI).
// Each table is a 0x4000-byte engine-malloc block of 4096
// uint32 entries built by _rwVectorOpen. Engine function
// pointers (TERAMATI offsets): +0x248 malloc, +0x250 free.
//
// Sqrt/invSqrt are table approximations, NOT libm (TERAMATI):
// for input bits b != 0, t = b + 0x800, the entry is
// table[((t & 0xFFF000) >> 10) / 4]; sqrt result bits are
// ((t >> 1) & 0x3FC00000) + entry, invSqrt result bits are
// (0x3FC00000 & ~(t >> 1)) + entry. Input bits exactly 0
// (+0.0f only; -0.0f goes through the table) return +0.0f.
// Negative/NaN/inf inputs also go through the table.
//
// Quirks preserved (TERAMATI): _rwV3dNormalize returns the
// inverse length and never reports an error, while
// RwV3dNormalize/RwV2dNormalize return the (approximate)
// length, write the scaled vector first, and only then
// report _rwerror(0x19) via RwErrorSet when the length is
// not > 0 (zero or NaN); the RwV3dTransform* wrappers ignore
// the installed function's return value and return their out
// argument; _rwVectorOpen installs the default mult
// functions and stores globalsOffset before allocating, and
// stores sqrtTable before the second allocation, so a failed
// open leaves those behind (numInstances not incremented)
// and a later _rwVectorClose frees whatever pointers are
// stored; _rwVectorClose frees invSqrtTable before
// sqrtTable, nulls each only when it was non-null, and
// decrements numInstances unconditionally; both ignore
// their size argument (Close also ignores offset).
//
// BELUM TERBUKTI: exact source spellings of the
// module-globals field names and of the mult-fn typedef
// names below.

using RwBool = int32; // RenderWare boolean
struct RwError;       // baerr.h, size 0x08 (RwTexture.h)

struct RwV2d { // batypes.h:358, size 0x08 (DWARF)
    float x; // 0x00
    float y; // 0x04
};
VALIDATE_SIZE(RwV2d, 0x8);
VALIDATE_OFFSET(RwV2d, x, 0x0);
VALIDATE_OFFSET(RwV2d, y, 0x4);

using RwV3dMultFn = RwV3d* (*)(RwV3d* out, const RwV3d* in,
                                const RwMatrixTag* matrix);
using RwV3dMultsFn = RwV3d* (*)(RwV3d* out, const RwV3d* in,
                                 int32 count,
                                 const RwMatrixTag* matrix);

// The 4 file-static defaults VectorMultPoint (0x2819F4),
// VectorMultPoints (0x281A60), VectorMultVector (0x281C48)
// and VectorMultVectors (0x281CA0) are declared only in
// RwVector.cpp; they are reached through the globals slots
// installed by _rwVectorOpen / _rwVectorSetMultFn.

RwBool _rwVectorSetMultFn(RwV3dMultFn multPointFn,
                          RwV3dMultsFn multPointsFn,
                          RwV3dMultFn multVectorFn,
                          RwV3dMultsFn multVectorsFn); // 0x28196C
float _rwV3dNormalize(RwV3d* out, const RwV3d* in);    // 0x281E50
float _rwInvSqrt(float value);                         // 0x281EF4
float RwV3dNormalize(RwV3d* out, const RwV3d* in);     // 0x281F68
float _rwSqrt(float value);                            // 0x282094
float RwV3dLength(const RwV3d* vector);                // 0x282104
float RwV2dLength(const RwV2d* vector);                // 0x282188
float RwV2dNormalize(RwV2d* out, const RwV2d* in);     // 0x282204
RwV3d* RwV3dTransformPoint(RwV3d* out, const RwV3d* in,
                           const RwMatrixTag* matrix); // 0x28231C
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in,
                            int32 count,
                            const RwMatrixTag* matrix); // 0x28235C
RwV3d* RwV3dTransformVector(RwV3d* out, const RwV3d* in,
                            const RwMatrixTag* matrix); // 0x28239C
RwV3d* RwV3dTransformVectors(RwV3d* out, const RwV3d* in,
                             int32 count,
                             const RwMatrixTag* matrix); // 0x2823DC
void* _rwVectorClose(void* instance, int32 offset,
                     int32 size); // 0x28241C
void* _rwVectorOpen(void* instance, int32 offset,
                    int32 size); // 0x2824B0
