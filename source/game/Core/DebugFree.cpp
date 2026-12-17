#include "DebugFree.h"

// DebugFree — reimplemented from the arm64 disassembly of
// the locked target build (SHA-256 12527bfd...c6af11),
// functions at 0x4CA08C, 0x4CA0A8 and 0x4CA0B0. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI. Quirks are kept
// as-is: the whole debug/exception facility is compiled out
// in this build, exactly like the CDebug text buffer.

// 0x4CA08C: bare ret. Nothing is installed or registered.
void SetupExceptionHandler() {
}

// 0x4CA0A8: mov x0, xzr; ret. Always nullptr (quirk: not
// the real return address, despite the name).
uint32* GetReturnAddress() {
    return nullptr;
}

// 0x4CA0B0: mov x0, xzr; ret. Always nullptr (quirk: not
// the real stack pointer, despite the name).
uint32* GetStackPointer() {
    return nullptr;
}
