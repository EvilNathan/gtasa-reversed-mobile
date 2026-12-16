#pragma once

#include "../../core/Types.h"

// CAEStreamTransformer — original Audio/AEStreamTransformer.cpp
// (class decl Audio/AEStreamTransformer.h:6, size 0x10, no
// base, no virtuals). Both ledger symbols are reimplemented
// in AEStreamTransformer.cpp from the arm64 disassembly of
// the locked target build (libGTASA.so SHA-256 12527bfd...),
// 0x4870F8..0x487130. Status: reversed, NOT verified on
// device. Claims are TERAMATI (DWARF/disassembly of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - AEDataStream.h defines its own CAEStreamTransformer
//   placeholder (key[16] + TransformBuffer only, layout
//   agrees) and declares the same extern global; this
//   definition supersedes it. Never include both headers
//   in one TU.
// - tests/test_ae_data_stream.cpp defines strong stubs of
//   AEStreamTransformer and TransformBuffer, and
//   tests/collision_stubs.cpp has weak stubs of both;
//   the strong definitions here supersede the weak ones.
//
// DWARF also declares a ctor (AEStreamTransformer.h:9) and
// dtor (:10) but no out-of-line symbols exist in the
// binary/ledger (ctor seen inlined at AEDataStream.cpp:14,
// the global's definition); the implicit ones are used.
// Member access is kept public as in the AEDataStream.h
// placeholder; the original access is BELUM TERBUKTI
// (methods are public in DWARF, key presumably private,
// INFERENSI). Parameter names are reused from that
// placeholder; DWARF leaves them unnamed.

class CAEStreamTransformer {
public:
    void TransformBuffer(void* buffer, unsigned long size,
                         unsigned long position); // 0x487108
    void Initialise();                            // 0x4870F8

    uint8 key[16]; // 0x00 (unsigned char[16], DWARF :16)
};
VALIDATE_SIZE(CAEStreamTransformer, 0x10);
VALIDATE_OFFSET(CAEStreamTransformer, key, 0x00);

extern CAEStreamTransformer AEStreamTransformer; // 0xBAAF88
