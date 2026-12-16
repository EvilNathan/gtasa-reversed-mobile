#pragma once

// OALBuffer -- original Audio/OALManagement.cpp (class decl
// Audio/OALManagement.h:95, size 0x18, DWARF TERAMATI:
// bufferId ALuint 0x0C line 98, preloopBufferId ALuint 0x10
// line 99, bufferSize unsigned int 0x14 line 101; base
// OALBase 0x10 with refCount 0x08). All 7 ledger symbols
// are reimplemented in OALBuffer.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...): ctor 0x339DE8 (C1/C2), preloop ctor
// 0x339E88 (C1/C2), dtor 0x339FEC (D1/D2), deleting dtor
// 0x33A06C (D0). Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// The class layout is NOT redefined here: Audio/OALSource.h
// is the canonical owner of OALBase / OALBuffer / OALSource
// (it already declares both ctors and the dtor with the
// exact signatures), so this header only pins/reuses it.
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): Audio/AEStreamingChannel.h
// defines its own layout stand-ins of OALBase/OALBuffer,
// Audio/AEAudioHardware.h forward-declares OALBuffer, and
// tests/test_oal_source.cpp + tests/test_ae_streaming_
// channel.cpp define strong OALBuffer ctor/dtor stubs that
// duplicate OALBuffer.cpp if linked into the same binary
// (test_oal_source's stubs must become weak or be dropped
// once OALBuffer.cpp joins the library). OALBase itself
// (Release 0x33A974, ~OALBase 0x33AA64, trashCan/livingCount
// statics) is not reversed yet; only its inlined ctor
// (refCount = 1, ++livingCount) and the inlined livingCount
// decrement in ~OALBase are TERAMATI here.

#include "OALSource.h"
