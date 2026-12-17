// ObrStr.cpp — Core/obrstr.cpp, 7/7 ledger functions:
// IntToStr 0x4D9534 (180 B), ObrInt 0x4D95E8 (204 B),
// ObrInt2 0x4D96B4 (480 B), ObrInt3 0x4D9894 (696 B),
// ObrInt4 0x4D9B4C (916 B), ObrInt5 0x4D9EE0 (1128 B),
// ObrInt6 0x4DA348 (1348 B). Sizes/addresses from the ledger,
// confirmed against nm (TERAMATI). Status: reversed, NOT
// verified on device.
//
// Hash note (TERAMATI, for the coordinator): the copy read
// here (samptest jniLibs arm64-v8a/libGTASA.so) hashed
// ab39a4ce...3355 at 49,783,136 bytes, not the locked
// 12527bfd...c6af11 / 49,784,160 of docs/TARGET.md, yet every
// symbol address/size, DWARF decl and relocation used below
// matches the ledger exactly. Equivalence of the two files
// beyond that is BELUM TERBUKTI; re-check against a pristine
// locked copy at integration if one is available.
//
// Evidence: DWARF decl_file ../Core/obrstr.cpp (IntToStr:12,
// obrstr:9 / obrstr2:10 char[128], ObrInt:44, ObrInt2:51,
// ObrInt3:60, ObrInt4:73, ObrInt5:89, ObrInt6:106; IntToStr
// DW_INL_inlined with call sites in each ObrInt*), disasm of
// 0x4D9534..0x4DA88C, and relocations: obrstr 0xBC288C /
// obrstr2 0xBC290C (GLOB_DAT, nm size 0x80 each),
// strlen@LIBC, strcat@LIBC, and the tail call to
// CDebug::DebugAddText (0x4CA0A0, already reversed in
// Core/Debug.cpp). No other externals.

#include "ObrStr.h"

#include <cstring>

#include "Debug.h"

char obrstr[128];
char obrstr2[128];

void IntToStr(int32 n, char* str) {
    int32 sign = 0;
    if (n < 0) {
        str[0] = '-';
        sign = 1;
        // Wrapping negation (TERAMATI: bare neg), so INT_MIN
        // stays INT_MIN instead of invoking UB.
        n = static_cast<int32>(0u - static_cast<uint32>(n));
    }
    // QUIRK (see header): digit count from the 16-bit
    // truncation of n, digits themselves from the full int.
    int32 digits = 1;
    for (int16 t = static_cast<int16>(static_cast<uint16>(n));
         t > 9; t = static_cast<int16>(t / 10)) {
        ++digits;
    }
    for (int32 i = digits - 1; i >= 0; --i) {
        str[sign + i] = static_cast<char>('0' + n % 10);
        n /= 10;
    }
    str[sign + digits] = '\0';
}

namespace {

// The repeated tail of ObrInt2..6 (unrolled in the original,
// one inlined IntToStr + strcat pair per value; observable
// behaviour identical): two spaces, then the value via
// obrstr2.
void AppendObrInt(int32 n) {
    std::strcat(obrstr, "  ");
    IntToStr(n, obrstr2);
    std::strcat(obrstr, obrstr2);
}

} // namespace

void ObrInt(int32 a) {
    IntToStr(a, obrstr);
    CDebug::DebugAddText(obrstr);
}

void ObrInt2(int32 a, int32 b) {
    IntToStr(a, obrstr);
    AppendObrInt(b);
    CDebug::DebugAddText(obrstr);
}

void ObrInt3(int32 a, int32 b, int32 c) {
    IntToStr(a, obrstr);
    AppendObrInt(b);
    AppendObrInt(c);
    CDebug::DebugAddText(obrstr);
}

void ObrInt4(int32 a, int32 b, int32 c, int32 d) {
    IntToStr(a, obrstr);
    AppendObrInt(b);
    AppendObrInt(c);
    AppendObrInt(d);
    CDebug::DebugAddText(obrstr);
}

void ObrInt5(int32 a, int32 b, int32 c, int32 d, int32 e) {
    IntToStr(a, obrstr);
    AppendObrInt(b);
    AppendObrInt(c);
    AppendObrInt(d);
    AppendObrInt(e);
    CDebug::DebugAddText(obrstr);
}

void ObrInt6(int32 a, int32 b, int32 c, int32 d, int32 e, int32 f) {
    IntToStr(a, obrstr);
    AppendObrInt(b);
    AppendObrInt(c);
    AppendObrInt(d);
    AppendObrInt(e);
    AppendObrInt(f);
    CDebug::DebugAddText(obrstr);
}
