#include "Debug.h"

// CDebug statics with storage in the locked build (TERAMATI,
// nm: both in .bss, so zero-initialised). ms_aTextBuffer is
// declared in Debug.h only — it has no storage in the
// original, so it is deliberately not defined here.
int16 CDebug::ms_nCurrentTextLine;      // 0xBC0FA8
bool CDebug::m_bUseZTestOnDebugStuff;   // 0xBC0FAA

// 0x4CA090: adrp/ldr GOT -> &ms_nCurrentTextLine (reloc
// 0x84B768 GLOB_DAT, TERAMATI), strh wzr, ret. Quirk kept:
// only the line counter is reset; the text buffer (no
// storage in this build) and m_bUseZTestOnDebugStuff are
// untouched.
void CDebug::DebugInitTextBuffer() {
    ms_nCurrentTextLine = 0;
}

// 0x4CA0A0: bare ret. The text argument is ignored and
// ms_nCurrentTextLine does not advance.
void CDebug::DebugAddText(const char* text) {
    (void)text;
}

// 0x4CA0A4: bare ret. Nothing is drawn.
void CDebug::DebugDisplayTextBuffer() {
}

// DebugLog (0x3C0654, weak) is defined inline in Debug.h,
// matching its vague-linkage symbol in the original.

// CDebug::DebugLog (0x3C0654, weak/inline in the original header):
// every caller inlined the empty variadic body, so no symbol was
// emitted. Explicit out-of-line entry with the exact ledger
// symbol; observable behaviour is the same empty body (format and
// arguments ignored, nothing printed or stored).
extern "C" void CDebugDebugLogEntry(const char* format, ...)
    asm("_ZN6CDebug8DebugLogEPKcz");
extern "C" void CDebugDebugLogEntry(const char* format, ...) {
    (void)format;
}
