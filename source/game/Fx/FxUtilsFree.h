#pragma once

#include "../../core/Types.h" // canonical: int32/uint8, VALIDATE_*

// FxUtilsFree — the 3 free functions of the original
// Effects/fxUtils.cpp (ledger source_file_dwarf=
// 'Effects/fxUtils.cpp', status unmapped before this batch;
// the FxPrtMult_c methods of the same TU are already reversed
// in FxPrtMult.h/.cpp), reimplemented in FxUtilsFree.cpp from
// the arm64 disassembly of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device.
// Claims are TERAMATI (DWARF/disassembly/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// All three are thin wrappers over the already-reversed
// CFileMgr (Core/FileMgr.h): each body is a single tail
// branch (OpenFile/CloseFile) or call (ReadLine) through the
// PLT to the CFileMgr namesake, arguments passed through
// untouched in x0..x2 (TERAMATI; PLT GOT slots 0x847C48 /
// 0x848320 / 0x848CB0 resolve to _ZN8CFileMgr8OpenFileEPKcS1_
// @0x4D2B74, _ZN8CFileMgr8ReadLineEyPci @0x4D2D48,
// _ZN8CFileMgr9CloseFileEy @0x4D2F4C). No globals, no layout
// of their own, so no VALIDATE_* applies here; CFileMgr's
// own layout is pinned in FileMgr.h (VALIDATE_SIZE 0x1).
//
// Return types are DWARF (fxUtils.cpp decl lines 762/779/
// 798): u_native (unsigned long long on this target, NOT
// uint64_t which mangles as unsigned long on LP64), bool8
// (spelled uint8, per repo convention), int32. Parameter
// names are INFERENSI from the CFileMgr signatures they
// forward to; DWARF carries no formal-parameter names here.
//
// CONFLICTS / DEDUPE for the coordinator (do not include
// together): Fx/FxManager.cpp, Fx/FxEmitter.cpp,
// Fx/FxSystemBP.cpp, Fx/FxInfoManager.cpp, Fx/FxPrimBP.cpp
// and Fx/FxInterpInfo{32,255,U255,Float}.cpp declare
// OpenFile/ReadLine/CloseFile TU-locally with asm labels
// (same signatures, ReadLine as uint8); replace those with
// an include of this header at integration.

// 0x440728, size 4, decl fxUtils.cpp:762. Tail branch to
// CFileMgr::OpenFile(name, mode); the u_native handle (0 =
// failure) is returned untouched (TERAMATI).
unsigned long long OpenFile(const char* name, const char* mode);

// 0x44072C, size 24, decl fxUtils.cpp:779. Calls
// CFileMgr::ReadLine(file, buf, size) and returns its result
// masked to bit 0 (`and w0, w0, #0x1`, TERAMATI quirk): the
// bool8 result is exactly 0 or 1 even if the callee's w0
// held other bits. Buffer contents are the callee's.
uint8 ReadLine(unsigned long long file, char* buf, int32 size);

// 0x440744, size 4, decl fxUtils.cpp:798. Tail branch to
// CFileMgr::CloseFile(file); its int32 result (nonzero on
// error, per FileMgr.h) is returned untouched (TERAMATI).
int32 CloseFile(unsigned long long file);
