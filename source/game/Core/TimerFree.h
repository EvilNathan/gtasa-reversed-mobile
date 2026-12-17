#pragma once

#include "Skeleton.h" // RsTimer (canonical decl, 0x5D4830)
#include "Timer.h"    // CTimer/TimerDefinition layout + VALIDATEs,
                      // OS_TimeAccurate, GetOSWPerformanceTime decl

// TimerFree — the 3 free functions of the original
// Core/Timer.cpp not yet reversed (ledger
// source_file_dwarf='Core/Timer.cpp', class='', scope=game,
// status != reversed; the 13 CTimer methods are already
// reversed in Timer.cpp), reimplemented in TimerFree.cpp from
// the arm64 disassembly of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims
// are TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. No
// parameters, so no parameter names to infer; return types
// are DWARF. No struct layout is touched here beyond the
// canonical Timer.h one (TimerDefinition size 0x10,
// timerFunction +0x0, cyclesPerMillisecond +0x8, pinned by
// VALIDATE_SIZE/VALIDATE_OFFSET there).
//
// Integration note (do not edit that file from here):
// Timer.cpp already carries a definition of
// GetOSWPerformanceTime (it installs it into
// timerDef.timerFunction in CTimer::Initialise), identical
// in behaviour to the one below. The coordinator must drop
// one of the two definitions when integrating, or the link
// sees a duplicate _Z21GetOSWPerformanceTimev. The ledger
// row was still unmapped, so the standalone body is given
// here to close the 3/3.

// 0x50432C, size 36, decl Timer.cpp:132, return uint64
// (DWARF). (uint64)(OS_TimeAccurate() * 1000000.0): the
// constant is the double 1e6 at .rodata 0x736D20 and the
// conversion is fcvtzu (TERAMATI), so negative/NaN results
// become 0 and overflow saturates at UINT64_MAX instead of
// trapping. OS_TimeAccurate is 0x31FA84 via PLT 0x2208D0 /
// GOT 0x841518 (TERAMATI relocations), returning seconds as
// double (DWARF). Declared in Timer.h; defined in
// TimerFree.cpp (see integration note above).
// uint64 GetOSWPerformanceTime(); // in Timer.h

// 0x504350, size 24, decl Timer.cpp:142, return uint64
// (DWARF). Quirk TERAMATI: the body is just RsTimer()
// (0x5D4830, return RwUInt32 per DWARF, via PLT 0x228390 /
// GOT 0x845278) followed by `mov w0, w0`, so the 32-bit
// millisecond count is zero-extended into the uint64 return
// and wraps every ~49.7 days; no scaling is applied despite
// the name pairing with GetOSWPerformanceTime.
uint64 GetMillisecondTime();

// 0x504368, size 4, decl Timer.cpp:147, return void (DWARF:
// no type). Bare `ret` in this build (TERAMATI): the
// performance-counter setup is compiled out on this
// platform, callers still call it.
void SetupPerformanceCounters();
