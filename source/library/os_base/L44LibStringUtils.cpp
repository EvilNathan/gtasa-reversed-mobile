// L44_os_base + L45_oswrapper — see L44LibStringUtils.h for
// provenance. Store/call order follows the original disassembly.

#include "L44LibStringUtils.h"

#include <cstdlib>
#include <cstring>

extern "C" int __cxa_atexit(void (*func)(void*), void* arg, void* dso);
extern "C" void* __dso_handle;

namespace gtasa_lib_l44 {

namespace {
// Raw byte-range writes: several original stores are unaligned
// qwords (e.g. pointers element +0x0C, gamepads element +0x4C),
// so fields are written through memcpy at exact offsets/widths.
void Write64(void* base, std::size_t off, std::uint64_t v) {
    std::memcpy(static_cast<char*>(base) + off, &v, 8);
}
void Write32(void* base, std::size_t off, std::uint32_t v) {
    std::memcpy(static_cast<char*>(base) + off, &v, 4);
}
void Write16(void* base, std::size_t off, std::uint16_t v) {
    std::memcpy(static_cast<char*>(base) + off, &v, 2);
}
void Write8(void* base, std::size_t off, std::uint8_t v) {
    std::memcpy(static_cast<char*>(base) + off, &v, 1);
}
void* ReadPtr(const void* base, std::size_t off) {
    void* p;
    std::memcpy(&p, static_cast<const char*>(base) + off, sizeof(p));
    return p;
}
void WritePtr(void* base, std::size_t off, void* p) {
    std::memcpy(static_cast<char*>(base) + off, &p, sizeof(p));
}
} // namespace

// _Z21OS_ConvertUTF16toUTF8PtPhi @ 0x3271F8.
int OS_ConvertUTF16toUTF8(unsigned short* src, unsigned char* dst,
                          int maxLen) {
    if (src == nullptr || src[0] == 0) {
        dst[0] = 0;
        return 1;
    }
    int offset = 0;
    unsigned short* next = src + 1;
    unsigned int c = src[0];
    for (;;) {
        unsigned char tmp[3];
        int len;
        if (c <= 0x7F) {
            len = 1;
            tmp[0] = static_cast<unsigned char>(c);
        } else if (c <= 0x7FF) {
            len = 2;
            tmp[0] = static_cast<unsigned char>(0xC0 | (c >> 6));
            tmp[1] = static_cast<unsigned char>(0x80 | (c & 0x3F));
        } else {
            // Includes lone/paired surrogates: no pair combining
            // (TERAMATI quirk).
            len = 3;
            tmp[0] = static_cast<unsigned char>(0xE0 | (c >> 12));
            tmp[1] = static_cast<unsigned char>(0x80 | ((c >> 6) & 0x3F));
            tmp[2] = static_cast<unsigned char>(0x80 | (c & 0x3F));
        }
        int newOffset = offset + len;
        if (newOffset >= maxLen) { // signed compare (TERAMATI)
            dst[offset] = 0;
            return 0;
        }
        std::memcpy(dst + offset, tmp, static_cast<std::size_t>(len));
        c = *next++;
        offset = newOffset;
        if (c == 0) {
            dst[offset] = 0;
            return 1;
        }
    }
}

// __cxx_global_array_dtor @ 0x232464: pointers[3..0], OSArray
// member at element+0x28 (int32@+0x28, int32@+0x2C, ptr@+0x30).
// Same shape as GlobalArrayDtor_OSWrapperInt below (element
// 0x78, leaf free only; TERAMATI disasm, batch8). The
// interleaved store schedule is mirrored from that body
// (INFERENSI identical scheduling; the batch8-pattern device
// case compares the zero-mask at each free orig vs rev, so a
// different schedule fails closed rather than passing).
void GlobalArrayDtor_pointers() {
    char* base = reinterpret_cast<char*>(pointers);
    void* p;
    p = ReadPtr(base, 0x198);          // pointers[3] data
    Write32(base, 0x194, 0);
    if (p != nullptr) {
        std::free(p);
        WritePtr(base, 0x198, nullptr);
    }
    p = ReadPtr(base, 0x120);          // pointers[2] data
    Write32(base, 0x190, 0);
    Write32(base, 0x11C, 0);
    if (p != nullptr) {
        std::free(p);
        WritePtr(base, 0x120, nullptr);
    }
    p = ReadPtr(base, 0xA8);           // pointers[1] data
    Write32(base, 0x118, 0);
    Write32(base, 0xA4, 0);
    if (p != nullptr) {
        std::free(p);
        WritePtr(base, 0xA8, nullptr);
    }
    p = ReadPtr(base, 0x30);           // pointers[0] data
    Write32(base, 0xA0, 0);
    Write32(base, 0x2C, 0);
    if (p != nullptr) {
        std::free(p);
        WritePtr(base, 0x30, nullptr);
    }
    Write32(base, 0x28, 0);
}

// __cxx_global_array_dtor.42 @ 0x2324E4: gamepads[3..0], OSArray
// member at element+0x58 (int32@+0x58, int32@+0x5C, ptr@+0x60).
// Store order is the original's interleaved schedule (TERAMATI):
// each element's +0x58 zero lands after the next element's load.
void GlobalArrayDtor_OSWrapperInt() {
    char* base = reinterpret_cast<char*>(gamepads);
    void* p;
    p = ReadPtr(base, 0x4F8);          // gamepads[3] data
    Write32(base, 0x4F4, 0);
    if (p != nullptr) {
        std::free(p);
        WritePtr(base, 0x4F8, nullptr);
    }
    p = ReadPtr(base, 0x370);          // gamepads[2] data
    Write32(base, 0x4F0, 0);
    Write32(base, 0x36C, 0);
    if (p != nullptr) {
        std::free(p);
        WritePtr(base, 0x370, nullptr);
    }
    p = ReadPtr(base, 0x1E8);          // gamepads[1] data
    Write32(base, 0x368, 0);
    Write32(base, 0x1E4, 0);
    if (p != nullptr) {
        std::free(p);
        WritePtr(base, 0x1E8, nullptr);
    }
    p = ReadPtr(base, 0x60);           // gamepads[0] data
    Write32(base, 0x1E0, 0);
    Write32(base, 0x5C, 0);
    if (p != nullptr) {
        std::free(p);
        WritePtr(base, 0x60, nullptr);
    }
    Write32(base, 0x58, 0);
}

// _GLOBAL__sub_I_OSWrapperInt.cpp @ 0x232564.
void GlobalSubI_OSWrapperInt_cpp() {
    // Points: AND_TouchPoint[2], inlined ctor per element, in the
    // original (interleaved) store order. Values per element end
    // up [-1, -1, 1, 0, 0, 0, 0] as int32 (TERAMATI).
    Write64(Points, 0x00, 0xFFFFFFFFFFFFFFFFull);
    Write32(Points, 0x08, 1);
    Write32(Points, 0x1C, 0xFFFFFFFFu);
    Write64(Points, 0x14, 0);
    Write64(Points, 0x0C, 0);
    Write64(Points, 0x28, 0);
    Write64(Points, 0x30, 0);
    Write64(Points, 0x20, 0x00000001FFFFFFFFull);

    // queries: OSArray<LeaderboardQuerySt*> zeroed + dtor.
    Write64(&queries, 0x00, 0);
    Write64(&queries, 0x08, 0);
    __cxa_atexit(&OSArrayLeaderboardQuery_dtor, &queries, __dso_handle);

    // ZIPFile::storageFiles: OSArray<ZIPFile*> zeroed + dtor.
    Write64(&storageFiles, 0x00, 0);
    Write64(&storageFiles, 0x08, 0);
    __cxa_atexit(&OSArrayZIPFile_dtor, &storageFiles, __dso_handle);

    // pointers: ButtonContainer<3>[4], inlined ctor unrolled in
    // the original; per-element store sequence is identical for
    // all 4 elements (TERAMATI). Bytes not listed (+0x00..0x0B,
    // +0x14..0x17, +0x24..0x27, +0x3F, +0x58..0x6F) are left
    // untouched (BSS zero in the original; quirk preserved).
    for (int i = 0; i < 4; ++i) {
        char* e = pointers[i].bytes;
        Write64(e, 0x0C, 0);
        Write64(e, 0x18, 0);
        Write32(e, 0x20, 0);
        Write64(e, 0x28, 0); // OSArray member (+0x28/+0x2C/+0x30)
        Write64(e, 0x30, 0);
        Write32(e, 0x38, 0x3E800000u); // 0.25f bit pattern
        Write64(e, 0x70, 0);
        Write8(e, 0x3E, 0);
        Write16(e, 0x3C, 0);
        Write64(e, 0x48, 0);
        Write64(e, 0x50, 0);
        Write64(e, 0x40, 0);
    }
    __cxa_atexit(reinterpret_cast<void (*)(void*)>(
                     &GlobalArrayDtor_pointers),
                 nullptr, __dso_handle);

    // keys: ButtonContainer<100> inlined ctor. Only the ranges
    // below plus memset(+0x1BC, 0, 0x384) are written; the rest
    // (+0x000..0x18F, +0x198..0x19B, +0x540..0x85F) is untouched
    // (TERAMATI quirk).
    {
        char* k = keys.bytes;
        Write64(k, 0x190, 0);
        Write64(k, 0x1AC, 0);
        Write32(k, 0x1B4, 0);
        Write64(k, 0x1A4, 0);
        Write64(k, 0x19C, 0);
        Write32(k, 0x1B8, 0x3F000000u); // 0.5f bit pattern
        Write64(k, 0x860, 0);
        std::memset(k + 0x1BC, 0, 0x384);
    }
    __cxa_atexit(&ButtonContainer100_dtor, &keys, __dso_handle);

    // gamepads: ButtonContainer<16>[4] inlined ctor. Element 0's
    // store schedule differs slightly from elements 1..3
    // (TERAMATI); byte ranges written per element are the same:
    // +0x40..0x47, +0x4C..0x7B except +0x48..0x4B/+0x7C..0x7F,
    // memset(+0x80, 0, 0x80), +0x180..0x187. +0x00..0x3F and
    // +0x100..0x17F are untouched (quirk preserved).
    {
        char* e = gamepads[0].bytes;
        Write64(e, 0x40, 0);
        Write64(e, 0x5C, 0);
        Write64(e, 0x54, 0);
        Write64(e, 0x4C, 0);
        Write32(e, 0x64, 0);
        Write32(e, 0x68, 0x3E800000u); // 0.25f bit pattern
        Write64(e, 0x180, 0);
        Write64(e, 0x74, 0);
        Write64(e, 0x6C, 0);
        std::memset(e + 0x80, 0, 0x80);
    }
    for (int i = 1; i < 4; ++i) {
        char* e = gamepads[i].bytes;
        Write64(e, 0x40, 0);
        Write64(e, 0x5C, 0);
        Write32(e, 0x64, 0);
        Write64(e, 0x54, 0);
        Write64(e, 0x4C, 0);
        Write32(e, 0x68, 0x3E800000u); // 0.25f bit pattern
        Write64(e, 0x180, 0);
        Write64(e, 0x74, 0);
        Write64(e, 0x6C, 0);
        std::memset(e + 0x80, 0, 0x80);
    }
    __cxa_atexit(reinterpret_cast<void (*)(void*)>(
                     &GlobalArrayDtor_OSWrapperInt),
                 nullptr, __dso_handle);

    // assetsFiles: OSArray<char*> zeroed + dtor (tail call in the
    // original).
    Write64(&assetsFiles, 0x00, 0);
    Write64(&assetsFiles, 0x08, 0);
    __cxa_atexit(&OSArrayCharPtr_dtor, &assetsFiles, __dso_handle);
}

} // namespace gtasa_lib_l44
