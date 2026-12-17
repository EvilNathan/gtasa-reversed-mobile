#pragma once

#include "../../core/Types.h"

// ProtCheck — original win/protCheck.cpp (DWARF decl_file
// ../win/protCheck.cpp), all 5 ledger functions of that TU
// reimplemented in ProtCheck.cpp from the arm64
// disassembly/DWARF/relocations of the locked target
// (libGTASA.so SHA-256 12527bfd...c6af11 per docs/TARGET.md;
// see the hash note in ProtCheck.cpp). Status: reversed, NOT
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Layout: no struct/class in this TU. The only storage is the
// two globals below (DWARF: UInt32[32] each, protCheck.cpp:49
// triggerDisplay / :50 trapDisplay; nm: triggerDisplay
// 0xD3DCC0 size 0x80, trapDisplay 0xD3DD40 size 0x80,
// adjacent .bss). VALIDATE_SIZE pins the array size; there is
// no member offset to pin (VALIDATE_OFFSET n/a).
extern uint32 triggerDisplay[32]; // 0xD3DCC0
extern uint32 trapDisplay[32];    // 0xD3DD40
VALIDATE_SIZE(triggerDisplay, 128);
VALIDATE_SIZE(trapDisplay, 128);

// 0x70BA74 (protCheck.cpp:17, 112 B): copies the literal
// "This is a test" (15 B incl. NUL, .rodata 0x7666E8) into a
// stack buffer and calls the function pointer at
// RwEngineInstance+0x210 with (buffer, literal), discarding
// the result. That slot is the RenderWare string compare
// (strcmp semantics INFERENSI, same pattern as
// VehicleModelInfo.cpp / CarFXRenderer.cpp); no null check on
// RwEngineInstance (quirk kept).
void test();

// 0x70BAE4 (protCheck.cpp:35, 4 B) and 0x70BAE8 (:42, 4 B):
// bare ret. QUIRK (TERAMATI): the argument is ignored and
// neither trapDisplay nor triggerDisplay is touched — the
// protection notifications are dead in this build, so the
// display counters below are only ever armed by
// SecuromDisplayInit. Parameter name is INFERENSI (DWARF
// carries none here).
void NotifyTrapFire(uint32 id);
void NotifyTriggerFail(uint32 id);

// 0x70BAEC (protCheck.cpp:52, 60 B): fills all 32 entries of
// both triggerDisplay and trapDisplay with 1000.
void SecuromDisplayInit();

// 0x70BB28 (protCheck.cpp:65, 604 B): debug overlay. Sets
// font state once (colour 200,200,200,255; style 1; scale
// 0.8f; edge 2; drop colour 0,0,0,255; proportional 1; wrap
// 640.0f; right-justify wrap 0.0f; orientation 1 — never
// restored, quirk kept), then two 16-row passes at
// y = 140 + 12*i: "Trigger: %d" at x 30 (triggerDisplay[i])
// and x 160 (triggerDisplay[i+16]), then "Trap: %d" at x 350
// (trapDisplay[i]) and x 450 (trapDisplay[i+16]). A row is
// printed only while its counter is nonzero, and the counter
// is decremented (reloaded after the print) once per call,
// so after SecuromDisplayInit every row shows for exactly
// 1000 calls. Text goes sprintf -> AsciiToGxtChar ->
// CFont::PrintString.
void SecuromStateDisplay();
