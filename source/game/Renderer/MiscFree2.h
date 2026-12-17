#pragma once

#include "RQRenderTarget.h"  // RQRenderTarget, RQTextureFormat
#include "RQVertexState.h"   // RQVertexState::curState/Apply,
                             // RQVertexBufferDescription (fwd)
#include "RtBmp.h"           // RwImage/RwRGBA/RwBool (canonical)
#include "../Audio/OALSource.h" // OALBase/OALSource/OSArray
#include "../Core/Pools.h"      // CPools::ms_pBuildingPool, CBuilding (fwd)

// MiscFree2 — 6 ledger free functions left unmapped by their
// class batches, reimplemented in MiscFree2.cpp from the arm64
// disassembly + DWARF + relocations of the locked target
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the samptest merged_jni_libs arm64-v8a copy).
// Status: reversed, NOT verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here):
// - RtBmp.cpp already carries a file-static copy of
//   BMPImageSetSpan (same body); this TU defines it with the
//   original _ZL mangling but global binding (asm label, the
//   EntityFree pattern) so the ledger symbol exists and tests
//   can call it. Dedupe: drop the RtBmp.cpp copy and call this
//   one, or drop this definition and keep the static one.
// - ArrayState.h defines RQVertexBufferDescription (0x8C) but
//   cannot be included here (its EmuShader/ES2Shader chain
//   redefines RenderQueue, which RQVertexState.h includes in
//   full); the description is therefore handled as 0x8C raw
//   bytes, exactly as RQVertexState.cpp does.
// - cachedDescription / bufferChanged are defined in
//   MiscFree2.cpp (RQBuffer.cpp TU globals, per the note in
//   RQVertexState.h); RQVertexBuffer.cpp's asm-labelled extern
//   bufferChanged resolves to this definition.

// RQES2Texture.cpp:166, 0x265420 (20 B). colorType (+0x08) ==
// TCT_RGB_565 (0) -> TF_RGB_565 (2), anything else ->
// TF_RGBA_8888 (0). No null check (quirk).
RQTextureFormat GetES2TargetFormat(RQRenderTarget* target);

// RQBuffer.cpp:185, 0x268B18 (332 B). Unapplies any current
// vertex state first; then a memcmp cache: an unchanged
// description with bufferChanged clear enqueues nothing.
// Otherwise cachedDescription is updated BEFORE enqueueing
// rqSetVertexDescription {bufferChanged word, description
// bytes}, and bufferChanged is cleared only AFTER the
// enqueue/Process/Flush sequence (quirks, TERAMATI order).
void RQSetDescription(const RQVertexBufferDescription& desc);
// RQBuffer.cpp TU globals: cachedDescription 0x89A258 (0x8C
// bytes, BSS), bufferChanged 0x852498 (bool, .data initial
// value 1 — the first call always enqueues, quirk TERAMATI).
extern char cachedDescription[0x8C];
extern bool bufferChanged;

// p2macros.cpp:16, 0x27BF14 (8 B). Returns x * x (int32
// wraparound, TERAMATI mul w0,w0,w0).
int32 _rxNotAFunction17(int32 x);

// rtbmp.cpp:626, 0x289664 (1912 B), file-local in the
// original. Converts one source row (cpSpan, `depth` bpp)
// into image row y; switchKey = image->depth | (depth << 8).
// Supported: 1/4/8 -> 4/8 (unpacked indices), 1/4/8 -> 32
// (through the palette), 15/16/24/32 -> 32 (alpha forced
// 0xFF; 24bpp bRGB selects R,G,B vs B,G,R source order).
// Anything else reports RwError{0, _rwerror(0x80000008)} and
// returns 0. The original materialises no success return
// value (x0 holds a destination pointer; both callers ignore
// it) — this returns 1 (deviation, noted in RtBmp.h too).
RwBool BMPImageSetSpan(RwImage* image, int32 y, uint8* cpSpan,
                       int32 depth, int32 bRGB)
    asm("_ZL15BMPImageSetSpanP7RwImageiPhii");

// OALManagement.cpp:64, 0x339C5C (272 B). Under trashMutex,
// drains OALBase::trashCan by deleting dataPtr[0] through
// the virtual (deleting) destructor and swap-removing the
// last entry into slot 0 (re-reading dataPtr/numEntries after
// each delete; a null entry is skipped but still removed).
// Then for every OALSource::activeSources entry: curState =
// 0, and for OST_Preloop sources requeues the processed
// buffers: while (processed-- != 0) unqueue 1 (result
// discarded) + queue &oalBuffer->bufferId. The active count
// is cached and only re-read after a preloop source
// (quirk TERAMATI); a negative processed count loops until
// it wraps (quirk, kept verbatim).
void OALService();

// Building.cpp:94, 0x33AC18 (84 B). CPool<CBuilding>
// IsValidPtr inlined: nullptr is invalid; the index is
// (building - pool storage) / 0x60 with a 32-byte alignment
// window (a pointer up to 31 bytes into a slot still counts,
// deeper derives an out-of-range index — quirk TERAMATI from
// the modular-inverse arithmetic); valid iff 0 <= index <
// pool size and the flag byte's sign bit is clear (not free).
// The pool pointer itself is dereferenced unchecked.
bool IsBuildingPointerValid(CBuilding* building);
