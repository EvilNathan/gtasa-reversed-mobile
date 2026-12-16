#pragma once

#include "../../core/Types.h"

// CDefaultAnimCallback — original in Task/TaskAnims.h:88 (DWARF
// decl). The single ledger symbol is reimplemented in
// DefaultAnimCallback.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11,
// 0x466664, 4 bytes). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Empty class: DWARF byte_size 1, no members, no vtable
// (TERAMATI). It exists only to namespace the default no-op
// animation callback installed by CAnimBlendAssociation when no
// finish/delete callback is set (call sites TERAMATI in
// Animation/AnimBlendAssociation.cpp and AnimBlendUpdate.cpp,
// which reference the symbol via asm labels; those files are
// not edited here — at integration they can include this
// header and drop their asm-label declarations).
//
// The original symbol is weak (W in nm, TERAMATI), i.e. the
// body was defined inline in TaskAnims.h and emitted as COMDAT;
// the out-of-line definition here is strong, which links the
// same and wins over any weak copy.

class CAnimBlendAssociation;

class CDefaultAnimCallback {
public:
    // 0x466664. Body is a bare `ret` (TERAMATI): both arguments
    // are ignored, nothing is read or written.
    static void DefaultAnimCB(CAnimBlendAssociation* association,
                              void* data);
};
VALIDATE_SIZE(CDefaultAnimCallback, 0x1);
