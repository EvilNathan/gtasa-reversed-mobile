#pragma once

#include "../../core/Types.h"
#include "ArrayState.h" // RQVertexAttributeType,
                        // RQVertexAttributeDescription (canonical)

// _rpGeometryStreamBuilder — original RWMBR/SDK/world/pipe/
// p2/mbr/native.cpp:35 (DWARF), size 0x28, no vptr. This TU
// implements the 1 ledger _rpGeometryStreamBuilder symbol,
// WriteStreamInfo (0x2CB4F8, 220 bytes, weak in the
// original; strong out-of-line here, same mangling), from
// the arm64 disassembly of the locked target (sha256
// 12527bfd...). Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF): type @0x00, desc @0x04 (0x14
// bytes: enabled +0x00, normalized +0x01, count +0x04,
// stride +0x08, offset +0x0C, format +0x10), buffer @0x18,
// ownsBuffer @0x20 (pad 0x21..0x27). No ctor/dtor is
// declared in the DWARF, so the implicit ones are the
// original's too (desc's inline ctor only clears enabled,
// via ArrayState.h). ReadStreamInfo (:55) and
// GetStreamInfoSize (:64, returns int) are declared in the
// DWARF but have no ledger symbol (inlined or unused:
// BELUM TERBUKTI), so they are not declared here.
//
// Quirks preserved (TERAMATI, see the .cpp): WriteStreamInfo
// writes 6 int32s in the order type, desc.format,
// desc.normalized, desc.count, desc.stride, desc.offset —
// desc.enabled, buffer and ownsBuffer are NOT written. Each
// value goes through a local int32 copy (normalized is the
// raw byte, zero-extended) and RwStreamWriteInt32(stream,
// &copy, 4) with numBytes=4; the first null return stops
// the sequence and returns false, otherwise true. In the
// locked build RwStreamWriteInt32 (0x27CBE4) returns its
// stream argument unchanged, so those checks only trip on
// a null stream; they are kept as written anyway.
//
// Integration conflicts (do not edit those files from
// here): none found — no other header defines
// _rpGeometryStreamBuilder or declares RwStreamWriteInt32,
// and tests/collision_stubs.cpp does not stub either. When
// the RQBuffer.h types move out of ArrayState.h into their
// own canonical header, include that instead.

struct RwStream; // RenderWare, incomplete here

// External, 0x27CBE4 (babinary.cpp:852). Returns stream.
RwStream* RwStreamWriteInt32(RwStream* stream,
                             const int32* ints,
                             uint32 numBytes);

struct _rpGeometryStreamBuilder {
    RQVertexAttributeType type;       // 0x00
    RQVertexAttributeDescription desc; // 0x04
    void* buffer;                     // 0x18
    bool ownsBuffer;                  // 0x20 (pad 0x21..0x27)

    // :41, 0x2CB4F8. See quirks above.
    bool WriteStreamInfo(RwStream* stream) const;
};

VALIDATE_SIZE(_rpGeometryStreamBuilder, 0x28);
VALIDATE_OFFSET(_rpGeometryStreamBuilder, type, 0x00);
VALIDATE_OFFSET(_rpGeometryStreamBuilder, desc, 0x04);
VALIDATE_OFFSET(_rpGeometryStreamBuilder, buffer, 0x18);
VALIDATE_OFFSET(_rpGeometryStreamBuilder, ownsBuffer, 0x20);
