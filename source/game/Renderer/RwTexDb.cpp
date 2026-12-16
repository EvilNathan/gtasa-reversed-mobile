#include "RwTexDb.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

// RwTexDb bodies from the arm64 disassembly of batexdb.cpp
// (0x282E60..0x2831B8). Reversed, NOT verified. Quirks are
// kept and marked; see the header for the full list. The
// original inlines HashMem into HashString/HashStringNoCase/
// HashFile and MakeUpper/HashString into HashStringNoCase
// (DWARF inlined_subroutine records); plain calls here are
// observably identical.

// 0x282E60. h = h*33 + byte, result h + (h >> 5).
uint32 HashMem(const uint8* data, uint32 size) {
    uint32 hash = 0;
    for (uint32 i = 0; i < size; ++i)
        hash = hash * 33 + data[i];
    return hash + (hash >> 5);
}

// 0x282E88. strlen is truncated to uint32 (quirk).
uint32 HashString(const char* str) {
    return HashMem(reinterpret_cast<const uint8*>(str),
                   static_cast<uint32>(std::strlen(str)));
}

// 0x282ECC. Only 'a'..'z' are mapped (adds 0xE0).
void MakeUpper(char* str) {
    for (; *str; ++str) {
        if (static_cast<uint8>(*str - 'a') <= 'z' - 'a')
            *str = static_cast<char>(*str - ('a' - 'A'));
    }
}

// 0x282EFC. Static char[128] buffer (0x89A978): strcpy
// overflows past 127 chars and the buffer is shared between
// calls (quirks, kept).
uint32 HashStringNoCase(const char* str) {
    static char buffer[128];
    std::strcpy(buffer, str);
    MakeUpper(buffer);
    return HashString(buffer);
}

// 0x282F90. No OS_File* result is checked (quirk): the
// handle is used even if the open failed, a negative size
// sign-extends into malloc, and the file is closed before
// the buffer is hashed and freed.
uint32 HashFile(const char* filename) {
    void* file;
    OS_FileOpen(OSFDA_Storage, &file, filename, OSFAT_Read);
    int32 size = OS_FileSize(file);
    uint8* data = static_cast<uint8*>(
        std::malloc(static_cast<std::size_t>(
            static_cast<int64>(size))));
    OS_FileRead(file, data, size);
    OS_FileClose(file);
    uint32 hash = HashMem(data, static_cast<uint32>(size));
    std::free(data);
    return hash;
}

// 0x283030. Segment RLE: a segment whose first byte equals
// marker is a run (next byte = repeat count, then one
// segment to repeat); anything else is a literal segment.
// Only dst < dst+dstSize is tested, after each segment, so
// writes can overshoot dstSize and src is never bounded
// (quirks, kept). dstSize 0 writes/reads nothing.
void RLEDecompress(uint8* dst, uint32 dstSize,
                   const uint8* src, uint32 segSize,
                   uint32 marker) {
    if (!dstSize)
        return;
    uint8* end = dst + dstSize;
    do {
        if (*src == marker) {
            uint32 count = src[1];
            for (uint32 i = 0; i < count; ++i)
                std::memcpy(dst + static_cast<std::size_t>(i) * segSize,
                            src + 2, segSize);
            dst += static_cast<std::size_t>(count) * segSize;
            src += segSize + 2;
        } else {
            std::memcpy(dst, src, segSize);
            dst += segSize;
            src += segSize;
        }
    } while (dst < end);
}

// 0x2830F8. Writes each 2- or 4-byte element most-
// significant byte first, one OS_FileWrite(..., 1) per
// byte; any other elementSize writes nothing. A size that
// is not a multiple of elementSize underflows the counter
// and keeps writing out of bounds (quirk, kept).
void FileWriteEndian(void* file, uint8* data, uint32 size,
                     uint32 elementSize) {
    if (elementSize == 2) {
        while (size) {
            OS_FileWrite(file, data + 1, 1);
            OS_FileWrite(file, data, 1);
            size -= 2;
            data += 2;
        }
    } else if (elementSize == 4) {
        while (size) {
            OS_FileWrite(file, data + 3, 1);
            OS_FileWrite(file, data + 2, 1);
            OS_FileWrite(file, data + 1, 1);
            OS_FileWrite(file, data, 1);
            size -= 4;
            data += 4;
        }
    }
}
