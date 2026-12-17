// RwFileSystem — RWMBR/SDK/src/plcore/bafsys.cpp, see
// RwFileSystem.h for layout, slots and quirks. Status:
// reversed, NOT verified on device.
#include "RwFileSystem.h"

#include <cstdint>

// 0x27D334 (bafsys.cpp:97). Bare RwEngineInstance + 0x178
// (add x0, x8, #0x178); no null check, so a null instance
// yields 0x178 — uintptr arithmetic keeps that exact
// instead of relying on null pointer arithmetic.
RwFileFunctions* RwOsGetFileInterface() {
    return reinterpret_cast<RwFileFunctions*>(
        reinterpret_cast<std::uintptr_t>(RwEngineInstance) +
        0x178);
}

// 0x27D59C (bafsys.cpp:105), file-static exactly as in the
// original (_ZL8rwfexistPKc). Goes through the currently
// installed slots, not the ES2 functions directly: fopen
// with mode "rb" (0x73E378), fclose only on a non-null
// handle with its return ignored, and RwEngineInstance is
// re-read for the fclose slot (the target reloads *x20,
// the GOT slot address it keeps in x20). DWARF locals:
// void* handle, RwBool fileExists.
static RwBool rwfexist(const RwChar* name) {
    void* handle = RwOsGetFileInterface()->rwfopen(name, "rb");
    RwBool fileExists = handle != nullptr;
    if (handle)
        RwOsGetFileInterface()->rwfclose(handle);
    return fileExists;
}

// 0x27D508 (bafsys.cpp:343). Fills all 11 fileFuncs slots
// (RwGlobals +0x178..+0x1C8) and returns 1 unconditionally;
// no null check on RwEngineInstance. Slot targets TERAMATI
// via GOT relocations, rwfexist/rwES2fopen via direct
// adrp/add (0x27D59C / 0x27D5EC). The target's store order
// is interleaved (q0/stp pairs); unobservable, so slot
// order here.
RwBool _rwFileSystemOpen() {
    RwFileFunctions* fileFuncs = RwOsGetFileInterface();
    fileFuncs->rwfexist = &rwfexist;
    fileFuncs->rwfopen = &rwES2fopen;
    fileFuncs->rwfclose = &_rwES2fclose;
    fileFuncs->rwfread = &_rwES2fread;
    fileFuncs->rwfwrite = &_rwES2fwrite;
    fileFuncs->rwfgets = &_rwES2fgets;
    fileFuncs->rwfputs = &_rwES2fputs;
    fileFuncs->rwfeof = &_rwES2feof;
    fileFuncs->rwfseek = &_rwES2fseek;
    fileFuncs->rwfflush = &_rwES2fflush;
    fileFuncs->rwftell = &_rwES2ftell;
    return 1;
}

// 0x27D63C (bafsys.cpp:373). Bare ret (4 bytes): the slots
// stay installed.
void _rwFileSystemClose() {}
