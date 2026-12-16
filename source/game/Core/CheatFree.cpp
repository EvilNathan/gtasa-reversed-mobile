#include "CheatFree.h"

#include <strings.h> // strcasecmp (real libc, as in the original)

// CheatFree — reimplemented from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...c6af11), functions at
// 0x3C1240, 0x3C3718 and 0x3C486C..0x3C5364. Status: reversed,
// NOT yet verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI. Quirks are kept as-is and
// noted where they look like original bugs.
//
// External classes are declared minimally below with their
// original mangled names (same practice as Cheat.cpp): the
// canonical headers cannot be combined in one TU yet
// (Streaming.h's CRect/CVector2D via Entity.h collide with
// Sprite2d.h's copies pulled in by MobileSettings.h, and
// Physical.h's CCheat placeholder collides with Cheat.h —
// TERAMATI by trial compile). Dedupe is the coordinator's.

enum eWeaponType : int32;

class CPed {
public:
    // Canonical Ped.h: int32 return; the original discards it
    // here (TERAMATI), mangling is unaffected.
    int32 GiveWeapon(eWeaponType weapon, uint32 ammo, bool a);
};
CPed* FindPlayerPed(int32 player); // unmapped in ledger

class CStreaming {
public:
    static void RequestModel(int32 model, int32 flags);
    static void LoadAllRequestedModels(bool priorityOnly);
};

class CWidgetList {
public:
    int32 GetSelectedEntry(char* buffer);
};

class CTouchInterface {
public:
    static void* m_pWidgets[]; // 0x8D2010; entry 151 read here
};

class CHID {
public:
    static int32 GetInputType(); // HIDInputType in HID.h
};

// MobileSettings::settings entry view: stride 0x28, value at
// +0x10 (canonical MobileSettings.h, TERAMATI). Only the value
// fields of settings[3] (MS_SteerType, +0x88) and settings[9]
// (MS_TouchLayout, +0x178) are read here (TERAMATI offsets;
// index arithmetic INFERENSI from the canonical layout).
struct MobileSettingView {
    uint8 pad00[0x10];
    int32 value; // 0x10
    uint8 pad14[0x28 - 0x14];
};
VALIDATE_SIZE(MobileSettingView, 0x28);
VALIDATE_OFFSET(MobileSettingView, value, 0x10);

class MobileSettings {
public:
    static MobileSettingView settings[]; // 0x8BEB38
};

class CText {
public:
    uint16* Get(const char* key);
};
// 0xCA0888. Original symbol is plain `TheText` (TERAMATI
// symtab), not _Z7TheText as Cheat.cpp/Text.h declare it —
// integration conflict for the coordinator.
extern CText TheText asm("TheText");

class CHud {
public:
    static void SetHelpMessage(const char* key, uint16* text,
                               bool a, bool b, bool c, uint32 d);
};

class CMessages {
public:
    static void AddToPreviousBriefArray(const char* key,
                                        uint16* text, int32 n1,
                                        int32 n2, int32 n3,
                                        int32 n4, int32 n5,
                                        int32 n6, uint16* brief);
};

namespace {

// One weapon-slot table row. model2 == 0 means no second
// model request (only HandleSlotThrow entry 3 requests two,
// TERAMATI 0x3C4F2C: models 363 then 364).
struct SlotEntry {
    int32 model;
    int32 model2;
    int32 weapon;
    uint32 ammo;
};

// Shared tail of every HandleSlot* (TERAMATI, identical in
// all ten): read the selection from widget 151 with a stack
// buffer (frame 0x150, buffer at sp+0x14; exact buffer size
// BELUM TERBUKTI, 256 as in Cheat.cpp's handlers), ignore
// out-of-range selections, else request model(s) with flags
// 2, load, and give the weapon with ammo and flag true.
// Quirk kept: no null check on the widget pointer.
template <int32 N>
void HandleSlot(const SlotEntry (&table)[N]) {
    char buffer[256];
    const int32 selected =
        static_cast<CWidgetList*>(CTouchInterface::m_pWidgets[151])
            ->GetSelectedEntry(buffer);
    if (static_cast<uint32>(selected) >= static_cast<uint32>(N))
        return;
    const SlotEntry& entry = table[selected];
    CStreaming::RequestModel(entry.model, 2);
    if (entry.model2)
        CStreaming::RequestModel(entry.model2, 2);
    CStreaming::LoadAllRequestedModels(false);
    FindPlayerPed(-1)->GiveWeapon(
        static_cast<eWeaponType>(entry.weapon), entry.ammo, true);
}

} // namespace

// 0x3C1240. Always false in this build (TERAMATI); callers
// still branch on it, so the dead branches are original.
bool IsCheatMenuOpen() { return false; }

// 0x3C3718. Shows the help text unless `condition` names a
// PRINT_HELP_FOREVER_CONDITIONAL_* tag whose input condition
// is not met. Tag strings and the per-tag checks are
// TERAMATI (strcasecmp chain at 0x3C3740, jump table at
// 0x73F2A8); an unmatched condition falls through to showing
// (code 0 minus 0xA78 wraps past the switch range — quirk
// kept). Input types: 0 touch, 1 joypad, 2 keyboard
// (INFERENSI names from the tags). settings[9] is
// MS_TouchLayout (0 classic, 1 adapted), settings[3] is
// MS_SteerType (0 analog, 1 digital, 2 flick) — INFERENSI
// from the tag names, offsets TERAMATI.
void DebugHelpSystem(const char* condition, const char* textKey,
                     int32 time) {
    // The original compares against every tag unconditionally
    // and keeps the last match (csel chain, TERAMATI); with
    // distinct tags at most one can match.
    int32 code = 0;
    if (strcasecmp(condition,
                   "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH") == 0)
        code = 0xA78;
    if (strcasecmp(condition,
                   "PRINT_HELP_FOREVER_CONDITIONAL_HID") == 0)
        code = 0xA79;
    if (strcasecmp(condition,
                   "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH_CLASSIC") ==
        0)
        code = 0xA7A;
    if (strcasecmp(condition,
                   "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH_ADAPTED") ==
        0)
        code = 0xA7B;
    if (strcasecmp(condition,
                   "PRINT_HELP_FOREVER_CONDITIONAL_HID_JOYPAD") == 0)
        code = 0xA7C;
    if (strcasecmp(condition,
                   "PRINT_HELP_FOREVER_CONDITIONAL_HID_KEYBOARD") ==
        0)
        code = 0xA7D;
    if (strcasecmp(condition,
                   "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH_ANALOG") ==
        0)
        code = 0xA7E;
    if (strcasecmp(condition,
                   "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH_DIGITAL") ==
        0)
        code = 0xA7F;
    if (strcasecmp(condition,
                   "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH_FLICK") ==
        0)
        code = 0xA80;

    bool show = true;
    switch (code - 0xA78) {
        case 0: // TOUCH
            show = CHID::GetInputType() == 0;
            break;
        case 1: // HID: joypad or keyboard; note the original
                // calls GetInputType() twice on this path
                // (TERAMATI 0x3C385C/0x3C3868, quirk kept)
            show = CHID::GetInputType() == 1 ||
                   CHID::GetInputType() == 2;
            break;
        case 2: // TOUCH_CLASSIC (orr of both values, TERAMATI)
            show = (CHID::GetInputType() |
                    MobileSettings::settings[9].value) == 0;
            break;
        case 3: // TOUCH_ADAPTED
            show = CHID::GetInputType() == 0 &&
                   MobileSettings::settings[9].value == 1;
            break;
        case 4: // HID_JOYPAD
            show = CHID::GetInputType() == 1;
            break;
        case 5: // HID_KEYBOARD (shares case 1's tail, TERAMATI)
            show = CHID::GetInputType() == 2;
            break;
        case 6: // TOUCH_ANALOG (orr of both values, TERAMATI)
            show = (CHID::GetInputType() |
                    MobileSettings::settings[3].value) == 0;
            break;
        case 7: // TOUCH_DIGITAL
            show = CHID::GetInputType() == 0 &&
                   MobileSettings::settings[3].value == 1;
            break;
        case 8: // TOUCH_FLICK
            show = CHID::GetInputType() == 0 &&
                   MobileSettings::settings[3].value == 2;
            break;
        default: // unmatched condition: show (quirk, see above)
            break;
    }
    if (!show)
        return;
    // TERAMATI: addToBrief=false here, yet the brief array is
    // appended manually right after, and TheText.Get runs
    // twice. Both kept as-is.
    CHud::SetHelpMessage(textKey, TheText.Get(textKey), false,
                         true, false, static_cast<uint32>(time));
    CMessages::AddToPreviousBriefArray(textKey,
                                       TheText.Get(textKey), -1,
                                       -1, -1, -1, -1, -1, nullptr);
}

// Slot tables: {model, model2, weapon, ammo} per selected
// entry, TERAMATI from each function's case blocks (jump
// tables at 0x73F318/0x73F33C/0x73F34C/0x73F35C/0x73F374 map
// entries to blocks in table order). Entry order quirks are
// original: e.g. SMG lists weapon 32 before 28/29, Assault
// lists 31 before 30, Other runs 15,14,10,11,12,13.

// 0x3C486C. Melee ammo is 1, unlike every other slot's 500.
void HandleSlotMelee() {
    static const SlotEntry table[] = {
        {331, 0, 1, 1}, {336, 0, 5, 1}, {334, 0, 3, 1},
        {338, 0, 7, 1}, {333, 0, 2, 1}, {337, 0, 6, 1},
        {335, 0, 4, 1}, {339, 0, 8, 1}, {341, 0, 9, 1},
    };
    HandleSlot(table);
}

// 0x3C4A38
void HandleSlotHandguns() {
    static const SlotEntry table[] = {
        {346, 0, 22, 500}, {347, 0, 23, 500}, {348, 0, 24, 500},
    };
    HandleSlot(table);
}

// 0x3C4B20
void HandleSlotSubmachineGuns() {
    static const SlotEntry table[] = {
        {372, 0, 32, 500}, {352, 0, 28, 500}, {353, 0, 29, 500},
    };
    HandleSlot(table);
}

// 0x3C4C08
void HandleSlotShotguns() {
    static const SlotEntry table[] = {
        {349, 0, 25, 500}, {350, 0, 26, 500}, {351, 0, 27, 500},
    };
    HandleSlot(table);
}

// 0x3C4CF0
void HandleSlotAssaultRifles() {
    static const SlotEntry table[] = {
        {356, 0, 31, 500}, {355, 0, 30, 500},
    };
    HandleSlot(table);
}

// 0x3C4DAC
void HandleSlotLongRifles() {
    static const SlotEntry table[] = {
        {357, 0, 33, 500}, {358, 0, 34, 500},
    };
    HandleSlot(table);
}

// 0x3C4E68. Entry 3 requests two models (363, 364) before
// loading — the only two-model entry in any slot.
void HandleSlotThrow() {
    static const SlotEntry table[] = {
        {344, 0, 18, 500}, {342, 0, 16, 500},
        {343, 0, 17, 500}, {363, 364, 39, 500},
    };
    HandleSlot(table);
}

// 0x3C4F8C
void HandleSlotArtillery() {
    static const SlotEntry table[] = {
        {361, 0, 37, 500}, {362, 0, 38, 500},
        {359, 0, 35, 500}, {360, 0, 36, 500},
    };
    HandleSlot(table);
}

// 0x3C50A4
void HandleSlotEquipment() {
    static const SlotEntry table[] = {
        {365, 0, 41, 500}, {367, 0, 43, 500}, {366, 0, 42, 500},
        {371, 0, 46, 500}, {369, 0, 45, 500}, {368, 0, 44, 500},
    };
    HandleSlot(table);
}

// 0x3C5204
void HandleSlotOther() {
    static const SlotEntry table[] = {
        {326, 0, 15, 500}, {325, 0, 14, 500}, {321, 0, 10, 500},
        {322, 0, 11, 500}, {323, 0, 12, 500}, {324, 0, 13, 500},
    };
    HandleSlot(table);
}
