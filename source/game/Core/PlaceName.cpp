#include "PlaceName.h"

#include <cstring>

#include "../Control/EntryExitManager.h" // CEntryExitManager, CVector

// Reimplemented from arm64 disassembly of the locked target
// build (SHA-256 12527bfd...c6af11):
//   ctor 0x504958, Init 0x504964, GetForMap 0x504970,
//   Process 0x504A40, Display 0x504B78,
//   ProcessAfterFrontEndShutDown 0x504B98.
//
// Externals (TERAMATI from PLT/GOT relocations):
//   CWorld::Players 0xBDC738 (stride 0x1D8, pPed at +0x00),
//   CWorld::PlayerInFocus 0xBDCAE8 (uint8, index unchecked),
//   CGame::currArea 0xBC2418 (int32; DWARF eVisibleArea),
//   CHud::m_ZoneState 0xC20D88, CHud::m_pLastZoneName
//   0xC1FA50, CHud::SetZoneName(uint16*, uint8) 0x51C3A4,
//   CZone::GetTranslatedName() 0x512058 (still unmapped),
//   CTheZones::FindSmallestZoneForPosition(const CVector*,
//   uint8) 0x512F40, CEntryExitManager::
//   GetPositionRelativeToOutsideWorld(CVector&) 0x3CC0E4.
// CHud/CWorld/CGame are reached by asm label because their
// canonical headers cannot be included next to Zones.h /
// EntryExitManager.h (duplicate CRect/CVector2D/eLevelName;
// see PlaceName.h). No class is redefined here.
//
// Player position (TERAMATI offsets; names from Peds/Ped.h
// and Core/Placeable.h): ped byte +0x585 bit 0 is
// CPedFlags::bInVehicle (m_nPedFlags at +0x584, bit 8); when
// set, the position entity is m_pMyVehicle (+0x708), else
// the ped itself. Position is m_pMat->t (+0x18 matrix,
// translation at +0x30) when a matrix exists, else
// m_transform.m_translate (+0x08). No null checks on the
// vehicle/matrix chain beyond that choice.

extern char ext_Players[] asm("_ZN6CWorld7PlayersE");
extern uint8 ext_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern int32 ext_currArea asm("_ZN5CGame8currAreaE");
extern int32 ext_ZoneState asm("_ZN4CHud11m_ZoneStateE");
extern uint16* ext_pLastZoneName asm("_ZN4CHud15m_pLastZoneNameE");
extern void ext_SetZoneName(uint16* name, uint8 force)
    asm("_ZN4CHud11SetZoneNameEPth");
extern uint16* ext_GetTranslatedName(CZone* zone)
    asm("_ZN5CZone17GetTranslatedNameEv");

namespace {

void* PlayerPed() {
    return *reinterpret_cast<void**>(ext_Players +
                                     ext_PlayerInFocus * 0x1D8);
}

// Dereferences ped (and its vehicle when bInVehicle) without
// a null check, exactly like Process; GetForMap checks first.
CVector PlayerPosition(void* ped) {
    const char* entity = static_cast<const char*>(ped);
    if (entity[0x585] & 1)
        entity = *reinterpret_cast<const char* const*>(entity + 0x708);
    const char* matrix =
        *reinterpret_cast<const char* const*>(entity + 0x18);
    const char* src = matrix != nullptr ? matrix + 0x30 : entity + 0x8;
    CVector pos;
    std::memcpy(&pos, src, sizeof(pos));
    return pos;
}

} // namespace

CPlaceName::CPlaceName() : pNavZone(nullptr), Timer(0) {}

void CPlaceName::Init() {
    pNavZone = nullptr;
    Timer = 0;
}

uint16* CPlaceName::GetForMap(float x, float y) {
    CVector pos(0.0f, 0.0f, 0.0f);
    if (void* ped = PlayerPed()) {
        pos = PlayerPosition(ped);
        CEntryExitManager::GetPositionRelativeToOutsideWorld(pos);
    }
    // Only x/y are overwritten: z stays the (outside-world)
    // player z, or 0 with no ped (TERAMATI quirk).
    pos.x = x;
    pos.y = y;
    CZone* zone = CTheZones::FindSmallestZoneForPosition(&pos, 0);
    // No null check on zone, as in the original.
    return ext_GetTranslatedName(zone);
}

void CPlaceName::Process() {
    // No ped null check here, unlike GetForMap (TERAMATI
    // quirk: crashes with no player ped).
    CVector pos = PlayerPosition(PlayerPed());
    CEntryExitManager::GetPositionRelativeToOutsideWorld(pos);
    CZone* zone = CTheZones::FindSmallestZoneForPosition(&pos, 0);

    if (zone == nullptr) {
        pNavZone = nullptr;
        Timer = 0;
        // Falls into the switch path below, which immediately
        // overwrites Timer with 250 (TERAMATI quirk).
    }

    bool keep = false;
    if (zone != nullptr) {
        const int32 currArea = ext_currArea;
        if (pNavZone != nullptr &&
            !(zone != pNavZone && currArea == 0))
            keep = true; // same zone, or indoors (currArea != 0)
        else if (pNavZone != nullptr &&
                 zone->TextLabel == pNavZone->TextLabel)
            keep = true; // different zone, same text label
    }

    if (keep) {
        if (Timer != 0)
            Timer--; // saturates at 0, never wraps
        ext_SetZoneName(ext_GetTranslatedName(pNavZone), 0);
    } else {
        pNavZone = zone;
        Timer = 250;
        ext_SetZoneName(zone != nullptr ? ext_GetTranslatedName(zone)
                                        : nullptr,
                        0);
    }
}

void CPlaceName::Display() {
    ext_SetZoneName(pNavZone != nullptr
                        ? ext_GetTranslatedName(pNavZone)
                        : nullptr,
                    0);
}

void CPlaceName::ProcessAfterFrontEndShutDown() {
    ext_ZoneState = 0;
    ext_pLastZoneName = nullptr;
    Timer = 250;
    // pNavZone deliberately not cleared (TERAMATI quirk).
}
