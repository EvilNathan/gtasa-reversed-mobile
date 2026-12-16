#pragma once

#include "RQTexture.h" // canonical RQTexture / RQTextureFormat

// DXTTextureSwizzler — original
// RWMBR/SDK/driver/mbr/DXTTextureSwizzler.cpp. All 15 ledger
// symbols of that TU (0x243B28..0x24628C) reimplemented in
// DXTTextureSwizzler.cpp from the arm64 disassembly/DWARF of
// the locked target (libGTASA.so SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI, see .cpp): the const data
// pointers are mutated in place by the ATC/PVR swizzlers;
// block counts use truncating width/4 (ATC/PVR, minimum 1)
// but ceil(width/4) in the uncompressed creators; unknown
// GL formats make CreateUncompressedTexture16/32 return
// nullptr and leak both allocations; ConvertDXTToRaw8888
// maps every non-DXT RQTextureFormat to DXT5 while
// ConvertDXTToRaw16 maps it to format 0 (nullptr);
// dxtSwizzler_DXTCtoPVRC drops bit 0 of color1 only; the
// 1-bit-alpha palette path triggers on color1 > color0
// (not color0 > color1); DecodeDXTColorBlock with type
// 0x8034 and a non-zero palette[3] assigns the raw 565
// palette unchanged; wrapped_glCompressedTexImage2D (GL
// overload) treats STF_PVR like STF_UNC; NativeFormat
// creators' padded stride is max(width, 4), not rounded
// up to a multiple of 4, so edge blocks spill into the
// next row (and past the temp buffer when height > 4
// is not a multiple of 4); NativeFormat
// resolves STF_UNKNOWN to STF_UNC (3) when neither the
// DXT nor the ATC capability is present.
//
// CONFLICTS / DEDUPE for the coordinator:
// - NativeFormat is defined in DXTTextureSwizzler.cpp
//   (DWARF decl line 50, initial value STF_UNKNOWN in
//   .data at 0x852120). RenderQueueFree.h declares it as
//   `extern int32 NativeFormat` and its
//   dxtSwizzler_GetNativeFormat stores 4 (not 3) for the
//   no-capability case; the disassembly at 0x243B08..14
//   stores 3 (STF_UNC). Do not include RenderQueueFree.h
//   together with this header until that is deduped.
// - RQCaps is external (defined in an unreversed TU);
//   indices 3/4 are RQC_DXT/RQC_ATC (DWARF enumerators).
// - Parameter names format/width/height/data/newFormat,
//   blockWidth/blockHeight/scratch, target/level/
//   internalformat/imageSize/hasMips are DWARF TERAMATI;
//   the remaining parameter names are INFERENSI.

// DXTTextureSwizzler.cpp:15 (DWARF), size 0x04.
enum SwizzledTextureFormat : int32 {
    STF_DXT = 0,
    STF_ATC = 1,
    STF_PVR = 2,
    STF_UNC = 3,
    STF_UNKNOWN = 4,
};

extern SwizzledTextureFormat NativeFormat; // 0x852120
extern bool RQCaps[16];                    // 0x896130

// Block layouts, DXTTextureSwizzler.cpp:46..97 (DWARF).
// u1/u2/u4 in the original are unsigned char/short/int.
struct alphablock { // line 53, DXT5 alpha
    uint8 alpha0;   // 0x00
    uint8 alpha1;   // 0x01
    uint8 a[6];     // 0x02, 3-bit indices
};
VALIDATE_SIZE(alphablock, 0x08);
VALIDATE_OFFSET(alphablock, alpha0, 0x00);
VALIDATE_OFFSET(alphablock, alpha1, 0x01);
VALIDATE_OFFSET(alphablock, a, 0x02);

struct DXT3alphablock { // line 60
    uint8 b_a;          // 0x00
    uint8 d_c;          // 0x01
    uint8 f_e;          // 0x02
    uint8 h_g;          // 0x03
    uint8 j_i;          // 0x04
    uint8 l_k;          // 0x05
    uint8 n_m;          // 0x06
    uint8 p_o;          // 0x07
};
VALIDATE_SIZE(DXT3alphablock, 0x08);
VALIDATE_OFFSET(DXT3alphablock, b_a, 0x00);
VALIDATE_OFFSET(DXT3alphablock, p_o, 0x07);

struct colorblock { // line 71
    uint16 color0;  // 0x00, RGB565
    uint16 color1;  // 0x02, RGB565
    uint8 d_c_b_a;  // 0x04, 2-bit indices, row 0
    uint8 h_g_f_e;  // 0x05
    uint8 l_k_j_i;  // 0x06
    uint8 p_o_n_m;  // 0x07
};
VALIDATE_SIZE(colorblock, 0x08);
VALIDATE_OFFSET(colorblock, color0, 0x00);
VALIDATE_OFFSET(colorblock, color1, 0x02);
VALIDATE_OFFSET(colorblock, d_c_b_a, 0x04);
VALIDATE_OFFSET(colorblock, p_o_n_m, 0x07);

struct DXT3block {          // line 80
    DXT3alphablock alpha;   // 0x00
    colorblock color;       // 0x08
};
VALIDATE_SIZE(DXT3block, 0x10);
VALIDATE_OFFSET(DXT3block, alpha, 0x00);
VALIDATE_OFFSET(DXT3block, color, 0x08);

struct DXT5block {  // line 85
    alphablock alpha; // 0x00
    colorblock color; // 0x08
};
VALIDATE_SIZE(DXT5block, 0x10);
VALIDATE_OFFSET(DXT5block, alpha, 0x00);
VALIDATE_OFFSET(DXT5block, color, 0x08);

struct pvrblock {   // line 90
    uint8 d_c_b_a;  // 0x00, 2-bit indices, row 0
    uint8 h_g_f_e;  // 0x01
    uint8 l_k_j_i;  // 0x02
    uint8 p_o_n_m;  // 0x03
    uint16 color0;  // 0x04, RGB5551-ish, top bit set
    uint16 color1;  // 0x06
};
VALIDATE_SIZE(pvrblock, 0x08);
VALIDATE_OFFSET(pvrblock, d_c_b_a, 0x00);
VALIDATE_OFFSET(pvrblock, color0, 0x04);
VALIDATE_OFFSET(pvrblock, color1, 0x06);

// 0x243B28. In-place DXT -> ATC conversion of data
// (const cast away); newFormat receives the ATC GL enum.
// Unknown format: returns with newFormat untouched.
void dxtSwizzler_InlineSwizzleATC(uint32 format, uint32 width,
                                  uint32 height,
                                  const void* data,
                                  uint32& newFormat);
// 0x243F1C. In-place DXT1 -> PVRTC 4bpp conversion with
// Morton-order block placement.
void dxtSwizzler_SwizzlePVR(uint32 width, uint32 height,
                            const void* data);
// 0x2440CC / 0x2447F4. Decode a DXT texture to a fresh
// malloc'd 16/32-bit image (caller frees); newFormat
// receives the GL pixel type. Unknown format: nullptr.
uint8* dxtSwizzler_CreateUncompressedTexture16(
    uint32 format, uint32 width, uint32 height,
    const void* data, uint32& newFormat);
uint8* dxtSwizzler_CreateUncompressedTexture32(
    uint32 format, uint32 width, uint32 height,
    const void* data, uint32& newFormat);
// 0x2451D4. Upload through an RQTexture, creating it
// (and SetWrap(WM_Repeat, WM_Repeat)) when target is
// null; imageSize is ignored.
void wrapped_glCompressedTexImage2D(RQTexture*& target,
                                    int32 level,
                                    uint32 internalformat,
                                    int32 width, int32 height,
                                    int32 imageSize,
                                    const void* data,
                                    bool hasMips);
// 0x245440. Upload through raw GL, converting when the
// native format cannot take DXT directly.
void wrapped_glCompressedTexImage2D(uint32 target, int32 level,
                                    uint32 internalformat,
                                    int32 width, int32 height,
                                    int32 imageSize,
                                    const void* data);
// 0x2455E4 / 0x24562C. RQTextureFormat wrappers around
// the two creators above.
uint8* ConvertDXTToRaw8888(const void* data,
                           RQTextureFormat format,
                           uint32 width, uint32 height);
uint8* ConvertDXTToRaw16(const void* data,
                         RQTextureFormat format, uint32 width,
                         uint32 height);
// 0x245670, weak in the original.
void dxtSwizzler_DXTCtoPVRC(colorblock* src, pvrblock* dst);
// 0x245790, weak. allowAlpha enables the 1-bit-alpha
// palette; type is a GL pixel type (0x8033/0x8034/other).
void dxtSwizzler_DecodeDXTColorBlock(const uint8* src,
                                     uint16* dst, uint32 stride,
                                     bool allowAlpha,
                                     uint32 type);
// 0x2459A8, weak. assign selects Assign+opaque alpha
// over Or into pre-written alpha; dxt1Alpha makes the
// fourth palette entry transparent instead of opaque.
void dxtSwizzler_DecodeDXTColorBlock8888(const uint8* src,
                                         uint32* dst,
                                         uint32 stride,
                                         bool assign,
                                         bool dxt1Alpha);
// 0x245BBC / 0x245F38, weak instantiations. src points
// at a colorblock; indices live at src[4..7].
template <typename T>
void OrBlockToPixels(const uint8* src, T* dst, uint32 stride,
                     T* palette);
// 0x245DD4 / 0x246138, weak instantiations.
template <typename T>
void AssignBlockToPixels(const uint8* src, T* dst,
                         uint32 stride, T* palette);
extern template void OrBlockToPixels<uint16>(const uint8*,
                                             uint16*, uint32,
                                             uint16*);
extern template void OrBlockToPixels<uint32>(const uint8*,
                                             uint32*, uint32,
                                             uint32*);
extern template void AssignBlockToPixels<uint16>(const uint8*,
                                                 uint16*,
                                                 uint32,
                                                 uint16*);
extern template void AssignBlockToPixels<uint32>(const uint8*,
                                                 uint32*,
                                                 uint32,
                                                 uint32*);
