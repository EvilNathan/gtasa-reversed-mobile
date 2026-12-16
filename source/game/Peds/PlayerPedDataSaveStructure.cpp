// CPlayerPedDataSaveStructure reimplementation from the arm64
// disassembly of the locked target build (Construct 0x576C80,
// Extract 0x576CDC). Status: reversed, NOT verified on device.
// Claims TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Canonical headers reused: CPlayerPedData (Core/PlayerInfo.h),
// CWanted (Core/Wanted.h, via the .cpp include below),
// CPedClothesDesc (Peds/PedClothesDesc.h). The only external
// call in either original body is memcpy@LIBC (PLT 0x21BD80,
// JUMP_SLOT GOT 0x83EF70, TERAMATI) for the 0x78-byte clothes
// block; everything else is plain field copies.
//
// Quirks kept: m_WantedLevel truncates eWantedLevel to one
// byte on Construct and zero-extends on Extract (the separate
// int32 m_nWantedLevel keeps full width); padding bytes
// 0x05..0x07 and 0x81..0x83 are written by neither body, so
// they carry whatever the buffer held into the save
// (INFERENSI consequence); no null checks on data, m_Wanted or
// m_pClothes; field order matches the original, which only
// matters under aliasing (INFERENSI).

#include "PlayerPedDataSaveStructure.h"

#include "../Core/Wanted.h" // CWanted (canonical)

#include <cstring>

void CPlayerPedDataSaveStructure::Construct(CPlayerPedData* data) {
    m_nWantedLevel = data->m_Wanted->m_nWantedLevel;
    m_WantedLevel =
        static_cast<uint8>(data->m_Wanted->m_WantedLevel);
    std::memcpy(&m_Clothes, data->m_pClothes, sizeof(m_Clothes));
    m_nChosenWeapon = data->m_nChosenWeapon;
    m_fMultiplier = data->m_Wanted->m_fMultiplier;
}

void CPlayerPedDataSaveStructure::Extract(CPlayerPedData* data) {
    data->m_Wanted->m_nWantedLevel = m_nWantedLevel;
    data->m_Wanted->m_WantedLevel =
        static_cast<eWantedLevel>(m_WantedLevel);
    std::memcpy(data->m_pClothes, &m_Clothes, sizeof(m_Clothes));
    data->m_nChosenWeapon = m_nChosenWeapon;
    data->m_Wanted->m_fMultiplier = m_fMultiplier;
}
