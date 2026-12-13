#pragma once

#include "../../core/Types.h"

// CShopping — Control/shopping.cpp in the original (DWARF
// shopping.h:39, byte_size 1, all-static). All 34 ledger symbols
// reimplemented in Shopping.cpp from the arm64 disassembly at
// 0x42DEE8..0x43029C and 0x580E54..0x580FB4 (Save/Load) of the
// locked target build (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global. No other file in this repo references
// CShopping yet, so there is no placeholder to dedupe (checked
// 2026-12-13).

class CMultiBuilding;

class CShopping {
public:
    // ItemPrice (shopping.h:43, byte_size 0x18, TERAMATI).
    struct ItemPrice {
        uint32 key;    // 0x00
        uint32 price;  // 0x04
        union {        // 0x08
            struct {
                uint32 ammo;  // weapon, +0x00
            } weapon;
            struct {
                uint32 modelKey;  // clothes, +0x00
                uint32 type;      // clothes, +0x04
            } clothes;
            struct {
                uint32 type1;   // tattoos, +0x00
                uint32 texKey;  // tattoos, +0x04
            } tattoos;
            struct {
                int32 extra1;  // general, +0x00
                int32 extra2;  // general, +0x04
            } general;
        };
        char nameTag[8];  // 0x10
    };
    // StatModifier (shopping.h:70, byte_size 4, TERAMATI).
    struct StatModifier {
        int8 stat1;        // 0x00
        int8 stat1Change;  // 0x01
        int8 stat2;        // 0x02
        int8 stat2Change;  // 0x03
    };
    // PriceModifier (shopping.h:77, byte_size 8, TERAMATI).
    struct PriceModifier {
        uint32 key;    // 0x00
        uint32 price;  // 0x04
    };

    static int32 ms_priceSectionLoaded;          // 0xA02298
    static int32 ms_numPrices;                   // 0xA0229C
    static ItemPrice ms_prices[300];             // 0xA022A8
    static int32 ms_numPriceModifiers;           // 0xA022A0
    static PriceModifier ms_priceModifiers[20];  // 0xA03EC8
    static int32 ms_shopType;                    // 0xA05318
    static char ms_shopLoaded[24];               // 0xA0531C
    static int32 ms_numItemsInShop;              // 0xA05334
    static uint32 ms_shopContents[300];          // 0xA05338
    // .data 0x85F8A8, 11 entries (TERAMATI via .rela.dyn addends):
    // "None", "CarMods", "CarPaintJobs", "Furniture", "Clothes",
    // "Haircuts", "Tattoos", "Gifts", "Food", "Weapons",
    // "Property". Index == price section / shop type.
    static const char* ms_sectionNames[11];
    static uint32 ms_numBuyableItems;            // 0xA022A4
    static uint32 ms_keys[560];                  // 0xA03F68
    static StatModifier ms_statModifiers[560];   // 0xA04828
    static bool ms_bHasBought[560];              // 0xA050E8

    static void Init();                           // 0x42E008
    static void ShutdownForRestart();             // 0x42E2B4
    static void LoadPrices(const char* name);     // 0x42E6C0
    static void LoadShop(const char* name);       // 0x42EB04
    static void LoadStats();                      // 0x42E06C
    static int32 GetPrice(uint32 key);            // 0x42F348
    static void Buy(uint32 key, int32 quantity);  // 0x42F65C
    static void IncrementStat(int32 stat, int32 change);   // 0x42F4A4
    static void IncrementStat2(int32 stat, int32 change);  // 0x42F4E4
    static void UpdateStats(int32 index, bool bought);     // 0x42F510
    static int32 GetExtraInfo(uint32 key, int32 which);    // 0x42F420
    static const char* GetNameTag(uint32 key);             // 0x42F3C8
    static void RemoveLoadedShop();               // 0x42E32C
    static void RemoveLoadedPrices();             // 0x42EA74
    static int32 GetPriceSectionFromName(const char* name);  // 0x42DEE8
    static void SetCurrentProperty(CMultiBuilding* property);  // 0x42FDBC
    static void StoreClothesState();              // 0x42FDC8
    static void RestoreClothesState();            // 0x42FE1C
    static void StoreVehicleMods();               // 0x42FE6C
    static void RestoreVehicleMods();             // 0x42FF64
    static void SetPlayerHasBought(uint32 key);   // 0x430260
    static bool HasPlayerBought(uint32 key);      // 0x430228
    static void AddPriceModifier(const char* name, const char* section,
                                 int32 price);    // 0x42EF6C
    static void AddPriceModifier(uint32 key, int32 price);  // 0x42F0C4
    static void RemovePriceModifier(const char* name,
                                    const char* section);  // 0x42F1E0
    static void RemovePriceModifier(uint32 key);           // 0x42F2D0
    static bool Save();                                    // 0x580E54
    static bool Load();                                    // 0x580F28
    static uint32 GetKey(const char* name, int32 type);    // 0x42E3B4
    static int32 FindItem(uint32 key);                     // 0x42F198
    static int32 GetItemIndex(uint32 key);                 // 0x42E384
    static bool FindSection(unsigned long long file,
                            const char* name);             // 0x42E500
    static const char* GetNextSection(unsigned long long file);  // 0x42E604
    static bool FindSectionInSection(unsigned long long file,
                                     const char* section,
                                     const char* subSection);  // 0x42EAC0

    // Declared in DWARF (shopping.h:95-103) but no symbol in the
    // locked build (inlined at every call site / dead); bodies
    // BELUM TERBUKTI, declared only for the original signatures.
    static int32 GetNumItemsInShop();
    static int32 GetItemInShop(int32 index);
    static const char* GetShopLoaded();
    static int32 GetPricesLoaded();
    static const char* GetPriceSectionName(int32 section);
};

VALIDATE_SIZE(CShopping, 0x1);
VALIDATE_SIZE(CShopping::ItemPrice, 0x18);
VALIDATE_OFFSET(CShopping::ItemPrice, key, 0x0);
VALIDATE_OFFSET(CShopping::ItemPrice, price, 0x4);
VALIDATE_OFFSET(CShopping::ItemPrice, nameTag, 0x10);
VALIDATE_SIZE(CShopping::StatModifier, 0x4);
VALIDATE_OFFSET(CShopping::StatModifier, stat1, 0x0);
VALIDATE_OFFSET(CShopping::StatModifier, stat1Change, 0x1);
VALIDATE_OFFSET(CShopping::StatModifier, stat2, 0x2);
VALIDATE_OFFSET(CShopping::StatModifier, stat2Change, 0x3);
VALIDATE_SIZE(CShopping::PriceModifier, 0x8);
VALIDATE_OFFSET(CShopping::PriceModifier, key, 0x0);
VALIDATE_OFFSET(CShopping::PriceModifier, price, 0x4);
