#pragma once

#include "../../core/Types.h"
#include "CustomCarEnvMapPipeline.h" // CCustomCarEnvMapPipeline
                                     // (already reversed)

// CCarFXRenderer — original in Pipes/CarFXRenderer.cpp (DWARF
// decl Pipes/CarFXRenderer.h:29, size 0x01: static-only, no
// instances, no vtable). All 14 ledger CCarFXRenderer symbols
// reimplemented in CarFXRenderer.cpp from the arm64
// disassembly of the locked target at 0x38B080..0x38B4F4
// (libGTASA.so SHA-256 12527bfd...). The Set/GetFxEnvMapLightMult
// pair is declared in Pipes/MBR/CustomCarEnvMapPipeline.h in the
// original (DWARF) and touches
// CCustomCarEnvMapPipeline::m_EnvMapLightingMult directly.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - ModelInfo/ClumpModelInfo.h carries a partial stand-in
//   `class CCarFXRenderer` (IsCCPCPipelineAttached +
//   CustomCarPipeAtomicSetup only); replace it with an include
//   of this header. Core/Game.cpp reaches Initialise/Shutdown
//   through asm-label externs; those bind to the definitions
//   here unchanged.
// - The RenderWare layouts below duplicate Peds/ClothesBuilder.h
//   (same DWARF layouts); do not include both in one TU.
//   CustomCarEnvMapPipeline.h only forward-declares them, so it
//   coexists with the completions below.
// - CTxdStore / CClothesBuilder are already reversed, but their
//   headers define RwTexture/RwTexDictionary layouts that clash
//   with the ones below, so CarFXRenderer.cpp reaches them via
//   asm-label declarations (repo convention).

struct RpClump;    // RenderWare, incomplete here
struct RpGeometry; // RenderWare, incomplete here
class CVehicleModelInfo; // ModelInfo/VehicleModelInfo.h,
                         // incomplete here (dirt array mirrored
                         // below; including that header would
                         // pull the ClumpModelInfo.h stand-in)

// RwRaster (baraster.h, DWARF size 0x48); only width/height are
// touched by this TU, at 0x18/0x1C (TERAMATI 0x38B2E0).
struct RwRaster {
    RwRaster* parent;    // 0x00
    uint8* cpPixels;     // 0x08
    uint8* palette;      // 0x10
    int32 width;         // 0x18
    int32 height;        // 0x1C
    int32 depth;         // 0x20
    int32 stride;        // 0x24 (never read here: quirk, the
                         // dirt loop assumes width*4 rows)
    int16 nOffsetX;      // 0x28
    int16 nOffsetY;      // 0x2A
    uint8 cType;         // 0x2C
    uint8 cFlags;        // 0x2D
    uint8 cFormat;       // 0x2E
    uint8 pad2F;
    int32 originalWidth;  // 0x30
    int32 originalHeight; // 0x34
    void* dbEntry;        // 0x38
    uint16 privateFlags;  // 0x40
    uint8 pad42[6];
};
VALIDATE_SIZE(RwRaster, 0x48);
VALIDATE_OFFSET(RwRaster, width, 0x18);
VALIDATE_OFFSET(RwRaster, height, 0x1C);

// RwTexture (batextur.h, DWARF size 0x68). filterAddressing is
// a uint32, but InitialiseDirtTexture stores a single byte (2)
// into it (TERAMATI 0x38B2D8, quirk kept).
struct RwTexture {
    RwRaster* raster;        // 0x00
    void* dict;              // 0x08 (RwTexDictionary*)
    uint8 lInDictionary[16]; // 0x10 (RwLLLink)
    char name[32];           // 0x20
    char mask[32];           // 0x40
    uint32 filterAddressing; // 0x60
    int32 refCount;          // 0x64
};
VALIDATE_SIZE(RwTexture, 0x68);
VALIDATE_OFFSET(RwTexture, name, 0x20);
VALIDATE_OFFSET(RwTexture, filterAddressing, 0x60);
VALIDATE_OFFSET(RwTexture, refCount, 0x64);

// RpMaterial (bamateri.h, DWARF size 0x28); only texture is
// touched here (TERAMATI 0x38B418).
struct RpMaterial {
    RwTexture* texture; // 0x00
    uint8 color[4];     // 0x08 (RwRGBA)
    uint8 pad0C[4];
    void* pipeline;     // 0x10 (RxPipeline*)
    float ambient;      // 0x18 (surfaceProps)
    float specular;     // 0x1C
    float diffuse;      // 0x20
    int16 refCount;     // 0x24
    int16 pad26;
};
VALIDATE_SIZE(RpMaterial, 0x28);
VALIDATE_OFFSET(RpMaterial, pipeline, 0x10);
VALIDATE_OFFSET(RpMaterial, refCount, 0x24);

// RpAtomic (DWARF size 0xA8); only geometry at 0x30 is touched
// here (TERAMATI 0x38B484).
struct RpAtomic {
    uint8 pad00[0x30];
    RpGeometry* geometry; // 0x30
    uint8 pad38[0x70];
};
VALIDATE_SIZE(RpAtomic, 0xA8);
VALIDATE_OFFSET(RpAtomic, geometry, 0x30);

// Mirror of the one CVehicleModelInfo field RemapDirt touches:
// m_aDirtMaterials[64] at 0x438 (TERAMATI 0x38B4C4..0x38B4E0
// walks 0x200 bytes; matches ModelInfo/VehicleModelInfo.h,
// which pins the same offset).
struct VehicleDirtMaterials {
    uint8 pad000[0x438];
    RpMaterial* m_aDirtMaterials[64]; // 0x438
};
VALIDATE_SIZE(VehicleDirtMaterials, 0x638);
VALIDATE_OFFSET(VehicleDirtMaterials, m_aDirtMaterials, 0x438);

class CCarFXRenderer {
public:
    // 0x8EAB48; 16 dirt levels, filled by InitialiseDirtTexture,
    // destroyed (and nulled) by Shutdown (TERAMATI).
    static RwTexture* ms_aDirtTextures[16];

    static bool Initialise();     // 0x38B080
    static void Shutdown();       // 0x38B09C
    static bool RegisterPlugins(); // 0x38B1BC
    static void PreRenderUpdate(); // 0x38B1D8
    static void CustomCarPipeAtomicSetup(RpAtomic* atomic); // 0x38B1DC
    static RpClump* CustomCarPipeClumpSetup(RpClump* clump); // 0x38B1E0
    static RpAtomic* SetCustomFXAtomicRenderPipelinesVMICB(
        RpAtomic* atomic, void* data); // 0x38B214
    static bool IsCCPCPipelineAttached(RpAtomic* atomic); // 0x38B238
    static void SetFxEnvMapLightMult(float mult); // 0x38B25C
    static float GetFxEnvMapLightMult();          // 0x38B26C
    static bool InitialiseDirtTexture();          // 0x38B27C
    static RpMaterial* MaterialRemapDirtCB(RpMaterial* material,
                                           void* data); // 0x38B408
    static RpAtomic* AtomicRemapDirtCB(RpAtomic* atomic,
                                       void* data); // 0x38B46C
    static void RemapDirt(CVehicleModelInfo* modelInfo,
                          uint32 dirtLevel); // 0x38B4A4
};
VALIDATE_SIZE(CCarFXRenderer, 0x1);
