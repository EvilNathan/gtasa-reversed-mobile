#pragma once

#include "VisibilityPlugins.h" // canonical RpAtomic +
                               // CVisibilityPlugins::
                               // ms_atomicPluginOffset

// VisibilityPluginsFree2 — the 2 file-static callbacks of
// RwStuff/VisibilityPlugins.cpp still unmapped in the ledger
// (setClumpForAllAtomicsFlagCB 0x6F9CF8, decl :678;
// clearClumpForAllAtomicsFlagCB 0x6F9D48, decl :702),
// reimplemented in VisibilityPluginsFree2.cpp from the arm64
// disassembly + DWARF + nm of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348bd
// 661da4edc6af11, verified on the merged_jni_libs arm64 copy
// in samptest, read-only). Status: reversed, NOT verified on
// device (verified only by Farhan after a real-device test).
// Claims are TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// Both callbacks are static in the original (_ZL... symbols),
// so they are defined static in the .cpp and not declared
// here; the host test includes the .cpp to reach them.
// Renderer/VisibilityPlugins.cpp already carries equivalent
// anonymous-namespace copies used by
// Set/ClearClumpForAllAtomicsFlag — those mangle differently
// and do not provide the ledger _ZL symbols; dedupe at
// integration (coordinator, outside this worker's files).
//
// Behaviour (TERAMATI, 8 instructions each): the uint16 at
// atomic + ms_atomicPluginOffset (sign-extended int32) + 2
// is ORed (set) / BICed (clear) with the low 32 bits of the
// void* data argument, truncated to 16 bits by the halfword
// store; the atomic pointer is returned verbatim. Callers
// pass the int32 flag sign-extended into the pointer
// (0x6F9CE8 / 0x6F9D38). No null checks: a null atomic or a
// plugin offset of -1 faults exactly as in the original
// (quirk kept). The int16 modelInfoIndex at +0 and the
// +4..+7 tail are never touched.

// RpAtomic plugin data (8 bytes; layout TERAMATI, see also
// VisibilityPlugins.h). Only +2 is touched by these two
// callbacks.
struct VisibilityPluginsFree2AtomicInfo {
    int16 modelInfoIndex; // 0x00, untouched here
    uint16 id;            // 0x02, flags/userValue share it
    uint32 unknown;       // 0x04, untouched here
};
VALIDATE_SIZE(VisibilityPluginsFree2AtomicInfo, 0x8);
VALIDATE_OFFSET(VisibilityPluginsFree2AtomicInfo,
                modelInfoIndex, 0x0);
VALIDATE_OFFSET(VisibilityPluginsFree2AtomicInfo, id, 0x2);
VALIDATE_OFFSET(VisibilityPluginsFree2AtomicInfo, unknown,
                0x4);
