#include "ImplShaderCache.h"

#include "../Core/FileMgr.h" // canonical CFileMgr (reversed)

#include <cstdio>

// ImplShaderCache.cpp — see ImplShaderCache.h. Every body
// below is TERAMATI from the arm64 disassembly at the
// address in its comment; parameter/local names are DWARF
// TERAMATI.

// TU globals, all .bss (zero-initialised).
uint32 regShaders[1200]; // :24, 0x8919D8
bool dirtyCache;         // :25, 0x892C98
int32 curNumShaders;     // :26, 0x892C9C

// 0x2547F8 (:30). Loads "scache.txt" (string 0x7109E0,
// mode "r" 0x745FD1) line by line into a 256-byte buffer,
// parsing each line as hex ("%x" 0x759EB8) and registering
// it; the insert scan is inlined in the original and is
// exactly InternalRegisterShader below. Quirks: the
// registry/count are not reset first (append semantics);
// flag is re-zeroed per line and the sscanf result ignored,
// so a bad line registers 0, which the scan always rejects
// as the empty marker; dirtyCache ends cleared after
// CloseFile, but is untouched if the open fails (early
// return, no close either).
void InitShaderCache() {
    unsigned long long shaderFile =
        CFileMgr::OpenFile("scache.txt", "r");
    if (!shaderFile)
        return;
    char buffer[256];
    if (CFileMgr::ReadLine(shaderFile, buffer, 256)) {
        do {
            uint32 flag = 0;
            std::sscanf(buffer, "%x", &flag);
            InternalRegisterShader(flag);
        } while (CFileMgr::ReadLine(shaderFile, buffer, 256));
    }
    CFileMgr::CloseFile(shaderFile);
    dirtyCache = false;
}

// 0x254928 (:58). Linear scan of all 1200 slots (loop bound
// cmp #0x4AF / b.ls in the original): stop at a duplicate
// (no-op) or at the first empty slot, which takes the new
// flag, marks the cache dirty and bumps the count. A full
// registry silently drops the flag; flag 0 always matches
// the first empty slot as a "duplicate" and never inserts.
void InternalRegisterShader(uint32 flags) {
    for (uint32 i = 0; i < 1200; i++) {
        if (regShaders[i] == flags)
            return;
        if (regShaders[i] == 0) {
            regShaders[i] = flags;
            dirtyCache = true;
            curNumShaders++;
            return;
        }
    }
}

// 0x254980 (:74). Empty in the original (single ret):
// the public entry point registers nothing (quirk).
void RegisterShader(uint32) {}

// 0x254984 (:96)
uint32* GetRegisteredShaders() { return regShaders; }

// 0x254990 (:100)
int32 GetRegisteredShaderCount() { return curNumShaders; }

// 0x2549A0 (:104). qsort comparator: wrapping unsigned
// subtraction of the two flag words, cast to int (quirk:
// not a total order across the 2^31 boundary).
int32 ShaderSort(const void* A, const void* B) {
    return static_cast<int32>(*static_cast<const uint32*>(A) -
                              *static_cast<const uint32*>(B));
}

// 0x2549B0 (:108). Empty in the original (single ret):
// the cache is never written back (quirk).
void UpdateShaderCache() {}
