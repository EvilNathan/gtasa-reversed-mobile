// Host tests for the Control/cheat.cpp free functions
// (CheatFree, reversed, not device-verified). Weak out-of-line
// stubs first for already-reversed external symbols, strong
// inert stub for the not-yet-reversed one (FindPlayerPed,
// ledger unmapped at writing). No libc/libm/std::/new/delete/
// vtable/typeinfo stubs: strcasecmp is the real one.

#undef NDEBUG
#include "../source/game/Core/CheatFree.h"

#include <cstdio>
#include <cstring>
#include <string>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// Controllable stub state / call log.
static std::vector<std::string> log_;
static int32 ctlSelected = 0;
static int32 ctlInputType = 0;
static int32 ctlInputCalls = 0;
static char fakeWidget[16];
static char fakePed[16];
static uint16 fakeText[4] = {1, 2, 3, 0};

static void Log(const char* name, long a = 0, long b = 0,
                long c = 0) {
    char buf[128];
    std::snprintf(buf, sizeof(buf), "%s(%ld,%ld,%ld)", name, a, b,
                  c);
    log_.emplace_back(buf);
}
static bool LogEq(std::vector<std::string> want) {
    if (log_ == want)
        return true;
    std::printf("log mismatch:\n got:");
    for (auto& s : log_)
        std::printf(" %s", s.c_str());
    std::printf("\n want:");
    for (auto& s : want)
        std::printf(" %s", s.c_str());
    std::printf("\n");
    return false;
}

// ---- external storage (data symbols, defined here) ----
void* g_widgets[190] asm("_ZN15CTouchInterface10m_pWidgetsE");
struct SettingView {
    uint8 pad[0x10];
    int32 value;
    uint8 pad2[0x28 - 0x14];
};
SettingView g_settings[37] asm("_ZN14MobileSettings8settingsE");
alignas(16) char g_theText[0xAB0] asm("TheText");

// ---- weak stubs: reversed externals ----
__attribute__((weak)) int32 stubGetSelectedEntry(void* self,
                                                 char* buffer)
    asm("_ZN11CWidgetList16GetSelectedEntryEPc");
__attribute__((weak)) int32 stubGetSelectedEntry(void* self,
                                                 char* buffer) {
    CHECK(self == fakeWidget);
    std::strcpy(buffer, "entry");
    Log("GetSelectedEntry");
    return ctlSelected;
}
__attribute__((weak)) void stubRequestModel(int32 model,
                                            int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
__attribute__((weak)) void stubRequestModel(int32 model,
                                            int32 flags) {
    Log("RequestModel", model, flags);
}
__attribute__((weak)) void stubLoadAll(bool priority)
    asm("_ZN10CStreaming22LoadAllRequestedModelsEb");
__attribute__((weak)) void stubLoadAll(bool priority) {
    Log("LoadAll", priority);
}
__attribute__((weak)) int32 stubGiveWeapon(void* self,
                                           int32 weapon,
                                           uint32 ammo, bool a)
    asm("_ZN4CPed10GiveWeaponE11eWeaponTypejb");
__attribute__((weak)) int32 stubGiveWeapon(void* self,
                                           int32 weapon,
                                           uint32 ammo, bool a) {
    CHECK(self == fakePed);
    Log("GiveWeapon", weapon, ammo, a);
    return 0;
}
__attribute__((weak)) int32 stubGetInputType()
    asm("_ZN4CHID12GetInputTypeEv");
__attribute__((weak)) int32 stubGetInputType() {
    ctlInputCalls++;
    return ctlInputType;
}
__attribute__((weak)) uint16* stubTextGet(void* self,
                                          const char* key)
    asm("_ZN5CText3GetEPKc");
__attribute__((weak)) uint16* stubTextGet(void* self,
                                          const char* key) {
    CHECK(self == g_theText);
    Log("TextGet");
    CHECK(std::strcmp(key, "HELP_KEY") == 0);
    return fakeText;
}
__attribute__((weak)) void stubSetHelp(const char* key,
                                       uint16* text, bool a,
                                       bool b, bool c, uint32 d)
    asm("_ZN4CHud14SetHelpMessageEPKcPtbbbj");
__attribute__((weak)) void stubSetHelp(const char* key,
                                       uint16* text, bool a,
                                       bool b, bool c, uint32 d) {
    CHECK(std::strcmp(key, "HELP_KEY") == 0);
    CHECK(text == fakeText);
    Log("SetHelp", a, b, c);
    Log("SetHelpTime", d);
}
__attribute__((weak)) void stubAddBrief(const char* key,
                                        uint16* text, int32 n1,
                                        int32 n2, int32 n3,
                                        int32 n4, int32 n5,
                                        int32 n6, uint16* brief)
    asm("_ZN9CMessages23AddToPreviousBriefArrayEPKcPtiiiiiiS2_");
__attribute__((weak)) void stubAddBrief(const char* key,
                                        uint16* text, int32 n1,
                                        int32 n2, int32 n3,
                                        int32 n4, int32 n5,
                                        int32 n6, uint16* brief) {
    CHECK(std::strcmp(key, "HELP_KEY") == 0);
    CHECK(text == fakeText);
    CHECK(brief == nullptr);
    Log("AddBrief", n1, n2, n3);
    Log("AddBrief2", n4, n5, n6);
}

// ---- strong inert stub: not-yet-reversed external ----
void* stubFindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* stubFindPlayerPed(int32 player) {
    CHECK(player == -1);
    Log("FindPlayerPed", player);
    return fakePed;
}

struct Row {
    int32 model, model2, weapon;
    uint32 ammo;
};
static void CheckSlot(void (*fn)(), const Row* rows, int32 n) {
    for (int32 i = 0; i < n; i++) {
        ctlSelected = i;
        log_.clear();
        fn();
        std::vector<std::string> want = {"GetSelectedEntry(0,0,0)"};
        char buf[128];
        std::snprintf(buf, sizeof(buf), "RequestModel(%d,2,0)",
                      rows[i].model);
        want.emplace_back(buf);
        if (rows[i].model2) {
            std::snprintf(buf, sizeof(buf),
                          "RequestModel(%d,2,0)", rows[i].model2);
            want.emplace_back(buf);
        }
        want.emplace_back("LoadAll(0,0,0)");
        want.emplace_back("FindPlayerPed(-1,0,0)");
        std::snprintf(buf, sizeof(buf), "GiveWeapon(%d,%u,1)",
                      rows[i].weapon, rows[i].ammo);
        want.emplace_back(buf);
        CHECK(LogEq(want));
    }
    // Out of range (incl. -1): selection read, nothing else.
    for (int32 bad : {-1, n, 99}) {
        ctlSelected = bad;
        log_.clear();
        fn();
        CHECK(LogEq({"GetSelectedEntry(0,0,0)"}));
    }
}

static bool ShowsHelp(const char* condition, int32 input,
                      int32 steer, int32 layout,
                      int32* inputCalls = nullptr) {
    ctlInputType = input;
    ctlInputCalls = 0;
    g_settings[3].value = steer;
    g_settings[9].value = layout;
    log_.clear();
    DebugHelpSystem(condition, "HELP_KEY", 1234);
    if (inputCalls)
        *inputCalls = ctlInputCalls;
    if (log_.empty())
        return false;
    CHECK(LogEq({"TextGet(0,0,0)", "SetHelp(0,1,0)",
                 "SetHelpTime(1234,0,0)", "TextGet(0,0,0)",
                 "AddBrief(-1,-1,-1)", "AddBrief2(-1,-1,-1)"}));
    return true;
}

int main() {
    g_widgets[151] = fakeWidget;

    CHECK(!IsCheatMenuOpen());

    static const Row melee[] = {
        {331, 0, 1, 1}, {336, 0, 5, 1}, {334, 0, 3, 1},
        {338, 0, 7, 1}, {333, 0, 2, 1}, {337, 0, 6, 1},
        {335, 0, 4, 1}, {339, 0, 8, 1}, {341, 0, 9, 1}};
    CheckSlot(HandleSlotMelee, melee, 9);
    static const Row handguns[] = {{346, 0, 22, 500},
                                   {347, 0, 23, 500},
                                   {348, 0, 24, 500}};
    CheckSlot(HandleSlotHandguns, handguns, 3);
    static const Row smg[] = {{372, 0, 32, 500},
                              {352, 0, 28, 500},
                              {353, 0, 29, 500}};
    CheckSlot(HandleSlotSubmachineGuns, smg, 3);
    static const Row shotguns[] = {{349, 0, 25, 500},
                                   {350, 0, 26, 500},
                                   {351, 0, 27, 500}};
    CheckSlot(HandleSlotShotguns, shotguns, 3);
    static const Row assault[] = {{356, 0, 31, 500},
                                  {355, 0, 30, 500}};
    CheckSlot(HandleSlotAssaultRifles, assault, 2);
    static const Row lng[] = {{357, 0, 33, 500},
                              {358, 0, 34, 500}};
    CheckSlot(HandleSlotLongRifles, lng, 2);
    static const Row thrw[] = {{344, 0, 18, 500},
                               {342, 0, 16, 500},
                               {343, 0, 17, 500},
                               {363, 364, 39, 500}};
    CheckSlot(HandleSlotThrow, thrw, 4);
    static const Row artillery[] = {{361, 0, 37, 500},
                                    {362, 0, 38, 500},
                                    {359, 0, 35, 500},
                                    {360, 0, 36, 500}};
    CheckSlot(HandleSlotArtillery, artillery, 4);
    static const Row equipment[] = {{365, 0, 41, 500},
                                    {367, 0, 43, 500},
                                    {366, 0, 42, 500},
                                    {371, 0, 46, 500},
                                    {369, 0, 45, 500},
                                    {368, 0, 44, 500}};
    CheckSlot(HandleSlotEquipment, equipment, 6);
    static const Row other[] = {{326, 0, 15, 500},
                                {325, 0, 14, 500},
                                {321, 0, 10, 500},
                                {322, 0, 11, 500},
                                {323, 0, 12, 500},
                                {324, 0, 13, 500}};
    CheckSlot(HandleSlotOther, other, 6);

    const char* T = "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH";
    const char* H = "PRINT_HELP_FOREVER_CONDITIONAL_HID";
    const char* TC =
        "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH_CLASSIC";
    const char* TA =
        "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH_ADAPTED";
    const char* HJ = "PRINT_HELP_FOREVER_CONDITIONAL_HID_JOYPAD";
    const char* HK =
        "PRINT_HELP_FOREVER_CONDITIONAL_HID_KEYBOARD";
    const char* TAN =
        "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH_ANALOG";
    const char* TD =
        "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH_DIGITAL";
    const char* TF = "PRINT_HELP_FOREVER_CONDITIONAL_TOUCH_FLICK";

    int32 calls = 0;
    CHECK(ShowsHelp(T, 0, 0, 0));
    CHECK(!ShowsHelp(T, 1, 0, 0));
    CHECK(!ShowsHelp(T, 2, 0, 0));
    // Case-insensitive (strcasecmp).
    CHECK(ShowsHelp("print_help_forever_conditional_touch", 0, 0,
                    0));

    CHECK(!ShowsHelp(H, 0, 0, 0, &calls));
    CHECK(calls == 2); // double GetInputType quirk
    CHECK(ShowsHelp(H, 1, 0, 0, &calls));
    CHECK(calls == 1);
    CHECK(ShowsHelp(H, 2, 0, 0, &calls));
    CHECK(calls == 2);

    CHECK(ShowsHelp(TC, 0, 0, 0));
    CHECK(!ShowsHelp(TC, 0, 0, 1));
    CHECK(!ShowsHelp(TC, 1, 0, 0));

    CHECK(ShowsHelp(TA, 0, 0, 1));
    CHECK(!ShowsHelp(TA, 0, 0, 0));
    CHECK(!ShowsHelp(TA, 1, 0, 1));

    CHECK(ShowsHelp(HJ, 1, 0, 0));
    CHECK(!ShowsHelp(HJ, 0, 0, 0));
    CHECK(!ShowsHelp(HJ, 2, 0, 0));

    CHECK(ShowsHelp(HK, 2, 0, 0));
    CHECK(!ShowsHelp(HK, 1, 0, 0));
    CHECK(!ShowsHelp(HK, 0, 0, 0));

    CHECK(ShowsHelp(TAN, 0, 0, 0));
    CHECK(!ShowsHelp(TAN, 0, 1, 0));
    CHECK(!ShowsHelp(TAN, 1, 0, 0));

    CHECK(ShowsHelp(TD, 0, 1, 0));
    CHECK(!ShowsHelp(TD, 0, 0, 0));
    CHECK(!ShowsHelp(TD, 1, 1, 0));

    CHECK(ShowsHelp(TF, 0, 2, 0));
    CHECK(!ShowsHelp(TF, 0, 1, 0));
    CHECK(!ShowsHelp(TF, 1, 2, 0));

    // Unmatched condition always shows (quirk).
    CHECK(ShowsHelp("SOMETHING_ELSE", 1, 2, 1));
    CHECK(ShowsHelp("", 2, 0, 0));

    if (failures == 0)
        std::printf("test_cheat_free: all checks passed\n");
    return failures ? 1 : 0;
}
