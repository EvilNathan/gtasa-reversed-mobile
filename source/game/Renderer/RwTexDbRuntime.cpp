#include "RwTexDbRuntime.h"

// RwTexDbRuntime bodies from the arm64 disassembly of
// batexdb_runtime.cpp (0x285128..0x2851DC). Reversed, NOT
// verified. Quirks are kept and marked; see the header.

// 0x285128. Bare ret: no thread is started (quirk).
void StartTexdbThread() {}

// 0x28512C. Bare ret: no thread is stopped (quirk).
void StopTexdbThread() {}

// 0x285130. mov w0, wzr: always false (quirk).
bool IsLowSpecDevice() { return false; }

// 0x285138. mov w0, #0x2D00000: fixed 45 MiB (quirk).
int32 GetMaxStorage() { return 0x2D00000; }

// 0x285140. Pump at most every 34 ms while loading: the
// static lastPump (0x89A9F8) is seeded with OS_TimeMS() on
// first call, the elapsed test is unsigned (wraps), the
// loading screen wins over the plain swap, and lastPump is
// updated even when neither flag pumped (quirks, kept).
void CheckForPump() {
    static uint32 lastPump = OS_TimeMS();
    uint32 now = OS_TimeMS();
    if (now - lastPump < 0x22)
        return;
    if (CLoadingScreen::m_bActive)
        CLoadingScreen::DisplayPCScreen();
    else if (bLoadingScene)
        Pump_SwapBuffers();
    lastPump = now;
}
