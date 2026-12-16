#pragma once

#include "../../core/Types.h"

// CRubbish — original in Renderer/rubbish.cpp (DWARF decl
// Renderer/rubbish.h:67, size 0x01, all-static, all public).
// The sole ledger function, SetVisibility(bool), is
// reimplemented in Rubbish.cpp from the arm64 disassembly of
// the locked target at 0x6DD16C (4 bytes).
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF): no instance members, no vtable;
// every member below is a static (DW_AT_external +
// DW_AT_declaration, no object pointer on any function).
// COneSheet is only a forward declaration in the target's
// DWARF (no size/members anywhere), so it stays incomplete
// here; its layout is BELUM TERBUKTI. CVehicle is canonical
// in Vehicles/Vehicle.h and incomplete here (pointer only).
//
// Statics and the other declared functions have NO symbols in
// the locked target (TERAMATI: nm/readelf show
// _ZN8CRubbish13SetVisibilityEb as the only CRubbish symbol),
// so they are declared here without definitions/bodies, like
// the original header. Whether their definitions were
// compiled out or stripped with the rubbish system is
// INFERENSI; what they did is BELUM TERBUKTI.
//
// Quirk (TERAMATI): SetVisibility is a single `ret`. It does
// not store to bRubbishInvisible (or anything else) and its
// bool argument is ignored, despite the name.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating): Animation/CutsceneMgr.cpp and
// Control/EntryExit.cpp reach SetVisibility through
// asm-labelled externs; tests/test_cutscene_mgr.cpp,
// tests/test_entry_exit.cpp and tests/collision_stubs.cpp
// stub the same mangling (the last one weak). This header is
// the canonical definition.

class COneSheet; // incomplete in target DWARF (above)
class CVehicle;  // Vehicles/Vehicle.h, incomplete here

class CRubbish {
public:
    static void Init();     // rubbish.h:70, no symbol (above)
    static void Shutdown(); // rubbish.h:71, no symbol
    static void Update();   // rubbish.h:73, no symbol
    static void Render();   // rubbish.h:75, no symbol

    // Statics (rubbish.h:77-84, no symbols; Int32 is the
    // original typedef for int, Core/dma.h:70).
    static COneSheet aSheets[48];       // :77
    static COneSheet StartEmptyList;    // :78
    static COneSheet EndEmptyList;      // :78
    static COneSheet StartStaticsList;  // :79
    static COneSheet EndStaticsList;    // :79
    static COneSheet StartMoversList;   // :80
    static COneSheet EndMoversList;     // :80
    static bool bRubbishInvisible;      // :81
    static int32 RubbishVisibility;     // :82
    static int32 EmptyOnes;             // :83
    static int32 DesiredRubbishNumber;  // :84

    // Int16 is the original typedef for short (Core/dma.h:64).
    static int16 ListSize(COneSheet*); // :86, no symbol
    static void StirUp(CVehicle*);     // :88, no symbol
    // 0x6DD16C, rubbish.h:90. Param name INFERENSI (DWARF
    // decl has none); the argument is ignored (quirk above).
    static void SetVisibility(bool visible);
    static void DoOneVortex(); // :92, no symbol
};

VALIDATE_SIZE(CRubbish, 0x1);
