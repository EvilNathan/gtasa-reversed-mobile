#pragma once

#include "../../core/Types.h"

// CFileMgr — Core/FileMgr.cpp in the original (DWARF decl
// FileMgr.h:19, byte_size 0x01: empty class, all members static).
// All 24 ledger symbols reimplemented in FileMgr.cpp from the
// arm64 disassembly at 0x4D282C..0x4D2FA8 of the locked target
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device (see ledger).
//
// The mobile build routes every file operation through the
// OS_File* platform layer (zip archives + app data areas); the
// CD-streaming entry points are stubs returning 0/nullptr
// (TERAMATI). Handles are opaque unsigned long long (u_native in
// the original, arch64define.h:25; 0 = failure) — NOT uint64_t,
// which mangles as unsigned long on LP64.
//
// Quirks kept as-is (TERAMATI):
//  - OpenFile rejects any mode starting with 'a' outright, so
//    OpenFileForAppending (which passes just "a") always fails.
//  - LoadFile's fourth parameter is never used.
//  - ReadLine keeps the trailing '\n' only on the byte-at-a-time
//    fallback path; the fast path strips it and rewinds the file
//    position to just past it.
//  - CloseFile returns OS_FileClose(...) != 0 (true on error).

enum OSFileDataArea : int32; // platform layer, values 0/1 used

class CFileMgr {
public:
    static char ms_dirName[128];     // 0xBC124C
    static char ms_rootDirName[128]; // 0xBC11CC
    static OSFileDataArea fileDataArea; // 0xBC11C8
    // Dual-layer DVD state; not touched by any function in this
    // batch (declared so existing asm-label users can migrate).
    static int32 ms_dualLayer;  // 0xBC12CC (4 bytes, TERAMATI)
    static int32 ms_layerStart; // 0xBC12D0

    static void Initialise(); // 0x4D282C
    static void ChangeDir(const char* dir); // 0x4D28B0
    static void SetDir(const char* dir);    // 0x4D293C
    static void SetDirMyDocuments();        // 0x4D29BC
    static unsigned long long LoadFile(const char* name,
                                       uint8* buf, int32 size,
                                       const char* unused); // 0x4D2A80
    static unsigned long long OpenFile(const char* name,
                                       const char* mode); // 0x4D2B74
    static unsigned long long
    OpenFileForWriting(const char* name); // 0x4D2C4C
    static unsigned long long
    OpenFileForAppending(const char* name); // 0x4D2C58
    static int32 Read_old(unsigned long long file, char* buf,
                          int32 size); // 0x4D2C64
    static int32 ReadBytes(unsigned long long file, char* buf,
                           int32 size); // 0x4D2C8C
    static int32 Write(unsigned long long file, char* buf,
                       int32 size); // 0x4D2CB4
    static bool Seek(unsigned long long file, int32 offset,
                     int32 whence); // 0x4D2CDC
    static bool ReadLine(unsigned long long file, char* buf,
                         int32 size); // 0x4D2D48
    static int32 CloseFile(unsigned long long file); // 0x4D2F4C
    static int32 GetTotalSize(unsigned long long file); // 0x4D2F68
    static int32 Tell(unsigned long long file);         // 0x4D2F6C
    static void InitCdSystem();                         // 0x4D2F70
    static void InitCd();                               // 0x4D2F74
    static int32 GetErrorReadWrite(unsigned long long file); // 0x4D2F78
    static int32 GetCdError();                               // 0x4D2F80
    static const char* GetCdErrorString(int32 error);        // 0x4D2F88
    static int32 GetCdFile(const char* name, uint32& offset,
                           uint32& size);              // 0x4D2F90
    static int32 ReadCd(uint32 offset, char* buf,
                        uint32 size);                  // 0x4D2F98
    static int32 SyncCd();                             // 0x4D2FA0
};

VALIDATE_SIZE(CFileMgr, 0x1);
