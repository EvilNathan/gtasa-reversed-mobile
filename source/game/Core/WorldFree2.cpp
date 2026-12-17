// WorldFree2 — see WorldFree2.h for scope/status. Bodies
// follow the arm64 disassembly of the locked target build
// function by function; addresses in comments are the
// original entry points. Status: reversed, NOT verified.
#include "WorldFree2.h"

// CPlayerPedData::~CPlayerPedData (0x4F125C, reversed
// elsewhere). The canonical PlayerInfo.h cannot be included
// here (it defines a second, full CPlayerInfo next to the
// partial one in World.h), so the destructor is declared by
// its original mangled name and called on the opaque
// m_playerPedData subobject at CPlayerInfo+0x08 (size 0xD8,
// TERAMATI; layout pinned by VALIDATE_SIZE in World.h).
extern void CPlayerPedDataDtor(void* self)
    asm("_ZN14CPlayerPedDataD1Ev");

// Layout pins for the strides/counts the original loops use
// (TERAMATI: 0x1D8 / 0x10 / 0x18 / 0x08 element strides,
// 2 / 14400 / 256 / 900 elements).
VALIDATE_SIZE(CPlayerInfo, 0x1D8);
VALIDATE_SIZE(CSector, 0x10);
VALIDATE_SIZE(CRepeatSector, 0x18);
VALIDATE_SIZE(CPtrListSingleLink, 0x8);
VALIDATE_SIZE(CPtrListDoubleLink, 0x8);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPlayerInfo, m_playerPedData, 0x8);
VALIDATE_OFFSET(CSector, m_buildingPtrListArray, 0x0);
VALIDATE_OFFSET(CSector, m_dummyPtrListArray, 0x8);
VALIDATE_OFFSET(CRepeatSector, m_ptrListArray, 0x0);
#pragma GCC diagnostic pop

// 0x235AA8: ~CPlayerPedData on Players[1], then Players[0]
// (unrolled in the original; no ~CPlayerInfo call).
extern "C" void WorldFree2GlobalArrayDtor() {
    CPlayerPedDataDtor(&CWorld::Players[1].m_playerPedData);
    CPlayerPedDataDtor(&CWorld::Players[0].m_playerPedData);
}

// 0x235AD4: sectors 14399..0, dummy Flush before building
// Flush per sector.
extern "C" void WorldFree2GlobalArrayDtor4() {
    for (int32 i = 14399; i >= 0; i--) {
        CWorld::ms_aSectors[i].m_dummyPtrListArray.Flush();
        CWorld::ms_aSectors[i].m_buildingPtrListArray.Flush();
    }
}

// 0x235B24: repeat sectors 255..0, lists [2], [1], [0].
extern "C" void WorldFree2GlobalArrayDtor6() {
    for (int32 i = 255; i >= 0; i--) {
        CWorld::ms_aRepeatSectors[i].m_ptrListArray[2].Flush();
        CWorld::ms_aRepeatSectors[i].m_ptrListArray[1].Flush();
        CWorld::ms_aRepeatSectors[i].m_ptrListArray[0].Flush();
    }
}

// 0x235B74: LOD lists 899..0.
extern "C" void WorldFree2GlobalArrayDtor8() {
    for (int32 i = 899; i >= 0; i--)
        CWorld::ms_aLodPtrLists[i].Flush();
}
