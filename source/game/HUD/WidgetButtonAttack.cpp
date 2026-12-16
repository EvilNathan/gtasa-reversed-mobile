#include "WidgetButtonAttack.h"

// CWidgetButtonAttack, reversed from libGTASA.so arm64
// 0x37444C..0x37461C (locked SHA-256 12527bfd...). Status:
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
// (HUD/HID.h: TOUCH=0, JOYPAD=1, KEYBOARD=2, TERAMATI there),
// which Widget.h's minimal CHID does not declare.
int32 GetInputType() asm("_ZN4CHID12GetInputTypeEv");
// CPedIntelligence::GetTaskJetPack() const 0x5B5C94; only
// null/non-null of the returned task pointer is tested.
void const* GetTaskJetPack(void const* intelligence)
    asm("_ZNK16CPedIntelligence14GetTaskJetPackEv");
} // namespace ext

namespace {
// Texture name per eWeaponType, table at 0x827190 in the
// original (47 entries, contents TERAMATI from the RELATIVE
// relocations; no symbol, so a local table here too). Only
// the types in the mask below ever reach the table; the
// "hud_throw" fillers for gun types are unreachable through
// GetTextureName but are kept as observed.
char const* const kWeaponTextures[47] = {
    "punch",           // 0
    "brassknuckle",    // 1
    "hud_golfclub",    // 2
    "hud_nightstick",  // 3
    "hud_knife",       // 4
    "hud_bat",         // 5
    "shovel",          // 6
    "hud_poolcue",     // 7
    "hud_katana",      // 8
    "hud_chainsaw",    // 9
    "hud_dildo1",      // 10
    "hud_dildo1",      // 11
    "hud_dildo2",      // 12
    "hud_dildo2",      // 13
    "hud_flowers",     // 14
    "hud_cane",        // 15
    "hud_throw",       // 16
    "hud_teargas",     // 17
    "hud_throw",       // 18
    "hud_throw",       // 19
    "hud_throw",       // 20
    "hud_throw",       // 21
    "hud_throw",       // 22
    "hud_throw",       // 23
    "hud_throw",       // 24
    "hud_throw",       // 25
    "hud_throw",       // 26
    "hud_throw",       // 27
    "hud_throw",       // 28
    "hud_throw",       // 29
    "hud_throw",       // 30
    "hud_throw",       // 31
    "hud_throw",       // 32
    "hud_throw",       // 33
    "hud_throw",       // 34
    "hud_throw",       // 35
    "hud_throw",       // 36
    "flamethrower",    // 37
    "hud_throw",       // 38
    "hud_throw",       // 39
    "hud_detonator",   // 40
    "hud_spraycan",    // 41
    "hud_extinguisher", // 42
    "hud_throw",       // 43
    "goggles",         // 44
    "goggles",         // 45
    "punch",           // 46
};
// Weapon types that get their table texture instead of the
// default "shoot": 0..18, 37, 39..42, 44..46 (TERAMATI, the
// 0x77A00007FFFF mask in the disassembly). Gun types
// 19..36, 38 and 43 fall through to "shoot".
const uint64 kTableWeaponMask = 0x77A00007FFFFULL;
} // namespace

// 0x37444C. Button flags are hardcoded to
// BUTTON_FLAGS_TURNS_RED (1), widget flags to 256 (no name
// declared in Widget.h's DWARF for this value; its meaning
// is BELUM TERBUKTI) and the mapping to HID_MAPPING_ATTACK
// (all TERAMATI).
CWidgetButtonAttack::CWidgetButtonAttack(
    char const* textureName, WidgetPosition const& pos)
    : CWidgetButton(textureName, pos, BUTTON_FLAGS_TURNS_RED,
                    256, HID_MAPPING_ATTACK) {}

// 0x374554. The current weapon's texture name, or "shoot"
// with no player ped, an out-of-range weapon type, or a
// weapon type outside the table mask (TERAMATI). The type
// is read as int32 from m_WeaponSlots[m_nCurrentWeapon]
// with no slot bounds check (TERAMATI quirk: a negative
// m_nCurrentWeapon reads before the slots).
char const* CWidgetButtonAttack::GetTextureName() {
    void* ped = ext::FindPlayerPed(-1);
    if (!ped)
        return "shoot";
    int8 currentWeapon = *reinterpret_cast<int8*>(
        static_cast<char*>(ped) + 0x8DC);
    int32 weaponType = *reinterpret_cast<int32*>(
        static_cast<char*>(ped) + currentWeapon * 0x20 +
        0x730);
    if (static_cast<uint32>(weaponType) > 46)
        return "shoot";
    if (!((kTableWeaponMask >> weaponType) & 1))
        return "shoot";
    return kWeaponTextures[weaponType];
}

// 0x374488. Base update, then the sprite texture is forced
// to GetTextureName() (inlined into Update in the original,
// DWARF call line 24, TERAMATI) and the HID mapping is
// rewritten every frame: HID_MAPPING_ATTACK, except with
// keyboard input (GetInputType() == 2) and a jetpack task,
// where it becomes HID_MAPPING_FLIGHT_PRIMARY_ATTACK (88)
// (TERAMATI). Quirks kept: FindPlayerPed(-1) is called up
// to three times, the third result and its
// m_pPedIntelligence are dereferenced with no null check,
// and the mapping store happens even when nothing changed.
void CWidgetButtonAttack::Update() {
    CWidgetButton::Update();
    SetTexture(m_Sprite,
               const_cast<char*>(GetTextureName()), true);
    HIDMapping mapping = HID_MAPPING_ATTACK;
    if (ext::GetInputType() == 2 && ext::FindPlayerPed(-1)) {
        void* intelligence = *reinterpret_cast<void**>(
            static_cast<char*>(ext::FindPlayerPed(-1)) +
            0x538);
        if (ext::GetTaskJetPack(intelligence))
            mapping = HID_MAPPING_FLIGHT_PRIMARY_ATTACK;
    }
    m_HIDMapping = mapping;
}
