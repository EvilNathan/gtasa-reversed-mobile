#pragma once

#include "RtCharse.h" // RtCharset / RtCharsetDesc /
                      // RtCharsetBuffer / _rtgBuffer (canonical)

// ChrPrint -- original RWMBR/SDK/tool/charse/chrprint.cpp.
// All 4 ledger symbols of that TU (0x28A1B4..0x28A9F8) are
// reimplemented in ChrPrint.cpp from the arm64 disassembly /
// DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before starting). Status: reversed, NOT yet
// verified on device (verified only by Farhan after a
// real-device test). Claims are TERAMATI (DWARF/disassembly/
// nm of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// The file-static CharsetProcessString (chrprint.cpp:38,
// internal linkage TERAMATI) stays static in the .cpp; it
// turns up to count chars into 4 vertices + 6 indices each
// (white, z = RwIm2DGetNearScreenZ(), rhw = 1/curCamera
// nearPlane), clipped against the current camera's
// frameBuffer raster, and returns how many chars were
// actually drawn. _rtgBuffer (chrprint.cpp:30, BSS 0x89B058)
// is defined in ChrPrint.cpp; RtCharse.h carries its
// canonical declaration.
//
// Quirks preserved (TERAMATI, details in ChrPrint.cpp):
// - CharsetProcessString's function-static `space` starts 0
//   and is set to 1 by any call with hideSpace == 0, forever:
//   the skipped char is ' ' only while space is still 0 and
//   '\0' afterwards, so after the first RtCharsetPrint (which
//   passes hideSpace = 0) or hideSpace = 0 buffered print,
//   spaces are drawn like any other glyph and hideSpace = 1
//   never hides them again.
// - No glyph range check: chars below ' ' wrap (unsigned
//   c - 0x20, udiv by tilewidth) to huge tile row/col and
//   far-off UVs; chars past the 91-glyph table likewise.
// - RtCharsetPrintBuffered checks emptiness through the
//   engine stringFuncs strlen slot (+0x220) but measures
//   every chunk with libc strlen; an empty string returns
//   nullptr with the buffer untouched, any other outcome
//   returns the charset even if nothing was drawn (the
//   buffer charSet is then cleared iff numChars == 0).
// - The buffered capacity is 0x400 chars; a longer string is
//   processed in chunks, flushing between chunks and
//   advancing x by desc.width per chunk char (drawn or not).
// - RtCharsetPrint returns nullptr with no error when the
//   string draws nothing at all, and reports
//   _rwerror(0x80000013, vertBytes + indexBytes) only on
//   allocation failure. An empty string returns the charset.
// - Flush/Print save render states 6,8,10,11,1,9,20, set
//   6=0, 8=0, 9=1, 1=charset, 10=5, 11=6, 20=1, render
//   indexed triangles, then restore in the save order;
//   state 20's saved value is zero-extended, the other ints
//   sign-extended. Flush always returns 1 and clears
//   numChars/charSet even when nothing was buffered.
//
// Integration conflict (do not edit that file from here):
// RtCharse.h declares RtCharsetBufferFlush as void; DWARF
// says RwBool (decl chrprint.cpp:427). ChrPrint.cpp defines
// it under its exact mangled name returning RwBool; fixing
// the RtCharse.h declaration to RwBool is a one-word
// integration change (callers ignoring the result are
// unaffected). tests/test_rt_charse.cpp also strong-fakes
// _rtgBuffer/RtCharsetBufferFlush and will collide once
// ChrPrint.cpp joins the build.
//
// BELUM TERBUKTI: the original parameter names (DWARF has
// none; spellings follow RenderWare convention, INFERENSI).

// ---- chrprint.cpp API (addresses + decl lines TERAMATI) -----
// RwBool RtCharsetBufferFlush(); // 0x28A1B4, :427, declared
// in RtCharse.h (void there, see conflict note above).
// Buffered print into _rtgBuffer (capacity 0x400 chars,
// flushing on charset change / overflow). Empty string:
// nullptr. Otherwise the charset. :549
RtCharset* RtCharsetPrintBuffered(RtCharset* charSet,
                                  const char* string, int32 x,
                                  int32 y, int32 hideSpace);
// 0x28A308
// Immediate print with freshly allocated vertex/index
// buffers. Empty string: the charset; nothing drawn or
// allocation failure: nullptr. :685
RtCharset* RtCharsetPrint(RtCharset* charSet,
                          const char* string, int32 x,
                          int32 y); // 0x28A768
