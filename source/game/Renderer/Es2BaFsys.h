#pragma once

#include "../../core/Types.h"

#include <cstddef>

// Es2BaFsys — original RWMBR/SDK/src/plcore/es2bafsys.inl
// (included by plcore/bafsys.cpp). All 10 ledger symbols of
// that file (0x27D348..0x27D63C) are reimplemented in
// Es2BaFsys.cpp from the arm64 disassembly / DWARF /
// relocations of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before starting). Status: reversed, NOT verified
// on device (verified only by Farhan after a real-device
// test). Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// These are the RwFileFunctions slots _rwFileSystemOpen
// (0x27D508, bafsys.cpp — NOT part of this batch) installs;
// each one is a thin shim over the OSWrapper file layer
// (OS_File*, ANDFile.cpp, also not part of this batch).
// Return types are DWARF of the locked build: int for
// fclose/fputs/feof/fseek/ftell/fflush, size_t for
// fread/fwrite, RwChar* (= char*, spelled char* here) for
// fgets, void* for rwES2fopen. DWARF carries no formal
// parameters for this TU, so parameter names are the
// conventional C stdio ones (INFERENSI); types are exact
// from the mangled names.
//
// No struct is defined or touched by this file, so there is
// no layout to VALIDATE here; RwFileFunctions itself belongs
// to bafsys.h/_rwFileSystemOpen (a local partial copy lives
// in Core/Skeleton.cpp — defining it here would collide).
//
// Quirks preserved (TERAMATI, details in Es2BaFsys.cpp):
// - A file-static lastError (0x89A834) is written by
//   fread/fgets/fseek only; fwrite does NOT update it, and
//   feof ignores its stream and just tests
//   lastError == OSFE_EndOfFile (2).
// - fread/fwrite return nmemb on success and 0 on any
//   error (never a partial count), and pass
//   (int32)(size * nmemb) — 32-bit truncated product — to
//   OS_FileRead/OS_FileWrite.
// - fgets reads one byte at a time, silently drops '\r'
//   (retrying the same slot), keeps the '\n', returns the
//   partial line on a mid-line read error, and returns
//   nullptr for n < 2 or when no byte was stored.
// - fputs and fflush are no-ops returning 0: nothing is
//   ever written through fputs.
// - fseek only special-cases whence == 1 (SEEK_CUR, via
//   OS_FileGetPosition); SEEK_END (2) is treated exactly
//   like SEEK_SET. Returns -1 on error, 0 on success.
// - fclose returns 1 on error, 0 on success (the inverse
//   of the usual EOF-on-error convention in sign only).
// - rwES2fopen always opens OSFDA_Storage (area 0) and
//   picks OSFAT_Write iff the mode string contains a
//   lowercase 'w' anywhere (strchr); "r+"/"a"/"W" all open
//   for reading.
//
// Integration note: rwES2fopen is file-static in the target
// (_ZL10rwES2fopenPKcS0_, 0x27D5EC); it is declared here
// with that asm label and external binding so the
// _rwFileSystemOpen batch (a different TU here, the same
// TU in the original) and the host test can reach it. The
// symbol name is exact; only the binding differs (T vs t).

void* rwES2fopen(const char* name, const char* access)
    asm("_ZL10rwES2fopenPKcS0_"); // 0x27D5EC, es2bafsys.inl:7
int32 _rwES2fclose(void* stream); // 0x27D348, es2bafsys.inl:34
std::size_t _rwES2fread(void* ptr, std::size_t size,
                        std::size_t nmemb,
                        void* stream); // 0x27D364, :52
std::size_t _rwES2fwrite(const void* ptr, std::size_t size,
                         std::size_t nmemb,
                         void* stream); // 0x27D3A8, :67
char* _rwES2fgets(char* s, int32 n,
                  void* stream); // 0x27D3E0, :84 (RwChar*)
int32 _rwES2fputs(const char* s,
                  void* stream); // 0x27D484, :113
int32 _rwES2feof(void* stream);  // 0x27D48C, :121
int32 _rwES2fseek(void* stream, long offset,
                  int32 whence); // 0x27D4A0, :129
int32 _rwES2ftell(void* stream); // 0x27D4FC, :163
int32 _rwES2fflush(void* stream); // 0x27D500, :170
