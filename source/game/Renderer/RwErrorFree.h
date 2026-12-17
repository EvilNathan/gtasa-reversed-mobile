#pragma once

#include "../../core/Types.h"

// RwErrorFree — original RWMBR/SDK/src/plcore/baerr.cpp.
// All 5 ledger symbols of that TU (0x27D220..0x27D334) are
// reimplemented in RwErrorFree.cpp from the arm64 disassembly
// + DWARF + relocations of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348bd6
// 61da4edc6af11, verified before starting on the merged_jni_libs
// copy; the jniLibs copy no longer matches that hash). Status:
// reversed, NOT yet verified on device (verified only by
// Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/nm/relocations of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical RwError definition (baerr.h:39
// in DWARF, size 0x08, members pluginID/errorCode RwInt32 at
// +0x00/+0x04) and the canonical RwModuleInfo definition
// (balibtyp.h:130, size 0x08). Copies of both already exist in
// other headers (RwTexture.h, RpMatFx.h, RwWorldObj.h,
// RpUvAnim.h, ...); do not include two definitions in one TU —
// dedupe at integration. Several TUs also declare RwErrorSet /
// RwErrorGet as returning void; DWARF says both return
// RwError* (the argument, untouched in x0), which is what is
// declared here — the mangled names are identical either way.
//
// State (TERAMATI): file-static errorModule (RwModuleInfo,
// baerr.cpp:69, split by the compiler into _ZL11errorModule.0
// globalsOffset at 0x89A82C and .1 numInstances at 0x89A830)
// plus the RwError slot inside the engine globals at
// RwEngineInstance + errorModule.globalsOffset (GOT relocation
// to the plain symbol RwEngineInstance, 0x89A358). The "no
// error" sentinel stored in that slot is {0, 0x80000000}.
//
// Quirks preserved (TERAMATI, details in RwErrorFree.cpp):
// - _rwErrorOpen/_rwErrorClose return their object argument
//   verbatim and ignore size; Open writes through the global
//   RwEngineInstance, not through object, and neither checks
//   for null. Close only decrements numInstances: it clears
//   neither globalsOffset nor the stored error.
// - RwErrorSet is first-error-wins: it stores only while the
//   slot still holds the sentinel {0, 0x80000000}, and a
//   negative errorCode forces the stored pluginID to 0
//   (dropping code->pluginID). The code argument is only
//   dereferenced when the store happens.
// - RwErrorGet copies the slot out and resets it to the
//   sentinel, even if it already was the sentinel.
// - _rwerror is an empty stub in this build: it saves the
//   variadic registers and returns code unchanged, without
//   touching the stored error (callers pair it with
//   RwErrorSet({0, _rwerror(...)})).
//
// Integration conflicts (do not edit those files here):
// - tests/collision_stubs.cpp weak-stubs all 5 symbols; the
//   strong definitions here win.
// - RwDevice.cpp / RwTexture.cpp / RtQuat.cpp / RtSlerp.cpp /
//   RpMatFx.cpp declare these functions (and some a local
//   RwError) themselves; replace with this header.
//
// BELUM TERBUKTI: the symbolic name of the 0x80000000 sentinel
// errorCode (no DWARF enumerator was read for it).

// baerr.h:39 (DWARF size 0x08, TERAMATI).
struct RwError {
    int32 pluginID;  // 0x00
    int32 errorCode; // 0x04
};
VALIDATE_SIZE(RwError, 0x8);
VALIDATE_OFFSET(RwError, pluginID, 0x00);
VALIDATE_OFFSET(RwError, errorCode, 0x04);

// balibtyp.h:130 (DWARF size 0x08, TERAMATI).
struct RwModuleInfo {
    int32 globalsOffset; // 0x00
    int32 numInstances;  // 0x04
};
VALIDATE_SIZE(RwModuleInfo, 0x8);
VALIDATE_OFFSET(RwModuleInfo, globalsOffset, 0x00);
VALIDATE_OFFSET(RwModuleInfo, numInstances, 0x04);

// Plain (unmangled) symbol in the target (TERAMATI);
// defined by Renderer/RwTexture.cpp.
extern "C" void* RwEngineInstance; // 0x89A358, RwGlobals*

// ---- baerr.cpp API (addresses TERAMATI) -------------------------
// ++errorModule.numInstances, errorModule.globalsOffset =
// offset, stored error at RwEngineInstance+offset reset to the
// sentinel {0, 0x80000000}; returns object. size is unused and
// RwEngineInstance is dereferenced unchecked.
void* _rwErrorOpen(void* object, int32 offset, int32 size);  // 0x27D220, baerr.cpp:85
// --errorModule.numInstances only; returns object. offset/size
// unused, stored error and globalsOffset left as-is.
void* _rwErrorClose(void* object, int32 offset, int32 size); // 0x27D260, baerr.cpp:111
// First-error-wins store into the engine slot (see header
// note); returns code.
RwError* RwErrorSet(RwError* code); // 0x27D274, baerr.cpp:146
// Copies the engine slot to *code and resets the slot to the
// sentinel; returns code. code is dereferenced unchecked.
RwError* RwErrorGet(RwError* code); // 0x27D2D0, baerr.cpp:192
// Empty stub: returns code unchanged, extra arguments ignored,
// stored error untouched.
int32 _rwerror(int32 code, ...);    // 0x27D308, baerr.cpp:205
