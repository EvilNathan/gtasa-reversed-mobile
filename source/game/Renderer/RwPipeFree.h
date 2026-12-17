#pragma once

#include "../../core/Types.h"

// RwPipeFree — original RWMBR/SDK/src/pipe/p2/bapipe.cpp.
// All 4 ledger symbols of that TU (0x2768A4..0x276908) are
// reimplemented in RwPipeFree.cpp from the arm64 disassembly
// + DWARF + relocations of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348bd6
// 61da4edc6af11, verified before starting on the merged_jni_libs
// arm64-v8a copy). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly/nm/relocations of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// This TU defines no struct layout of its own, so there is
// nothing to VALIDATE_SIZE/VALIDATE_OFFSET here: RwCamera is
// only forward-declared (bacamera.h, size 0x1B0 per DWARF as
// noted in RwClump.h/BaIntoGl.h; never dereferenced here).
// RwBool is the canonical bacore.h alias (DWARF return type
// of _rwPipeAttach); identical aliases already exist in
// P2Core.h and other headers — do not include two definitions
// in one TU, dedupe at integration.
//
// State (TERAMATI): none owned by this TU. _rwRenderPipelineOpen
// writes the plain (unmangled) global _rxPipelineGlobalsOffset
// (0x89A778, GOT slot 0x84E188; defined in P2Core.cpp) and
// delegates to _rxPipelineOpen/_rxPipelineClose (p2core.cpp,
// reversed in P2Core.cpp; PLT relocations 0x842718/0x846598).
//
// Quirks preserved (TERAMATI, details in RwPipeFree.cpp):
// - Open stores offset into _rxPipelineGlobalsOffset BEFORE
//   calling _rxPipelineOpen, so the offset stays written even
//   when the open fails. size is unused, object is never
//   dereferenced (null is returned verbatim on success), and
//   any nonzero _rxPipelineOpen result — negative included —
//   counts as success; only exactly 0 yields nullptr.
// - Close ignores offset/size and the _rxPipelineClose result,
//   always returns object verbatim, and does NOT clear
//   _rxPipelineGlobalsOffset.
// - _rwPipeAttach is a constant stub in this build: it
//   returns 1 (TRUE) with no side effects. Why (plugin
//   registration compiled out?) is BELUM TERBUKTI.
// - _rwPipeInitForCamera is an empty stub: a single ret, the
//   camera argument (null included) is untouched.
//
// Integration conflicts (do not edit those files here):
// - tests/collision_stubs.cpp weak-stubs all 4 symbols; the
//   strong definitions here win.
// - RwDevice.cpp declares _rwPipeAttach (as returning int32;
//   same mangling) and _rwRenderPipelineOpen/Close itself,
//   RwCamera.cpp declares _rwPipeInitForCamera itself;
//   replace with this header.

using RwBool = int32; // bacore.h, DWARF return type below

struct RwCamera; // bacamera.h, size 0x1B0 (DWARF, see above)

// Defined in P2Core.cpp (p2core.cpp); plain symbol, TERAMATI.
extern "C" int32 _rxPipelineGlobalsOffset; // 0x89A778

// bapipe.cpp:124. Stores offset, then _rxPipelineOpen();
// nullptr iff that returns 0, else object verbatim.
void* _rwRenderPipelineOpen(void* object, int32 offset,
                            int32 size); // 0x2768A4
// bapipe.cpp:171. _rxPipelineClose(), result ignored;
// always returns object verbatim.
void* _rwRenderPipelineClose(void* object, int32 offset,
                             int32 size); // 0x2768D8
// bapipe.cpp:184. Constant TRUE stub in this build.
RwBool _rwPipeAttach(); // 0x2768FC
// bapipe.cpp:194. Empty stub in this build.
void _rwPipeInitForCamera(const RwCamera* camera); // 0x276904
