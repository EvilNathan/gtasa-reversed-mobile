#include "Es2BaFsys.h"

#include "../Core/CdStreamOsw.h" // OSFileError / OSFileDataArea /
                                 // OSFileAccessType (canonical)

#include <cstring>

// Es2BaFsys bodies, reversed from the arm64 disassembly of
// the locked target (0x27D348..0x27D63C). Status: reversed,
// NOT yet verified on device. See Es2BaFsys.h for quirks.
//
// PLT targets TERAMATI via .rela.plt GOT slots:
// OS_FileClose 0x31C04C, OS_FileRead 0x31C190,
// OS_FileWrite 0x31C548, OS_FileGetPosition 0x31C850,
// OS_FileSetPosition 0x31BF34, OS_FileOpen 0x31B7CC,
// strchr@LIBC. OS_File* return OSFileError (DWARF) except
// OS_FileGetPosition, which returns int.

OSFileError OS_FileOpen(OSFileDataArea area, void** file,
                        const char* filename,
                        OSFileAccessType access); // 0x31B7CC
OSFileError OS_FileClose(void* file);             // 0x31C04C
OSFileError OS_FileRead(void* file, void* buffer,
                        int32 size);              // 0x31C190
OSFileError OS_FileWrite(void* file, const void* buffer,
                         int32 size);             // 0x31C548
OSFileError OS_FileSetPosition(void* file,
                               int32 pos);        // 0x31BF34
int32 OS_FileGetPosition(void* file);             // 0x31C850

// File-static last OS error (0x89A834, 4 bytes, nm
// _ZL9lastError). Type OSFileError is INFERENSI from the
// assignments and the == OSFE_EndOfFile test in _rwES2feof.
static OSFileError lastError asm("_ZL9lastError");

// 0x27D5EC (es2bafsys.inl:7). File-static in the target;
// see the binding note in Es2BaFsys.h.
void* rwES2fopen(const char* name, const char* access) {
    void* file;
    OSFileAccessType mode = std::strchr(access, 'w')
                                ? OSFAT_Write
                                : OSFAT_Read;
    if (OS_FileOpen(OSFDA_Storage, &file, name, mode) !=
        OSFE_NoError)
        return nullptr;
    return file;
}

// 0x27D348 (es2bafsys.inl:34). 1 on error, 0 on success;
// lastError is not touched.
int32 _rwES2fclose(void* stream) {
    return OS_FileClose(stream) != OSFE_NoError;
}

// 0x27D364 (es2bafsys.inl:52). The byte count is the
// 32-bit-truncated product (mul w2, w19, w1); any error
// yields 0, success yields the full nmemb.
std::size_t _rwES2fread(void* ptr, std::size_t size,
                        std::size_t nmemb, void* stream) {
    lastError = OS_FileRead(
        stream, ptr,
        static_cast<int32>(static_cast<uint32>(nmemb) *
                           static_cast<uint32>(size)));
    return lastError == OSFE_NoError ? nmemb : 0;
}

// 0x27D3A8 (es2bafsys.inl:67). Same shape as fread but
// lastError is NOT updated (TERAMATI asymmetry).
std::size_t _rwES2fwrite(const void* ptr, std::size_t size,
                         std::size_t nmemb, void* stream) {
    OSFileError error = OS_FileWrite(
        stream, ptr,
        static_cast<int32>(static_cast<uint32>(nmemb) *
                           static_cast<uint32>(size)));
    return error == OSFE_NoError ? nmemb : 0;
}

// 0x27D3E0 (es2bafsys.inl:84). Byte-at-a-time; '\r' is
// dropped by retrying the same slot, '\n' is stored and
// ends the line, a read error ends the line with whatever
// was stored. n < 2 or zero stored bytes return nullptr
// (buffer left unterminated in both cases).
char* _rwES2fgets(char* s, int32 n, void* stream) {
    if (n < 2)
        return nullptr;
    int64 limit = n - 1;
    int64 i = 0;
    for (;;) {
        lastError = OS_FileRead(stream, s + i, 1);
        if (lastError != OSFE_NoError)
            break;
        if (s[i] == '\r')
            continue;
        if (s[i] == '\n') {
            // add w22, w22, #1: 32-bit increment in the
            // target; i < limit <= INT32_MAX here, so the
            // truncation is unobservable.
            ++i;
            break;
        }
        if (++i >= limit)
            break;
    }
    if (static_cast<int32>(i) < 1)
        return nullptr;
    s[i] = '\0';
    return s;
}

// 0x27D484 (es2bafsys.inl:113). No-op: returns 0 without
// writing anything or touching lastError.
int32 _rwES2fputs(const char*, void*) {
    return 0;
}

// 0x27D48C (es2bafsys.inl:121). Stream ignored; purely a
// test of the shared lastError.
int32 _rwES2feof(void*) {
    return lastError == OSFE_EndOfFile;
}

// 0x27D4A0 (es2bafsys.inl:129). Only whence == 1
// (SEEK_CUR) is relative; every other whence, including
// SEEK_END (2), seeks from position 0. The target position
// is 32-bit (add w1, w8, w19). -1 on error, 0 on success.
int32 _rwES2fseek(void* stream, long offset, int32 whence) {
    int32 base = whence == 1 ? OS_FileGetPosition(stream) : 0;
    lastError = OS_FileSetPosition(
        stream, static_cast<int32>(static_cast<uint32>(base) +
                                   static_cast<uint32>(offset)));
    return lastError != OSFE_NoError ? -1 : 0;
}

// 0x27D4FC (es2bafsys.inl:163). Tail call; DWARF return
// type is int, not long.
int32 _rwES2ftell(void* stream) {
    return OS_FileGetPosition(stream);
}

// 0x27D500 (es2bafsys.inl:170). No-op returning 0.
int32 _rwES2fflush(void*) {
    return 0;
}
