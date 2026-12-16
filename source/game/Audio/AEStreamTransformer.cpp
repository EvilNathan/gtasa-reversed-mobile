// CAEStreamTransformer — see AEStreamTransformer.h.
// Reimplemented from the arm64 disassembly of the locked
// build, 0x4870F8..0x487130. No external calls.

#include "AEStreamTransformer.h"

#include <cstring>

// 0xBAAF88 (.bss, so key starts zeroed: transforming
// before Initialise is the identity, quirk).
CAEStreamTransformer AEStreamTransformer;

// 0x4870F8. Copies the 16-byte constant at .rodata
// 0x74C4E0 into key, unconditionally (idempotent, no
// other state, no return value). How the original source
// spelled the constant is BELUM TERBUKTI.
void CAEStreamTransformer::Initialise() {
    static const uint8 kKey[16] = {
        0xEA, 0x3A, 0xC4, 0xA1, 0x9A, 0xA8, 0x14, 0xF3,
        0x48, 0xB0, 0xD7, 0x23, 0x9D, 0xE8, 0xFF, 0xF1,
    };
    std::memcpy(key, kKey, sizeof(key));
}

// 0x487108. In-place XOR with key[position & 0xF],
// position advancing per byte (64-bit wrap). Quirks: the
// key index follows the absolute stream position, not the
// offset within this buffer, so chunked calls must pass a
// continuing position; size 0 dereferences nothing (a null
// buffer is safe); XOR makes encrypt/decrypt identical.
void CAEStreamTransformer::TransformBuffer(
    void* buffer, unsigned long size, unsigned long position) {
    uint8* bytes = static_cast<uint8*>(buffer);
    while (size != 0) {
        *bytes = static_cast<uint8>(*bytes ^ key[position & 0xF]);
        ++bytes;
        ++position;
        --size;
    }
}
