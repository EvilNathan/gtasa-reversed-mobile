#include "NetMessagesFree.h"

// NetMessagesFree — reimplemented from the arm64 disassembly
// of the locked target build (SHA-256 12527bfd...c6af11,
// verified), functions at 0x539168, 0x539198 and 0x5391AC.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI. Quirks
// are kept as-is and noted where they look like original
// bugs.
//
// Layout reached by ApplyPanelDamageToCar (TERAMATI):
// car+0x76C is the panel word = CAutomobile::Damage (+0x758,
// Automobile.h) + CDamageManager::m_Panels (+0x14,
// Automobile.h's CDamageManager). The canonical headers
// already VALIDATE these; repeated here so this TU pins the
// exact offsets it depends on.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CAutomobile, Damage, 0x758);
#pragma GCC diagnostic pop
VALIDATE_SIZE(CDamageManager, 0x18);
VALIDATE_OFFSET(CDamageManager, m_Panels, 0x14);
static_assert(0x758 + 0x14 == 0x76C, "panel word offset");

// 0x539168. Scan CBArray[0..44] (loop bound cmp #0x2c with
// the check before the increment, TERAMATI — all 45 entries
// are examined, including the last). Returns the matching
// index, or 0 when nothing matches; a match at index 0 also
// returns 0 (quirk, see header).
uint8 FindCBFunctionID(CAnimBlendAssocationCallback callback) {
    for (int32 i = 0; i < 45; i++) {
        if (CBArray[i] == callback)
            return static_cast<uint8>(i);
    }
    return 0;
}

// 0x539198. CBArray[id & 0xFF], no bounds check against the
// 45-entry table (TERAMATI, quirk kept).
CAnimBlendAssocationCallback FindCBFunction(uint8 id) {
    return CBArray[id & 0xFF];
}

// 0x5391AC. The original is unrolled per panel; this loop is
// the same sequence (TERAMATI): panels in order 0..6, each
// nibble compared against the car's current m_Panels —
// reloaded after every notification call, so a callee that
// rewrites m_Panels affects the remaining panels — written
// before the notification, and notified via SetPanelDamage
// (0, 1, 4), SetBumperDamage (5, 6) or not at all (2, 3, the
// rear panels; quirk kept). `flag` is forwarded unchanged
// (masked to 1 bit at each call site, TERAMATI — that is
// just the bool ABI). Nibbles above panel 6 are never read
// from `panels` nor written to the car.
void ApplyPanelDamageToCar(uint32 panels, CAutomobile* car,
                           bool flag) {
    for (int32 panel = 0; panel < MAX_PANELS; panel++) {
        const uint32 mask = 0xFu << (panel * 4);
        const uint32 current = car->Damage.m_Panels;
        if (((current ^ panels) & mask) == 0)
            continue;
        car->Damage.m_Panels =
            (current & ~mask) | (panels & mask);
        switch (panel) {
            case FRONT_LEFT_PANEL:
            case FRONT_RIGHT_PANEL:
            case WINDSCREEN_PANEL:
                car->SetPanelDamage(
                    static_cast<ePanels>(panel), flag);
                break;
            case FRONT_BUMPER:
            case REAR_BUMPER:
                car->SetBumperDamage(
                    static_cast<ePanels>(panel), flag);
                break;
            default: // REAR_LEFT_PANEL, REAR_RIGHT_PANEL
                break;
        }
    }
}
