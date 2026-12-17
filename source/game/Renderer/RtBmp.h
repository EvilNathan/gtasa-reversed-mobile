#pragma once

#include "RwImage.h" // RwImage / RwRGBA / RwError / RwBool /
                     // RwEngineInstance (canonical, DWARF layout)

// RtBmp free functions — original RWMBR/SDK/tool/bmp/rtbmp.cpp.
// All 3 ledger symbols of that TU (0x289034..0x28A1B4) are
// reimplemented in RtBmp.cpp from the arm64 disassembly + DWARF
// of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11;
// symbol addresses/sizes match the ledger exactly). Status:
// reversed, NOT yet verified on device (verified only by
// Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/relocations) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// BMPImageSetSpan (0x289664, rtbmp.cpp:626) is file-local in
// the original (internal linkage, TERAMATI mangling
// _ZL15BMPImageSetSpanP7RwImageiPhii); it stays static in
// RtBmp.cpp and is exercised through RtBMPImageRead.
//
// Integration conflicts (do not edit those files from here):
// - RwStreamType/RwStreamAccessType below duplicate RtPng.h /
//   RwStreamFree.h (same DWARF values); RwStream stays
//   incomplete here and the stream entry points are declared
//   in RtBmp.cpp with RwStreamFree.h signatures.
// - Core/MainFree.h declares RtBMPImageWrite returning RwBool
//   and tests/test_main_free.cpp fakes it that way; DWARF
//   (rtbmp.cpp:1224) says RwImage* (same mangling). The
//   definition here wins; dedupe at integration.
// - tests/collision_stubs.cpp weak-stubs RtBMPImageWrite; the
//   strong definition here wins.
//
// Quirks preserved (TERAMATI, details in RtBmp.cpp):
// - Read consumes the header as 4 + 14 + (nHeadSize - 4)
//   bytes, checks only the low 16 bits of the first word
//   against 'BM' (0x4D42) after RwMemNative32, and never
//   validates nFileSize/nPlanes. nCompress == 2 (BI_RLE4) is
//   rejected with RwError{0, _rwerror(0x80000009)} before the
//   image is created; other compression values fall through
//   to the RLE8 path check (== 1) after allocation.
// - Read palette failures (short palette read, or a
//   paletted image whose nHeadSize is neither 12 nor 40)
//   close the stream and return nullptr but leak the image;
//   allocate/skip/scanline failures destroy it.
// - Read RLE8 escape 2 (delta) is an error, not a skip;
//   escape 0 ends the row, escape 1 writes row 0 but the
//   row loop carries on regardless.
// - SetSpan's RwBool result is never materialised in the
//   original (x0 is left holding a destination pointer, or
//   the RwErrorSet result on the error path); both callers
//   ignore it. This reimplementation returns 1 / 0.
// - Write always emits a 24bpp BI_RGB BMP (54-byte header,
//   no palette) whatever the image depth, reading pixels
//   through the palette for depth 4/8 (one index byte per
//   pixel even at depth 4) and directly for depth 32; any
//   other depth dereferences a null RGBA pointer. The
//   nFileSize field is always 54: the inlined row-size
//   formula pads the row bit count to a multiple of 32 and
//   then tests the padded value, yielding 0 row bytes.
// - Write has no null-image check (the stream is opened
//   first) and ignores every write result.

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

// RwBmpHeader (rtbmp.cpp:65, DWARF size 0x38, members
// TERAMATI). caDummy + 2 pad bytes align nFileSize; in the
// file the fields from nFileSize on are packed, which is why
// Read consumes them in the odd 4 + 14 split above.
struct RwBmpHeader {
    uint8 caDummy[2];    // 0x00
    uint8 pad02[2];
    int32 nFileSize;     // 0x04
    int16 nResv1;        // 0x08
    int16 nResv2;        // 0x0A
    int32 nOffset;       // 0x0C
    int32 nHeadSize;     // 0x10
    int32 width;         // 0x14
    int32 height;        // 0x18
    int16 nPlanes;       // 0x1C
    int16 nBitsPixel;    // 0x1E
    int32 nCompress;     // 0x20
    int32 nSize;         // 0x24
    int32 nPixMeterX;    // 0x28
    int32 nPixMeterY;    // 0x2C
    int32 nColsUsed;     // 0x30
    int32 nImportantCols; // 0x34
};
VALIDATE_SIZE(RwBmpHeader, 0x38);
VALIDATE_OFFSET(RwBmpHeader, nFileSize, 0x4);
VALIDATE_OFFSET(RwBmpHeader, nResv1, 0x8);
VALIDATE_OFFSET(RwBmpHeader, nOffset, 0xC);
VALIDATE_OFFSET(RwBmpHeader, nHeadSize, 0x10);
VALIDATE_OFFSET(RwBmpHeader, width, 0x14);
VALIDATE_OFFSET(RwBmpHeader, height, 0x18);
VALIDATE_OFFSET(RwBmpHeader, nPlanes, 0x1C);
VALIDATE_OFFSET(RwBmpHeader, nBitsPixel, 0x1E);
VALIDATE_OFFSET(RwBmpHeader, nCompress, 0x20);
VALIDATE_OFFSET(RwBmpHeader, nColsUsed, 0x30);
VALIDATE_OFFSET(RwBmpHeader, nImportantCols, 0x34);

// ---- rtbmp.cpp API (addresses TERAMATI) --------------------------
// Reads a BMP into a new RwImage. OS/2 header (nHeadSize 12,
// 3-byte palette entries) and Windows header (nHeadSize 40,
// 4-byte entries) are supported for depth <= 8; depth 1/4
// become image depth 4, depth 8 stays 8, everything else
// becomes 32. Rows are stored bottom-up; BI_RLE8
// (nCompress 1, depth != 24) is decoded, BI_RLE4 rejected.
// Returns the image, or nullptr on failure. rtbmp.cpp:857.
RwImage* RtBMPImageRead(const char* imageName); // 0x289034
// Writes image as a 24bpp BMP to imageName (bottom-up BGR
// rows padded to 4 bytes). Returns image on success,
// nullptr only when the stream cannot be opened.
// rtbmp.cpp:1224.
RwImage* RtBMPImageWrite(RwImage* image,
                         const char* imageName); // 0x289DDC
