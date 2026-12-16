// RwStringFree — RWMBR/SDK/src/plcore/rwstring.cpp, see
// RwStringFree.h for layout, slots and quirks. Status:
// reversed, NOT verified on device.
#include "RwStringFree.h"

#include <cstdio>
#include <cstring>

// File-static helpers, exactly as in the original TU: their
// addresses are installed into stringFuncs by _rwStringOpen
// below, and the mangled names match the target (_ZL...).
// DWARF return types TERAMATI: RwChar* for StrChr/StrRChr/
// StrUpr/StrLwr, int for StrICmp.

// rwstring.cpp:54. Null on either side returns 0 (quirk);
// folds A-Z only; returns the unsigned-byte difference of the
// first differing folded bytes.
static int32 StrICmp(const char* string1, const char* string2) {
    // 0x282D9C
    int32 diff = 0;
    if (!string1 || !string2)
        return diff;
    for (;;) {
        uint8 c1 = static_cast<uint8>(*string1);
        uint8 c2 = static_cast<uint8>(*string2);
        if (static_cast<uint8>(c1 - 'A') < 0x1A)
            c1 = static_cast<uint8>(c1 + 0x20);
        if (static_cast<uint8>(c2 - 'A') < 0x1A)
            c2 = static_cast<uint8>(c2 + 0x20);
        diff = static_cast<int32>(c1) - static_cast<int32>(c2);
        if (diff)
            return diff;
        ++string1;
        ++string2;
        if (!c1)
            return 0;
    }
}

// rwstring.cpp:101. Returns the argument verbatim (null and
// empty included); converts a-z in place, nothing else.
static char* StrUpr(char* string) { // 0x282DF4
    if (string) {
        for (char* p = string; *p; ++p) {
            if (static_cast<uint8>(*p - 'a') <= 0x19)
                *p = static_cast<char>(*p - 0x20);
        }
    }
    return string;
}

// rwstring.cpp:126. Returns the argument verbatim (null and
// empty included); converts A-Z in place, nothing else.
static char* StrLwr(char* string) { // 0x282E28
    if (string) {
        for (char* p = string; *p; ++p) {
            if (static_cast<uint8>(*p - 'A') <= 0x19)
                *p = static_cast<char>(*p + 0x20);
        }
    }
    return string;
}

// rwstring.cpp:151. First match of the low byte of c,
// terminating NUL included; nullptr if absent. The string is
// dereferenced unchecked and the result drops const.
static char* StrChr(const char* string, int32 c) { // 0x282D80
    const uint8 wanted = static_cast<uint8>(c);
    for (;;) {
        const uint8 ch = static_cast<uint8>(*string);
        if (ch == wanted)
            return const_cast<char*>(string);
        ++string;
        if (!ch)
            return nullptr;
    }
}

// rwstring.cpp:184. Last match of the low byte of c,
// terminating NUL included; nullptr if absent. The string is
// dereferenced unchecked and the result drops const.
static char* StrRChr(const char* string, int32 c) { // 0x282D5C
    const uint8 wanted = static_cast<uint8>(c);
    const char* found = nullptr;
    for (;;) {
        const uint8 ch = static_cast<uint8>(*string);
        if (ch == wanted)
            found = string;
        ++string;
        if (!ch)
            return const_cast<char*>(found);
    }
}

RwBool _rwStringOpen() { // 0x282C94
    // stringFuncs at RwGlobals +0x1D0; RwEngineInstance is
    // dereferenced unchecked, exactly as in the original.
    auto* stringFuncs = reinterpret_cast<RwStringFunctions*>(
        static_cast<char*>(RwEngineInstance) + 0x1D0);
    *stringFuncs = {
        ::sprintf,  ::vsprintf, ::strcpy,  ::strncpy, ::strcat,
        ::strncat,  StrRChr,    StrChr,    ::strcmp,  StrICmp,
        ::strlen,   StrUpr,     StrLwr,    ::strtok,  ::sscanf,
    };
    return 1;
}

void _rwStringClose() { // 0x282E5C, bare ret in the original
}
