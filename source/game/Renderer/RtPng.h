#pragma once

#include "RwImage.h" // RwImage / RwRGBA / RwError / RwEngineInstance
                     // (canonical, DWARF layout)

// RtPng free functions — original RWMBR/SDK/tool/png/rtpng.cpp
// (libpng headers lpng1012 per DWARF decl_file, but the version
// string passed to png_create_*_struct_2 is "1.6.34", TERAMATI
// at 0x715314). All 7 ledger symbols of that TU
// (0x2AD4D0..0x2ADD7C) are reimplemented in RtPng.cpp from the
// arm64 disassembly + DWARF of the locked target (libGTASA.so
// SHA-256 12527bfd...c6af11; symbol addresses/sizes match the
// ledger exactly). Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly/relocations) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 5 file-local helpers keep internal linkage in RtPng.cpp
// (TERAMATI mangling): PNGMalloc 0x2AD874, PNGFree 0x2AD88C,
// PNGWrite 0x2AD8A4, PNGFlush 0x2AD8C4, PNGRead 0x2ADD5C.
// PNGMalloc/PNGFree forward to the engine memoryFuncs slots
// RwEngineInstance+0x248/+0x250, ignoring the png_ptr.
// PNGWrite/PNGRead forward to RwStreamWrite/RwStreamRead on
// png_ptr->io_ptr (length truncated to uint32), or call
// png_error(png_ptr, nullptr) when io_ptr is null. PNGFlush
// is an empty function.
//
// Integration conflicts (do not edit those files from here):
// - RwStreamType/RwStreamAccessType below duplicate
//   RwStreamFree.h / MultiTexEffect.h (same DWARF values);
//   RwStreamFree.h cannot be included next to RwImage.h
//   (RwRGBA/RwLLLink/RwRaster redefinitions), so RwStream
//   stays incomplete here and the stream entry points are
//   declared in RtPng.cpp with RwStreamFree.h signatures.
// - Sprite2d.cpp / TextureDatabaseEntry.cpp declare
//   RtPNGImageRead and ClothesBuilderFree.cpp declares
//   RtPNGImageWrite (the latter with a wrong RwImage* return
//   in the declaration, same mangling) as externals; the
//   definitions here win. tests/collision_stubs.cpp
//   weak-stubs RtPNGImageRead; the strong definition wins.
//
// Quirks preserved (TERAMATI, details in RtPng.cpp):
// - Write with a null imageName returns the image unchanged;
//   only a null image (or a failed stream/png/rowPointers
//   allocation, or a libpng longjmp) returns nullptr.
// - Write depth other than 4/8/32 still calls png_set_IHDR
//   with bit_depth 0 / color_type 0 and writes the rows.
// - Write palette/trans buffers and the info struct leak on
//   the rowPointers-allocation and longjmp error paths
//   (destroy is called with a null info pointer there).
// - Read of an unknown color_type creates the image with
//   depth 0; palette PLTE/tRNS are only applied for depth
//   4/8 with a non-null palette, after zeroing it to
//   {0,0,0,255}. A failed RwImageCreate leaks png/info.

// bastream.h:36/53 (DWARF values TERAMATI, see conflicts).
enum RwStreamType : int32 {
    rwNASTREAM = 0,
    rwSTREAMFILE = 1,
    rwSTREAMFILENAME = 2,
    rwSTREAMMEMORY = 3,
    rwSTREAMCUSTOM = 4,
    rwSTREAMTYPEFORCEENUMSIZEINT = 2147483647,
};
enum RwStreamAccessType : int32 {
    rwNASTREAMACCESS = 0,
    rwSTREAMREAD = 1,
    rwSTREAMWRITE = 2,
    rwSTREAMAPPEND = 3,
    rwSTREAMACCESSTYPEFORCEENUMSIZEINT = 2147483647,
};

struct RwStream; // incomplete here (bastream.h, RwStreamFree.h)

// pngstruct.h:143 png_struct_def (DWARF size 0x520). Only
// io_ptr (pngstruct.h:158, offset 0x140) is touched by this
// TU; the rest stays padding.
struct png_struct_def {
    uint8 pad000[0x140];
    void* io_ptr; // 0x140
    uint8 pad148[0x520 - 0x148];
};
VALIDATE_SIZE(png_struct_def, 0x520);
VALIDATE_OFFSET(png_struct_def, io_ptr, 0x140);

struct png_info_def; // incomplete here (pnginfo.h)
struct png_color_16; // incomplete here (png.h)

// png.h png_color (DWARF size 0x03).
struct png_color {
    uint8 red;   // 0x00
    uint8 green; // 0x01
    uint8 blue;  // 0x02
};
VALIDATE_SIZE(png_color, 0x3);
VALIDATE_OFFSET(png_color, blue, 0x2);

// ---- rtpng.cpp API (addresses TERAMATI) --------------------------
// Writes image as PNG to imageName via RwStream + libpng.
// Depth 4/8: palette color_type 3 with PLTE + tRNS split out
// of image->palette; depth 32: color_type 6, bit_depth 8.
// Returns image on success (and for a null imageName),
// nullptr on failure. rtpng.cpp:252.
RwImage* RtPNGImageWrite(RwImage* image,
                         const char* imageName); // 0x2AD4D0
// Reads a PNG into a new RwImage: gray -> depth 8 (expand
// 1/2/4-bit to 8), palette -> depth 4 (bit_depth <= 7, with
// png_set_packing) or 8, RGB -> depth 32 with 0xFF filler,
// gray+alpha -> depth 32 via gray_to_rgb, RGBA -> depth 32,
// anything else -> depth 0. Always png_set_strip_16.
// Null imageName sets RwError{0, _rwerror(0x80000016)}.
// Returns the image, or nullptr on failure. rtpng.cpp:573.
RwImage* RtPNGImageRead(const char* imageName); // 0x2AD8C8
