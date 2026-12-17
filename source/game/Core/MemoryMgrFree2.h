#pragma once

#include "MemoryMgr.h" // canonical CMemoryMgr (same original TU)

// MemoryMgrFree2 — the two free functions left out of the
// CMemoryMgr batch (see MemoryMgr.h note): original
// RwStuff/MemoryMgr.cpp:874/:887 (DWARF decl lines), reimplemented
// from the arm64 disassembly at 0x6F7F3C/0x6F7F7C of the locked
// target (libGTASA.so SHA-256 12527bfd...c6af11, verified on the
// merged_jni_libs arm64 copy before starting). Status: reversed,
// NOT yet verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Parameter names INFERENSI.
//
// Quirks preserved (TERAMATI): both are plain libc wrappers with
// no CMemoryMgr tracking and no null checks. mallocAlignPC adds
// size+align in 32 bits, sign-extends the sum for malloc (a
// negative sum becomes a huge size_t), aligns up as
// (p + align) & -align with align sign-extended, and stores the
// malloc base at result-8 unchecked (malloc failure faults on
// that store; align 0 stores p at p-8 and returns p).
// freeAlignPC frees *(ptr-8) unchecked (nullptr faults).

void* mallocAlignPC(int size, int align); // 0x6F7F3C
void freeAlignPC(void* ptr);              // 0x6F7F7C
