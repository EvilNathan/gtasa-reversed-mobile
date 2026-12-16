#pragma once

#include "../../core/Types.h"
#include "RwBinary.h" // RwStream (incomplete) / RwStreamFindChunk,
                      // via RwTexture.h: RwTexture / RwTexDictionary /
                      // RwBool / RwEngineInstance (canonical)

// TxdLoad free functions — original in RwStuff/TxdLoad.cpp.
// All 12 ledger symbols of that TU (0x6F8168..0x6F88FC) are
// reimplemented in TxdLoadFree.cpp from the arm64 disassembly of
// the locked target (libGTASA.so SHA-256 12527bfd...). Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// RwTexture/RwTexDictionary/RwStream are reused from the canonical
// headers above; no struct is redefined here. The stream word at
// +0x10 that Read1 saves / Read2 diffs against is reached by byte
// offset in the .cpp (TERAMATI offset and uint32 width; its field
// name is BELUM TERBUKTI — RwStream stays incomplete).
// Engine function pointer used here: +0x150 nativeTextureRead
// (TERAMATI offset, INFERENSI name, same as RwBinTex.cpp).
//
// Integration conflicts (do not edit those files from here):
// - Core/FileLoader.cpp locally declares
//   RwTexDictionaryGtaStreamRead; identical signature, dedupe.
// - Renderer/RwBinTex.cpp has a file-static destroyTexture with
//   the same signature; this TU's is the external original
//   (0x6F8168, passed to RwTexDictionaryForAllTextures here).
// - HUD/Font.h (CFont) and Core/Pad.h (CPad) cannot be included
//   next to Sprite2d.h (duplicate CRGBA/CRect/CSprite2d and
//   CVector2D definitions), so TxdLoadFree.cpp reaches CFont/CPad
//   through asm-labelled externs; swap to the real headers once
//   deduped. Handy.h (DefinedState2d) and Core/MainFree.h
//   (DoRWStuff*/LoadingScreen) are likewise declared locally in
//   the .cpp with identical signatures. Core/Text.h declares
//   TheText without an asm label, which would emit the mangled
//   _Z7TheText instead of the original plain symbol, so the .cpp
//   reaches TheText/CText::Get through asm-labelled externs too.
// - tests/collision_stubs.cpp weak-stubs
//   RwTexDictionaryGtaStreamRead; the strong definition here wins.

// Texture-load timing globals (plain unmangled symbols, TERAMATI
// via relocations, hence extern "C"): running-average load time
// in ms and sample count, updated only while gGameState == 8.
extern "C" {
extern float texLoadTime;   // 0xD2854C
extern int32 texNumLoaded;  // 0xD28550
// Owned by win/osw.cpp (also declared, without the plain-symbol
// linkage, in HUD/MobileMenuImplFree.h; dedupe at integration).
extern uint32 gGameState;   // 0xD3D640
}

// ---- TxdLoad.cpp API (addresses TERAMATI) ------------------------
// RwTextureDestroy(texture), data ignored; always returns
// nullptr, which is ForAllTextures' stop signal — so the
// dictionary-clearing calls below only destroy the FIRST texture
// and leak the rest (quirk, TERAMATI).
RwTexture* destroyTexture(RwTexture* texture, void* data); // 0x6F8168
// Finds a type-0x15 native-texture chunk and reads it through the
// engine nativeTextureRead slot. While gGameState == 8 it folds
// the elapsed cycles/ms into texLoadTime/texNumLoaded. Afterwards
// a filterAddressing low byte of 1 becomes 2 and 3 becomes 4
// (nearest -> linear, mip-nearest -> mip-linear, INFERENSI names);
// other values and the upper bytes are untouched. The texture
// slot is uninitialised in the original if nativeTextureRead
// returns true without writing it; zeroed here (deviation noted).
RwTexture* RwTextureGtaStreamRead(RwStream* stream); // 0x6F8180
// Type-1 chunk holding a uint16 texture count (read with the raw
// chunk length into a 4-byte stack slot — a longer chunk would
// overflow it, quirk); short read or missing chunk returns
// nullptr. Any failed texture destroys the textures added so far
// (via destroyTexture above) plus the dictionary, returns nullptr.
RwTexDictionary* RwTexDictionaryGtaStreamRead(
    RwStream* stream); // 0x6F82A8
// First half of a split load: reads ceil(count/2) textures (the
// loop runs while remaining > count/2, signed compare), leaves
// the rest for Read2, and records the remaining count plus the
// stream word at +0x10 in file statics. Count 0 reads nothing but
// still records the stream word. Failure path as above.
RwTexDictionary* RwTexDictionaryGtaStreamRead1(
    RwStream* stream); // 0x6F835C
// Second half: skips (saved stream word - current stream word)
// bytes, then reads the remaining count recorded by Read1 into
// the given dictionary. The counter is post-decremented, so it
// ends at -1 (quirk). Failure destroys the whole dictionary.
RwTexDictionary* RwTexDictionaryGtaStreamRead2(
    RwStream* stream, RwTexDictionary* dict); // 0x6F8450
// Sets all four outputs to 0xFFFFFFFF, then reads 4 raw uint32s
// from DATA\CAPS.DAT ("rb") when it opens; read results ignored,
// file closed either way it opened.
void ReadVideoCardCapsFile(uint32& a, uint32& b, uint32& c,
                           uint32& d); // 0x6F84E4
bool CanVideoCardDoDXT();   // 0x6F85A4, always true
bool CheckVideoCardCaps();  // 0x6F85AC, always true
void WriteVideoCardCapsFile(); // 0x6F85B4, empty
// Progress screen: splash + three rects (track, fill scaled by
// done/total, panel) + the GXT string for textKey, in a 640x448
// design space scaled by RsGlobal maximumWidth/Height. Does
// nothing when DoRWStuffStartOfFrame reports failure (bit 0).
void ConvertingTexturesScreen(uint32 done, uint32 total,
                              const char* textKey); // 0x6F85B8
// Loops ConvertingTexturesScreen + pad update until Escape or
// RsGlobal.quit, then clears quit, calls LoadingScreen(nullptr,
// nullptr, nullptr) and sets quit back to 1 (quirk, TERAMATI).
void DealWithTxdWriteError(uint32 done, uint32 total,
                           const char* textKey); // 0x6F8854
// Allocates a CDirectory(5000) and leaks it (never stored or
// freed, quirk); always returns true.
bool CreateTxdImageForVideoCard(); // 0x6F88DC
