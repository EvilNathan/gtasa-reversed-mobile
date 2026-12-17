#pragma once

#include "../../core/Types.h"
#include "Es2BaFsys.h" // the _rwES2f* / rwES2fopen slots
                       // _rwFileSystemOpen installs (canonical)

#include <cstddef>

// RwFileSystem — original RWMBR/SDK/src/plcore/bafsys.cpp.
// All 4 ledger symbols of that TU (0x27D334, 0x27D508,
// 0x27D59C, 0x27D63C) are reimplemented in RwFileSystem.cpp
// from the arm64 disassembly + DWARF + relocations of the
// locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before starting on the merged_jni_libs copy; the
// jniLibs copy no longer matches that hash). The other 10
// symbols interleaved in the same address range belong to
// es2bafsys.inl and live in Es2BaFsys.h/.cpp. Status:
// reversed, NOT yet verified on device (verified only by
// Farhan after a real-device test). Claims are TERAMATI
// (DWARF/disassembly/nm/relocations of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical RwFileFunctions definition
// (bafsys.h:137 in DWARF, size 0x58, all 11 rwFn* slot
// typedefs at bafsys.h:43..103 and member names/offsets
// TERAMATI). The struct lives inside RwGlobals at +0x178
// (balibtyp.h:106 fileFuncs; RwDevice.h keeps that range as
// padding, full RwGlobals layout there — dedupe at
// integration). RwStreamFree.h carries a partial copy with
// the unused slots as void* and Core/Skeleton.cpp a local
// partial copy; both should be replaced by an include of
// this header — do not include two definitions in one TU.
//
// Slot contents installed by _rwFileSystemOpen (TERAMATI via
// GOT relocations + the two direct adrp/add addresses):
// rwfexist = the file-static rwfexist (0x27D59C, this TU),
// rwfopen = rwES2fopen (0x27D5EC), and the remaining nine
// slots are the _rwES2fclose/fread/fwrite/fgets/fputs/feof/
// fseek/fflush/ftell shims from es2bafsys.inl, in slot order
// except rwfflush (0x48) before rwftell (0x50) as laid out.
//
// Quirks preserved (TERAMATI, details in RwFileSystem.cpp):
// - RwOsGetFileInterface is a bare RwEngineInstance + 0x178
//   with no null check (a null instance yields 0x178).
// - _rwFileSystemOpen fills all 11 slots through
//   RwEngineInstance with no null check and always returns
//   1; _rwFileSystemClose is a bare ret and does NOT clear
//   the slots.
// - rwfexist does not call the ES2 functions directly: it
//   calls whatever rwfopen/rwfclose slots are currently
//   installed, opening with mode "rb" (string at 0x73E378),
//   closes the handle only when fopen returned non-null,
//   ignores fclose's return, and re-reads RwEngineInstance
//   for the fclose slot (so a fopen that swaps the instance
//   changes where fclose comes from). It returns
//   handle != nullptr as RwBool 1/0.
//
// Integration conflicts (do not edit those files from here):
// - Renderer/RwStreamFree.h and Core/Skeleton.cpp define
//   their own RwFileFunctions; Renderer/RwDevice.cpp
//   declares _rwFileSystemOpen/_rwFileSystemClose locally.
//   Replace with an include of this header.
// - tests/collision_stubs.cpp may weak-stub
//   RwOsGetFileInterface/_rwFileSystemOpen/
//   _rwFileSystemClose; the strong definitions here win.
//
// BELUM TERBUKTI: nothing in the 4 bodies; the exact source
// spelling of the slot-assignment statements (INFERENSI,
// unobservable) only.

using RwBool = int32; // ostypes.h:36, = RwInt32 = int
using RwChar = char;  // ostypes.h:34

// Plain (unmangled) symbol in the target (TERAMATI via nm,
// 0x89A358); defined by Renderer/RwTexture.cpp.
extern "C" void* RwEngineInstance; // RwGlobals*

// bafsys.h slot typedefs (DWARF signatures TERAMATI;
// RwChar spelled char by the alias above).
using rwFnFexist = RwBool (*)(const RwChar*);          // :43
using rwFnFopen = void* (*)(const RwChar*,
                            const RwChar*);            // :49
using rwFnFclose = int32 (*)(void*);                   // :55
using rwFnFread = std::size_t (*)(void*, std::size_t,
                                  std::size_t,
                                  void*);              // :61
using rwFnFwrite = std::size_t (*)(const void*,
                                   std::size_t,
                                   std::size_t,
                                   void*);             // :67
using rwFnFgets = RwChar* (*)(RwChar*, int32, void*);  // :73
using rwFnFputs = int32 (*)(const RwChar*, void*);     // :79
using rwFnFeof = int32 (*)(void*);                     // :85
using rwFnFseek = int32 (*)(void*, long, int32);       // :91
using rwFnFflush = int32 (*)(void*);                   // :97
using rwFnFtell = int32 (*)(void*);                    // :103

// bafsys.h:137 (DWARF size 0x58, TERAMATI). At RwGlobals
// +0x178, so slot offsets below +0x178 are the absolute
// RwGlobals offsets _rwFileSystemOpen writes (0x178..0x1C8).
struct RwFileFunctions {
    rwFnFexist rwfexist;  // 0x00, bafsys.h:139
    rwFnFopen rwfopen;    // 0x08, :140
    rwFnFclose rwfclose;  // 0x10, :141
    rwFnFread rwfread;    // 0x18, :142
    rwFnFwrite rwfwrite;  // 0x20, :143
    rwFnFgets rwfgets;    // 0x28, :144
    rwFnFputs rwfputs;    // 0x30, :145
    rwFnFeof rwfeof;      // 0x38, :146
    rwFnFseek rwfseek;    // 0x40, :147
    rwFnFflush rwfflush;  // 0x48, :148
    rwFnFtell rwftell;    // 0x50, :149
};
VALIDATE_SIZE(RwFileFunctions, 0x58);
VALIDATE_OFFSET(RwFileFunctions, rwfexist, 0x00);
VALIDATE_OFFSET(RwFileFunctions, rwfopen, 0x08);
VALIDATE_OFFSET(RwFileFunctions, rwfclose, 0x10);
VALIDATE_OFFSET(RwFileFunctions, rwfread, 0x18);
VALIDATE_OFFSET(RwFileFunctions, rwfwrite, 0x20);
VALIDATE_OFFSET(RwFileFunctions, rwfgets, 0x28);
VALIDATE_OFFSET(RwFileFunctions, rwfputs, 0x30);
VALIDATE_OFFSET(RwFileFunctions, rwfeof, 0x38);
VALIDATE_OFFSET(RwFileFunctions, rwfseek, 0x40);
VALIDATE_OFFSET(RwFileFunctions, rwfflush, 0x48);
VALIDATE_OFFSET(RwFileFunctions, rwftell, 0x50);

// ---- bafsys.cpp API (addresses TERAMATI) ------------------------
// RwEngineInstance + 0x178 (&fileFuncs), no null check.
RwFileFunctions* RwOsGetFileInterface(); // 0x27D334, :97
// Fills all 11 fileFuncs slots (see header note) and
// returns 1 unconditionally.
RwBool _rwFileSystemOpen();  // 0x27D508, :343
// Bare ret: slots are left installed.
void _rwFileSystemClose();   // 0x27D63C, :373
// rwfexist (0x27D59C, :105) is file-static in the original
// (_ZL8rwfexistPKc) and stays file-static in the .cpp; it is
// reached through the rwfexist slot _rwFileSystemOpen
// installs.
