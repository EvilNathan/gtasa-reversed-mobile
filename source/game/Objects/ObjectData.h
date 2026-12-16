#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CObjectData + CObjectInfo — original in Objects/ObjectData.h
// (DWARF decl ObjectData.h:47 / :16, sizes 0x01 / 0x58; DWARF is
// limited here: no member DIEs, so every member offset below is
// TERAMATI from the arm64 disassembly of the locked target build,
// Initialise 0x5536AC and SetObjectData 0x53F584). Both ledger
// CObjectData symbols are reimplemented in ObjectData.cpp.
// Status: reversed, NOT yet verified on device.
// Member names are INFERENSI from use (shared names kept from the
// partial CObjectInfo in Objects/Object.h so dedupe is mechanical).
//
// Integration conflicts (do not edit those files from here):
// - Objects/Object.h defines a PARTIAL CObjectInfo (ends at
//   fBreakArg 0x48, sizeof 0x50) plus `struct FxSystemBP_c;`.
//   This header is the full 0x58 layout; Object.h's copy must be
//   deleted and replaced by an include of this header (its
//   CObject::m_pObjectInfo then points at the real stride).
//   Until then ObjectData.cpp cannot include Object.h and touches
//   CObject through a local offset layout (offsets from Object.h).
// - tests/test_object.cpp, tests/collision_stubs.cpp and
//   Weapons/ProjectileInfo.cpp stub/declare
//   CObjectData::SetObjectData / ms_aObjectInfo via asm labels;
//   the real definitions here replace those stubs.
// - ModelInfo/ModelInfo.h carries a placeholder CFileMgr that
//   collides with Core/FileMgr.h; ObjectData.cpp therefore uses
//   the placeholder's OpenFile/CloseFile and an asm label for
//   CFileMgr::SetDir until the placeholder is deleted.
// - Core/FileLoader.cpp declares Initialise via an asm label
//   (const char* there, char* in the original mangling Pc).

class CObject;       // Objects/Object.h (see conflict note)
class FxSystemBP_c;  // Fx/FxSystem.h, opaque here

// CObjectInfo (size 0x58): one parsed object.dat record.
// ms_aObjectInfo holds 160 of them (symbol size 14080 = 160*0x58,
// TERAMATI); entries 0..4 are presets built by Initialise, parsed
// records are deduplicated into slots from 5 on.
class CObjectInfo {
public:
    float fMass;              // 0x00
    float fTurnMass;          // 0x04
    float fAirResistance;     // 0x08, -> CPhysical::m_fAirResistance
    float fElasticity;        // 0x0C, -> CPhysical::m_fElasticity
    float fBuoyancyConstant;  // 0x10, computed in Initialise,
                              //   -> CPhysical::m_fBuoyancyConstant
    float field14;            // 0x14, >0 gate in Object.cpp
    float fDamageMultiplier;  // 0x18
    uint8 field1C;            // 0x1C, -> CObject collision damage
                              //   effect; 0 also gates a flag bit
    uint8 field1D;            // 0x1D, special response class
                              //   (6..9 switch in SetObjectData)
    uint8 field1E;            // 0x1E, preset selector in Initialise
    uint8 bExplodes;          // 0x1F
    uint8 nFxType;            // 0x20, >=1 resolves pFxSystemBP
    uint8 pad21[3];           // 0x21, not compared in dedupe
    CVector vecFxOffset;      // 0x24
    // 0x30: only 4-byte aligned fields precede it; the pointer
    // itself is 8-aligned in this layout (TERAMATI stores).
    FxSystemBP_c* pFxSystemBP; // 0x30
    float fBreakThreshold;    // 0x38
    CVector vecBreak;         // 0x3C
    float fBreakArg;          // 0x48
    int32 field4C;            // 0x4C, parsed %d, use BELUM TERBUKTI
    uint8 field50;            // 0x50, parsed %d truncated to byte
    uint8 pad51[7];           // 0x51, not compared in dedupe
};

VALIDATE_SIZE(CObjectInfo, 0x58);
VALIDATE_OFFSET(CObjectInfo, fMass, 0x00);
VALIDATE_OFFSET(CObjectInfo, fTurnMass, 0x04);
VALIDATE_OFFSET(CObjectInfo, fAirResistance, 0x08);
VALIDATE_OFFSET(CObjectInfo, fElasticity, 0x0C);
VALIDATE_OFFSET(CObjectInfo, fBuoyancyConstant, 0x10);
VALIDATE_OFFSET(CObjectInfo, field14, 0x14);
VALIDATE_OFFSET(CObjectInfo, fDamageMultiplier, 0x18);
VALIDATE_OFFSET(CObjectInfo, field1C, 0x1C);
VALIDATE_OFFSET(CObjectInfo, field1D, 0x1D);
VALIDATE_OFFSET(CObjectInfo, field1E, 0x1E);
VALIDATE_OFFSET(CObjectInfo, bExplodes, 0x1F);
VALIDATE_OFFSET(CObjectInfo, nFxType, 0x20);
VALIDATE_OFFSET(CObjectInfo, vecFxOffset, 0x24);
VALIDATE_OFFSET(CObjectInfo, pFxSystemBP, 0x30);
VALIDATE_OFFSET(CObjectInfo, fBreakThreshold, 0x38);
VALIDATE_OFFSET(CObjectInfo, vecBreak, 0x3C);
VALIDATE_OFFSET(CObjectInfo, fBreakArg, 0x48);
VALIDATE_OFFSET(CObjectInfo, field4C, 0x4C);
VALIDATE_OFFSET(CObjectInfo, field50, 0x50);

// CObjectData (size 0x01): static-only.
class CObjectData {
public:
    static CObjectInfo ms_aObjectInfo[160]; // 0xC32F18

    // 0x5536AC: builds presets 0..4, then parses the object.dat
    // style file `name`. The bool is never read (TERAMATI quirk).
    static void Initialise(char* name, bool unknown);
    // 0x53F584: copies ms_aObjectInfo[modelInfo->m_dynamicIndex]
    // physics fields into `object`; index -1 uses preset 0 with
    // hardcoded 99999 mass and no response-class switch.
    static void SetObjectData(int32 modelId, CObject& object);
};

VALIDATE_SIZE(CObjectData, 0x1);
