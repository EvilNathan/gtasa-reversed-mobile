#pragma once

#include "../Core/Vector.h" // CVector (canonical)

// CPlaneBanners (Renderer/fluff.h:331, size 0x01, all-static) —
// the 4 ledger functions are defined in PlaneBanners.cpp from
// the arm64 disassembly of the locked target:
// Init 0x6CA8CC, Render 0x6CA8D0, Update 0x6CA8D4,
// RegisterPoint 0x6CA8D8 (fluff.cpp:2803/2822/2841/2861).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly/symbols of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirk (the whole class, TERAMATI): every function is a bare
// 4-byte `ret`. Init/Render/Update/RegisterPoint do nothing —
// no aArray access, no calls, arguments ignored, so
// RegisterPoint has no bounds check to violate: any index
// (including >= 5) is silently dropped. The sibling
// CPlaneBanner::{Init,Render,Update,RegisterPoint}
// (0x6CA8BC..0x6CA8C8) are likewise bare `ret`s; they belong
// to that class's own batch and are only declared here.
// INFERENSI: the banner feature is compiled out on mobile
// (bodies ~19 source lines apart in DWARF yet empty).
//
// aArray (fluff.h:336, CPlaneBanner[5]) is DWARF-declared
// external but has NO symbol in the locked binary (nm/readelf,
// TERAMATI — unlike CPlaneTrails::aArray at 0xCCC01C), so it
// is declared here and deliberately NOT defined in
// PlaneBanners.cpp, mirroring the binary. BELUM TERBUKTI
// whether the source definition was linker-GC'd as
// unreferenced or never emitted. A TU that references aArray
// must provide the storage itself (the host test does).
//
// Integration conflicts: none found in tree (no other
// CPlaneBanner/CPlaneBanners declaration, stub, or reference
// in source/ or tests/, TERAMATI by grep). When the
// CPlaneBanner batch lands, dedupe its declaration against
// the one below. CMakeLists/ledger wiring is the
// coordinator's, not done here.

// CPlaneBanner (fluff.h:313, size 0x60). Methods are
// DWARF-declared (fluff.h:321-324, non-static) but not
// defined here — own batch. Param name INFERENSI.
class CPlaneBanner {
public:
    CVector aPoints[8]; // 0x00

    void Init();                      // 0x6CA8BC
    void Render();                    // 0x6CA8C0
    void Update();                    // 0x6CA8C4
    void RegisterPoint(CVector point);  // 0x6CA8C8
};

VALIDATE_SIZE(CPlaneBanner, 0x60);
VALIDATE_OFFSET(CPlaneBanner, aPoints, 0x0);

// CPlaneBanners (fluff.h:331, size 0x01, all-static; DWARF
// shows no artificial `this` parameter, TERAMATI).
class CPlaneBanners {
public:
    static CPlaneBanner aArray[5]; // no symbol in binary

    static void Init();   // 0x6CA8CC
    static void Render(); // 0x6CA8D0
    static void Update(); // 0x6CA8D4
    // Param names INFERENSI; index type UInt32 in DWARF,
    // mangled `j` (unsigned int), TERAMATI.
    static void RegisterPoint(CVector point,
                              uint32 banner); // 0x6CA8D8
};

VALIDATE_SIZE(CPlaneBanners, 0x1);
