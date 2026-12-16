#pragma once

#include "../../core/Types.h"
#include "../Core/PathFind.h" // CNodeAddress
#include "../Core/Vector.h"   // CVector
#include "../Peds/PedType.h"  // ePedType

class CVehicle;

// CRoadBlocks + CScriptRoadBlock — original in
// Control/roadblocks.cpp/.h (DWARF decl roadblocks.h:21 / :41).
// All 8 ledger symbols reimplemented in RoadBlocks.cpp from the
// arm64 disassembly at 0x3ED354..0x3EF530 of the locked target
// build (SHA-256 12527bfd...c6af11). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Static-only class (DWARF byte_size 1). GenerateFile is declared
// in DWARF (roadblocks.h:54) but has no symbol in this build
// (dead/inlined), so it is not declared here; its body is
// BELUM TERBUKTI. GetRoadBlockNodeInfo /
// ClearSpaceForRoadBlockObject / GenerateRoadBlockPedsForCar
// return bool (DWARF), which the ledger demangling omits.
//
// Integration conflicts (do not edit those files from here):
// Vehicles/CarCtrl.cpp and tests/test_car_ctrl.cpp carry a
// placeholder CRoadBlocks with GenerateRoadBlockPedsForCar
// mangled as (CVehicle*, int, int); the real third parameter is
// ePedType. Core/Game.cpp and Control/MissionCleanup.cpp reach
// Init/GenerateRoadBlocks/ClearScriptRoadBlocks by asm label.

class CScriptRoadBlock {
public:
    CVector Coors1;       // 0x00
    CVector Coors2;       // 0x0C
    uint8 bActive;        // 0x18, bool8
    uint8 bSafeToCreate;  // 0x19, bool8
    uint8 bGangRoadBlock; // 0x1A, bool8
    uint8 m_pad1B;        // 0x1B, never written (TERAMATI)
};

VALIDATE_SIZE(CScriptRoadBlock, 0x1C);
VALIDATE_OFFSET(CScriptRoadBlock, Coors1, 0x00);
VALIDATE_OFFSET(CScriptRoadBlock, Coors2, 0x0C);
VALIDATE_OFFSET(CScriptRoadBlock, bActive, 0x18);
VALIDATE_OFFSET(CScriptRoadBlock, bSafeToCreate, 0x19);
VALIDATE_OFFSET(CScriptRoadBlock, bGangRoadBlock, 0x1A);

class CRoadBlocks {
public:
    enum {
        MAXNUMROADBLOCKS = 325,
        MAXNUMSCRIPTROADBLOCKS = 16,
    };

    static int32 NumRoadBlocks; // 0x99A5E0
    static CNodeAddress RoadBlockNodes[MAXNUMROADBLOCKS]; // 0x99A5E4
    static uint8 InOrOut[MAXNUMROADBLOCKS];               // 0x99AAF8
    static CScriptRoadBlock
        aScriptRoadBlocks[MAXNUMSCRIPTROADBLOCKS]; // 0x99AC40
    static bool bGenerateDynamicRoadBlocks;        // 0x99AE00

    static void Init();               // 0x3ED354
    static void GenerateRoadBlocks(); // 0x3ED464
    // nOrientationToCar indexes vecPositions*[n*2 + i] with no
    // bounds check. Returns false only when no gang ped model
    // could be chosen; true otherwise (even with 0 peds).
    static bool GenerateRoadBlockPedsForCar(CVehicle* pVehicle,
                                            int32 nOrientationToCar,
                                            ePedType pedType); // 0x3EEAF0
    // bGangRoadBlock is Bool (uint32) in DWARF/mangling; any
    // nonzero value is a gang roadblock, not just 1.
    static void CreateRoadBlockBetween2Points(CVector Point1,
                                              CVector Point2,
                                              uint32 bGangRoadBlock); // 0x3EDDE4
    static void RegisterScriptRoadBlock(CVector ArgCoors1,
                                        CVector ArgCoors2,
                                        bool bGangRoadBlock); // 0x3EF3C0
    static void ClearScriptRoadBlocks();                      // 0x3ED418
    // Width/VecAlongRoadBlock are only written on success.
    static bool GetRoadBlockNodeInfo(CNodeAddress Node, float& Width,
                                     CVector& VecAlongRoadBlock); // 0x3EDCA4
    static bool ClearSpaceForRoadBlockObject(CVector BoxMinTrans,
                                             CVector BoxMaxTrans); // 0x3EF280
};

VALIDATE_SIZE(CRoadBlocks, 0x1);
