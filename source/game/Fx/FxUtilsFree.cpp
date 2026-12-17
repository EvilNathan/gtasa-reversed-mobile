#include "FxUtilsFree.h"

#include "../Core/FileMgr.h" // CFileMgr (canonical, reversed)

// FxUtilsFree — see FxUtilsFree.h. Reimplemented from the
// arm64 disassembly at 0x440728..0x440748 of the locked
// target. Status: reversed, NOT yet verified.

unsigned long long OpenFile(const char* name, const char* mode) {
    return CFileMgr::OpenFile(name, mode);
}

uint8 ReadLine(unsigned long long file, char* buf, int32 size) {
    // Original masks the callee result to bit 0 before
    // returning it as bool8 (and w0, w0, #0x1).
    return static_cast<uint8>(CFileMgr::ReadLine(file, buf, size) & 1);
}

int32 CloseFile(unsigned long long file) {
    return CFileMgr::CloseFile(file);
}
