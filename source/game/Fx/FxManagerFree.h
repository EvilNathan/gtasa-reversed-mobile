#pragma once

#include "FxEmitter.h" // canonical Fx header: RwV3d,
                       // RwMatrixTag (0x40, VALIDATE_* in
                       // Maths/Quaternion.h)

// FxManagerFree — the 2 free functions of the original
// Effects/fxManager.cpp (ledger source_file_dwarf=
// 'Effects/fxManager.cpp', status unmapped before this
// batch; the FxManager_c methods of the same TU are
// already reversed in FxManager.h/.cpp), reimplemented in
// FxManagerFree.cpp from the arm64 disassembly of the
// locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI from use (DWARF has no
// formal-parameter DIEs for these); types are from the
// mangled names and return-void from DWARF (no DW_AT_type).
// No globals and no layout of their own, so no VALIDATE_*
// applies here; RwMatrixTag's layout (right 0x00, flags
// 0x0C, up 0x10, pad1 0x1C, at 0x20, pad2 0x2C, pos 0x30,
// pad3 0x3C, size 0x40) is pinned in Maths/Quaternion.h.
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): FxEmitter.h (included above) redefines
// FxEmitterPrt_c/FxSystem_c/FxSystemBP_c against
// FxManager.h/FxSystem.h. TestMatrix is declared TU-locally
// with asm labels in Fx/FxManager.cpp, Fx/FxSystem.cpp,
// Fx/FxEmitter_c.cpp, Animation/RpAnimBlend.cpp,
// Animation/CutsceneMgr.cpp and Peds/IKChain.cpp, and
// plainly in Vehicles/Bike.h and Fx/FxEmitter_c.h (same
// void signature); Core/Cam.cpp declares it
// `bool TestMatrix(void*)` under the same asm label —
// DWARF says void, so that declaration is wrong and its
// caller reads an untouched x0. Replace all of these with
// an include of this header at integration. Strong
// TestMatrix stubs in several tests/*.cpp will collide if
// this TU is linked into those test executables; the weak
// stub in tests/collision_stubs.cpp will not.

// 0x43D9F4, size 4, decl fxManager.cpp:40. A single `ret`:
// all three arguments are ignored and nothing is logged
// in this build (TERAMATI).
void LogTestMatrix(const char* a, const char* b, int32 c);

// 0x43D9F8, size 428, decl fxManager.cpp:46. Sanity-fixes
// a matrix in place (TERAMATI):
// - Null matrix: returns immediately.
// - Every component of right/up/at/pos must lie in
//   [-70000.0f, 70000.0f] (bounds inclusive; constants at
//   .rodata 0x744760/0x744764). Any component outside —
//   including NaN (fcmp+b.lt takes the reset branch on
//   unordered) and infinities — resets the whole matrix:
//   right=(1,0,0), up=(0,1,0), at=(0,0,1), pos=(0,0,0)
//   and flags |= 0x20003 (other flag bits preserved).
//   pad1/pad2/pad3 are left untouched.
// - Otherwise each basis vector that is exactly (0,0,0)
//   (-0.0 counts as zero) is replaced by its identity
//   axis, independently per axis. A zero pos is NOT
//   fixed, flags/pads are untouched, and there is no
//   length/orthonormality check: e.g. right=(70000,0,0)
//   passes verbatim.
void TestMatrix(RwMatrixTag* matrix);
