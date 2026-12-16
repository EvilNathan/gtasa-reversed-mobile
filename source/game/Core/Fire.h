#pragma once

#include "FireManager.h"

// CFire methods — original in Core/Fire.cpp, declared in
// Core/Fire.h:40 (DWARF). All 8 ledger rows for CFire
// (0x4D2FA8..0x4D48E0, incl. C1/C2 and D1/D2 aliases) are
// reimplemented in Fire.cpp from the arm64 disassembly +
// DWARF of the locked target build (libGTASA.so SHA-256
// 12527bfd...). Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICT / integration note: FireManager.h already defines
// the CFire layout (size 0x38, same DWARF) without method
// declarations, because CFireManager embeds CFire[60]. That
// layout is reused here unchanged (no second definition, the
// two headers can be included together). A class cannot be
// reopened, so the methods are declared as asm-label free
// functions taking CFire* first; the emitted symbols are the
// exact original mangled names. When integrating, move these
// declarations into CFire in FireManager.h, drop the asm
// labels, and delete this shim. No vtable (TERAMATI).

struct RwV3d;
struct RwMatrixTag;

// Layout pinned again from this header (same values as
// FireManager.h; duplicate static_asserts are harmless).
VALIDATE_SIZE(CFire, 0x38);
VALIDATE_OFFSET(CFire, m_nFlags, 0x00);
VALIDATE_OFFSET(CFire, ScriptReferenceIndex, 0x02);
VALIDATE_OFFSET(CFire, m_vLocation, 0x04);
VALIDATE_OFFSET(CFire, m_pEntityOnFire, 0x10);
VALIDATE_OFFSET(CFire, m_pEntityStartedFire, 0x18);
VALIDATE_OFFSET(CFire, m_nTimeToBurn, 0x20);
VALIDATE_OFFSET(CFire, m_Strength, 0x24);
VALIDATE_OFFSET(CFire, m_nNumGenerationsAllowed, 0x28);
VALIDATE_OFFSET(CFire, m_RemovalDist, 0x29);
VALIDATE_OFFSET(CFire, m_fxSysPtr, 0x30);

extern "C" {
// 0x4D2FA8 (C1/C2). Identical body to Initialise (TERAMATI):
// flags = (old & 0xE0) | 0x14, so the top 3 flag bits and
// the pad bytes at 0x01/0x2A..0x2F survive.
void CFire_Ctor(CFire* fire) __asm__("_ZN5CFireC2Ev");
void CFire_CtorComplete(CFire* fire) __asm__("_ZN5CFireC1Ev");
// 0x4D3028 (D1/D2), empty (single ret).
void CFire_Dtor(CFire* fire) __asm__("_ZN5CFireD2Ev");
void CFire_DtorComplete(CFire* fire) __asm__("_ZN5CFireD1Ev");
// 0x4D2FE8.
void CFire_Initialise(CFire* fire)
    __asm__("_ZN5CFire10InitialiseEv");
// 0x4D31FC. No-op when inactive; mask 0xE6 keeps the script
// flag, sets first-generation, clears active/noise/extinguish.
void CFire_Extinguish(CFire* fire)
    __asm__("_ZN5CFire10ExtinguishEv");
// 0x4D3AD4.
void CFire_ProcessFire(CFire* fire)
    __asm__("_ZN5CFire11ProcessFireEv");
// 0x4D4840. Kills any existing fx, creates "fire_large"
// (strength > 2) / "fire_med" (> 1) / "fire", plays it.
void CFire_CreateFxSysForStrength(CFire* fire, RwV3d* pos,
                                  RwMatrixTag* matrix)
    __asm__("_ZN5CFire22CreateFxSysForStrengthEP5RwV3dP11RwMatrixTag");
}
