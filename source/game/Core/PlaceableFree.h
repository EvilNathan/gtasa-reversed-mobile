#pragma once

#include "Placeable.h"  // canonical CSimpleTransform / CMatrix /
                        // CMatrixLinkList / gMatrixList (reused)

// PlaceableFree — the 9 free functions of the original
// Core/Placeable.cpp not yet reversed (ledger
// source_file_dwarf='Core/Placeable.cpp', status != reversed),
// reimplemented in PlaceableFree.cpp from the arm64 disassembly
// of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims
// are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI (DWARF carries no formal
// parameters for these); signatures, return types, decl lines
// and layouts are TERAMATI (DWARF / disassembly / Placeable.h).
//
// Entity.cpp / PlantMgr.cpp / AttractorScanner.cpp / Camera.cpp
// already declare some of these locally with identical mangling;
// including this header there instead is the coordinator's
// dedupe call, not done here.

// 0x4EB6D4, size 160, decl Placeable.cpp:166. sprintf's into the
// caller's buffer (no size argument, TERAMATI): format at
// 0x750578 is "Free %d, Used %d, Used2 %d", filled with the
// gMatrixList free / list1 / list2 counts in that order (the
// GetNumFree/GetNumUsed1/GetNumUsed2 walks inlined). The
// sprintf return value is discarded (DWARF return void).
void PrintNumMatrices(char* buffer);

// Rotation is around Z by m_heading: x' = c*x - s*y,
// y' = s*x + c*y with c = cosf(heading) computed before
// s = sinf(heading) (TERAMATI PLT order in all six simple-
// transform functions). Points also add m_translate; vectors
// pass z through untouched (raw word copy in the out/plural
// forms, TERAMATI).

// 0x4EB774, size 108, decl Placeable.cpp:179. Returns by value
// in s0-s2; inputs are fully loaded before computing.
RwV3d TransformPoint(const CSimpleTransform& transform,
                     const RwV3d& in);
// 0x4EB7E0, size 140, decl Placeable.cpp:194. Quirk: out.x is
// stored before in.x/in.y are reloaded for out.y, so aliasing
// out with in feeds the NEW x into y (TERAMATI store order).
void TransformPoint(RwV3d& out, const CSimpleTransform& transform,
                    const RwV3d& in);
// 0x4EB86C, size 416, decl Placeable.cpp:208. cosf/sinf run
// even when count == 0 (TERAMATI: before the cbz). The body is
// a NEON 4-wide loop plus scalar tail (compiler vectorisation
// of the per-element form); the scalar tail keeps the same
// store-then-reload aliasing quirk per element. Negative count
// wraps to a huge uint32 trip count (cbz + decrement loop),
// it does not return early.
void TransformPoints(RwV3d* out, int32 count,
                     const CSimpleTransform& transform,
                     const RwV3d* in);

// 0x4EBA0C, size 88, decl Placeable.cpp:227. No translation.
RwV3d TransformVector(const CSimpleTransform& transform,
                      const RwV3d& in);
// 0x4EBA64, size 104, decl Placeable.cpp:242. Same aliasing
// quirk as TransformPoint(out, ...): y reads the stored x when
// out aliases in.
void TransformVector(RwV3d& out, const CSimpleTransform& transform,
                     const RwV3d& in);
// 0x4EBACC, size 136, decl Placeable.cpp:256. Scalar loop;
// cosf/sinf run even when count == 0; negative count wraps.
void TransformVectors(RwV3d* out, int32 count,
                      const CSimpleTransform& transform,
                      const RwV3d* in);

// Matrix forms: both copy the CMatrix into the shared
// CGame::m_pWorkingMatrix1 (0xBC2458) via
// CMatrix::CopyToRwMatrix, call RwMatrixUpdate on it AGAIN
// (CopyToRwMatrix already updates — double update TERAMATI),
// then loop RwV3dTransformVector/Point per element, reloading
// m_pWorkingMatrix1 every iteration. All of that runs even
// when count == 0; negative count wraps. Return values of the
// RW calls are ignored.
// 0x4EBB54, size 108, decl Placeable.cpp:277.
void TransformVectors(RwV3d* out, int32 count, const CMatrix& matrix,
                      const RwV3d* in);
// 0x4EBBC0, size 108, decl Placeable.cpp:295.
void TransformPoints(RwV3d* out, int32 count, const CMatrix& matrix,
                      const RwV3d* in);
