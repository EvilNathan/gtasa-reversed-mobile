#pragma once

#include "../../core/Types.h"

// CDebug — original Core/Debug.h (DWARF decl Debug.h:95,
// byte_size 0x04; members :98-104, methods :106-111;
// definitions Core/Debug.cpp) reimplemented from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting).
// All 4 ledger CDebug functions: DebugLog 0x3C0654 (weak,
// inline in the original header), DebugInitTextBuffer
// 0x4CA090, DebugAddText 0x4CA0A0, DebugDisplayTextBuffer
// 0x4CA0A4. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly/nm of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI): one public Int32 member (DWARF typedef
// Int32; int32 here) at 0x00, no vtable, no padding. Every
// method is static (no this formal in DWARF) and the debug
// text system is compiled out in this build: AddText and
// DisplayTextBuffer are a bare ret, DebugLog only spills
// the variadic argument registers to its stack frame and
// returns, and InitTextBuffer does nothing but zero
// ms_nCurrentTextLine (strh wzr) — it does not clear
// ms_aTextBuffer (quirk kept; the buffer has no storage in
// the locked build at all, see below).

class CDebug {
public:
    int32 NumMessagesInReleaseMode; // 0x00 (Debug.h:98)

    // Statics; addresses are libGTASA+offset in the locked build.
    static bool m_bUseZTestOnDebugStuff; // 0xBC0FAA (Debug.h:99)
    // Declared in DWARF (Debug.h:103) but no storage in the
    // locked build (unused, optimised out; absent from nm);
    // declared only, not defined in Debug.cpp.
    static char ms_aTextBuffer[15][80];
    static int16 ms_nCurrentTextLine; // 0xBC0FA8 (Debug.h:104)

    // 0x4CA090 (Debug.cpp:158): ms_nCurrentTextLine = 0 only.
    static void DebugInitTextBuffer();
    // 0x4CA0A0 (Debug.cpp:174): bare ret, argument ignored.
    static void DebugAddText(const char* text);
    // 0x4CA0A4 (Debug.cpp:271): bare ret.
    static void DebugDisplayTextBuffer();

    // 0x3C0654 (Debug.h:111): weak symbol, i.e. defined
    // inline in the original header (TERAMATI, nm W). The
    // body spills the variadic registers (x1-x7, q0-q7) to
    // a 0xC0 stack frame and returns without reading them;
    // an empty variadic body is the same observable
    // behaviour. Format string and arguments are ignored,
    // nothing is printed or stored.
    static void DebugLog(const char* format, ...) {
        (void)format;
    }
};

VALIDATE_SIZE(CDebug, 0x04);
VALIDATE_OFFSET(CDebug, NumMessagesInReleaseMode, 0x00);
