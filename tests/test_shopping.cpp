// Host tests for CShopping (reversed, NOT verified on device).
// All external symbols Shopping.cpp needs are stubbed here only.
// Stubs for classes already reversed in this repo are weak.
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

#include "../source/game/Core/Shopping.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- fake state ------------------------------------------------------
static std::vector<std::string> g_lines;
static std::size_t g_linePos = 0;
static std::vector<std::pair<std::vector<std::string>, std::size_t>>
    g_files;
static int g_openCount = 0;
static int g_closeCount = 0;
static int g_suspendCount = 0;
static int g_resumeCount = 0;
static std::vector<std::pair<int, float>> g_modifyStat;
static std::vector<int> g_deletable;
static std::vector<std::pair<int, int>> g_requestModel;
static std::vector<std::pair<int, int>> g_requestUpgrade;
static int g_loadAllCount = 0;
static bool g_loadAllPriority = false;
static int g_animBlock = -1;
static int g_dependency = 9;
static int g_wantedCleared = 0;
static std::vector<std::pair<unsigned, unsigned>> g_setTexture;
static std::vector<int> g_setTextureType;
static std::vector<std::pair<int, unsigned>> g_giveWeapon;
static std::vector<int> g_setCurrentWeapon;
static std::vector<int> g_addUpgrade;
static std::vector<int> g_removeUpgrade;
static int g_setupUpgrades = 0;
static std::vector<int> g_fixTyre;
static std::vector<std::pair<int, int>> g_fixPanel;
static std::vector<std::pair<int, int>> g_fixDoor;
static std::vector<std::pair<int, int>> g_panelDamage;
static std::vector<std::pair<int, int>> g_doorDamage;
static uint32 g_wheelStatus[4] = {};
static uint32 g_panelStatus[8] = {};
static uint32 g_doorStatus[4] = {};
static std::vector<std::pair<int, unsigned>> g_setWheel;
static std::vector<std::pair<int, unsigned>> g_setPanel;
static std::vector<std::pair<int, unsigned>> g_setDoor;
static int g_numWheelUpgrades = 0;
static int g_wheelUpgrades[4] = {};
static char g_saveBuf[0x400];
static int g_saveLen = 0;
static int g_loadPos = 0;

alignas(16) static char g_players[2 * 0x1D8];
alignas(16) static char g_ped[0x1000];
alignas(16) static char g_pedData[0x100];
alignas(16) static char g_clothes[0x78];
alignas(16) static char g_vehicle[0x1000];
alignas(16) static char g_wanted[0x100];
alignas(16) static char g_modelInfo[20000][8];
static void* g_modelInfoPtrs[20000];
alignas(16) static char g_vehInfo[0x1000];
alignas(16) static char g_modInfo[0x100];
alignas(16) static char g_componentTable[32 * 32];

static void SetLines(std::vector<std::string> lines) {
    g_lines = std::move(lines);
    g_linePos = 0;
}
static uint32 HashKey(const char* s) {
    uint32 h = 0;
    for (; *s; ++s) {
        char c = *s;
        if (c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 'a' + 'A');
        h = h * 31 + static_cast<uint8>(c);
    }
    return h;
}

// ---- data stubs ------------------------------------------------------
// Reversed elsewhere (weak): CWorld, CModelInfo.
extern char stub_Players[] asm("_ZN6CWorld7PlayersE");
__attribute__((weak)) char stub_Players[2 * 0x1D8];
extern uint8 stub_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE");
__attribute__((weak)) uint8 stub_PlayerInFocus = 0;
extern void* stub_ms_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
__attribute__((weak)) void* stub_ms_modelInfoPtrs[20000];
// Not reversed yet (strong): CTheZones.
extern int32 stub_m_CurrLevel asm("_ZN9CTheZones11m_CurrLevelE");
int32 stub_m_CurrLevel = 0;

// ---- function stubs --------------------------------------------------
#define STUB(name, mangled) extern "C" name asm(mangled); name
#define WSTUB(name, mangled)                                            \
    extern "C" name asm(mangled);                                       \
    __attribute__((weak)) name

WSTUB(unsigned long long stub_OpenFile(const char*, const char*),
      "_ZN8CFileMgr8OpenFileEPKcS1_") {
    ++g_openCount;
    g_files.emplace_back(g_lines, 0);
    return g_files.size();  // 1-based handle, own cursor
}
WSTUB(int stub_CloseFile(unsigned long long),
      "_ZN8CFileMgr9CloseFileEy") {
    ++g_closeCount;
    return 0;
}
WSTUB(char* stub_LoadLine(unsigned long long file),
      "_ZN11CFileLoader8LoadLineEy") {
    if (file >= 1 && file <= g_files.size()) {
        auto& cursor = g_files[file - 1];
        if (cursor.second >= cursor.first.size())
            return nullptr;
        return cursor.first[cursor.second++].data();
    }
    if (g_linePos >= g_lines.size())
        return nullptr;
    return g_lines[g_linePos++].data();
}
WSTUB(unsigned stub_GetUppercaseKey(const char* s),
      "_ZN7CKeyGen15GetUppercaseKeyEPKc") {
    return HashKey(s);
}
STUB(int stub_FindWeaponType(const char* name),
     "_ZN11CWeaponInfo14FindWeaponTypeEPKc") {
    if (std::strcmp(name, "pistol") == 0)
        return 22;
    if (std::strcmp(name, "foodgun") == 0)
        return 48;
    return 0;
}
WSTUB(void* stub_GetModelInfo(const char* name, int* id),
      "_ZN10CModelInfo12GetModelInfoEPKcPi") {
    if (std::strcmp(name, "wheel") == 0)
        *id = 1073;
    else if (std::strcmp(name, "spoiler") == 0)
        *id = 1000;
    else if (std::strcmp(name, "house") == 0)
        *id = 1272;
    else if (std::strcmp(name, "gift") == 0)
        *id = 321;
    else if (std::strcmp(name, "burger") == 0)
        *id = 2880;
    else
        return nullptr;
    return g_modelInfo[*id];
}
WSTUB(int stub_GetAnimationBlockIndex(const char*),
      "_ZN12CAnimManager22GetAnimationBlockIndexEPKc") {
    return g_animBlock;
}
WSTUB(void stub_RequestModel(int model, int flags),
      "_ZN10CStreaming12RequestModelEii") {
    g_requestModel.emplace_back(model, flags);
}
WSTUB(void stub_SetModelIsDeletable(int model),
      "_ZN10CStreaming19SetModelIsDeletableEi") {
    g_deletable.push_back(model);
}
WSTUB(void stub_RequestVehicleUpgrade(int model, int flags),
      "_ZN10CStreaming21RequestVehicleUpgradeEii") {
    g_requestUpgrade.emplace_back(model, flags);
}
WSTUB(void stub_LoadAllRequestedModels(bool priority),
      "_ZN10CStreaming22LoadAllRequestedModelsEb") {
    ++g_loadAllCount;
    g_loadAllPriority = priority;
}
WSTUB(void stub_Suspend(), "_ZN6CTimer7SuspendEv") {
    ++g_suspendCount;
}
WSTUB(void stub_Resume(), "_ZN6CTimer6ResumeEv") {
    ++g_resumeCount;
}
WSTUB(void stub_ModifyStat(unsigned short stat, float value),
      "_ZN6CStats10ModifyStatEtf") {
    g_modifyStat.emplace_back(stat, value);
}
STUB(void* stub_FindPlayerVehicle(int, bool),
     "_Z17FindPlayerVehicleib") {
    return g_vehicle;
}
STUB(void* stub_FindPlayerWanted(int), "_Z16FindPlayerWantedi") {
    return g_wanted;
}
STUB(void stub_ClearWanted(void*),
     "_ZN7CWanted29ClearWantedLevelAndGoOnParoleEv") {
    ++g_wantedCleared;
}
STUB(int stub_GetTextureDependency(int),
     "_ZN8CClothes20GetTextureDependencyEi") {
    return g_dependency;
}
STUB(void stub_SetTextureAndModel(void*, unsigned tex, unsigned model,
                                  int type),
     "_ZN15CPedClothesDesc18SetTextureAndModelEjji") {
    g_setTexture.emplace_back(tex, model);
    g_setTextureType.push_back(type);
}
WSTUB(int stub_GiveWeapon(void*, int weapon, unsigned ammo, bool),
      "_ZN4CPed10GiveWeaponE11eWeaponTypejb") {
    g_giveWeapon.emplace_back(weapon, ammo);
    return 0;
}
WSTUB(int stub_GetWeaponSlot(void*, int weapon),
      "_ZN4CPed13GetWeaponSlotE11eWeaponType") {
    return weapon + 100;
}
WSTUB(void stub_SetCurrentWeapon(void*, int slot),
      "_ZN4CPed16SetCurrentWeaponEi") {
    g_setCurrentWeapon.push_back(slot);
}
WSTUB(int stub_AddVehicleUpgrade(void*, int upgrade),
      "_ZN8CVehicle17AddVehicleUpgradeEi") {
    g_addUpgrade.push_back(upgrade);
    return 0;
}
WSTUB(void stub_RemoveVehicleUpgrade(void*, int upgrade),
      "_ZN8CVehicle20RemoveVehicleUpgradeEi") {
    g_removeUpgrade.push_back(upgrade);
}
WSTUB(void stub_SetupUpgradesAfterLoad(void*),
      "_ZN8CVehicle22SetupUpgradesAfterLoadEv") {
    ++g_setupUpgrades;
}
WSTUB(void stub_FixTyre(void*, int wheel),
      "_ZN11CAutomobile7FixTyreE7eWheels") {
    g_fixTyre.push_back(wheel);
}
WSTUB(void stub_FixPanel(void*, int component, int panel),
      "_ZN11CAutomobile8FixPanelEi7ePanels") {
    g_fixPanel.emplace_back(component, panel);
}
WSTUB(void stub_FixDoor(void*, int component, int door),
      "_ZN11CAutomobile7FixDoorEi6eDoors") {
    g_fixDoor.emplace_back(component, door);
}
WSTUB(void stub_SetPanelDamage(void*, int panel, bool),
      "_ZN11CAutomobile14SetPanelDamageE7ePanelsb") {
    g_panelDamage.emplace_back(panel, 1);
}
WSTUB(void stub_SetDoorDamage(void*, int door, bool),
      "_ZN11CAutomobile13SetDoorDamageE6eDoorsb") {
    g_doorDamage.emplace_back(door, 1);
}
STUB(unsigned stub_GetWheelStatus(const void*, int wheel),
     "_ZNK14CDamageManager14GetWheelStatusEi") {
    return g_wheelStatus[wheel];
}
STUB(unsigned stub_GetPanelStatus(const void*, int panel),
     "_ZNK14CDamageManager14GetPanelStatusEi") {
    return g_panelStatus[panel];
}
STUB(unsigned stub_GetDoorStatus(const void*, int door),
     "_ZNK14CDamageManager13GetDoorStatusE6eDoors") {
    return g_doorStatus[door];
}
STUB(void stub_SetWheelStatus(void*, int wheel, unsigned status),
     "_ZN14CDamageManager14SetWheelStatusEij") {
    g_setWheel.emplace_back(wheel, status);
}
STUB(void stub_SetPanelStatus(void*, int panel, unsigned status),
     "_ZN14CDamageManager14SetPanelStatusEij") {
    g_setPanel.emplace_back(panel, status);
}
STUB(void stub_SetDoorStatus(void*, int door, unsigned status),
     "_ZN14CDamageManager13SetDoorStatusE6eDoorsj") {
    g_setDoor.emplace_back(door, status);
}
WSTUB(int stub_GetNumWheelUpgrades(int),
      "_ZN17CVehicleModelInfo19GetNumWheelUpgradesEi") {
    return g_numWheelUpgrades;
}
WSTUB(int stub_GetWheelUpgrade(int, int index),
      "_ZN17CVehicleModelInfo15GetWheelUpgradeEii") {
    return g_wheelUpgrades[index];
}
STUB(void stub_SaveData(void* data, int size),
     "_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi") {
    std::memcpy(g_saveBuf + g_saveLen, data, size);
    g_saveLen += size;
}
STUB(void stub_LoadData(void* data, int size),
     "_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi") {
    std::memcpy(data, g_saveBuf + g_loadPos, size);
    g_loadPos += size;
}

class CVehicle;
bool IsValidModForVehicle(uint32 key, CVehicle* vehicle);
int32 GetChangingStatIndex(const char* name);
int32 GetStatFromChangingStatIndex(int32 index);

static void SetupPlayer() {
    std::memset(g_players, 0, sizeof(g_players));
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_clothes, 0, sizeof(g_clothes));
    std::memset(g_vehicle, 0, sizeof(g_vehicle));
    // Players storage is the weak stub array; point the fake
    // player layout into it.
    std::memcpy(stub_Players, g_players, sizeof(g_players));
    At<void*>(stub_Players, 0x00) = g_ped;
    At<int32>(stub_Players, 0xF0) = 10000;
    At<uint8>(stub_Players, 0x18C) = 80;
    stub_PlayerInFocus = 0;
    At<void*>(g_ped, 0x540) = g_pedData;
    At<void*>(g_pedData, 0x08) = g_clothes;
    At<int16>(g_vehicle, 0x32) = 411;
    for (int i = 0; i < 20000; ++i)
        stub_ms_modelInfoPtrs[i] = g_modelInfoPtrs[i];
    stub_ms_modelInfoPtrs[411] = g_vehInfo;
    stub_ms_modelInfoPtrs[1073] = g_modInfo;
    stub_ms_modelInfoPtrs[1000] = g_modInfo;
}

static std::vector<std::string> Dat() {
    return {
        "section prices",
        "section Clothes",
        "shirt, SHIRT, tank, 3, respect, 2, sexy, 1, 100",
        "end",
        "section Weapons",
        "pistol, PISTOL, 50, fat, 1, -, 0, 200",
        "end",
        "section CarMods",
        "wheel, WHEEL, fat, 0, -, 0, 300",
        "end",
        "section CarPaintJobs",
        "paint, PAINT, fat, 0, -, 0, 400",
        "end",
        "end",
        "section shops",
        "section binco",
        "type Clothes",
        "item shirt",
        "end",
        "end",
    };
}

int main() {
    SetupPlayer();

    // Section names / helpers.
    CHECK(CShopping::GetPriceSectionFromName("None") == 0);
    CHECK(CShopping::GetPriceSectionFromName("carmods") == 1);
    CHECK(CShopping::GetPriceSectionFromName("Property") == 10);
    CHECK(CShopping::GetPriceSectionFromName("nope") == -1);
    CHECK(GetChangingStatIndex("-") == -1);
    CHECK(GetChangingStatIndex("fat") == 0);
    CHECK(GetChangingStatIndex("respect") == 1);
    CHECK(GetChangingStatIndex("calories") == 5);
    CHECK(GetChangingStatIndex("junk") == -1);
    CHECK(GetStatFromChangingStatIndex(0) == 21);
    CHECK(GetStatFromChangingStatIndex(2) == 80);

    // GetKey branches incl. type-2 quirk.
    const char* name = "shirt";
    CHECK(CShopping::GetKey(name, 4) == HashKey("shirt"));
    CHECK(CShopping::GetKey("pistol", 9) == 22);
    CHECK(CShopping::GetKey("wheel", 1) == 1073);
    CHECK(CShopping::GetKey("unknown", 1) == 0xFFFFFFFFu);
    CHECK(CShopping::GetKey(name, 2) ==
          static_cast<uint32>(
              reinterpret_cast<std::uintptr_t>(name)));

    // Init + LoadStats.
    SetLines(Dat());
    CShopping::Init();
    CHECK(CShopping::ms_numBuyableItems == 4);
    CHECK(CShopping::ms_keys[0] == HashKey("shirt"));
    CHECK(CShopping::ms_keys[1] == 22);
    CHECK(CShopping::ms_keys[2] == 1073);
    CHECK(CShopping::ms_keys[3] == 0);  // paint: never written
    // Second LoadStats without Init's memset proves it stays.
    CShopping::ms_keys[3] = 0xDEADBEEF;
    SetLines(Dat());
    CShopping::LoadStats();
    CHECK(CShopping::ms_keys[3] == 0xDEADBEEF);
    CHECK(CShopping::ms_statModifiers[0].stat1 == 1);
    CHECK(CShopping::ms_statModifiers[0].stat1Change == 2);
    CHECK(CShopping::ms_statModifiers[0].stat2 == 2);
    CHECK(CShopping::ms_statModifiers[0].stat2Change == 1);
    CHECK(CShopping::ms_statModifiers[1].stat1 == 0);
    CHECK(CShopping::ms_statModifiers[1].stat2 == -1);
    CHECK(!CShopping::ms_bHasBought[0]);
    CHECK(CShopping::GetItemIndex(22) == 1);
    CHECK(CShopping::GetItemIndex(999999) == -1);
    CHECK(!CShopping::HasPlayerBought(22));
    CShopping::SetPlayerHasBought(22);
    CHECK(CShopping::HasPlayerBought(22));
    CShopping::ms_bHasBought[1] = false;

    // LoadPrices clothes + early-out + anim request.
    g_animBlock = 5;
    SetLines(Dat());
    int opens = g_openCount;
    CShopping::LoadPrices("Clothes");
    CHECK(CShopping::ms_priceSectionLoaded == 4);
    CHECK(CShopping::ms_numPrices == 1);
    CHECK(CShopping::ms_prices[0].key == HashKey("shirt"));
    CHECK(std::strcmp(CShopping::ms_prices[0].nameTag, "SHIRT") == 0);
    CHECK(CShopping::ms_prices[0].clothes.modelKey == HashKey("tank"));
    CHECK(CShopping::ms_prices[0].clothes.type == 3);
    CHECK(CShopping::ms_prices[0].price == 100);
    CHECK(g_requestModel.size() == 1 &&
          g_requestModel[0].first == 5 + 0x63E7 &&
          g_requestModel[0].second == 0x1A);
    CHECK(g_loadAllCount == 1 && g_loadAllPriority);
    SetLines(Dat());
    CShopping::LoadPrices("Clothes");
    CHECK(g_openCount == opens + 1);  // second load was a no-op

    // Price / extra info / name tag, level multiplier.
    CHECK(CShopping::FindItem(HashKey("shirt")) == 0);
    CHECK(CShopping::FindItem(12345) == -1);
    CHECK(CShopping::GetPrice(HashKey("shirt")) == 100);
    stub_m_CurrLevel = 3;
    CHECK(CShopping::GetPrice(HashKey("shirt")) == 120);
    stub_m_CurrLevel = 0;
    CHECK(CShopping::GetExtraInfo(HashKey("shirt"), 0) ==
          static_cast<int32>(HashKey("tank")));
    CHECK(CShopping::GetExtraInfo(HashKey("shirt"), 1) == 3);
    CHECK(CShopping::GetExtraInfo(HashKey("shirt"), 2) == 0);
    CHECK(std::strcmp(CShopping::GetNameTag(HashKey("shirt")),
                      "SHIRT") == 0);

    // Price modifiers.
    CShopping::AddPriceModifier(HashKey("shirt"), 55);
    CHECK(CShopping::ms_numPriceModifiers == 1);
    CHECK(CShopping::ms_prices[0].price == 55);
    CShopping::AddPriceModifier("shirt", "Clothes", 66);
    CHECK(CShopping::ms_numPriceModifiers == 1);
    CHECK(CShopping::ms_prices[0].price == 66);
    CShopping::AddPriceModifier("paint", "CarPaintJobs", 44);
    CHECK(CShopping::ms_priceModifiers[1].key == 2);  // quirk
    CShopping::RemovePriceModifier("paint", "CarPaintJobs");
    CHECK(CShopping::ms_numPriceModifiers == 1);
    CShopping::RemovePriceModifier(999999);
    CHECK(CShopping::ms_numPriceModifiers == 1);

    // LoadPrices weapons: unload anim, modifier reapplied later.
    SetLines(Dat());
    CShopping::LoadPrices("Weapons");
    CHECK(CShopping::ms_priceSectionLoaded == 9);
    CHECK(CShopping::ms_prices[0].key == 22);
    CHECK(CShopping::ms_prices[0].weapon.ammo == 50);
    CHECK(CShopping::ms_prices[0].price == 200);
    CHECK(g_deletable.size() == 1 &&
          g_deletable[0] == 5 + 0x63E7);
    SetLines(Dat());
    CShopping::LoadPrices("Clothes");
    CHECK(CShopping::ms_prices[0].price == 66);  // modifier applied
    CShopping::RemovePriceModifier(HashKey("shirt"));
    CHECK(CShopping::ms_numPriceModifiers == 0);

    // LoadPrices CarPaintJobs key quirk.
    SetLines(Dat());
    CShopping::LoadPrices("CarPaintJobs");
    CHECK(CShopping::ms_prices[0].key == 0xFFFFFFFEu);
    CHECK(CShopping::ms_prices[0].price == 400);

    // LoadShop via type/item, same-shop no-op.
    CShopping::ms_shopLoaded[0] = '\0';
    SetLines(Dat());
    CShopping::LoadShop("binco");
    CHECK(std::strcmp(CShopping::ms_shopLoaded, "binco") == 0);
    CHECK(CShopping::ms_priceSectionLoaded == 4);
    CHECK(CShopping::ms_numItemsInShop == 1);
    CHECK(CShopping::ms_shopContents[0] == HashKey("shirt"));
    opens = g_openCount;
    SetLines(Dat());
    CShopping::LoadShop("BINCO");
    CHECK(g_openCount == opens);

    // Buy clothes: old texture stats removed, wanted cleared
    // when dependency bit is in 0x18B.
    At<uint32>(g_clothes, 0x28 + 3 * 4) = HashKey("shirt");
    g_dependency = 0;
    g_modifyStat.clear();
    int money = At<int32>(stub_Players, 0xF0);
    CShopping::Buy(HashKey("shirt"), 1);
    CHECK(At<int32>(stub_Players, 0xF0) == money - 100);
    CHECK(CShopping::ms_bHasBought[0]);
    CHECK(g_setTexture.size() == 1 &&
          g_setTexture[0].first == HashKey("shirt") &&
          g_setTexture[0].second == HashKey("tank") &&
          g_setTextureType[0] == 3);
    CHECK(g_wantedCleared == 1);
    // respect +2*10, sexy +1*10 (bought), stat 62 = price,
    // stat 14 = price, then negated for the old item.
    CHECK(g_modifyStat.size() == 6);
    CHECK(g_modifyStat[0] == std::make_pair(66, 20.0f));
    CHECK(g_modifyStat[1] == std::make_pair(80, 10.0f));
    CHECK(g_modifyStat[2] == std::make_pair(62, 100.0f));
    CHECK(g_modifyStat[3] == std::make_pair(14, 100.0f));
    CHECK(g_modifyStat[4] == std::make_pair(66, -20.0f));
    CHECK(g_modifyStat[5] == std::make_pair(80, -10.0f));

    // LoadShop("bought"): only bought items, no Resume (quirk).
    int resumes = g_resumeCount;
    SetLines(Dat());
    CShopping::LoadShop("bought");
    CHECK(CShopping::ms_numItemsInShop == 1);
    CHECK(CShopping::ms_shopContents[0] == HashKey("shirt"));
    CHECK(g_resumeCount == resumes);

    // Buy weapon / gift / food / paint / furniture.
    SetLines(Dat());
    CShopping::LoadPrices("Weapons");
    g_giveWeapon.clear();
    CShopping::Buy(22, 1);
    CHECK(g_giveWeapon.size() == 1 &&
          g_giveWeapon[0] == std::make_pair(22, 50u));
    CHECK(g_setCurrentWeapon.size() == 1 &&
          g_setCurrentWeapon[0] == 122);
    // Weapon key 48: health byte copied to ped float.
    CShopping::ms_prices[0].key = 48;
    CShopping::ms_keys[1] = 48;
    CShopping::Buy(48, 1);
    CHECK(At<float>(g_ped, 0x6B4) == 80.0f);
    CShopping::ms_keys[1] = 22;

    CShopping::ms_keys[3] = 321;
    CShopping::ms_statModifiers[3] = {-1, 0, -1, 0};
    CShopping::ms_priceSectionLoaded = 7;
    CShopping::ms_prices[0].key = 321;
    CShopping::ms_prices[0].price = 10;
    CShopping::ms_numPrices = 1;
    g_giveWeapon.clear();
    CShopping::Buy(321, 1);
    CHECK(g_giveWeapon.size() == 1 &&
          g_giveWeapon[0] == std::make_pair(14, 0u));

    CShopping::ms_priceSectionLoaded = 8;
    g_modifyStat.clear();
    CShopping::Buy(321, 1);
    CHECK(g_modifyStat.size() >= 3);
    CHECK(g_modifyStat[g_modifyStat.size() - 2] ==
          std::make_pair(200, 1.0f));
    CHECK(g_modifyStat[g_modifyStat.size() - 1] ==
          std::make_pair(20, 10.0f));

    CShopping::ms_priceSectionLoaded = 2;
    g_modifyStat.clear();
    CShopping::Buy(321, 1);
    CHECK(g_modifyStat.back() == std::make_pair(55, 10.0f));

    CShopping::ms_priceSectionLoaded = 3;
    g_modifyStat.clear();
    CShopping::Buy(321, 1);
    CHECK(g_modifyStat.size() == 1);  // only stat 62

    // Buy CarMods with tyre fix (component type 2 via table).
    CShopping::ms_priceSectionLoaded = 1;
    CShopping::ms_prices[0].key = 1073;
    CShopping::ms_prices[0].price = 300;
    At<uint16>(g_modInfo, 0x2C) = 0;  // type index 0, no 0x100 bit
    At<void*>(g_vehInfo, 0x90) = g_componentTable;
    At<int32>(g_componentTable, 0xD0) = 2;
    At<int32>(g_vehicle, 0x734) = 0;
    g_fixTyre.clear();
    CShopping::Buy(1073, 1);
    CHECK(g_addUpgrade.size() == 1 && g_addUpgrade[0] == 1073);
    CHECK(g_fixTyre == std::vector<int>({0, 2, 1, 3}));
    At<int32>(g_componentTable, 0xD0) = 12;
    CShopping::Buy(1073, 1);
    CHECK(g_fixPanel.size() == 1 &&
          g_fixPanel[0] == std::make_pair(12, 5));
    At<int32>(g_componentTable, 0xD0) = 17;
    CShopping::Buy(1073, 1);
    CHECK(g_fixDoor.size() == 1 &&
          g_fixDoor[0] == std::make_pair(17, 1));

    // IsValidModForVehicle branches.
    At<uint16>(g_modInfo, 0x2C) = 0x4400;
    At<uint8>(g_vehicle, 0x247) = 1;
    CHECK(!IsValidModForVehicle(1073, reinterpret_cast<CVehicle*>(g_vehicle)));
    At<uint8>(g_vehicle, 0x247) = 0;
    At<uint8>(g_vehicle, 0x232) = 0;
    CHECK(IsValidModForVehicle(1073, reinterpret_cast<CVehicle*>(g_vehicle)));
    At<uint8>(g_vehicle, 0x232) = 1;
    At<uint8>(g_vehicle, 0x56E) = 0x10;
    CHECK(IsValidModForVehicle(1073, reinterpret_cast<CVehicle*>(g_vehicle)));
    At<uint8>(g_vehicle, 0x56E) = 0;
    CHECK(!IsValidModForVehicle(1073, reinterpret_cast<CVehicle*>(g_vehicle)));
    At<uint16>(g_modInfo, 0x2C) = 0x0900;
    At<int8>(g_vehInfo, 0x7F) = 2;
    g_numWheelUpgrades = 2;
    g_wheelUpgrades[0] = 999;
    g_wheelUpgrades[1] = 1073;
    CHECK(IsValidModForVehicle(1073, reinterpret_cast<CVehicle*>(g_vehicle)));
    g_wheelUpgrades[1] = 998;
    CHECK(!IsValidModForVehicle(1073, reinterpret_cast<CVehicle*>(g_vehicle)));
    At<uint16>(g_modInfo, 0x2C) = 0;
    At<int16>(g_vehInfo, 0x65E) = 1073;
    CHECK(IsValidModForVehicle(1073, reinterpret_cast<CVehicle*>(g_vehicle)));
    At<int16>(g_vehInfo, 0x65E) = -1;
    CHECK(!IsValidModForVehicle(1073, reinterpret_cast<CVehicle*>(g_vehicle)));

    // IncrementStat / UpdateStats sign handling.
    g_modifyStat.clear();
    CShopping::IncrementStat(-1, 5);
    CShopping::IncrementStat2(-1, 5);
    CHECK(g_modifyStat.empty());
    CShopping::IncrementStat(1, 3);   // respect x10
    CShopping::IncrementStat2(21, 3);
    CHECK(g_modifyStat[0] == std::make_pair(66, 30.0f));
    CHECK(g_modifyStat[1] == std::make_pair(21, 3.0f));
    g_modifyStat.clear();
    CShopping::UpdateStats(0, false);
    CHECK(g_modifyStat[0] == std::make_pair(66, -20.0f));
    CHECK(g_modifyStat[1] == std::make_pair(80, -10.0f));

    // FindSection / GetNextSection / FindSectionInSection.
    SetLines({"section prices", "section Clothes", "end",
              "section Weapons", "end", "end"});
    CHECK(CShopping::FindSection(9999, "prices"));
    const char* next = CShopping::GetNextSection(9999);
    CHECK(next && std::strcmp(next, "Clothes") == 0);
    SetLines({"section prices", "section Clothes", "end", "end"});
    CHECK(CShopping::FindSectionInSection(9999, "prices", "Clothes"));
    SetLines({"section prices", "end"});
    CHECK(!CShopping::FindSectionInSection(9999, "prices", "Clothes"));
    SetLines({"# comment", "", "end"});
    CHECK(CShopping::GetNextSection(9999) == nullptr);
    SetLines({"item x"});
    CHECK(!CShopping::FindSection(9999, "prices"));

    // Store / restore clothes.
    At<uint32>(g_clothes, 0x28) = 4242;
    CShopping::StoreClothesState();
    At<uint32>(g_clothes, 0x28) = 0;
    CShopping::RestoreClothesState();
    CHECK(At<uint32>(g_clothes, 0x28) == 4242);
    CShopping::SetCurrentProperty(nullptr);

    // Store / restore vehicle mods + damage.
    for (int i = 0; i < 15; ++i)
        At<int16>(g_vehicle, 0x57A + i * 2) =
            static_cast<int16>(1000 + i);
    At<int32>(g_vehicle, 0x734) = 0;
    g_wheelStatus[2] = 3;
    g_panelStatus[5] = 2;
    g_doorStatus[0] = 4;
    CShopping::StoreVehicleMods();
    for (int i = 0; i < 15; ++i)
        At<int16>(g_vehicle, 0x57A + i * 2) = -1;
    g_removeUpgrade.clear();
    g_requestUpgrade.clear();
    g_deletable.clear();
    CShopping::RestoreVehicleMods();
    CHECK(At<int16>(g_vehicle, 0x57A) == 1000);
    CHECK(At<int16>(g_vehicle, 0x57A + 14 * 2) == 1014);
    CHECK(g_removeUpgrade.empty());
    CHECK(g_requestUpgrade.size() == 15);
    CHECK(g_setupUpgrades == 1);
    CHECK(g_deletable.size() == 15);
    CHECK(g_setWheel.size() == 1 &&
          g_setWheel[0] == std::make_pair(2, 3u));
    CHECK(g_setPanel.size() == 1 &&
          g_setPanel[0] == std::make_pair(5, 2u));
    CHECK(g_panelDamage.size() == 1);
    CHECK(g_setDoor.size() == 1 &&
          g_setDoor[0] == std::make_pair(0, 4u));
    CHECK(g_doorDamage.size() == 1);

    // Save / Load roundtrip.
    CShopping::ms_numPriceModifiers = 2;
    CShopping::ms_priceModifiers[0] = {111, 222};
    CShopping::ms_priceModifiers[1] = {333, 444};
    CShopping::ms_numBuyableItems = 4;
    CShopping::ms_bHasBought[0] = true;
    CShopping::ms_bHasBought[1] = false;
    CShopping::ms_bHasBought[2] = true;
    CShopping::ms_bHasBought[3] = false;
    g_saveLen = 0;
    CHECK(CShopping::Save());
    CHECK(g_saveLen == 4 + 16 + 4 + 4);
    CShopping::ms_numPriceModifiers = 0;
    CShopping::ms_priceModifiers[0] = {0, 0};
    CShopping::ms_numBuyableItems = 0;
    std::memset(CShopping::ms_bHasBought, 0,
                sizeof(CShopping::ms_bHasBought));
    g_loadPos = 0;
    CHECK(CShopping::Load());
    CHECK(CShopping::ms_numPriceModifiers == 2);
    CHECK(CShopping::ms_priceModifiers[1].key == 333);
    CHECK(CShopping::ms_priceModifiers[1].price == 444);
    CHECK(CShopping::ms_numBuyableItems == 4);
    CHECK(CShopping::ms_bHasBought[0] &&
          !CShopping::ms_bHasBought[1] &&
          CShopping::ms_bHasBought[2]);

    // RemoveLoadedPrices / RemoveLoadedShop / Shutdown.
    CShopping::ms_priceSectionLoaded = 4;
    std::strcpy(CShopping::ms_shopLoaded, "binco");
    g_animBlock = 7;
    g_deletable.clear();
    CShopping::RemoveLoadedPrices();
    CHECK(CShopping::ms_priceSectionLoaded == 0);
    CHECK(std::strcmp(CShopping::ms_shopLoaded, "binco") == 0);
    CHECK(g_deletable.size() == 1 &&
          g_deletable[0] == 7 + 0x63E7);
    CShopping::ms_priceSectionLoaded = 4;
    CShopping::RemoveLoadedShop();
    CHECK(CShopping::ms_shopLoaded[0] == '\0');
    CHECK(CShopping::ms_priceSectionLoaded == 0);
    CShopping::ms_priceSectionLoaded = 4;
    std::strcpy(CShopping::ms_shopLoaded, "binco");
    CShopping::ShutdownForRestart();
    CHECK(CShopping::ms_numPriceModifiers == 0);
    CHECK(!CShopping::ms_bHasBought[0]);
    CHECK(CShopping::ms_shopLoaded[0] == '\0');

    if (failures == 0)
        std::printf("test_shopping: all checks passed\n");
    return failures ? 1 : 0;
}
