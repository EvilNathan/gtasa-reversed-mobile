#pragma once

#include "../../core/Types.h"
#include "../Core/PlayerInfo.h" // CPlayerPedData (canonical)
#include "PedClothesDesc.h"     // CPedClothesDesc (canonical, 0x78)

// CPlayerPedDataSaveStructure — original declared in
// Core/player.h:161 (DWARF, byte_size 0x88), bodies in
// SaveLoad/savegame_overlay.cpp. Both ledger rows
// (Construct 0x576C80, Extract 0x576CDC, 92 bytes each) are
// reimplemented in PlayerPedDataSaveStructure.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11, verified before starting).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// No integration conflicts found: nothing else in source/ or
// tests/ defines or stubs this class (TERAMATI, grep). The
// implicit default ctor is artificial/inlined in the original
// (DWARF; call sites 0x5773A8/0x5774D0 in CPlayerPed::Save/Load
// call only the CPedClothesDesc ctor on m_Clothes), which the
// member layout below reproduces: m_Clothes is zeroed, every
// other field (and the padding) is left uninitialised.

class CPlayerPedDataSaveStructure {
public:
    int32 m_nWantedLevel;   // 0x00 (player.h:165)
    uint8 m_WantedLevel;    // 0x04 (player.h:166)
    // 0x05..0x07 padding, never touched by either body
    CPedClothesDesc m_Clothes; // 0x08 (player.h:167)
    int8 m_nChosenWeapon;   // 0x80 (player.h:168)
    // 0x81..0x83 padding, never touched by either body
    float m_fMultiplier;    // 0x84 (player.h:169)

    // 0x576C80. Copies, in this order (TERAMATI):
    // data->m_Wanted->m_nWantedLevel, the low byte of
    // data->m_Wanted->m_WantedLevel (eWantedLevel truncated to
    // uint8, quirk), all 0x78 bytes of *data->m_pClothes via
    // memcpy, data->m_nChosenWeapon, and
    // data->m_Wanted->m_fMultiplier (bit copy). No null checks:
    // m_Wanted/m_pClothes are dereferenced unconditionally.
    void Construct(CPlayerPedData* data);

    // 0x576CDC. Exact inverse, same order: m_WantedLevel is
    // zero-extended back into the eWantedLevel (ldrb + 32-bit
    // store, TERAMATI), so a truncated/negative original value
    // does not round-trip (quirk). No null checks either.
    void Extract(CPlayerPedData* data);
};

VALIDATE_SIZE(CPlayerPedDataSaveStructure, 0x88);
VALIDATE_OFFSET(CPlayerPedDataSaveStructure, m_nWantedLevel, 0x0);
VALIDATE_OFFSET(CPlayerPedDataSaveStructure, m_WantedLevel, 0x4);
VALIDATE_OFFSET(CPlayerPedDataSaveStructure, m_Clothes, 0x8);
VALIDATE_OFFSET(CPlayerPedDataSaveStructure, m_nChosenWeapon, 0x80);
VALIDATE_OFFSET(CPlayerPedDataSaveStructure, m_fMultiplier, 0x84);
