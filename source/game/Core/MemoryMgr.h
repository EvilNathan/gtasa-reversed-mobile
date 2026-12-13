#pragma once

// CMemoryMgr — original in RwStuff/MemoryMgr.cpp, not yet reversed.
// Single declaration shared by every header that needs it (was
// duplicated in AnimBlendSequence.h and ColModel.h, which made
// those headers impossible to include in one TU). Addresses
// TERAMATI via PLT/GOT in the locked target:
//   Malloc            _ZN10CMemoryMgr6MallocEm          @ 0x6F7A68
//   Free              _ZN10CMemoryMgr4FreeEPv           @ 0x6F7A64
//   MallocAlign       _ZN10CMemoryMgr11MallocAlignEmm   @ 0x6F7C50
//   FreeAlign         _ZN10CMemoryMgr9FreeAlignEPv      @ 0x6F7C88
//   MoveMemory        _ZN10CMemoryMgr10MoveMemoryEPv    @ 0x6F7C90
//   LockScratchPad    _ZN10CMemoryMgr14LockScratchPadEv @ 0x6F7C48
//   ReleaseScratchPad _ZN10CMemoryMgr17ReleaseScratchPadEv @ 0x6F7C4C
//   InitScratchPad    _ZN10CMemoryMgr14InitScratchPadEv    @ 0x6F7A74
class CMemoryMgr {
public:
    static void* Malloc(unsigned long size);
    static void Free(void* ptr);
    static void* MallocAlign(unsigned long size, unsigned long align);
    static void FreeAlign(void* ptr);
    static void* MoveMemory(void* ptr);
    static void LockScratchPad();
    static void ReleaseScratchPad();
    static void InitScratchPad();
};
