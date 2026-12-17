#pragma once

#include "CdStreamOsw.h" // OSFileDataArea/OSFileAccessType/
                         // OSFileError (canonical definitions)
#include "Entity.h"      // canonical CEntity/CReference +
                         // CVector2D via Range.h (reused)
#include "FileMgr.h"     // canonical CFileMgr (reused)
#include "Pools.h"       // canonical CPool<T, U> (reused)
#include "../Peds/OctTree.h"           // canonical COctTree
#include "../Renderer/CarFXRenderer.h" // canonical
                                       // CCarFXRenderer/RpAtomic

// MiscFree4 — the last 6 unmapped ledger rows (scope=game,
// status != reversed), from five original TUs plus Pool.h,
// reimplemented in MiscFree4.cpp from the arm64 disassembly/
// DWARF/relocations of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs arm64-v8a copy read).
// Status: reversed, NOT verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
// Parameter names are INFERENSI (no formal-parameter DIEs
// survive); signatures, return types and decl lines are
// DWARF TERAMATI.
//
// Behaviour/quirks (TERAMATI, disassembly):
// - OSWOpenFile: a ':' anywhere in `name` (strchr) bypasses
//   the CFileMgr::ms_dirName prefix entirely; otherwise the
//   name opened is ms_dirName + name built with strcpy/
//   strcat into a 512-byte stack buffer (size INFERENSI
//   from the frame: buffer at sp+8, canary 0x200 bytes
//   above it) with no bounds check. OS_FileOpen's
//   OSFileError result and the handle it writes pass
//   through untouched. No null check on `name`.
// - TestModelIndices: bare `ret`, no arguments, no globals
//   touched; whatever it once checked is compiled out.
// - CheckReferences: walks entity->pReferences (+0x38)
//   through CReference::pNext (+0x00) to the null tail and
//   does nothing else — no writes, ppReferenceAddress
//   never read (the per-node check it once held is
//   compiled out, INFERENSI). Quirks kept: `entity` is
//   dereferenced unchecked (nullptr faults reading +0x38),
//   a cyclic list never returns, a dangling node faults.
// - GetTextureCorners: corners[4] = the axis-aligned square
//   x in [x*500-3000, x*500-2500], y in [(11-y)*500-3000,
//   (11-y)*500-2500], ordered (min,min), (max,min),
//   (max,max), (min,max), each int32 result converted to
//   float. No normalisation/division (raw 500-unit tiles,
//   y flipped about 11) and the int32 multiply/subtract
//   wraps on overflow; both kept. `corners` unchecked.
// - CPool<COctTree, COctTree>::~CPool: if m_nSize < 1 it
//   returns touching nothing (arrays not freed, pointers
//   not nulled). Otherwise, when m_bOwnsArrays, it
//   operator delete[]s m_aStorage and m_aFlags (each
//   null-checked; element destructors never run), then
//   nulls both pointers and zeroes m_nSize and
//   m_nFreeIndex (one 8-byte store at +0x10).
//   m_bOwnsArrays/m_bDealWithNoMemory are left as-is.
// - ForceVehiclePipeOnAtomicCB: file-static in the
//   original (_ZL mangling); calls
//   CCarFXRenderer::CustomCarPipeAtomicSetup(atomic),
//   ignores `data` and the callee's (void) result, and
//   returns `atomic`. No null check.
//
// The pool destructor and the callback are defined in
// MiscFree4.cpp only (asm labels carrying the exact ledger
// mangling, repo convention; see the .cpp for why the pool
// destructor cannot be a plain explicit instantiation
// against the canonical Pools.h), so the host test externs
// them by mangled name like StoreTemplate's test does.

using COctTreePool = CPool<COctTree, COctTree>;

VALIDATE_SIZE(COctTreePool, 0x20);
VALIDATE_OFFSET(COctTreePool, m_aStorage, 0x0);
VALIDATE_OFFSET(COctTreePool, m_aFlags, 0x8);
VALIDATE_OFFSET(COctTreePool, m_nSize, 0x10);
VALIDATE_OFFSET(COctTreePool, m_nFreeIndex, 0x14);
VALIDATE_OFFSET(COctTreePool, m_bOwnsArrays, 0x18);
VALIDATE_OFFSET(COctTreePool, m_bDealWithNoMemory, 0x19);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEntity, pReferences, 0x38);
VALIDATE_OFFSET(CReference, pNext, 0x0);
#pragma GCC diagnostic pop

// 0x4D29D0, size 176, decl Core/FileMgr.cpp:338.
OSFileError OSWOpenFile(OSFileDataArea area, void** file,
                        const char* name,
                        OSFileAccessType access);

// 0x4D9530, size 4, decl Core/ModelIndices.cpp:235. Empty.
void TestModelIndices();

// 0x4F3EC0, size 16, decl Core/references.cpp:453.
void CheckReferences(CEntity* entity);

// 0x5284CC, size 72, decl FrontEnd/Radar.cpp:3289.
void GetTextureCorners(int32 x, int32 y, CVector2D* corners);

// Defined in MiscFree4.cpp only (see header note):
// - CPool<COctTree, COctTree>::~CPool(), 0x54790C, size 96,
//   weak D2 only (no D1 in the binary), decl
//   Templates/Pool.h:50 (DWARF).
// - ForceVehiclePipeOnAtomicCB(RpAtomic*, void*), 0x5511BC,
//   size 36, decl Objects/CutsceneObject.cpp:83, returns
//   RpAtomic*.
