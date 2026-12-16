#include "WidgetButtonVCShoot.h"

// CWidgetButtonVCShoot, reversed from libGTASA.so arm64
// 0x3764C4..0x3765F8 (locked SHA-256 12527bfd...). Status:
// reversed, NOT verified on device. Quirks of the original
// are kept and noted inline.

namespace ext { // external symbols, original mangled names
// FindPlayerPed(int) 0x4EFAE0. Returns CPed*; only the
// m_pPedIntelligence pointer at +0x538, the weapon slots at
// +0x730 (stride 0x20, eWeaponType int32 at slot +0x00) and
// m_nCurrentWeapon (int8) at +0x8DC are read here (offsets
// TERAMATI, see Peds/Ped.h), so the type stays void*.
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
// CHID::GetInputType() 0x3472C8; returns HIDInputType
// (HUD/HID.h: TOUCH=0, JOYPAD=1, KEYBOARD=2, TERAMATI
// there), which Widget.h's minimal CHID does not declare.
int32 GetInputType() asm("_ZN4CHID12GetInputTypeEv");
// CPedIntelligence::GetTaskJetPack() const 0x5B5C94; only
// null/non-null of the returned task pointer is tested.
void const* GetTaskJetPack(void const* intelligence)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
} // namespace ext

// 0x3764C4. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1), widget flags to 256 (no name
// declared in Widget.h's DWARF for this value; its meaning
// is BELUM TERBUKTI) and the mapping to HID_MAPPING_ATTACK
// (all TERAMATI).
CWidgetButtonVCShoot::CWidgetButtonVCShoot(
    char const* pszSprite, WidgetPosition const& WidgetPos)
    : CWidgetButton(pszSprite, WidgetPos,
                    BUTTON_FLAGS_TURNS_RED, 256,
                    HID_MAPPING_ATTACK) {}

// 0x376500. Base update, then the sprite texture is set
// (force=false, TERAMATI: unlike CWidgetButtonAttack's
// forced update) to "hud_camera" while the current weapon
// type is 43 (WEAPONTYPE_CAMERA, Weapons/Weapon.h) and to
// "shoot" otherwise, including with no player ped. The HID
// mapping is then rewritten every frame: HID_MAPPING_ATTACK,
// except with keyboard input (GetInputType() == 2) and a
// jetpack task, where it becomes
// HID_MAPPING_FLIGHT_SECONDARY_ATTACK (89) (TERAMATI;
// Attack uses the primary, 88). Quirks kept:
// FindPlayerPed(-1) is called up to four times, the second
// and fourth results (and the fourth's m_pPedIntelligence)
// are dereferenced with no null check, the weapon slot
// index is used with no bounds check, and the mapping store
// happens even when nothing changed.
void CWidgetButtonVCShoot::Update() {
    CWidgetButton::Update();
    char const* texture = "shoot";
    if (ext::FindPlayerPed(-1)) {
        void* ped = ext::FindPlayerPed(-1);
        int8 currentWeapon = *reinterpret_cast<int8*>(
            static_cast<char*>(ped) + 0x8DC);
        int32 weaponType = *reinterpret_cast<int32*>(
            static_cast<char*>(ped) + currentWeapon * 0x20 +
            0x730);
        if (weaponType == 43) // WEAPONTYPE_CAMERA
            texture = "hud_camera";
    }
    SetTexture(m_Sprite, const_cast<char*>(texture), false);
    HIDMapping mapping = HID_MAPPING_ATTACK;
    if (ext::GetInputType() == 2 && ext::FindPlayerPed(-1)) {
        void* intelligence = *reinterpret_cast<void**>(
            static_cast<char*>(ext::FindPlayerPed(-1)) +
            0x538);
        if (ext::GetTaskJetPack(intelligence))
            mapping = HID_MAPPING_FLIGHT_SECONDARY_ATTACK;
    }
    m_HIDMapping = mapping;
}
