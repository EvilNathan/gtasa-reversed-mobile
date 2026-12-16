#pragma once

#include "../../core/Types.h"

#include <cstdarg>
#include <cstddef>

// RwStringFree — original RWMBR/SDK/src/plcore/rwstring.cpp.
// All 7 ledger symbols of that TU (0x282C94..0x282E60) are
// reimplemented in RwStringFree.cpp from the arm64 disassembly
// + DWARF + relocations of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348bd6
// 61da4edc6af11, verified before starting on the merged_jni_libs
// copy; the jniLibs copy no longer matches that hash). Status:
// reversed, NOT yet verified on device (verified only by
// Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/relocations of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical RwStringFunctions definition
// (rwstring.h:108 in DWARF, size 0x78; member names vec* are
// DWARF TERAMATI via Core/Osw.cpp's local copy, which should
// be replaced by an include of this header at integration —
// do not include both definitions in one TU). The struct
// lives inside RwGlobals at +0x1D0 (RwDevice.h keeps that
// range as padding; full RwGlobals layout there, dedupe at
// integration). _rwStringOpen fills all 15 slots through
// RwEngineInstance (plain symbol 0x89A358) with no null check
// and always returns 1; _rwStringClose is a bare ret and does
// NOT clear the slots (quirk).
//
// Slot contents installed by _rwStringOpen (TERAMATI via GOT
// relocations): 10 libc functions (sprintf, vsprintf, strcpy,
// strncpy, strcat, strncat, strcmp, strlen, strtok, sscanf)
// plus the 5 file-static helpers StrRChr/StrChr/StrICmp/
// StrUpr/StrLwr, which stay file-static in the .cpp exactly
// as in the original (mangled _ZL... in both).
//
// Quirks preserved (TERAMATI, details in RwStringFree.cpp):
// - StrChr/StrRChr compare only the low byte of the int
//   argument (uxtb), scan including the terminating NUL (so
//   searching for 0 returns the terminator), return a
//   non-const char* into the const input, and dereference a
//   null string unchecked.
// - StrICmp returns 0 when either argument is null, folds
//   only ASCII A-Z to lower case, and returns the unsigned
//   byte difference of the first differing folded bytes
//   (-255..255), not just a sign.
// - StrUpr/StrLwr return their argument verbatim (null and
//   empty included), convert only ASCII a-z / A-Z in place,
//   and leave every other byte (including >= 0x80) alone.
//
// Integration conflicts (do not edit those files here):
// - Core/Osw.cpp defines its own local RwStringFunctions /
//   RwGlobals; Renderer/RwDevice.cpp declares _rwStringOpen /
//   _rwStringClose locally. Replace with this header.
// - tests/collision_stubs.cpp may weak-stub _rwStringOpen /
//   _rwStringClose; the strong definitions here win.
//
// BELUM TERBUKTI: exact DWARF typedef spellings for the slot
// signatures (INFERENSI from the installed libc/static
// functions, whose types are TERAMATI).

using RwBool = int32; // bacore.h RenderWare boolean
using RwChar = char;  // bacore.h

// Plain (unmangled) symbol in the target (TERAMATI);
// defined by Renderer/RwTexture.cpp.
extern "C" void* RwEngineInstance; // 0x89A358, RwGlobals*

// rwstring.h:108 (DWARF size 0x78, TERAMATI). At
// RwGlobals +0x1D0, so slot offsets below +0x1D0 are the
// absolute RwGlobals offsets _rwStringOpen writes.
struct RwStringFunctions {
    int32 (*vecSprintf)(char*, const char*, ...);            // 0x00
    int32 (*vecVsprintf)(char*, const char*, std::va_list);  // 0x08
    char* (*vecStrcpy)(char*, const char*);                  // 0x10
    char* (*vecStrncpy)(char*, const char*, std::size_t);    // 0x18
    char* (*vecStrcat)(char*, const char*);                  // 0x20
    char* (*vecStrncat)(char*, const char*, std::size_t);    // 0x28
    char* (*vecStrrchr)(const char*, int32);                 // 0x30
    char* (*vecStrchr)(const char*, int32);                  // 0x38
    int32 (*vecStrcmp)(const char*, const char*);            // 0x40
    int32 (*vecStricmp)(const char*, const char*);           // 0x48
    std::size_t (*vecStrlen)(const char*);                   // 0x50
    char* (*vecStrupr)(char*);                               // 0x58
    char* (*vecStrlwr)(char*);                               // 0x60
    char* (*vecStrtok)(char*, const char*);                  // 0x68
    int32 (*vecSscanf)(const char*, const char*, ...);       // 0x70
};
VALIDATE_SIZE(RwStringFunctions, 0x78);
VALIDATE_OFFSET(RwStringFunctions, vecSprintf, 0x00);
VALIDATE_OFFSET(RwStringFunctions, vecVsprintf, 0x08);
VALIDATE_OFFSET(RwStringFunctions, vecStrcpy, 0x10);
VALIDATE_OFFSET(RwStringFunctions, vecStrncpy, 0x18);
VALIDATE_OFFSET(RwStringFunctions, vecStrcat, 0x20);
VALIDATE_OFFSET(RwStringFunctions, vecStrncat, 0x28);
VALIDATE_OFFSET(RwStringFunctions, vecStrrchr, 0x30);
VALIDATE_OFFSET(RwStringFunctions, vecStrchr, 0x38);
VALIDATE_OFFSET(RwStringFunctions, vecStrcmp, 0x40);
VALIDATE_OFFSET(RwStringFunctions, vecStricmp, 0x48);
VALIDATE_OFFSET(RwStringFunctions, vecStrlen, 0x50);
VALIDATE_OFFSET(RwStringFunctions, vecStrupr, 0x58);
VALIDATE_OFFSET(RwStringFunctions, vecStrlwr, 0x60);
VALIDATE_OFFSET(RwStringFunctions, vecStrtok, 0x68);
VALIDATE_OFFSET(RwStringFunctions, vecSscanf, 0x70);

// ---- rwstring.cpp API (addresses TERAMATI) ----------------------
// Fills RwEngineInstance+0x1D0 stringFuncs (15 slots, see
// header note) and returns 1 unconditionally; RwEngineInstance
// is dereferenced unchecked.
RwBool _rwStringOpen();  // 0x282C94, rwstring.cpp:226
// Bare ret: slots are left installed.
void _rwStringClose();   // 0x282E5C, rwstring.cpp:284
// The 5 file-static helpers (StrICmp 0x282D9C, StrUpr
// 0x282DF4, StrLwr 0x282E28, StrChr 0x282D80, StrRChr
// 0x282D5C) are declared only in RwStringFree.cpp and are
// reached through the vecStricmp/vecStrupr/vecStrlwr/
// vecStrchr/vecStrrchr slots above.
