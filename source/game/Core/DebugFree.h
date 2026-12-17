#pragma once

#include "Debug.h" // canonical CDebug (reused, not redefined)

// DebugFree — the 3 free functions of the original
// Core/Debug.cpp not yet reversed (ledger
// source_file_dwarf='Core/Debug.cpp', status != reversed;
// the 3 CDebug methods are already in Debug.h/.cpp),
// reimplemented in DebugFree.cpp from the arm64 disassembly
// of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// No new struct/layout here, so no new VALIDATE_SIZE/OFFSET;
// CDebug's layout is already pinned in Debug.h. All three
// bodies are compiled-out stubs in this build (TERAMATI):
// no calls, no globals read or written.

// 0x4CA08C, size 4. DWARF decl Debug.cpp:148, no return type
// (void), no parameters (TERAMATI). Body is a bare `ret`:
// no exception/signal handler is installed. Quirk kept.
void SetupExceptionHandler();

// 0x4CA0A8, size 8. DWARF decl Debug.cpp:1524, return type
// uint32* (TERAMATI), no parameters. Body is
// `mov x0, xzr; ret` — always nullptr, never the caller's
// actual return address. Quirk kept.
uint32* GetReturnAddress();

// 0x4CA0B0, size 8. DWARF decl Debug.cpp:1528, return type
// uint32* (TERAMATI), no parameters. Body is
// `mov x0, xzr; ret` — always nullptr, never the actual
// stack pointer. Quirk kept.
uint32* GetStackPointer();
