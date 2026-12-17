// OsIntf.cpp — RWMBR/SDK/os/mbr/osintf.cpp, 2/2 ledger
// functions: _rwpathisabsolute 0x254A48 (68 B),
// _rwgetcurrenttime 0x254A8C (140 B). Sizes/addresses from
// the ledger, confirmed against nm (TERAMATI). Status:
// reversed, NOT verified on device.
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
// Evidence: DWARF decl_file RWMBR/SDK/os/mbr/osintf.cpp
// (_rwpathisabsolute:37 int(const RwChar* path),
// _rwgetcurrenttime:46 RwChar*(RwChar* buffer, RwInt32
// bufSiz), locals time_t t:48 / RwChar* timeString:49),
// disasm of 0x254A48..0x254B18, and relocations: PLT calls
// time@LIBC (0x219150) and ctime@LIBC (0x21FF00), GOT slot
// 0x84F318 -> RwEngineInstance (0x89A358). No other externals;
// strlen/strcpy are reached only through the RwGlobals
// stringFuncs slots +0x220 / +0x1E0.

#include "OsIntf.h"

#include <ctime>

namespace {

// RwGlobals view (size 0x288, DWARF TERAMATI; canonical full
// layout in Renderer/RwDevice.h, which keeps stringFuncs as
// padding, and a local copy in Core/Osw.cpp — dedupe at
// integration). Only stringFuncs (+0x1D0) is reached here.
struct RwGlobals {
    uint8 pad000[0x1D0];
    RwStringFunctions stringFuncs; // 0x1D0
    uint8 pad248[0x288 - 0x1D0 - 0x78];
};
VALIDATE_SIZE(RwGlobals, 0x288);
VALIDATE_OFFSET(RwGlobals, stringFuncs, 0x1D0);
static_assert(0x1D0 + offsetof(RwStringFunctions, vecStrcpy) == 0x1E0,
              "vecStrcpy absolute offset mismatch");
static_assert(0x1D0 + offsetof(RwStringFunctions, vecStrlen) == 0x220,
              "vecStrlen absolute offset mismatch");

// Re-read on every call: the original loads RwEngineInstance
// again for the vecStrcpy slot after vecStrlen returns.
RwGlobals* Globals() {
    return static_cast<RwGlobals*>(RwEngineInstance);
}

} // namespace

int32 _rwpathisabsolute(const RwChar* path) {
    const uint8 first = static_cast<uint8>(path[0]);
    if (first == '\\')
        return 1;
    // QUIRK (see header): unsigned-byte letter test, '/' fails.
    const uint8 letter = static_cast<uint8>((first & 0xDF) - 'A');
    if (letter <= 0x19)
        return path[1] == ':' ? 1 : 0;
    return 0;
}

RwChar* _rwgetcurrenttime(RwChar* buffer, int32 bufSiz) {
    std::time_t t;
    std::time(&t); // return ignored (TERAMATI)
    RwChar* timeString = std::ctime(&t);
    // QUIRK (see header): unsigned bufSiz - 1 threshold, so an
    // exactly-fitting buffer fails and bufSiz <= 0 wraps huge.
    if (timeString != nullptr &&
        Globals()->stringFuncs.vecStrlen(timeString) <
            static_cast<uint32>(bufSiz) - 1u) {
        Globals()->stringFuncs.vecStrcpy(buffer, timeString);
        return buffer;
    }
    return nullptr;
}
