// CBulletTrace::Update body, reversed from the arm64
// disassembly of the locked target (see BulletTrace.h).
// Status: reversed, NOT verified on device. TERAMATI
// unless marked otherwise.
//
// Disasm 0x6E6700 (9 instructions): GOT load of
// CTimer::m_snTimeInMilliseconds (reloc at 0x84C030 ->
// _ZN6CTimer22m_snTimeInMillisecondsE, 0xBDC558), ldp
// w9,w10,[x0,#0x1c] (TimeCreated, LifeTime), sub/cmp/b.lo
// (unsigned), strb wzr,[x0,#0x18] on expiry, ret. No calls,
// no bIsUsed read (quirk), no other writes.

#include "BulletTrace.h"

#include "Timer.h" // CTimer::m_snTimeInMilliseconds (canonical)

// 0x6E6700.
void CBulletTrace::Update() {
    if (CTimer::m_snTimeInMilliseconds - TimeCreated >= LifeTime)
        bIsUsed = false;
}
