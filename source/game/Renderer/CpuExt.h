#pragma once

#include "../../core/Types.h" // int32 / VALIDATE_SIZE (canonical)

// CpuExt — original RWMBR/SDK/driver/common/cpuext.cpp.
// All 5 ledger symbols of that TU (0x239F98..0x239FC0) are
// reimplemented in CpuExt.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before starting; note the copy under
// samptest/app/src/main/jniLibs/arm64-v8a no longer matches
// that hash, the matching copy used here is the one under
// samptest/app/build/intermediates/merged_jni_libs/debug/
// mergeDebugJniLibFolders/out/arm64-v8a). Status: reversed,
// NOT verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (ledger / DWARF /
// disassembly / nm of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// No struct is defined here, so there is no layout to pin
// beyond RwBool itself: DWARF return type of the four
// _rwCPUHave* functions, spelled int32 as in the canonical
// headers (e.g. Renderer/RwTexture.h, RwWorldObj.h; the
// identical alias below coexists with those). The char*
// parameter of _rwCPUGetCPUName is exact from its mangled
// name (_Z16_rwCPUGetCPUNamePc); its DWARF subprogram
// (decl cpuext.cpp:104) carries no return type, i.e. void.
// Parameter name spelling is BELUM TERBUKTI (INFERENSI).
//
// This TU is the non-x86 stub set of cpuext.cpp: on arm64
// none of the x86 CPU extensions exist, so every probe
// answers "absent" and the name getter yields an empty
// string. No globals, no calls, no CPUID (TERAMATI: each
// function is exactly 8 bytes, two instructions).
//
// Quirks preserved (TERAMATI, details in CpuExt.cpp):
// - _rwCPUGetCPUName writes ONLY the terminating NUL at
//   cpuName[0]; the rest of the caller's buffer keeps
//   whatever it held. No null check: passing nullptr
//   dereferences it in the original too.
// - _rwCPUHaveMMX/SSE/SSE2/3DNow unconditionally return 0
//   (RwBool false); they probe nothing.

using RwBool = int32; // RenderWare boolean (DWARF return type)
VALIDATE_SIZE(RwBool, 0x4);

// ---- cpuext.cpp API (addresses / decl lines TERAMATI) --------
// cpuName[0] = '\0'; nothing else is written.
void _rwCPUGetCPUName(char* cpuName); // 0x239F98, decl :104
RwBool _rwCPUHaveMMX();               // 0x239FA0, decl :122, always 0
RwBool _rwCPUHaveSSE();               // 0x239FA8, decl :142, always 0
RwBool _rwCPUHaveSSE2();              // 0x239FB0, decl :162, always 0
RwBool _rwCPUHave3DNow();             // 0x239FB8, decl :182, always 0
