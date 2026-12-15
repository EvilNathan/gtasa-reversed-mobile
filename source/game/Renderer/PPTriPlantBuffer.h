#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CPPTriPlantBuffer — original Pipes/PC_GrassRenderer.cpp,
// DWARF decl Pipes/PC_GrassRenderer.h:109 (size 0xD30).
// All 10 ledger symbols (8 unique addresses; C1/C2 and D1/D2
// share bodies) reimplemented in PPTriPlantBuffer.cpp from the
// arm64 disassembly of the locked target:
//   ChangeCurrentPlantModelsSet 0x38EBA8
//   GetPPTriPlantPtr            0x38EC2C
//   IncreaseBufferIndex         0x38ECBC
//   Flush                       0x38EDD0
//   SetPlantModelsTab           0x38EE78
//   GetPlantModelsTab           0x38EEBC
//   ctor                        0x38F308
//   dtor                        0x38F320 (single ret)
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflict (do not edit that file from here;
// dedupe when integrating): Renderer/GrassRenderer.h already
// defines bool8/RwV2d/RwRGBA/PPTriPlant and a layout-only
// CPPTriPlantBuffer (no methods, so the methods cannot be
// defined against that declaration). This header is the
// canonical definition with methods; integrating means
// removing the duplicates from GrassRenderer.h and including
// this header there. Including both headers in one TU is a
// redefinition error until then. PPTriPlant layout below is
// byte-identical to the GrassRenderer.h copy.
//
// Quirks preserved (TERAMATI):
// - The ctor zeroes only m_currentIndex, m_plantModelsSet and
//   m_pPlantModelsTab[4]; m_Buffer is left untouched (hence
//   the anonymous-union storage: a plain PPTriPlant[32] member
//   would be default-constructed, zeroing the CVector fields
//   via their NSDMIs, which the original ctor does not do).
// - Every flush (Flush itself and the inlined copies in
//   ChangeCurrentPlantModelsSet / GetPPTriPlantPtr /
//   IncreaseBufferIndex) draws, zeroes the count, then
//   srand()s with the rand() value taken just before the
//   draw, so drawing does not advance the caller's RNG
//   sequence. The model table is nullptr when the set index,
//   read as unsigned, is > 3 (negative sets included).
// - The flush paths never set DrawTriPlants' 4th argument
//   register (x3) in the original; DrawTriPlants ignores its
//   matrix argument, so nullptr is passed here. The original
//   argument value is BELUM TERBUKTI (register left over from
//   the caller).
// - ChangeCurrentPlantModelsSet with an unchanged set does
//   nothing at all; with a changed set but count < 1 it only
//   stores the new set (a negative count is NOT reset).
// - GetPPTriPlantPtr(n) flushes only when count >= 1 AND
//   count + n >= 33 (signed). With count < 1 it returns
//   &m_Buffer[count] unchecked (negative count included);
//   with count == 32 and n == 0 it returns one past the end.
// - IncreaseBufferIndex(set, inc) is a no-op unless set
//   equals m_plantModelsSet (signed compare); it stores
//   count += inc BEFORE the >= 32 flush check, so the flush
//   can draw more than 32 plants when inc overshoots. Its
//   flush takes the table from the set argument (equal to
//   m_plantModelsSet on that path), not a reload.
// - SetPlantModelsTab/GetPlantModelsTab reject index > 3
//   (unsigned): Set returns 0, Get returns nullptr.

using bool8 = uint8; // DWARF typedef of unsigned char

struct RwTexture; // RenderWare, incomplete here
struct RpAtomic;  // RenderWare, incomplete here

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
    CVector V1;             // 0x00
    CVector V2;             // 0x0C
    CVector V3;             // 0x18
    CVector center;         // 0x24
    uint16 model_id;        // 0x30
    uint16 num_plants;      // 0x32
    RwV2d scale;            // 0x34
    // 0x3C..0x3F padding
    RwTexture* texture_ptr; // 0x40
    RwRGBA color;           // 0x48
    uint8 intensity;        // 0x4C
    uint8 intensity_var;    // 0x4D
    // 0x4E..0x4F padding
    float seed;             // 0x50
    float scale_var_xy;     // 0x54
    float scale_var_z;      // 0x58
    float wind_bend_scale;  // 0x5C
    float wind_bend_var;    // 0x60
    // 0x64..0x67 tail padding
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
// No vtable (TERAMATI: ctor stores no vptr, dtor is one ret).
class CPPTriPlantBuffer {
public:
    int32 m_currentIndex; // 0x0000
    // 0x0004..0x0007 padding
    union {
        PPTriPlant m_Buffer[32]; // 0x0008, not ctor-initialised
    };
    int32 m_plantModelsSet;          // 0x0D08
    // 0x0D0C..0x0D0F padding
    RpAtomic** m_pPlantModelsTab[4]; // 0x0D10

    CPPTriPlantBuffer();  // 0x38F308
    ~CPPTriPlantBuffer(); // 0x38F320, empty

    // Flush first when the set changes (only if count >= 1),
    // then store the new set. Parameter name INFERENSI.
    void ChangeCurrentPlantModelsSet(int32 plantModelsSet);

    // Flush first when count >= 1 and count + num >= 33, then
    // return &m_Buffer[m_currentIndex] (unchecked, see above).
    // Parameter name INFERENSI.
    PPTriPlant* GetPPTriPlantPtr(int32 num);

    // count += inc and flush at >= 32, but only when
    // plantModelsSet == m_plantModelsSet. Parameter names
    // INFERENSI from the compares/add in the disassembly.
    void IncreaseBufferIndex(int32 plantModelsSet, int32 inc);

    // Draw the buffered plants and reset the count; no-op
    // when count < 1.
    void Flush();

    // plantModelsSet > 3: Set returns 0 / Get returns nullptr.
    bool8 SetPlantModelsTab(uint32 plantModelsSet, RpAtomic** tab);
    RpAtomic** GetPlantModelsTab(uint32 plantModelsSet);
};
VALIDATE_SIZE(CPPTriPlantBuffer, 0xD30);
VALIDATE_OFFSET(CPPTriPlantBuffer, m_currentIndex, 0x0);
VALIDATE_OFFSET(CPPTriPlantBuffer, m_Buffer, 0x8);
VALIDATE_OFFSET(CPPTriPlantBuffer, m_plantModelsSet, 0xD08);
VALIDATE_OFFSET(CPPTriPlantBuffer, m_pPlantModelsTab, 0xD10);
