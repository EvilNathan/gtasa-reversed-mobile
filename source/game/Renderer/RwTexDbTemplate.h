#pragma once

#include "../../core/Types.h"
#include "RQES2ShaderFree.h"       // RQCompiledShader (canonical)
#include "TextureDatabaseRuntime.h" // TDBArray<T> (canonical)

// RwTexDbTemplate — the 2 remaining unmapped ledger rows whose
// source_file_dwarf is exactly RWMBR/SDK/src/texdb/batexdb.h
// (7 rows: 5 reversed, these 2 unmapped; TERAMATI, ledger
// filter). Reimplemented in RwTexDbTemplate.cpp from the
// arm64 disassembly. Status: reversed, NOT yet verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI (DWARF/disassembly/relocations) unless
// marked INFERENSI / BELUM TERBUKTI. Ledger addresses/sizes
// are for the locked target (libGTASA.so SHA-256
// 12527bfd...c6af11); the local samptest copy read for this
// batch hashes differently (ab39a4ce..., 1024 bytes smaller,
// as in the RwTexDb batch) but carries both symbols at the
// ledger addresses with ledger sizes — coordinator to
// re-check against a pristine locked copy.
//
//   TDBArray<RQCompiledShader>::~TDBArray()  0x263144, 52 B, weak
//   textureCompare(const void*, const void*) 0x286338, 40 B
//
// DWARF (TERAMATI): ~TDBArray is declared at batexdb.h:101
// and this instantiation is emitted in the RQES2Shader.cpp
// CU (the pixelShaders/vertexShaders TU); only the D2
// symbol exists, no D1. textureCompare is declared at
// batexdb_runtime.cpp:812 (return int) with its body on
// line 813 inlining TDBArray<uint32>::operator[](uint32)
// (batexdb.h:244-245) twice; the ledger nevertheless files
// it under batexdb.h, kept as-is. Its file-static
// staticOffsets (TDBArray<uint32>*, batexdb_runtime.cpp:811,
// linkage _ZL13staticOffsets) has no DWARF location and no
// symbol in the target, and no caller/GOT/data reference to
// textureCompare was found (TERAMATI scan): it is dead code
// in this build, the compiler folded the never-assigned
// staticOffsets to null, and the body literally loads
// dataPtr from address 0x8 (orr w8, wzr, #8; ldr x8, [x8]),
// so calling it as shipped would fault (quirk kept in
// spirit: see below).
//
// Layout (TERAMATI, DWARF + disassembly + canonical
// headers): TDBArray<T> is 0x10 bytes — numAlloced +0x00,
// numEntries +0x04, dataPtr +0x08; RQCompiledShader is
// 0x08 (hash +0x00, shader +0x04, RQES2ShaderFree.h).
//
// Behaviour (TERAMATI, disassembly):
// - ~TDBArray<RQCompiledShader> is exactly Dealloc():
//   numEntries = 0 first, free(dataPtr) + dataPtr = nullptr
//   only when dataPtr is non-null, then numAlloced = 0
//   (zeroed even when dataPtr was null). Elements are not
//   destructed (trivial type; free only).
// - textureCompare reads a uint32 index from each argument
//   (zero-extended, no null/bounds check) and returns
//   (*staticOffsets)[ia] >= (*staticOffsets)[ib] ? 1 : -1
//   with an UNSIGNED comparison (cmp + cneg hs): it never
//   returns 0, equal values return 1, so it is not a valid
//   qsort comparator for equal keys (quirk kept).
//
// Fix batch5 (TERAMATI disasm ab39a4ce): the earlier extern
// deviation (assignable staticOffsets for host testability)
// made the reversed body diverge from the shipped original,
// which has no staticOffsets symbol and folds it to null.
// staticOffsets is now file-static const null in
// RwTexDbTemplate.cpp, so the reversed body folds the same
// way and faults loading dataPtr from 0x8 exactly as shipped;
// the comparator return values are dead code in both. The
// fault equivalence is A/B-tested on device
// (test_batch5_renderware.cpp); host tests no longer exercise
// the comparator logic. Parameter names are INFERENSI (DWARF
// has no parameter DIEs for textureCompare).

// 0x286338, batexdb_runtime.cpp:812-813. See header notes:
// unsigned >= ? 1 : -1, never 0, indices unchecked.
int32 textureCompare(const void* a, const void* b);

// 0x263144, batexdb.h:101. Explicitly instantiated in
// RwTexDbTemplate.cpp (weak D2, as in the target).
extern template TDBArray<RQCompiledShader>::~TDBArray();

VALIDATE_SIZE(TDBArray<RQCompiledShader>, 0x10);
VALIDATE_OFFSET(TDBArray<RQCompiledShader>, numAlloced, 0x0);
VALIDATE_OFFSET(TDBArray<RQCompiledShader>, numEntries, 0x4);
VALIDATE_OFFSET(TDBArray<RQCompiledShader>, dataPtr, 0x8);
VALIDATE_SIZE(TDBArray<uint32>, 0x10);
VALIDATE_OFFSET(TDBArray<uint32>, dataPtr, 0x8);
