#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"        // CVector
#include "../Maths/Quaternion.h"    // RwV3d, RwMatrixTag

// CGrassRenderer — original Pipes/PC_GrassRenderer.cpp, DWARF decl
// Pipes/PC_GrassRenderer.h:45 (size 1, all members static).
// All 15 ledger CGrassRenderer symbols reimplemented in
// GrassRenderer.cpp from the arm64 disassembly of the locked
// target at 0x38EA2C..0x38F308 (+ Initialise 0x391094).
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - PPTriPlant/CPPTriPlantBuffer are declared in the original
//   Pipes/PC_PlantsMgr.h / PC_GrassRenderer.h; Renderer/PlantMgr.h
//   does not define them yet, so the layouts live here for now.
// - CPPTriPlantBuffer methods are a separate ledger class (10
//   symbols, still unmapped); only its layout is given here, no
//   method bodies. CGrassRenderer reaches the file-static
//   PPTriPlantBuffer global (0x8EAC50) through inlined buffer
//   logic, exactly as the original compiler emitted it.
// - bool8/RwBool aliases duplicate other headers (same types).
// - tests/collision_stubs.cpp weak-stubs Initialise/Shutdown/
//   SetCurrentScanCode/SetGlobalCameraPos/SetGlobalWindBending
//   (strong definitions here win). Core/Game.cpp and
//   Renderer/PlantMgr.cpp already call through asm labels.
// - GenPointInTriangle is declared in DWARF (PC_GrassRenderer.h:63)
//   but has no out-of-line symbol in the locked build; it is
//   inlined into DrawTriPlants. Declared here, not defined.
//
// Quirks preserved (TERAMATI):
// - Initialise returns true unconditionally; Shutdown and
//   SetCurrentScanCode are empty (scan code is dropped).
// - m_farDist starts at 10.0f (.data 0x85EBD0); m_closeDist and
//   m_windBending start at 0 (BSS).
// - Every buffer flush draws, then reseeds rand() with the value
//   rand() returned just before the draw, so drawing does not
//   advance the caller's RNG sequence.
// - AddTriPlant copies only 0x64 of the 0x68-byte PPTriPlant
//   (all members, not the tail padding).
// - DrawTriPlants ignores its RwMatrixTag* argument entirely,
//   returns 1 always, and srand()s from each plant's seed before
//   scattering its instances. Plants beyond farDist+20 are
//   skipped before the srand, so they do not reseed.
// - Instances closer than m_closeDist-2 to the camera are not
//   drawn but still consume 3 rand() calls (scale xy/z, wind).
// - Material colour channels are (intensity * channel) >> 8,
//   alpha fades linearly over the last 20 units before farDist.

using bool8 = uint8;  // DWARF typedef of unsigned char
using RwBool = int32; // RenderWare boolean

struct RwTexture;  // RenderWare, incomplete here
struct RpAtomic;   // RenderWare, incomplete here
struct RpMaterial; // RenderWare, incomplete here
struct RpGeometry; // RenderWare, incomplete here

// RwV2d (batypes.h, size 0x8, DWARF).
struct RwV2d {
    float x; // 0x00
    float y; // 0x04
};
VALIDATE_SIZE(RwV2d, 0x8);
VALIDATE_OFFSET(RwV2d, x, 0x0);
VALIDATE_OFFSET(RwV2d, y, 0x4);

// RwRGBA (batypes.h, size 0x4, DWARF member order in PPTriPlant).
struct RwRGBA {
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03
};
VALIDATE_SIZE(RwRGBA, 0x4);
VALIDATE_OFFSET(RwRGBA, r, 0x0);
VALIDATE_OFFSET(RwRGBA, a, 0x3);

// PPTriPlant (PC_PlantsMgr.h:119, size 0x68, DWARF).
struct PPTriPlant {
    CVector V1;            // 0x00
    CVector V2;            // 0x0C
    CVector V3;            // 0x18
    CVector center;        // 0x24
    uint16 model_id;       // 0x30
    uint16 num_plants;     // 0x32
    RwV2d scale;           // 0x34
    // 0x3C..0x3F padding
    RwTexture* texture_ptr; // 0x40
    RwRGBA color;           // 0x48
    uint8 intensity;        // 0x4C
    uint8 intensity_var;    // 0x4D, never read by DrawTriPlants
    // 0x4E..0x4F padding
    float seed;             // 0x50
    float scale_var_xy;     // 0x54
    float scale_var_z;      // 0x58
    float wind_bend_scale;  // 0x5C
    float wind_bend_var;    // 0x60
    // 0x64..0x67 tail padding (not copied by AddTriPlant)
};
VALIDATE_SIZE(PPTriPlant, 0x68);
VALIDATE_OFFSET(PPTriPlant, V1, 0x0);
VALIDATE_OFFSET(PPTriPlant, V2, 0xC);
VALIDATE_OFFSET(PPTriPlant, V3, 0x18);
VALIDATE_OFFSET(PPTriPlant, center, 0x24);
VALIDATE_OFFSET(PPTriPlant, model_id, 0x30);
VALIDATE_OFFSET(PPTriPlant, num_plants, 0x32);
VALIDATE_OFFSET(PPTriPlant, scale, 0x34);
VALIDATE_OFFSET(PPTriPlant, texture_ptr, 0x40);
VALIDATE_OFFSET(PPTriPlant, color, 0x48);
VALIDATE_OFFSET(PPTriPlant, intensity, 0x4C);
VALIDATE_OFFSET(PPTriPlant, intensity_var, 0x4D);
VALIDATE_OFFSET(PPTriPlant, seed, 0x50);
VALIDATE_OFFSET(PPTriPlant, scale_var_xy, 0x54);
VALIDATE_OFFSET(PPTriPlant, scale_var_z, 0x58);
VALIDATE_OFFSET(PPTriPlant, wind_bend_scale, 0x5C);
VALIDATE_OFFSET(PPTriPlant, wind_bend_var, 0x60);

// CPPTriPlantBuffer (PC_GrassRenderer.h:109, size 0xD30, DWARF).
// Layout only; methods are a separate ledger class (see above).
// The original ctor zeroes m_currentIndex, m_plantModelsSet and
// m_pPlantModelsTab, leaving m_Buffer untouched (0x38F308).
class CPPTriPlantBuffer {
public:
    int32 m_currentIndex;          // 0x0000
    // 0x0004..0x0007 padding
    PPTriPlant m_Buffer[32];       // 0x0008
    int32 m_plantModelsSet;        // 0x0D08
    // 0x0D0C..0x0D0F padding
    RpAtomic** m_pPlantModelsTab[4]; // 0x0D10
};
VALIDATE_SIZE(CPPTriPlantBuffer, 0xD30);
VALIDATE_OFFSET(CPPTriPlantBuffer, m_currentIndex, 0x0);
VALIDATE_OFFSET(CPPTriPlantBuffer, m_Buffer, 0x8);
VALIDATE_OFFSET(CPPTriPlantBuffer, m_plantModelsSet, 0xD08);
VALIDATE_OFFSET(CPPTriPlantBuffer, m_pPlantModelsTab, 0xD10);

// CGrassRenderer (PC_GrassRenderer.h:45, size 1, all static).
// Static addresses (TERAMATI, nm): m_vecCameraPos 0x8EAC38,
// m_windBending 0x8EAC44, m_closeDist 0x8EAC48,
// m_farDist 0x85EBD0 (= 10.0f in .data).
class CGrassRenderer {
public:
    static CVector m_vecCameraPos;
    static float m_closeDist;
    static float m_farDist;
    static float m_windBending;

    CGrassRenderer();  // 0x38EA2C, empty
    ~CGrassRenderer(); // 0x38EA30, empty

    static bool Initialise(); // 0x391094, returns true
    static void Shutdown();   // 0x38EA34, empty

    // Buffer plant, flushing first when the model set changes or
    // the 32-entry buffer is full (and again when it fills).
    static void AddTriPlant(PPTriPlant* plant,
                            uint32 plantModelsSet); // 0x38EA3C
    static void FlushTriPlantBuffer();              // 0x38ED4C

    // Draw num tri-plants with the given model table; matrix is
    // ignored. Always returns 1.
    static RwBool DrawTriPlants(PPTriPlant* plants, int32 num,
                                RpAtomic** plantModelsTab,
                                RwMatrixTag* matrix); // 0x38EF20

    // DWARF-declared, no out-of-line symbol (inlined above).
    static void GenPointInTriangle(CVector* out, const CVector* v1,
                                   const CVector* v2,
                                   const CVector* v3, float r1,
                                   float r2);

    // plantModelsSet > 3: Set returns 0 / Get returns nullptr.
    static bool8 SetPlantModelsTab(uint32 plantModelsSet,
                                   RpAtomic** tab); // 0x38EE50
    static RpAtomic** GetPlantModelsTab(
        uint32 plantModelsSet); // 0x38EE98

    static void SetGlobalCameraPos(const CVector& pos); // 0x38EED8
    static void SetCloseFarAlphaDist(float closeDist,
                                     float farDist);    // 0x38EEF4
    static void SetGlobalWindBending(float bending);    // 0x38EF10
    static void SetCurrentScanCode(uint16 scanCode);    // 0x38EA38, empty
};
VALIDATE_SIZE(CGrassRenderer, 0x1);
