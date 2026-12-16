// CData — see Data.h. Reimplemented from the arm64
// disassembly (0x66D210-0x66D2A8) of the locked
// libGTASA.so. Status: reversed, NOT device-verified.
//
// Externals (TERAMATI via PLT/GOT relocations):
// operator new[] (_Znam), operator delete[] (_ZdaPv) and
// CFileMgr::Read_old (0x4D2C64, reversed in FileMgr.cpp)
// via its canonical header, exact mangling from the class
// declaration.
//
// Quirks retained (TERAMATI):
// - Load: Count = size >> 1 (logical shift, stored as
//   Int32) is stored BEFORE the allocation, and any
//   previous pBuffer is overwritten without being freed
//   (leak). The allocation is size & ~1 bytes
//   (new GxtChar[Count]) but Read_old is asked for the
//   full size bytes, so an odd size overruns the buffer
//   by 1 byte; pBuffer is stored before the read. The
//   size reaches Read_old as a plain int32 (size > 2 GiB
//   goes negative). The flag argument and the Read_old
//   return value are ignored, *offset advances by the
//   full size (uint32 wrap; a null offset faults only
//   after the read), and the function always returns 1.
// - Unload: pBuffer is nulled only on the non-null path
//   (already-null stays null); Count is always cleared.

#include "Data.h"

#include "FileMgr.h"

// 0x66D210
uint8 CData_Load(CData* self, uint32 size,
                 unsigned long long file, uint32* offset,
                 uint8 /*flag*/) {
    self->Count = static_cast<int32>(size >> 1);
    self->pBuffer = new uint16[self->Count];
    CFileMgr::Read_old(file,
                       reinterpret_cast<char*>(self->pBuffer),
                       static_cast<int32>(size));
    *offset += size;
    return 1;
}

// 0x66D278
void CData_Unload(CData* self) {
    if (self->pBuffer) {
        delete[] self->pBuffer;
        self->pBuffer = nullptr;
    }
    self->Count = 0;
}
