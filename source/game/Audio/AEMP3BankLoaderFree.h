#pragma once

#include "AEMP3BankLoader.h" // canonical CAEMP3BankLoader /
                             // LoadTask / ZIPFile layout +
                             // VALIDATEs + TU globals

// AEMP3BankLoaderFree — the 4 free functions of the
// original Audio/AEMP3BankLoader.cpp not yet reversed
// (ledger source_file_dwarf='Audio/AEMP3BankLoader.cpp',
// class='', status != reversed; the _GLOBAL__sub_I entry
// is Library/CRT and excluded), reimplemented in
// AEMP3BankLoaderFree.cpp from the arm64 disassembly at
// the ledger addresses of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11; see report for
// the hash of the copy actually read). Status: reversed,
// NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly/relocations) unless marked INFERENSI
// / BELUM TERBUKTI. Return types are DWARF/mangling;
// parameter names are INFERENSI from use (no
// formal-parameter DIEs survive).
//
// Integration notes (do not edit those files from here):
// - AEMP3BankLoader.cpp already declares AddLoaderTask /
//   BankLoadingThread as externals and inlines HasLoadTask
//   into LoadRequest (DWARF inlined_subroutine at
//   LoadRequest, call line 460); the definitions below
//   satisfy those declarations, mangling-identical.
// - WaveHeader's layout-true definition lives in
//   AEWaveDecoder.h (size 0x2C, VALIDATEs there), but that
//   header cannot be included together with
//   AEMP3BankLoader.h (AEStreamingChannel.h redefines
//   OALBase/OALSource/OALBuffer). The empty body below
//   needs no members, so WaveHeader stays forward-declared
//   here; dedupe the OAL stand-ins to include both.
// - SkipBankLoader (DWARF AEMP3BankLoader.cpp:266, int,
//   0x85DCE8, .data initial value 1 TERAMATI) is defined
//   in AEMP3BankLoaderFree.cpp; Core/GameStateFree.cpp
//   already references it as an extern.

// Forward declaration only (see note above).
struct WaveHeader;

// Primary template declared so the explicit
// specialization below is well-formed; only the
// WaveHeader instantiation exists in this TU. Other
// instantiations live in their own TUs (e.g.
// SwapEndianness<tTrackLookup> 0x3395E8) and are not
// declared/defined here.
template <typename T>
void SwapEndianness(T* value);

// 0x337648, size 4. Body is a bare `ret` (TERAMATI):
// little-endian no-op, the header bytes are untouched,
// null included.
template <>
void SwapEndianness<WaveHeader>(WaveHeader* header);

// 0x33764C, size 220, decl AEMP3BankLoader.cpp:239,
// return void (DWARF: no type). Under loaderMutex,
// appends task to loaderTasks (OSArray growth
// 4*(n+1)/3+3, TERAMATI), releases the mutex, then
// tail-calls OS_SemaphorePost(loaderSemaphore).
void AddLoaderTask(LoadTask* task);

// 0x337728, size 176, decl AEMP3BankLoader.cpp:247,
// return bool (DWARF). Under loaderMutex, true iff a
// queued task has fromZIP == zip and bankId == bank and
// (soundId == -1 or soundId == sound). Quirk: the fourth
// argument (slot, INFERENSI) is never read, so a task
// queued for another slot still counts (TERAMATI).
bool HasLoadTask(ZIPFile* zip, int bank, int sound,
                 int slot);

// TU global (DWARF AEMP3BankLoader.cpp:266), defined in
// the .cpp with its .data initial value.
extern int SkipBankLoader; // 0x85DCE8

// 0x3377D8, size 460, decl AEMP3BankLoader.cpp:267,
// return unsigned int (DWARF), always 0. Loader thread
// body; arg is the CAEMP3BankLoader* (INFERENSI from the
// ctor's OS_ThreadLaunch and the +0x29 bankIsLoading
// store, TERAMATI offset). Loop, in order:
// - killLoaderThread set: return 0 (checked before the
//   first wait, after each 10 s sleep, after each
//   semaphore wait, and after each finished task).
// - while SkipBankLoader == 2: OS_ThreadSleep(10000),
//   re-checking killLoaderThread after each sleep.
// - OS_SemaphoreWait(loaderSemaphore) (result ignored),
//   then take loaderTasks[0] under loaderMutex with no
//   emptiness check (quirk: a spurious post dereferences
//   dataPtr[0] unchecked).
// - bankIsLoading = true, task->Load(),
//   bankIsLoading = false (both outside the mutex).
// - under loaderMutex: remove loaderTasks[0]
//   (memmove + numEntries--, whatever is first by then)
//   and append the task to finishedTasks.
// - if SkipBankLoader == 1, set it to 2 (so with the
//   .data initial value 1, exactly one task runs before
//   the sleep loop until something external resets it;
//   who resets it is BELUM TERBUKTI here).
uint32 BankLoadingThread(void* arg);
