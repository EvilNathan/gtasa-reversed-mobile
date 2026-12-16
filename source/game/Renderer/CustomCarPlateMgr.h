#pragma once

#include "../../core/Types.h"
#include "CarFXRenderer.h" // RwRaster/RwTexture/RpMaterial/RpAtomic
                           // layouts (canonical, already reversed)
#include "Weather.h"       // CWeather::WeatherRegion (canonical)

// CCustomCarPlateMgr — original in Renderer/CustomCarPlateMgr.cpp
// (DWARF decl Renderer/CustomCarPlateMgr.h:52, size 0x01:
// static-only, no instances, no vtable). All 14 ledger symbols
// of this TU reimplemented in CustomCarPlateMgr.cpp from the
// arm64 disassembly of the locked target at 0x6C863C..0x6C908C
// (libGTASA.so SHA-256 12527bfd...): the 10 CCustomCarPlateMgr
// methods plus the 4 file-static callbacks (SetCustomCarPlateCB,
// SetCustomCarPlateAfterUpgradeCB, SetCarPlateMatCB,
// SetCarPlateMatAfterUpgradeCB). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Vehicles/Vehicle.cpp carries partial stand-ins
//   `class CCustomCarPlateMgr` (CreatePlateTexture(char*, int8)
//   — wrong signedness, mangles EPca not EPch) and
//   `class CCustomCarPlateMgr2` (SetupClumpAfterVehicleUpgrade
//   with void*/int8); replace both with an include of this
//   header. ModelInfo/VehicleModelInfo.cpp and Core/Game.cpp
//   reach GeneratePlateText/SetupClump/Initialise/Shutdown
//   through asm-label externs; those bind to the definitions
//   here unchanged.
// - CTxdStore is already reversed, but Renderer/TxdStore.h
//   pulls TextureDatabaseRuntime.h, whose RwTexture layout
//   clashes with CarFXRenderer.h's, so CustomCarPlateMgr.cpp
//   reaches CTxdStore via asm-label declarations (repo
//   convention). CFileMgr/CFileLoader/CWeather headers are
//   included directly (no CRGBA/CSprite2d duplicates).
// - tests/collision_stubs.cpp may weak-stub methods here; the
//   strong definitions in CustomCarPlateMgr.cpp win.

using bool8 = uint8; // DWARF typedef of unsigned char; return
                     // type of Initialise/GeneratePlateText/
                     // LoadPlatecharsetDat/
                     // SetupClumpAfterVehicleUpgrade (TERAMATI)

class CCustomCarPlateMgr {
public:
    // Statics (addresses TERAMATI via nm/GOT relocations).
    static RwTexture* pCharsetTex;        // 0xCC7E90
    static RwTexture* pPlatebackTexTab[3]; // 0xCC7E98
    // Declared in DWARF (CustomCarPlateMgr.h:92) but never
    // touched by any body in this TU (TERAMATI: no GOT slot
    // for 0xCC7EB0 in 0x6C863C..0x6C908C); presumably filled
    // by the absent DrawPlate path (BELUM TERBUKTI).
    static uint16* pPalette1555Tab[3];    // 0xCC7EB0

    static bool8 Initialise();  // 0x6C863C
    static void Shutdown();     // 0x6C8890
    static bool8 LoadPlatecharsetDat(const char* name,
                                     uint8* buf, int32 unused1,
                                     int32 unused2); // 0x6C8D58
    static uint8 GetMapRegionPlateDesign();          // 0x6C8A8C
    static RpMaterial* SetupClump(RpClump* clump, char* text,
                                  uint8 design);     // 0x6C892C
    static bool8 SetupClumpAfterVehicleUpgrade(
        RpClump* clump, RpMaterial* material,
        uint8 design);                               // 0x6C89A4
    static RpMaterial* SetupMaterialPlateTexture(
        RpMaterial* material, char* text,
        uint8 design);                               // 0x6C8AC0
    static RwTexture* CreatePlateTexture(char* text,
                                         uint8 design); // 0x6C8B14
    static RpMaterial* SetupMaterialPlatebackTexture(
        RpMaterial* material, uint8 design);         // 0x6C8A18
    static bool8 GeneratePlateText(char* text,
                                   int32 length);    // 0x6C8720

    // Declared in DWARF (CustomCarPlateMgr.h:80/84) but with
    // no body/symbol in the locked target (TERAMATI via nm);
    // declared only, BELUM TERBUKTI.
    static void DebugDrawInternalCamTexture();
    static bool8 DrawPlate(char* text);
};
VALIDATE_SIZE(CCustomCarPlateMgr, 0x1);
