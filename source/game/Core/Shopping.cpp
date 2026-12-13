#include "Shopping.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <strings.h>

// CShopping — reimplemented from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...), 0x42DEE8..0x43029C
// plus Save/Load at 0x580E54..0x580FB4. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Quirks are kept as-is and noted.
//
// External classes are declared minimally below with their
// original mangled names (same practice as Cheat.cpp/GangWars.cpp);
// raw offsets are TERAMATI from the disassembly. Including this TU
// next to the real headers for those classes will need dedupe by
// the coordinator.

enum eWeaponType : int32;
enum eWheels : int32;
enum ePanels : int32;
enum eDoors : int32;

class CVehicle {
public:
    int32 AddVehicleUpgrade(int32 upgrade);
    void RemoveVehicleUpgrade(int32 upgrade);
    void SetupUpgradesAfterLoad();
};
class CAutomobile : public CVehicle {
public:
    void FixTyre(eWheels wheel);
    void FixPanel(int32 component, ePanels panel);
    void FixDoor(int32 component, eDoors door);
    void SetPanelDamage(ePanels panel, bool dontSpawn);
    void SetDoorDamage(eDoors door, bool dontSpawn);
};
class CDamageManager {
public:
    uint32 GetWheelStatus(int32 wheel) const;
    uint32 GetPanelStatus(int32 panel) const;
    uint32 GetDoorStatus(eDoors door) const;
    void SetWheelStatus(int32 wheel, uint32 status);
    void SetPanelStatus(int32 panel, uint32 status);
    void SetDoorStatus(eDoors door, uint32 status);
};
class CPed {
public:
    int32 GiveWeapon(eWeaponType weapon, uint32 ammo, bool a);
    int32 GetWeaponSlot(eWeaponType weapon);
    void SetCurrentWeapon(int32 slot);
};
class CWanted {
public:
    void ClearWantedLevelAndGoOnParole();
};
CVehicle* FindPlayerVehicle(int32 player, bool a);
CWanted* FindPlayerWanted(int32 player);

// CPedClothesDesc (DWARF byte_size 0x78): only the fields
// CShopping touches. texturesKeyArray at +0x28 (TERAMATI).
class CPedClothesDesc {
public:
    uint32 modelsKeyArray[10];    // 0x00
    uint32 texturesKeyArray[10];  // 0x28
    uint8 m_pad50[0x20];          // 0x50
    float m_fatStat;              // 0x70
    float m_strengthStat;         // 0x74
    void SetTextureAndModel(uint32 textureKey, uint32 modelKey,
                            int32 type);
};
VALIDATE_SIZE(CPedClothesDesc, 0x78);
VALIDATE_OFFSET(CPedClothesDesc, texturesKeyArray, 0x28);

class CClothes {
public:
    static int32 GetTextureDependency(int32 type);
};
class CKeyGen {
public:
    static uint32 GetUppercaseKey(const char* str);
};
class CWeaponInfo {
public:
    static eWeaponType FindWeaponType(const char* name);
};
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[];  // 0xB666E0
    static void* GetModelInfo(const char* name, int32* id);
};
class CVehicleModelInfo {
public:
    static int32 GetNumWheelUpgrades(int32 wheelClass);
    static int32 GetWheelUpgrade(int32 wheelClass, int32 index);
};
class CAnimManager {
public:
    static int32 GetAnimationBlockIndex(const char* name);
};
class CStreaming {
public:
    static void RequestModel(int32 model, int32 flags);
    static void SetModelIsDeletable(int32 model);
    static void RequestVehicleUpgrade(int32 model, int32 flags);
    static void LoadAllRequestedModels(bool priorityOnly);
};
class CTimer {
public:
    static void Suspend();
    static void Resume();
};
class CStats {
public:
    static void ModifyStat(uint16 stat, float value);
};
class CFileMgr {
public:
    static unsigned long long OpenFile(const char* name,
                                       const char* mode);
    static int32 CloseFile(unsigned long long file);
};
class CFileLoader {
public:
    static char* LoadLine(unsigned long long file);
};
class CTheZones {
public:
    static int32 m_CurrLevel;  // price multiplier index
};
class CWorld {
public:
    // CPlayerInfo[2], stride 0x1D8 (TERAMATI): pPed +0x00,
    // money int32 +0xF0, health byte +0x18C (name INFERENSI).
    static uint8 Players[];
    static uint8 PlayerInFocus;
};
class CGenericGameStorage {
public:
    static void _SaveDataToWorkBuffer(void* data, int32 size);
    static void _LoadDataFromWorkBuffer(void* data, int32 size);
};

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T>
static const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + off);
}

// File-local state (shopping.cpp:65-67, 1151-1152, TERAMATI).
static CPedClothesDesc gStoredClothesState;       // 0xA057E8
static bool gClothesHaveBeenStored;               // 0xA05860
static CMultiBuilding* gpCurrentProperty;         // 0xA05868
static int16 gStoredVehicleMods[15];              // 0xA05870
static int8 gComponentDamageState[25];            // 0xA0588E

int32 CShopping::ms_priceSectionLoaded;
int32 CShopping::ms_numPrices;
CShopping::ItemPrice CShopping::ms_prices[300];
int32 CShopping::ms_numPriceModifiers;
CShopping::PriceModifier CShopping::ms_priceModifiers[20];
int32 CShopping::ms_shopType;
char CShopping::ms_shopLoaded[24];
int32 CShopping::ms_numItemsInShop;
uint32 CShopping::ms_shopContents[300];
const char* CShopping::ms_sectionNames[11] = {
    "None",    "CarMods", "CarPaintJobs", "Furniture",
    "Clothes", "Haircuts", "Tattoos",     "Gifts",
    "Food",    "Weapons",  "Property",
};
uint32 CShopping::ms_numBuyableItems;
uint32 CShopping::ms_keys[560];
CShopping::StatModifier CShopping::ms_statModifiers[560];
bool CShopping::ms_bHasBought[560];

// Changing-stat index -> CStats id, .rodata 0x7441DC (TERAMATI):
// fat, respect, sexy, health, stamina, calories.
static const int32 kChangingStats[6] = {21, 66, 80, 335, 22, 245};
// Price multiplier by CTheZones::m_CurrLevel, .rodata 0x7442A0.
static const float kPriceMultipliers[4] = {1.0f, 1.0f, 1.0f, 1.2f};

// 0x42E418. No bounds check in the original.
int32 GetStatFromChangingStatIndex(int32 index) {
    return kChangingStats[index];
}

// 0x42E428. Note "fat" returns the strcmp result 0.
int32 GetChangingStatIndex(const char* name) {
    if (std::strcmp("-", name) == 0)
        return -1;
    if (std::strcmp("fat", name) == 0)
        return 0;
    if (std::strcmp("respect", name) == 0)
        return 1;
    if (std::strcmp("sexy", name) == 0)
        return 2;
    if (std::strcmp("health", name) == 0)
        return 3;
    if (std::strcmp("stamina", name) == 0)
        return 4;
    if (std::strcmp("calories", name) == 0)
        return 5;
    return -1;
}

// 0x42DEE8. Unrolled strcasecmp chain; unknown name returns -1.
int32 CShopping::GetPriceSectionFromName(const char* name) {
    for (int32 i = 0; i < 11; ++i) {
        if (strcasecmp(name, ms_sectionNames[i]) == 0)
            return i;
    }
    return -1;
}

// 0x42E008. Quirk: ms_priceSectionLoaded / ms_shopLoaded /
// ms_numItemsInShop / ms_shopType are NOT reset here.
void CShopping::Init() {
    ms_numPrices = 0;
    ms_numPriceModifiers = 0;
    ms_numBuyableItems = 0;
    gClothesHaveBeenStored = false;
    std::memset(ms_bHasBought, 0, sizeof(ms_bHasBought));
    std::memset(ms_keys, 0, sizeof(ms_keys));
    LoadStats();
}

// 0x42E06C. Token consumption per section differs (TERAMATI):
// after the item name, sections 4-6 skip 3 tokens, section 9
// skips 2, section 2 and the model sections skip 1, then 4 stat
// tokens (stat1, change, stat2, change) are read. Section 2
// (CarPaintJobs) never writes ms_keys[n] — the previous value
// stays (uninitialised-key quirk, see GetKey).
void CShopping::LoadStats() {
    unsigned long long file =
        CFileMgr::OpenFile("data\\shopping.dat", "r");
    FindSection(file, "prices");
    ms_numBuyableItems = 0;
    const char* sectionName = GetNextSection(file);
    while (sectionName) {
        int32 section = GetPriceSectionFromName(sectionName);
        char* line;
        while ((line = CFileLoader::LoadLine(file)) != nullptr) {
            if (line[0] == '\0' || line[0] == '#')
                continue;
            if (line[0] == 'e' && line[1] == 'n' && line[2] == 'd')
                break;
            char* token = std::strtok(line, " \t,");
            uint32 n = ms_numBuyableItems;
            if (section >= 4 && section <= 6) {
                ms_keys[n] = CKeyGen::GetUppercaseKey(token);
                ms_bHasBought[n] = false;
                std::strtok(nullptr, " \t,");
                std::strtok(nullptr, " \t,");
                std::strtok(nullptr, " \t,");
            } else if (section == 9) {
                ms_keys[n] = static_cast<uint32>(
                    CWeaponInfo::FindWeaponType(token));
                ms_bHasBought[n] = false;
                std::strtok(nullptr, " \t,");
                std::strtok(nullptr, " \t,");
            } else if (section == 2) {
                ms_bHasBought[n] = false;
                std::strtok(nullptr, " \t,");
            } else {
                int32 key = -1;
                CModelInfo::GetModelInfo(token, &key);
                ms_keys[n] = static_cast<uint32>(key);
                ms_bHasBought[n] = false;
                std::strtok(nullptr, " \t,");
            }
            char* stat1 = std::strtok(nullptr, " \t,");
            char* change1 = std::strtok(nullptr, " \t,");
            char* stat2 = std::strtok(nullptr, " \t,");
            char* change2 = std::strtok(nullptr, " \t,");
            ms_statModifiers[n].stat1 =
                static_cast<int8>(GetChangingStatIndex(stat1));
            ms_statModifiers[n].stat2 =
                static_cast<int8>(GetChangingStatIndex(stat2));
            ms_statModifiers[n].stat1Change =
                static_cast<int8>(std::atoi(change1));
            ms_statModifiers[n].stat2Change =
                static_cast<int8>(std::atoi(change2));
            ms_numBuyableItems = n + 1;
        }
        sectionName = GetNextSection(file);
    }
    CFileMgr::CloseFile(file);
}

// Shared tail of ShutdownForRestart / RemoveLoadedShop /
// RemoveLoadedPrices / LoadPrices (inlined in the original):
// make the loaded section's anim block deletable. The anim model
// id is block index + 0x63E7 (25575, TERAMATI).
static void RemoveLoadedSectionAnim(int32 section) {
    int32 block =
        CAnimManager::GetAnimationBlockIndex(
            CShopping::ms_sectionNames[section]);
    if (block != -1)
        CStreaming::SetModelIsDeletable(block + 0x63E7);
}

// 0x42E2B4.
void CShopping::ShutdownForRestart() {
    ms_shopLoaded[0] = '\0';
    RemoveLoadedSectionAnim(ms_priceSectionLoaded);
    ms_priceSectionLoaded = 0;
    ms_numPriceModifiers = 0;
    std::memset(ms_bHasBought, 0, sizeof(ms_bHasBought));
}

// 0x42E32C.
void CShopping::RemoveLoadedShop() {
    ms_shopLoaded[0] = '\0';
    RemoveLoadedSectionAnim(ms_priceSectionLoaded);
    ms_priceSectionLoaded = 0;
}

// 0x42EA74. Quirk: ms_shopLoaded is not cleared here.
void CShopping::RemoveLoadedPrices() {
    RemoveLoadedSectionAnim(ms_priceSectionLoaded);
    ms_priceSectionLoaded = 0;
}

// 0x42E384. Always scans all 560 keys.
int32 CShopping::GetItemIndex(uint32 key) {
    for (int32 i = 0; i < 560; ++i) {
        if (ms_keys[i] == key)
            return i;
    }
    return -1;
}

// 0x42E3B4. Quirk (TERAMATI): type 2 (CarPaintJobs) assigns
// nothing in the original — the standalone body returns the low
// 32 bits of the name pointer left in w0. INFERENSI: an
// uninitialised local in the source; each inlined call site
// observes a different leftover register (noted at those sites).
uint32 CShopping::GetKey(const char* name, int32 type) {
    if (type >= 4 && type <= 6)
        return CKeyGen::GetUppercaseKey(name);
    if (type == 2)
        return static_cast<uint32>(
            reinterpret_cast<std::uintptr_t>(name));
    if (type == 9)
        return static_cast<uint32>(
            CWeaponInfo::FindWeaponType(name));
    int32 key = -1;
    CModelInfo::GetModelInfo(name, &key);
    return static_cast<uint32>(key);
}

// 0x42E500. Only the outermost section name is compared; nested
// sections are skipped by depth counting. Lines starting with
// '#' or empty are ignored; "end" at depth 0 / EOF returns false.
bool CShopping::FindSection(unsigned long long file,
                            const char* name) {
    int32 depth = 0;
    char* line = CFileLoader::LoadLine(file);
    while (line) {
        if (line[0] != '\0' && line[0] != '#') {
            if (std::strncmp(line, "section", 7) == 0) {
                std::strtok(line, " \t");
                char* token = std::strtok(nullptr, " \t");
                ++depth;
                if (depth == 1 &&
                    strcasecmp(name, token) == 0)
                    return true;
            } else if (line[0] == 'e' && line[1] == 'n' &&
                       line[2] == 'd') {
                if (depth <= 0)
                    return false;
                --depth;
            }
        }
        line = CFileLoader::LoadLine(file);
    }
    return false;
}

// 0x42E604. Returns the next section's name token, or nullptr on
// "end" / EOF.
const char* CShopping::GetNextSection(unsigned long long file) {
    char* line = CFileLoader::LoadLine(file);
    while (line) {
        if (line[0] != '\0' && line[0] != '#') {
            if (std::strncmp(line, "section", 7) == 0) {
                std::strtok(line, " \t");
                return std::strtok(nullptr, " \t");
            }
            if (line[0] == 'e' && line[1] == 'n' && line[2] == 'd')
                return nullptr;
        }
        line = CFileLoader::LoadLine(file);
    }
    return nullptr;
}

// 0x42EAC0.
bool CShopping::FindSectionInSection(unsigned long long file,
                                     const char* section,
                                     const char* subSection) {
    return FindSection(file, section) &&
           FindSection(file, subSection);
}

// 0x42E6C0. Quirk: section 2 items get key == section - 4 == -2
// (leftover register, TERAMATI). Unknown section name (-1) is
// stored as loaded and indexes ms_sectionNames[-1] at the end.
void CShopping::LoadPrices(const char* name) {
    int32 section = GetPriceSectionFromName(name);
    if (section == ms_priceSectionLoaded)
        return;
    if (ms_priceSectionLoaded != 0) {
        RemoveLoadedSectionAnim(ms_priceSectionLoaded);
        ms_priceSectionLoaded = 0;
    }
    ms_priceSectionLoaded = section;
    ms_numPrices = 0;
    ms_numItemsInShop = 0;
    CTimer::Suspend();
    unsigned long long file =
        CFileMgr::OpenFile("data\\shopping.dat", "r");
    if (FindSection(file, "prices"))
        FindSection(file, name);
    char* line;
    while ((line = CFileLoader::LoadLine(file)) != nullptr) {
        if (line[0] == '\0' || line[0] == '#')
            continue;
        if (line[0] == 'e' && line[1] == 'n' && line[2] == 'd')
            break;
        char* token = std::strtok(line, " \t,");
        uint32 key;
        if (section >= 4 && section <= 6) {
            key = CKeyGen::GetUppercaseKey(token);
        } else if (section == 2) {
            key = static_cast<uint32>(section - 4);
        } else if (section == 9) {
            key = static_cast<uint32>(
                CWeaponInfo::FindWeaponType(token));
        } else {
            int32 model = -1;
            CModelInfo::GetModelInfo(token, &model);
            key = static_cast<uint32>(model);
        }
        ItemPrice& item = ms_prices[ms_numPrices];
        item.key = key;
        std::strncpy(item.nameTag, std::strtok(nullptr, " \t,"),
                     sizeof(item.nameTag));
        if (section == 4 || section == 5) {
            char* model = std::strtok(nullptr, " \t,");
            char* type = std::strtok(nullptr, " \t,");
            item.clothes.modelKey =
                CKeyGen::GetUppercaseKey(model);
            item.clothes.type =
                static_cast<uint32>(std::atoi(type));
        } else if (section == 6) {
            char* type1 = std::strtok(nullptr, " \t,");
            char* tex = std::strtok(nullptr, " \t,");
            item.tattoos.type1 = type1[0] == '-'
                ? 0xFFFFFFFFu
                : static_cast<uint32>(std::atoi(type1));
            item.tattoos.texKey = CKeyGen::GetUppercaseKey(tex);
        } else if (section == 9) {
            item.weapon.ammo = static_cast<uint32>(
                std::atoi(std::strtok(nullptr, " \t,")));
        }
        // Skip stat1/change/stat2/change, price is the 5th token.
        std::strtok(nullptr, " \t,");
        std::strtok(nullptr, " \t,");
        std::strtok(nullptr, " \t,");
        std::strtok(nullptr, " \t,");
        item.price = static_cast<uint32>(
            std::atoi(std::strtok(nullptr, " \t,")));
        for (int32 i = 0; i < ms_numPriceModifiers; ++i) {
            if (ms_priceModifiers[i].key == key)
                item.price = ms_priceModifiers[i].price;
        }
        ++ms_numPrices;
    }
    CFileMgr::CloseFile(file);
    int32 block = CAnimManager::GetAnimationBlockIndex(
        ms_sectionNames[section]);
    if (block != -1) {
        CStreaming::RequestModel(block + 0x63E7, 0x1A);
        CStreaming::LoadAllRequestedModels(true);
    }
    CTimer::Resume();
}

// 0x42EDCC (file-local helper, global symbol). Flags word is the
// uint16 at modelInfo+0x2C masked with 0x7D00 (TERAMATI); field
// names INFERENSI. Dereferences vehicle unconditionally.
bool IsValidModForVehicle(uint32 key, CVehicle* vehicle) {
    const void* modInfo = CModelInfo::ms_modelInfoPtrs[key];
    uint32 flags = At<uint16>(modInfo, 0x2C) & 0x7D00;
    if (flags == 0x4400) {
        if (At<uint8>(vehicle, 0x247) != 0)
            return false;
        if (At<uint8>(vehicle, 0x232) != 1)
            return true;
        return (At<uint8>(vehicle, 0x56E) & 0x10) != 0;
    }
    const void* vehicleInfo = CModelInfo::ms_modelInfoPtrs[
        At<int16>(vehicle, 0x32)];
    if (flags == 0x900) {
        int32 wheelClass = At<int8>(vehicleInfo, 0x7F);
        int32 count =
            CVehicleModelInfo::GetNumWheelUpgrades(wheelClass);
        for (int32 i = 0; i < count; ++i) {
            if (static_cast<uint32>(
                    CVehicleModelInfo::GetWheelUpgrade(
                        wheelClass, i)) == key)
                return true;
        }
        return false;
    }
    for (int32 i = 0; i < 18; ++i) {
        if (static_cast<uint32>(
                At<int16>(vehicleInfo, 0x65E + i * 2)) == key)
            return true;
    }
    return false;
}

// 0x42EB04. Quirks: the "bought" shop returns without
// CTimer::Resume(); section 2 items get the token pointer
// truncated to 32 bits as key (leftover register, TERAMATI).
void CShopping::LoadShop(const char* name) {
    if (strcasecmp(name, ms_shopLoaded) == 0)
        return;
    std::strcpy(ms_shopLoaded, name);
    CTimer::Suspend();
    ms_numItemsInShop = 0;
    if (strcasecmp("bought", name) == 0) {
        for (int32 i = 0; i < ms_numPrices; ++i) {
            uint32 key = ms_prices[i].key;
            if (ms_bHasBought[GetItemIndex(key)])
                ms_shopContents[ms_numItemsInShop++] = key;
        }
        return;  // no Resume, as in the original
    }
    unsigned long long file =
        CFileMgr::OpenFile("data\\shopping.dat", "r");
    if (FindSection(file, "shops"))
        FindSection(file, name);
    char* line;
    while ((line = CFileLoader::LoadLine(file)) != nullptr) {
        if (line[0] == '\0' || line[0] == '#')
            continue;
        if (line[0] == 'e' && line[1] == 'n' && line[2] == 'd')
            break;
        char* token = std::strtok(line, " \t");
        if (std::strcmp("type", token) == 0) {
            char type[32];  // size INFERENSI (stack slot)
            std::strcpy(type, std::strtok(nullptr, " \t"));
            LoadPrices(type);
        } else if (std::strcmp("item", token) == 0) {
            char* item = std::strtok(nullptr, " \t");
            int32 section = ms_priceSectionLoaded;
            uint32 key;
            if (section >= 4 && section <= 6) {
                key = CKeyGen::GetUppercaseKey(item);
            } else if (section == 9) {
                key = static_cast<uint32>(
                    CWeaponInfo::FindWeaponType(item));
            } else if (section == 2) {
                key = static_cast<uint32>(
                    reinterpret_cast<std::uintptr_t>(item));
            } else {
                int32 model = -1;
                CModelInfo::GetModelInfo(item, &model);
                key = static_cast<uint32>(model);
            }
            if (section == 1 &&
                !IsValidModForVehicle(
                    key, FindPlayerVehicle(-1, false)))
                continue;
            ms_shopContents[ms_numItemsInShop++] = key;
        }
    }
    CFileMgr::CloseFile(file);
    CTimer::Resume();
}

// 0x42F0C4. No bounds check on the 20 modifiers (quirk).
void CShopping::AddPriceModifier(uint32 key, int32 price) {
    int32 i;
    for (i = 0; i < ms_numPriceModifiers; ++i) {
        if (ms_priceModifiers[i].key == key) {
            ms_priceModifiers[i].price =
                static_cast<uint32>(price);
            break;
        }
    }
    if (i == ms_numPriceModifiers) {
        ms_priceModifiers[i].key = key;
        ms_priceModifiers[i].price = static_cast<uint32>(price);
        ++ms_numPriceModifiers;
    }
    int32 item = FindItem(key);
    if (item != -1)
        ms_prices[item].price = static_cast<uint32>(price);
}

// 0x42EF6C. Quirk: section 2 key is the section index itself
// (leftover register, TERAMATI).
void CShopping::AddPriceModifier(const char* name,
                                 const char* section,
                                 int32 price) {
    int32 sectionIndex = GetPriceSectionFromName(section);
    uint32 key;
    if (sectionIndex >= 4 && sectionIndex <= 6) {
        key = CKeyGen::GetUppercaseKey(name);
    } else if (sectionIndex == 2) {
        key = static_cast<uint32>(sectionIndex);
    } else if (sectionIndex == 9) {
        key = static_cast<uint32>(
            CWeaponInfo::FindWeaponType(name));
    } else {
        int32 model = -1;
        CModelInfo::GetModelInfo(name, &model);
        key = static_cast<uint32>(model);
    }
    AddPriceModifier(key, price);
}

// 0x42F198.
int32 CShopping::FindItem(uint32 key) {
    for (int32 i = 0; i < ms_numPrices; ++i) {
        if (ms_prices[i].key == key)
            return i;
    }
    return -1;
}

// 0x42F2D0. Swap-remove with the last modifier.
void CShopping::RemovePriceModifier(uint32 key) {
    int32 i;
    for (i = 0; i < ms_numPriceModifiers; ++i) {
        if (ms_priceModifiers[i].key == key)
            break;
    }
    if (i == ms_numPriceModifiers)
        return;
    --ms_numPriceModifiers;
    if (ms_numPriceModifiers >= 1)
        ms_priceModifiers[i] =
            ms_priceModifiers[ms_numPriceModifiers];
}

// 0x42F1E0. Quirk: section 2 key is the section index itself.
void CShopping::RemovePriceModifier(const char* name,
                                    const char* section) {
    int32 sectionIndex = GetPriceSectionFromName(section);
    uint32 key;
    if (sectionIndex >= 4 && sectionIndex <= 6) {
        key = CKeyGen::GetUppercaseKey(name);
    } else if (sectionIndex == 2) {
        key = static_cast<uint32>(sectionIndex);
    } else if (sectionIndex == 9) {
        key = static_cast<uint32>(
            CWeaponInfo::FindWeaponType(name));
    } else {
        int32 model = -1;
        CModelInfo::GetModelInfo(name, &model);
        key = static_cast<uint32>(model);
    }
    RemovePriceModifier(key);
}

// 0x42F348. Quirk: unknown key indexes ms_prices[-1]; price is
// converted as signed before the level multiplier.
int32 CShopping::GetPrice(uint32 key) {
    int32 index = FindItem(key);
    return static_cast<int32>(
        kPriceMultipliers[CTheZones::m_CurrLevel] *
        static_cast<float>(
            static_cast<int32>(ms_prices[index].price)));
}

// 0x42F3C8. Quirk: unknown key returns &ms_prices[-1].nameTag.
const char* CShopping::GetNameTag(uint32 key) {
    return ms_prices[FindItem(key)].nameTag;
}

// 0x42F420. which 0 -> extra1, 1 -> extra2, else 0 (FindItem
// still runs; unknown key indexes ms_prices[-1] for 0/1).
int32 CShopping::GetExtraInfo(uint32 key, int32 which) {
    int32 index = FindItem(key);
    if (which == 0)
        return ms_prices[index].general.extra1;
    if (which == 1)
        return ms_prices[index].general.extra2;
    return 0;
}

// 0x42F4A4. stat is a changing-stat index; respect (66) and
// sexy (80) changes are multiplied by 10.
void CShopping::IncrementStat(int32 stat, int32 change) {
    if (stat == -1)
        return;
    stat = GetStatFromChangingStatIndex(stat);
    IncrementStat2(stat, change);
}

// 0x42F4E4. stat is a CStats id directly.
void CShopping::IncrementStat2(int32 stat, int32 change) {
    if (stat == -1)
        return;
    if (stat == 80 || stat == 66)
        change *= 10;
    CStats::ModifyStat(static_cast<uint16>(stat),
                       static_cast<float>(change));
}

// 0x42F510.
void CShopping::UpdateStats(int32 index, bool bought) {
    const StatModifier& mod = ms_statModifiers[index];
    if (bought) {
        IncrementStat(mod.stat1, mod.stat1Change);
        IncrementStat(mod.stat2, mod.stat2Change);
    } else {
        IncrementStat(mod.stat1, -mod.stat1Change);
        IncrementStat(mod.stat2, -mod.stat2Change);
    }
}

// 0x42F65C. Second argument is unused in the original (TERAMATI).
// Quirks: unknown key reads ms_prices[-1], unknown item writes
// ms_bHasBought[-1]; money is deducted and stats applied before
// the per-section effect, with no affordability check here.
void CShopping::Buy(uint32 key, int32 /*quantity*/) {
    int32 index = FindItem(key);
    int32 itemIndex = GetItemIndex(ms_prices[index].key);
    uint8* player = CWorld::Players +
                    CWorld::PlayerInFocus * 0x1D8;
    CPed* ped = At<CPed*>(player, 0x00);
    // ped+0x540 -> player data, +0x08 -> CPedClothesDesc*
    // (offsets TERAMATI, names INFERENSI).
    CPedClothesDesc* clothes = At<CPedClothesDesc*>(
        At<void*>(ped, 0x540), 0x08);
    CPedClothesDesc* oldClothes =
        gClothesHaveBeenStored ? &gStoredClothesState : clothes;
    int32 price = GetPrice(key);
    At<int32>(player, 0xF0) -= price;
    UpdateStats(itemIndex, true);
    CStats::ModifyStat(62, static_cast<float>(price));
    ms_bHasBought[itemIndex] = true;

    switch (ms_priceSectionLoaded) {
    case 1: {  // CarMods
        CStats::ModifyStat(55, static_cast<float>(price));
        CVehicle* vehicle = FindPlayerVehicle(-1, false);
        const void* vehicleInfo = CModelInfo::ms_modelInfoPtrs[
            At<int16>(vehicle, 0x32)];
        const void* modInfo = CModelInfo::ms_modelInfoPtrs[key];
        vehicle->AddVehicleUpgrade(static_cast<int32>(key));
        if (At<int32>(vehicle, 0x734) != 0)
            return;
        uint16 flags = At<uint16>(modInfo, 0x2C);
        int32 type = (flags >> 10) & 0x1F;
        if ((flags & 0x100) == 0) {
            // vehicleInfo+0x90 -> component table, stride 0x20,
            // type int32 at +0xD0 (TERAMATI offsets).
            const char* table = At<const char*>(vehicleInfo, 0x90);
            type = At<int32>(table + type * 0x20, 0xD0);
        }
        CAutomobile* automobile =
            static_cast<CAutomobile*>(vehicle);
        switch (type) {
        case 2:
            automobile->FixTyre(static_cast<eWheels>(0));
            automobile->FixTyre(static_cast<eWheels>(2));
            automobile->FixTyre(static_cast<eWheels>(1));
            automobile->FixTyre(static_cast<eWheels>(3));
            break;
        case 12:
            automobile->FixPanel(12, static_cast<ePanels>(5));
            break;
        case 13:
            automobile->FixPanel(13, static_cast<ePanels>(6));
            break;
        case 16:
            automobile->FixDoor(16, static_cast<eDoors>(0));
            break;
        case 17:
            automobile->FixDoor(17, static_cast<eDoors>(1));
            break;
        default:
            break;
        }
        return;
    }
    case 2:  // CarPaintJobs
        CStats::ModifyStat(55, static_cast<float>(price));
        return;
    case 4:   // Clothes
    case 5: {  // Haircuts
        CStats::ModifyStat(ms_priceSectionLoaded == 4 ? 14 : 31,
                           static_cast<float>(price));
        int32 type = static_cast<int32>(
            ms_prices[index].clothes.type);
        uint32 oldKey = oldClothes->texturesKeyArray[type];
        if (oldKey != 0)
            UpdateStats(GetItemIndex(oldKey), false);
        clothes->SetTextureAndModel(
            key, ms_prices[index].clothes.modelKey, type);
        if (ms_priceSectionLoaded == 5) {
            FindPlayerWanted(-1)
                ->ClearWantedLevelAndGoOnParole();
            return;
        }
        int32 dependency = CClothes::GetTextureDependency(type);
        if (dependency <= 8 &&
            ((1 << dependency) & 0x18B) != 0) {
            FindPlayerWanted(-1)
                ->ClearWantedLevelAndGoOnParole();
        }
        return;
    }
    case 6:  // Tattoos
        CStats::ModifyStat(30, static_cast<float>(price));
        clothes->SetTextureAndModel(
            key, ms_prices[index].tattoos.texKey, 0);
        return;
    case 7:  // Gifts
        ped->GiveWeapon(static_cast<eWeaponType>(14), 0, false);
        return;
    case 8:  // Food
        CStats::ModifyStat(200, 1.0f);
        CStats::ModifyStat(20, static_cast<float>(price));
        return;
    case 9:  // Weapons
        CStats::ModifyStat(13, static_cast<float>(price));
        if (key == 48) {
            // Player health byte +0x18C -> ped float +0x6B4
            // (offsets TERAMATI, names INFERENSI).
            At<float>(ped, 0x6B4) =
                static_cast<float>(At<uint8>(player, 0x18C));
            return;
        }
        ped->GiveWeapon(static_cast<eWeaponType>(key),
                        ms_prices[index].weapon.ammo, false);
        ped->SetCurrentWeapon(ped->GetWeaponSlot(
            static_cast<eWeaponType>(key)));
        return;
    default:  // None / Furniture / Property / unknown
        return;
    }
}

// 0x42FDBC.
void CShopping::SetCurrentProperty(CMultiBuilding* property) {
    gpCurrentProperty = property;
}

// Player ped's clothes desc, as reached in the original.
static CPedClothesDesc* PlayerClothesDesc() {
    uint8* player = CWorld::Players +
                    CWorld::PlayerInFocus * 0x1D8;
    CPed* ped = At<CPed*>(player, 0x00);
    return At<CPedClothesDesc*>(At<void*>(ped, 0x540), 0x08);
}

// 0x42FDC8.
void CShopping::StoreClothesState() {
    std::memcpy(&gStoredClothesState, PlayerClothesDesc(),
                sizeof(gStoredClothesState));
    gClothesHaveBeenStored = true;
}

// 0x42FE1C.
void CShopping::RestoreClothesState() {
    std::memcpy(PlayerClothesDesc(), &gStoredClothesState,
                sizeof(gStoredClothesState));
    gClothesHaveBeenStored = false;
}

// Component index -> damage query, shared by Store/Restore
// (jump tables 0x74415C / 0x74419C, TERAMATI). Damage manager
// is at vehicle+0x758.
static uint32 GetComponentDamage(CVehicle* vehicle, int32 i) {
    CDamageManager* damage =
        reinterpret_cast<CDamageManager*>(
            static_cast<char*>(static_cast<void*>(vehicle)) +
            0x758);
    switch (i) {
    case 2: return damage->GetWheelStatus(2);
    case 4: return damage->GetWheelStatus(3);
    case 5: return damage->GetWheelStatus(0);
    case 7: return damage->GetWheelStatus(1);
    case 12: return damage->GetPanelStatus(5);
    case 13: return damage->GetPanelStatus(6);
    case 16: return damage->GetDoorStatus(
                 static_cast<eDoors>(0));
    case 17: return damage->GetDoorStatus(
                 static_cast<eDoors>(1));
    default: return 0;
    }
}

// 0x42FE6C. Upgrades are int16[15] at vehicle+0x57A; damage is
// skipped when vehicle+0x734 is non-zero (name INFERENSI).
void CShopping::StoreVehicleMods() {
    CVehicle* vehicle = FindPlayerVehicle(-1, false);
    std::memcpy(gStoredVehicleMods,
                static_cast<char*>(static_cast<void*>(vehicle)) +
                    0x57A,
                sizeof(gStoredVehicleMods));
    if (At<int32>(vehicle, 0x734) != 0)
        return;
    for (int32 i = 0; i < 25; ++i) {
        gComponentDamageState[i] = static_cast<int8>(
            GetComponentDamage(vehicle, i));
    }
}

// 0x42FF64.
void CShopping::RestoreVehicleMods() {
    CVehicle* vehicle = FindPlayerVehicle(-1, false);
    char* upgrades =
        static_cast<char*>(static_cast<void*>(vehicle)) + 0x57A;
    for (int32 i = 0; i < 15; ++i) {
        int16 current = At<int16>(upgrades, i * 2);
        if (current != -1)
            vehicle->RemoveVehicleUpgrade(current);
        int16 stored = gStoredVehicleMods[i];
        At<int16>(upgrades, i * 2) = stored;
        if (stored != -1)
            CStreaming::RequestVehicleUpgrade(stored, 10);
    }
    CStreaming::LoadAllRequestedModels(false);
    vehicle->SetupUpgradesAfterLoad();
    for (int32 i = 0; i < 15; ++i) {
        if (gStoredVehicleMods[i] != -1)
            CStreaming::SetModelIsDeletable(
                gStoredVehicleMods[i]);
    }
    if (At<int32>(vehicle, 0x734) != 0)
        return;
    CDamageManager* damage =
        reinterpret_cast<CDamageManager*>(
            static_cast<char*>(static_cast<void*>(vehicle)) +
            0x758);
    CAutomobile* automobile =
        static_cast<CAutomobile*>(vehicle);
    for (int32 i = 0; i < 25; ++i) {
        int8 state = gComponentDamageState[i];
        if (state < 1)
            continue;
        switch (i) {
        case 2: damage->SetWheelStatus(2, state); break;
        case 4: damage->SetWheelStatus(3, state); break;
        case 5: damage->SetWheelStatus(0, state); break;
        case 7: damage->SetWheelStatus(1, state); break;
        case 12:
            damage->SetPanelStatus(5, state);
            automobile->SetPanelDamage(
                static_cast<ePanels>(5), true);
            break;
        case 13:
            damage->SetPanelStatus(6, state);
            automobile->SetPanelDamage(
                static_cast<ePanels>(6), true);
            break;
        case 16:
            damage->SetDoorStatus(static_cast<eDoors>(0),
                                  state);
            automobile->SetDoorDamage(
                static_cast<eDoors>(0), true);
            break;
        case 17:
            damage->SetDoorStatus(static_cast<eDoors>(1),
                                  state);
            automobile->SetDoorDamage(
                static_cast<eDoors>(1), true);
            break;
        default:
            break;
        }
    }
}

// 0x430228. Quirk: unknown key reads ms_bHasBought[-1].
bool CShopping::HasPlayerBought(uint32 key) {
    return ms_bHasBought[GetItemIndex(key)];
}

// 0x430260. Quirk: unknown key writes ms_bHasBought[-1].
void CShopping::SetPlayerHasBought(uint32 key) {
    ms_bHasBought[GetItemIndex(key)] = true;
}

// 0x580E54. The malloc+copy per value is the inlined save
// helper in the original (TERAMATI), kept as-is.
bool CShopping::Save() {
    void* copy = std::malloc(4);
    *static_cast<int32*>(copy) = ms_numPriceModifiers;
    CGenericGameStorage::_SaveDataToWorkBuffer(copy, 4);
    std::free(copy);
    for (int32 i = 0; i < ms_numPriceModifiers; ++i) {
        copy = std::malloc(8);
        *static_cast<PriceModifier*>(copy) =
            ms_priceModifiers[i];
        CGenericGameStorage::_SaveDataToWorkBuffer(copy, 8);
        std::free(copy);
    }
    copy = std::malloc(4);
    *static_cast<uint32*>(copy) = ms_numBuyableItems;
    CGenericGameStorage::_SaveDataToWorkBuffer(copy, 4);
    std::free(copy);
    CGenericGameStorage::_SaveDataToWorkBuffer(
        ms_bHasBought, static_cast<int32>(ms_numBuyableItems));
    return true;
}

// 0x580F28.
bool CShopping::Load() {
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &ms_numPriceModifiers, 4);
    for (int32 i = 0; i < ms_numPriceModifiers; ++i) {
        CGenericGameStorage::_LoadDataFromWorkBuffer(
            &ms_priceModifiers[i], 8);
    }
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        &ms_numBuyableItems, 4);
    CGenericGameStorage::_LoadDataFromWorkBuffer(
        ms_bHasBought, static_cast<int32>(ms_numBuyableItems));
    return true;
}
