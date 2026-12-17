#pragma once

#include "RwErrorFree.h" // canonical RwModuleInfo (balibtyp.h:130)

// RwColorFree — original RWMBR/SDK/src/plcore/bacolor.cpp.
// Both ledger symbols of that TU (0x27D1F8..0x27D220) are
// reimplemented in RwColorFree.cpp from the arm64 disassembly
// + DWARF + nm of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4ed
// c6af11, verified before starting on the merged_jni_libs
// arm64 copy; the jniLibs copy no longer matches that hash).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (ledger/DWARF/disassembly/nm of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical RwRGBA / RwRGBAReal definition
// (bacolor.h: typedefs at :60/:27, members red/green/blue/
// alpha — RwUInt8 at :79-:82, offsets 0x00..0x03, size 0x04;
// RwReal at :49-:52, offsets 0x00/0x04/0x08/0x0C, size 0x10).
// Copies already exist in many headers (RwTexture.h,
// PostEffects.h, RpLight.h, ClothesBuilder.h, ...), several
// spelling the RwRGBA members r/g/b/a instead — layout is
// identical, but do not include two definitions in one TU;
// dedupe at integration. RwModuleInfo comes from
// RwErrorFree.h, its canonical home.
//
// State (TERAMATI): file-static colorModule (RwModuleInfo,
// bacolor.cpp:68). Only its numInstances half is emitted in
// the target (_ZL11colorModule.1 at 0x89A828); globalsOffset
// has no symbol and is never read or written by either
// function — the color module owns no engine globals (the
// module table in Renderer/RwDevice.cpp likewise registers
// it with size 0, pluginID 0x40D).
//
// Quirks preserved (TERAMATI): both functions ignore offset
// and size entirely (Open does NOT store globalsOffset,
// unlike most RW modules), touch nothing through instance,
// and return instance verbatim (x0 untouched) — nullptr is
// returned as-is. Close decrements numInstances even if Open
// was never called; the count is a plain int32 add/sub of 1
// (wrapping at the instruction level) and is not observable
// through any other symbol in this TU.
//
// Integration conflicts (do not edit those files here):
// - tests/collision_stubs.cpp weak-stubs both symbols; the
//   strong definitions here win.
// - Renderer/RwDevice.cpp declares both functions itself;
//   replace with this header.
//
// BELUM TERBUKTI: exact DWARF parameter names (spelled
// instance/offset/size here, INFERENSI from RwDevice.cpp).

// bacolor.h:60 typedef, members :79-:82 (DWARF size 0x04).
struct RwRGBA {
    uint8 red;   // 0x00
    uint8 green; // 0x01
    uint8 blue;  // 0x02
    uint8 alpha; // 0x03
};
VALIDATE_SIZE(RwRGBA, 0x4);
VALIDATE_OFFSET(RwRGBA, red, 0x00);
VALIDATE_OFFSET(RwRGBA, green, 0x01);
VALIDATE_OFFSET(RwRGBA, blue, 0x02);
VALIDATE_OFFSET(RwRGBA, alpha, 0x03);

// bacolor.h:27 typedef, members :49-:52 (DWARF size 0x10).
struct RwRGBAReal {
    float red;   // 0x00
    float green; // 0x04
    float blue;  // 0x08
    float alpha; // 0x0C
};
VALIDATE_SIZE(RwRGBAReal, 0x10);
VALIDATE_OFFSET(RwRGBAReal, red, 0x00);
VALIDATE_OFFSET(RwRGBAReal, green, 0x04);
VALIDATE_OFFSET(RwRGBAReal, blue, 0x08);
VALIDATE_OFFSET(RwRGBAReal, alpha, 0x0C);

// ---- bacolor.cpp API (addresses TERAMATI) -----------------------
// ++colorModule.numInstances only; returns instance.
// offset/size unused, globalsOffset never stored.
void* _rwColorOpen(void* instance, int32 offset, int32 size);  // 0x27D1F8, bacolor.cpp:78
// --colorModule.numInstances only; returns instance.
// offset/size unused, decrements even if never opened.
void* _rwColorClose(void* instance, int32 offset, int32 size); // 0x27D20C, bacolor.cpp:100
