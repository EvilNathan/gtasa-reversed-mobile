#pragma once

#include "../../core/Types.h"
#include "../HUD/LoadingScreen.h" // CLoadingScreen (canonical)

// RwTexDbRuntime free functions — original RWMBR/SDK/src/
// texdb/batexdb_runtime.cpp. Only the 5 still-unmapped ledger
// free functions of that TU (0x285128..0x2851DC) live here;
// its TextureListingContainer / TextureDatabaseEntry /
// TextureDatabaseRuntime / EntryIndex members already live in
// their own TUs and are not redefined. No struct is defined
// by these 5 functions, so there is no new layout/VALIDATE
// to pin (CLoadingScreen's VALIDATE_SIZE is in its canonical
// header); the only state is CheckForPump's function-local
// static uint32 lastPump at 0x89A9F8 (size 4, guard 8 bytes
// at 0x89AA00, TERAMATI via nm -S).
// Status: reversed, NOT yet verified on device (verified
// only by Farhan after a real-device test). Claims are
// TERAMATI (DWARF/disassembly/relocations) unless marked
// INFERENSI / BELUM TERBUKTI. Ledger addresses/sizes are for
// the locked target (libGTASA.so SHA-256 12527bfd...c6af11);
// the local samptest copy read for this batch hashes
// differently (ab39a4ce..., 1024 bytes smaller) but carries
// all 5 symbols at the ledger addresses with ledger sizes —
// coordinator to re-check against a pristine locked copy.
//
// Quirks preserved (TERAMATI):
// - StartTexdbThread/StopTexdbThread are bare `ret`: no
//   thread is started or stopped in this build.
// - IsLowSpecDevice unconditionally returns false and
//   GetMaxStorage unconditionally returns 0x2D00000
//   (45 MiB); neither probes the device.
// - CheckForPump's static lastPump is initialised from
//   OS_TimeMS() on first call (guard acquire/release), so
//   the first call itself never pumps (diff 0, barring a
//   >33 ms gap between the two OS_TimeMS() calls).
// - The throttle test is unsigned: now - lastPump < 0x22
//   (34 ms) returns; exactly 34 pumps, and the subtraction
//   wraps modulo 2^32 across the OS_TimeMS() rollover.
// - Branch priority: CLoadingScreen::m_bActive wins over
//   bLoadingScene (DisplayPCScreen vs Pump_SwapBuffers);
//   lastPump = now is stored even when neither flag is set
//   and nothing was pumped.
//
// Integration conflicts (coordinator, outside this worker's
// 3 files): OS_TimeMS is declared int32 in Core/MainFree.h
// and HUD/TelemetryFree.h but uint32 here (DWARF "unsigned
// int", ANDTiming.cpp:87; return type does not affect
// mangling). bLoadingScene is declared uint8 in
// Core/Game.cpp but bool here (DWARF bool, streaming.cpp:
// 191; same 1-byte storage). tests/collision_stubs.cpp
// weak-stubs CheckForPump/IsLowSpecDevice; the strong
// definitions in RwTexDbRuntime.cpp win.

// Externals used by CheckForPump (TERAMATI PLT/GOT).
uint32 OS_TimeMS();       // 0x321F68
void Pump_SwapBuffers();  // 0x4D926C
extern bool bLoadingScene asm("bLoadingScene"); // 0x972DE0

// --- batexdb_runtime.cpp free API (addresses TERAMATI) -----------
void StartTexdbThread();  // 0x285128, batexdb_runtime.cpp:41 (empty)
void StopTexdbThread();   // 0x28512C, batexdb_runtime.cpp:55 (empty)
bool IsLowSpecDevice();   // 0x285130, batexdb_runtime.cpp:73
int32 GetMaxStorage();    // 0x285138, batexdb_runtime.cpp:102
void CheckForPump();      // 0x285140, batexdb_runtime.cpp:138
