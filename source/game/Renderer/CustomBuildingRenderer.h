#pragma once

#include "../../core/Types.h"
#include "CustomBuildingDNPipeline.h" // CCustomBuildingDNPipeline, RwBool
#include "CustomBuildingPipeline.h"   // CCustomBuildingPipeline

// CCustomBuildingRenderer — original in
// Pipes/CustomBuildingRenderer.cpp (DWARF decl
// CustomBuildingRenderer.h:27, size 0x01, static-only, no
// vtable). Bodies in CustomBuildingRenderer.cpp from the arm64
// disassembly of the locked target at 0x38B4F4..0x38B7A8
// (libGTASA.so SHA-256 12527bfd...): all 11 ledger
// CCustomBuildingRenderer symbols (9 unique; C1/C2 and D1/D2
// share bodies).
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Return types from DWARF: AtomicSetup returns RpAtomic*
// (decl line 41), IsCBPCPipelineAttached returns RwBool
// (decl line 50), UpdateDayNightBalanceParam is void
// (decl line 62). Initialise/PluginAttach bool-ify an RwBool
// with cset ne (TERAMATI); their DWARF decl lines and
// Shutdown/Update decl lines are BELUM TERBUKTI here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - ModelInfo/ClumpModelInfo.h and ModelInfo/BaseModelInfo.cpp
//   carry partial stand-ins spelling AtomicSetup as void and
//   IsCBPCPipelineAttached as bool; the mangled names match,
//   so they link, but the return values are dropped/narrowed
//   there. Replace with an include of this header.
// - Core/Game.cpp and Objects/Object.cpp reach
//   Initialise/Shutdown/Update/IsCBPCPipelineAttached through
//   asm-label externs; those bind to the definitions here.
// - tests/collision_stubs.cpp weak-stubs AtomicSetup,
//   IsCBPCPipelineAttached, Initialise, Update and Shutdown;
//   the strong definitions in the .cpp win.

class CCustomBuildingRenderer {
public:
    CCustomBuildingRenderer();  // 0x38B4F4, bare ret
    ~CCustomBuildingRenderer(); // 0x38B4F8, bare ret

    // 0x38B4FC: CCustomBuildingPipeline::CreatePipe first;
    // only on success CCustomBuildingDNPipeline::CreatePipe.
    static bool Initialise();
    // 0x38B520: plain pipeline DestroyPipe, then DN one.
    static void Shutdown();
    // 0x38B534: DN ExtraVertColourPluginAttach, bool-ified.
    static bool PluginAttach();

    // 0x38B550: DN CustomPipeAtomicSetup when the geometry
    // carries day/night data, else the plain pipeline one;
    // the chosen setup's return value is passed through.
    static RpAtomic* AtomicSetup(RpAtomic* atomic);
    // 0x38B5A8: 1 when either building pipeline is attached
    // or the geometry carries day/night data, else 0.
    static RwBool IsCBPCPipelineAttached(RpAtomic* atomic);

    // 0x38B610 and 0x38B6DC: identical bodies in the
    // original (neither calls the other, TERAMATI); both
    // recompute CCustomBuildingDNPipeline::m_fDNBalanceParam
    // from the game clock.
    static void UpdateDayNightBalanceParam();
    static void Update();
};
VALIDATE_SIZE(CCustomBuildingRenderer, 0x1);
