#pragma once

#include "../Core/Vector.h" // CVector (canonical)

// CPlaneBanner (Renderer/fluff.h:313, size 0x60) — the 4
// ledger functions are defined in PlaneBanner.cpp from the
// arm64 disassembly of the locked target: Init 0x6CA8BC,
// Render 0x6CA8C0, Update 0x6CA8C4, RegisterPoint 0x6CA8C8.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly/nm of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (DWARF, TERAMATI): the only member is aPoints,
// CVector[8] at 0x00 (fluff.h:319), filling the whole 0x60.
// No vtable, no statics, no ctor/dtor symbol in the locked
// binary (nm, TERAMATI); the 4 methods are non-static
// (artificial this in DWARF) but ignore it entirely (below).
//
// Quirk preserved (TERAMATI): all 4 bodies are a single
// `ret` (4 bytes each). Init does not clear aPoints,
// RegisterPoint discards its point, Update/Render do
// nothing — the banner feature is compiled out / stubbed
// in this build (INFERENSI as to why). The sibling
// CPlaneBanners (fluff.h:331, size 0x01, static
// aArray CPlaneBanner[5] at fluff.h:336) is likewise 4
// bare `ret`s at 0x6CA8CC..0x6CA8D8 and has no aArray
// symbol in nm; it is a separate class/batch and is not
// declared here.
//
// No direct bl/b caller of any of the 8 banner addresses
// exists in the locked binary (full disassembly grep,
// TERAMATI); indirect calls through a pointer are not
// excluded by that check. BELUM TERBUKTI: original ctor
// semantics (none emitted; aPoints relies on CVector's
// canonical zero default / .bss zeroing of any static
// array).

class CPlaneBanner {
public:
    CVector aPoints[8]; // 0x00

    void Init();   // 0x6CA8BC, empty ret
    void Render(); // 0x6CA8C0, empty ret
    void Update(); // 0x6CA8C4, empty ret
    // Param name INFERENSI (DWARF formal has no name).
    void RegisterPoint(CVector point); // 0x6CA8C8, empty ret
};

VALIDATE_SIZE(CPlaneBanner, 0x60);
VALIDATE_OFFSET(CPlaneBanner, aPoints, 0x0);
