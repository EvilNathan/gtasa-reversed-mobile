#pragma once

#include "../../core/Types.h"
#include "RwTexture.h" // RwTexture / RwRaster / RwTexDictionary /
                       // RwPluginRegistry / RwError / RwBool /
                       // textureTKList / texDictTKList /
                       // RwEngineInstance (canonical, batextur.cpp)

// RwBinTex free functions — original in RWMBR/SDK/src/babintex.cpp.
// All 19 ledger symbols of that TU (0x26BFC4..0x26CE38) are
// reimplemented in RwBinTex.cpp from the arm64 disassembly of the
// locked target (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// RwTexture/RwRaster/RwTexDictionary/RwPluginRegistry/RwError are
// reused from RwTexture.h (which pulls Sprite2d.h/TxdStore.h);
// no struct is redefined here. RwStream stays incomplete.
// RwRaster::cFormat (+0x2E, past Sprite2d.h's pad) is reached by
// byte offset in the .cpp, same pattern as RwTexture.cpp.
//
// Engine function pointers used by this TU (TERAMATI offsets,
// INFERENSI names): +0x148 nativeTextureGetSize,
// +0x150 nativeTextureRead, +0x158 nativeTextureWrite,
// +0x220 strlen, +0x248 malloc, +0x250 free. The exact RwGlobals
// field names at those offsets are BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here):
// - RwPluginDataChunk*CallBack aliases below match RwClump.h /
//   RwGeometry.h spellings (same types; alias redeclaration is
//   benign, dedupe at integration anyway).
// - tests/collision_stubs.cpp may weak-stub functions here; the
//   strong definitions in RwBinTex.cpp win.

struct RwStream; // incomplete here (bastream.h)

using RwPluginDataChunkReadCallBack =
    RwStream* (*)(RwStream*, int32, void*, int32, int32);
using RwPluginDataChunkWriteCallBack =
    RwStream* (*)(RwStream*, int32, const void*, int32, int32);
using RwPluginDataChunkGetSizeCallBack =
    int32 (*)(const void*, int32, int32);
using RwPluginDataChunkAlwaysCallBack = int32 (*)(void*, int32, int32);

// rpTextureChunkInfo (babintex.h:30, size 0x0C, DWARF). Field
// names INFERENSI from the bit extraction in
// _rwTextureChunkInfoRead (filterMode = v & 0xFF,
// addressingU = (v >> 8) & 0xF, addressingV = (v >> 12) & 0xF).
struct rpTextureChunkInfo {
    int32 filterMode;  // 0x00
    int32 addressingU; // 0x04
    int32 addressingV; // 0x08
};
VALIDATE_SIZE(rpTextureChunkInfo, 0xC);
VALIDATE_OFFSET(rpTextureChunkInfo, addressingU, 0x4);
VALIDATE_OFFSET(rpTextureChunkInfo, addressingV, 0x8);

// ---- babintex.cpp API (addresses TERAMATI) -----------------------
// Frees via engine+0x250 with no null check of its own; returns 1.
RwBool _rwStringDestroy(char* string); // 0x26BFC4
// Null counts as "" (TERAMATI); size is (strlen + 8) & ~7, i.e.
// payload plus chunk header, padded to 8.
int32 _rwStringStreamGetSize(const char* string); // 0x26BFEC
// Writes a type-2 chunk (version 0x36003, build 0xFFFF) holding
// the padded string; returns the (null-adjusted) string, or
// nullptr when the header or payload write fails.
const char* _rwStringStreamWrite(const char* string,
                                 RwStream* stream); // 0x26C028
// Scans chunk headers until a type-2 (plain) or type-0x13
// (UTF-16, low byte kept) string chunk, skipping other chunks.
// A null string is malloc'd (engine+0x248) at the chunk length
// (for UTF-16 that is twice the converted size — quirk). Short
// read: the UTF-16 path frees its own allocation, the plain path
// leaks it (quirk). Alloc failure reports _rwerror(0x80000013,
// length) via RwErrorSet with pluginID 0.
char* _rwStringStreamFindAndRead(char* string,
                                 RwStream* stream); // 0x26C0B8

RwBool RwTextureRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB); // 0x26C3DC
RwBool RwTextureSetStreamAlwaysCallBack(
    uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB); // 0x26C40C
// name + mask string sizes + plugin size + 0x34.
int32 RwTextureStreamGetSize(const RwTexture* texture); // 0x26C42C
// Type-6 chunk: type-1 struct chunk (filterAddressing low 16
// bits, plus bit 16 when a raster exists and its cFormat lacks
// bit 4), name/mask string chunks, plugin data chunks. Any
// failed write returns nullptr.
const RwTexture* RwTextureStreamWrite(const RwTexture* texture,
                                      RwStream* stream); // 0x26C4A4
// Reads the struct chunk (version gate ((v-0x34000)>>2) > 0x800
// reports _rwerror(0x80000004)), fixes a missing addressing
// nibble by copying the filter nibble up, drives the global
// mipmapping/auto-mipmapping state from the filter mode while
// RwTextureRead runs, restores it, then reads plugin chunks.
// filterAddressing is only applied when refCount == 1, and only
// its low 16 bits. Plugin-read failure returns nullptr without
// destroying the texture (quirk).
RwTexture* RwTextureStreamRead(RwStream* stream); // 0x26C670

RwBool RwTexDictionaryRegisterPluginStream(
    uint32 pluginID, RwPluginDataChunkReadCallBack readCB,
    RwPluginDataChunkWriteCallBack writeCB,
    RwPluginDataChunkGetSizeCallBack getSizeCB); // 0x26C834
RwBool RwTexDictionarySetStreamAlwaysCallBack(
    uint32 pluginID,
    RwPluginDataChunkAlwaysCallBack alwaysCB); // 0x26C864
// 0x10 + sum over textures of (native size + 0xC, plugin size
// + 0xC) + dict plugin size + 0xC; 0 when any native size fails.
int32 RwTexDictionaryStreamGetSize(
    const RwTexDictionary* dict); // 0x26C884
// Type-0x16 chunk: type-1 count chunk (count written as 4 bytes
// although counted through a 16-bit slot in the original — the
// upper bytes there are stack residue, BELUM TERBUKTI whether
// source-level; zeroed here), one type-0x15 native texture chunk
// per texture, dict plugin chunks.
const RwTexDictionary* RwTexDictionaryStreamWrite(
    const RwTexDictionary* dict, RwStream* stream); // 0x26C988
// Creates the dict, reads numTextures native chunks (same
// version gate), adds each texture, then dict plugin chunks.
// Any failure destroys the textures already added plus the dict;
// a texture whose plugin read fails was never added and leaks
// (quirk).
RwTexDictionary* RwTexDictionaryStreamRead(RwStream* stream); // 0x26CB98

// Reads a type-1 chunk header + 4-byte filter word, skips the
// rest of the chunk (length - 4, result ignored), fills info,
// stores length + 0xC in *size. nullptr on header/read failure
// (info and *size untouched then).
rpTextureChunkInfo* _rwTextureChunkInfoRead(
    RwStream* stream, rpTextureChunkInfo* info,
    int32* size); // 0x26CD98

// ---- file statics (internal linkage, TERAMATI; defined in
// RwBinTex.cpp, reached through RwTexDictionaryForAllTextures)
// addNativeTextureSize 0x26C8F8, countTexturesInDictionary
// 0x26CAC0, writeNativeTexture 0x26CAD0, destroyTexture
// 0x26CD74.
