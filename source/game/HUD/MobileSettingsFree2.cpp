#include "MobileSettingsFree2.h"

// Reversed from libGTASA.so arm64 (locked SHA-256 12527bfd...).
// Status: reversed, NOT verified on device.

// 0x4F4200 (24 bytes; DWARF decl Core/Renderer.cpp:128, bool).
// TERAMATI: returns settings[MS_Visuals].value != 0 — the
// inlined MobileSettings::Get(0) at +0x10 of settings[0].
// Quirk: ANY nonzero value (including negative, and values
// above the 0..3 setup range) allows fog; there is no
// threshold or clamp. INFERENSI: source was
// `return MobileSettings::Get(MS_Visuals) != 0;` or equivalent
// truthiness of the int.
bool AllowDistanceFog() {
    return MobileSettings::settings[MS_Visuals].value != 0;
}

// 0x6DDDF4 (56 bytes; DWARF decl Renderer/Shadows.cpp:598,
// bool, param `type` int32). TERAMATI: false unless
// settings[MS_Shadows].value == 2 (inlined Get(5) at
// settings+0xD8) AND type, compared UNSIGNED, is <= 11
// (so negative types are rejected); then bit `type` of the
// mask 0xE03 decides: true only for type 0, 1, 9, 10, 11.
// Quirks: Shadows values other than exactly 2 (incl. >2)
// disable advanced shadows for every type; the shift count
// is masked with 0xFFF in the original, unobservable after
// the <=11 gate. What entity `type` values 0/1/9/10/11 mean
// is BELUM TERBUKTI from this TU.
bool UseAdvancedShadows(int32 type) {
    if (MobileSettings::settings[MS_Shadows].value != 2)
        return false;
    if (static_cast<uint32>(type) > 11)
        return false;
    return (0xE03 >> type) & 1;
}
