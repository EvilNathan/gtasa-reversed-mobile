#pragma once

#include <array>

#include "../../core/Types.h"

// CKeyGen — Core/KeyGen.cpp in the original (DWARF decl KeyGen.h:42,
// byte_size 0x01: empty class, all members static). All 4 symbols
// reimplemented in KeyGen.cpp from the arm64 disassembly at
// 0x4D71FC..0x4D7314. Status: reversed, NOT yet verified on device
// (see ledger).
//
// Hash is table-driven CRC-32 (IEEE, reflected poly 0xEDB88320),
// seeded 0xFFFFFFFF with NO final xor — so GetKey(s) equals
// ~zlib_crc32(s), and the empty string hashes to 0xFFFFFFFF
// (TERAMATI). keyTable in the original is a protected static
// uint32[256] at 0x885dac (.data, pre-initialised); here it is
// generated at compile time and verified byte-identical to the
// table extracted from the locked binary.
class CKeyGen {
public:
    static uint32 GetKey(const char* str, int32 length);
    static uint32 GetKey(const char* str);
    static uint32 GetUppercaseKey(const char* str);
    static uint32 AppendStringToKey(uint32 key, const char* str);

protected:
    // uint32[256] in the original; std::array here only so the
    // table can be generated at compile time (same 1024-byte layout).
    static const std::array<uint32, 256> keyTable;
};

VALIDATE_SIZE(CKeyGen, 0x1);
