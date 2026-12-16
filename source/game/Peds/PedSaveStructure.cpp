// CPedSaveStructure reimplementation from the arm64
// disassembly of the locked target build (Construct
// 0x576758, Extract 0x576960). Status: reversed, NOT
// verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Canonical headers reused: Ped.h (CPed/CWeapon/CPedFlags
// layouts and the GiveWeapon/SetCharCreatedBy/
// SetCurrentWeapon declarations, all reversed) and
// Core/Streaming.h (CStreaming::RequestModel /
// LoadAllRequestedModels, reversed). CWeaponInfo::
// GetWeaponInfo and CEntryExitManager::mp_poolEntryExits
// are asm-labelled externals because WeaponInfo.h /
// EntryExitManager.h collide with Ped.h (duplicate
// eWeaponType/CWeapon, duplicate CRect); field offsets are
// the canonical ones from those headers: CWeaponInfo
// m_modelId +0xC, m_modelId2 +0x10; CEntryExit areacode
// +0x32, pLink +0x38, size 0x40; CEntryExitPool m_pObjects
// +0x0, m_aFlags +0x8. IsMissionSave is the byte global at
// 0xC885F5 (owning TU not yet reversed).
//
// Quirks kept: weapon slots are raw 0x1C copies (padding
// and the low half of m_pWeaponFxSys included, never read
// back); padding bytes 0x187/0x18E/0x18F and the word at
// 0x1A0 are untouched by both bodies; Construct stores the
// entry-exit pool index of m_pLastEntryExit itself, gated
// on the area code of its pLink when linked; Extract
// writes m_nCurrentWeapon directly and again through
// SetCurrentWeapon after the weapons loop; ped flags are
// restored only when IsMissionSave, but bUsingMobilePhone
// is cleared unconditionally; GetWeaponInfo is called
// twice per weapon (once per model id) and
// LoadAllRequestedModels(false) runs after each single
// model request; GiveWeapon's return is ignored and the
// saved ammo-in-clip is written into slot i regardless of
// where GiveWeapon actually put the weapon; an entry-exit
// index whose pool flag byte is negative (free slot), or
// exactly -1, resolves to nullptr with no bounds check.

#include "PedSaveStructure.h"

#include "../Core/Streaming.h" // CStreaming

#include <cmath>
#include <cstdint>
#include <cstring>

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
EXT(void*, ext_GetWeaponInfo,
    "_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea",
    (eWeaponType, int8));
extern void* ext_mp_poolEntryExits
    __asm__("_ZN17CEntryExitManager17mp_poolEntryExitsE");
extern uint8 ext_IsMissionSave __asm__("IsMissionSave");

namespace {

template <typename T>
T& fieldAt(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) +
                                 offset);
}

} // namespace

void CPedSaveStructure::Construct(CPed* ped) {
    if (ped->m_pMat) {
        m_vecPos = CVector(ped->m_pMat->tx, ped->m_pMat->ty,
                           ped->m_pMat->tz);
        m_fHeading = atan2f(-ped->m_pMat->xy, ped->m_pMat->yy);
    } else {
        m_vecPos = ped->m_transform.m_translate;
        m_fHeading = ped->m_transform.m_heading;
    }
    m_fHealth = ped->m_nHealth;
    m_fArmour = ped->m_nArmour;
    m_nCharCreatedBy = ped->CharCreatedBy;
    m_nCurrentWeapon = ped->m_nCurrentWeapon;
    m_nAreaCode = ped->m_areaCode;
    m_nExtraMeleeCombo = ped->m_nExtraMeleeCombo;
    m_nExtraMeleeComboFlags = ped->m_nExtraMeleeComboFlags;
    m_nLastEntryExitIndex = -1;
    std::memcpy(&m_nPedFlags, &ped->m_nPedFlags,
                sizeof(m_nPedFlags));
    if (ped->m_pLastEntryExit) {
        void* entryExit = ped->m_pLastEntryExit;
        void* linked = fieldAt<void*>(entryExit, 0x38); // pLink
        if (!linked)
            linked = entryExit;
        if (fieldAt<uint8>(linked, 0x32) != 0) { // areacode
            void* objects = fieldAt<void*>(ext_mp_poolEntryExits,
                                           0x0); // m_pObjects
            // Logical shift of the pointer difference, as in
            // the original (lsr), truncated to int32.
            m_nLastEntryExitIndex = static_cast<int32>(
                (reinterpret_cast<std::uintptr_t>(entryExit) -
                 reinterpret_cast<std::uintptr_t>(objects)) >>
                6); // CEntryExit size 0x40
        }
    }
    for (int i = 0; i < 13; i++)
        std::memcpy(&m_aWeapons[i], &ped->m_WeaponSlots[i],
                    sizeof(WeaponSave));
}

void CPedSaveStructure::Extract(CPed* ped) {
    if (ped->m_pMat) {
        ped->m_pMat->tx = m_vecPos.x;
        ped->m_pMat->ty = m_vecPos.y;
        ped->m_pMat->tz = m_vecPos.z;
    } else {
        ped->m_transform.m_translate = m_vecPos;
    }
    ped->m_fDesiredHeading = m_fHeading;
    ped->m_fCurrentHeading = m_fHeading;
    ped->m_nHealth = m_fHealth;
    ped->m_nArmour = m_fArmour;
    ped->m_nCurrentWeapon = m_nCurrentWeapon;
    ped->SetCharCreatedBy(m_nCharCreatedBy);
    ped->m_nExtraMeleeCombo = m_nExtraMeleeCombo;
    ped->m_nExtraMeleeComboFlags = m_nExtraMeleeComboFlags;
    if (ext_IsMissionSave)
        std::memcpy(&ped->m_nPedFlags, &m_nPedFlags,
                    sizeof(m_nPedFlags));
    ped->m_nPedFlags.bUsingMobilePhone = false;
    for (int i = 0; i < 13; i++) {
        const WeaponSave& weapon = m_aWeapons[i];
        if (weapon.m_eWeaponType == WEAPONTYPE_UNARMED)
            continue;
        // Two GetWeaponInfo calls, one per model id, and a
        // full load after each request (quirks TERAMATI).
        void* info = ext_GetWeaponInfo(weapon.m_eWeaponType, 1);
        int32 modelId = fieldAt<int32>(info, 0xC);
        if (modelId != -1) {
            CStreaming::RequestModel(modelId, 8);
            CStreaming::LoadAllRequestedModels(false);
        }
        info = ext_GetWeaponInfo(weapon.m_eWeaponType, 1);
        int32 modelId2 = fieldAt<int32>(info, 0x10);
        if (modelId2 != -1) {
            CStreaming::RequestModel(modelId2, 8);
            CStreaming::LoadAllRequestedModels(false);
        }
        ped->GiveWeapon(weapon.m_eWeaponType,
                        static_cast<uint32>(weapon.m_nAmmoTotal),
                        false);
        ped->m_WeaponSlots[i].m_nAmmoInClip =
            weapon.m_nAmmoInClip;
    }
    ped->SetCurrentWeapon(static_cast<int>(m_nCurrentWeapon));
    ped->m_areaCode = m_nAreaCode;
    void* entryExit = nullptr;
    if (m_nLastEntryExitIndex != -1) {
        int8* flags = fieldAt<int8*>(ext_mp_poolEntryExits,
                                     0x8); // m_aFlags
        if (flags[m_nLastEntryExitIndex] >= 0) {
            uint8* objects = fieldAt<uint8*>(
                ext_mp_poolEntryExits, 0x0); // m_pObjects
            entryExit = objects +
                        (static_cast<int64>(m_nLastEntryExitIndex)
                         << 6); // CEntryExit size 0x40; signed,
                                // index < -1 is not rejected
        }
    }
    ped->m_pLastEntryExit =
        reinterpret_cast<CEntryExit*>(entryExit);
}
