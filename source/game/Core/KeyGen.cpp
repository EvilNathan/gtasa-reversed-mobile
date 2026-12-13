#include "KeyGen.h"

#include <cctype>

// Reimplemented from arm64 disassembly of the locked target build
// (SHA-256 in docs/TARGET.md). PLT call resolved via GOT relocation:
// toupper. The only global touched is CKeyGen::keyTable, protected
// static uint32[256] at 0x885dac in the original (.data,
// pre-initialised, read-only in all 4 functions; GOT slot
// 0x84f980). The table extracted from the binary is byte-identical
// to the standard reflected CRC-32 table (poly 0xEDB88320), so it
// is generated here at compile time instead of pasted (TERAMATI).
// Everything below is transcribed; quirks are kept as-is.

namespace {
constexpr std::array<uint32, 256> MakeKeyTable() {
    std::array<uint32, 256> table{};
    for (uint32 i = 0; i < 256; ++i) {
        uint32 crc = i;
        for (int bit = 0; bit < 8; ++bit)
            crc = (crc & 1) ? (crc >> 1) ^ 0xEDB88320u : crc >> 1;
        table[i] = crc;
    }
    return table;
}
}  // namespace

const std::array<uint32, 256> CKeyGen::keyTable = MakeKeyTable();
static_assert(sizeof(std::array<uint32, 256>) == 1024, "keyTable size");

// 0x4D71FC. Hashes exactly `length` bytes (embedded NULs included);
// length < 1 returns the seed 0xFFFFFFFF untouched.
uint32 CKeyGen::GetKey(const char* str, int32 length) {
    uint32 key = 0xFFFFFFFFu;
    if (length < 1)
        return key;
    for (int32 i = 0; i < length; ++i)
        key = keyTable[(key ^ static_cast<uint8>(str[i])) & 0xFF] ^
              (key >> 8);
    return key;
}

// 0x4D7244. NUL-terminated; empty string returns 0xFFFFFFFF.
uint32 CKeyGen::GetKey(const char* str) {
    uint32 key = 0xFFFFFFFFu;
    while (*str != '\0')
        key = keyTable[(key ^ static_cast<uint8>(*str++)) & 0xFF] ^
              (key >> 8);
    return key;
}

// 0x4D7280. toupper((uint8)c) per byte before hashing.
uint32 CKeyGen::GetUppercaseKey(const char* str) {
    uint32 key = 0xFFFFFFFFu;
    while (*str != '\0')
        key = keyTable[(key ^ static_cast<uint8>(std::toupper(
                                   static_cast<uint8>(*str++)))) &
                       0xFF] ^
              (key >> 8);
    return key;
}

// 0x4D72E4. Continues an existing key; empty string returns it
// unchanged.
uint32 CKeyGen::AppendStringToKey(uint32 key, const char* str) {
    while (*str != '\0')
        key = keyTable[(key ^ static_cast<uint8>(*str++)) & 0xFF] ^
              (key >> 8);
    return key;
}
