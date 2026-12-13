#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h" // CVector

// CPickups / CPickup / CPickupMessage — original in
// Control/pickups.cpp (DWARF decl Control/pickups.h:179 CPickups,
// CPickup size 0x24, CPickupMessage size 0x28). All 37 ledger
// CPickups symbols are reimplemented in Pickups.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...); Save/Load live in SaveLoad/savegame_overlay.cpp in
// the original. Status: reversed, NOT yet verified on device
// (verified only after Farhan's real-device test). Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// CPickup's own methods (Update, Remove, GiveUsAPickUpObject, ...)
// are a separate ledger class, not yet reversed; they are only
// declared here as externals. CPickups::FindColourIndexForWeaponMI,
// RegisterLineEffect, SendUpdateToClients and
// ProcessUpdateFromServer are declared in the original header
// (DWARF) but have no symbol in this build (inlined/absent), so
// they are not declared here either.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Minimal `class CPickups` stand-ins exist in Core/Entity.cpp,
//   Core/Physical.h, Core/World.cpp, Core/Interior.cpp,
//   Core/Cheat.cpp and HUD/Radar.cpp (the last also declares
//   `static uint8* aPickUps`, wrong type). This header is the real
//   CPickups; those stand-ins must be removed and this header
//   included instead. Note Interior.cpp/Cheat.cpp declare
//   GenerateNewOne/GenerateNewOne_WeaponType/
//   GivePlayerGoodiesWithPickUpMI as void; the real return type
//   is Int32/Int32/bool (DWARF).
// - Peds/Ped.cpp reaches CreatePickupCoorsCloseToCoors through an
//   asm alias; the real declaration below supersedes it.
// - eWeaponType is only forward-declared here (compatible with
//   the full definition in Weapons/Weapon.h and the forward
//   declarations in Core/Physical.h, Objects/Object.h, ...).

class CEntity;
class CObject;
class CPlayerPed;
class CVehicle;
struct CMsgPickup; // network message, not yet reversed

enum eWeaponType : int32; // full enum in Weapons/Weapon.h

// Pickup types. CPickup::Type is a plain UInt8 in the original
// (no enum in DWARF); the numeric values below are TERAMATI from
// the comparisons in Pickups.cpp, the names are INFERENSI from
// the gta-reversed PC reference.
enum ePickupType : uint8 {
    PICKUP_NONE = 0,
    PICKUP_IN_SHOP = 1,
    PICKUP_ON_STREET = 2,
    PICKUP_ONCE = 3,
    PICKUP_ONCE_TIMEOUT = 4,
    PICKUP_ONCE_TIMEOUT_SLOW = 5,
    PICKUP_COLLECTABLE1 = 6,
    PICKUP_IN_SHOP_OUT_OF_STOCK = 7,
    PICKUP_MONEY = 8,
    PICKUP_MINE_INACTIVE = 9,
    PICKUP_MINE_ACTIVE = 10,
    PICKUP_NAUTICAL_MINE_INACTIVE = 11,
    PICKUP_NAUTICAL_MINE_ACTIVE = 12,
    PICKUP_FLOATINGPACKAGE = 13,
    PICKUP_FLOATINGPACKAGE_FLOATING = 14,
    PICKUP_ON_STREET_SLOW = 15,
    PICKUP_ASSET_REVENUE = 16,
    PICKUP_PROPERTY_LOCKED = 17,
    PICKUP_PROPERTY_FORSALE = 18,
    PICKUP_MONEY_DOESNTDISAPPEAR = 19,
    PICKUP_SNAPSHOT = 20,
    PICKUP_2P = 21,
    PICKUP_2P_SLOW = 22,
};

// CPickup (Control/pickups.h, size 0x24, DWARF). Quirk TERAMATI:
// pObject sits at offset 0x04, only 4-byte aligned (the layout is
// the 32-bit original with a widened pointer squeezed in), so the
// whole array is 620 * 0x24 bytes with unaligned object pointers.
// Never take &pObject without going through a byte offset.
class CPickup {
public:
    float CurrentValue;                     // 0x00
    CObject* pObject __attribute__((packed)); // 0x04
    int32 MonetaryValue;                    // 0x0C
    uint32 RegenerationTime;                // 0x10
    int16 CoorsX;                           // 0x14, world x * 8
    int16 CoorsY;                           // 0x16, world y * 8
    int16 CoorsZ;                           // 0x18, world z * 8
    uint16 MoneyPerDay;                     // 0x1A
    uint16 MI;                              // 0x1C
    uint16 ReferenceIndex;                  // 0x1E
    uint8 Type;                             // 0x20, ePickupType
    uint8 State : 1;                        // 0x21 bit 0
    uint8 bNoAmmo : 1;                      // 0x21 bit 1
    uint8 bHelpMessageDisplayed : 1;        // 0x21 bit 2
    uint8 bIsPickupNearby : 1;              // 0x21 bit 3
    uint8 TextIndex : 3;                    // 0x21 bits 4..6
    // 0x21 bit 7, 0x22..0x23 padding

    // External, not yet reversed (separate ledger class).
    bool Update(CPlayerPed* player, CVehicle* vehicle,
                int32 playerIndex);                  // 0x3E4AB4
    void Remove();                                   // 0x3E427C
    void GetRidOfObjects();                          // 0x3E4A20
    void ProcessGunShot(CVector* start, CVector* end); // 0x3E6D74
    void GiveUsAPickUpObject(CObject** object,
                             int32 modelIndex);      // 0x3E46D4
    void ExtractAmmoFromPickup(CPlayerPed* player);  // 0x3E6F30
    bool IsPickUpCloseEnoughForObjects();            // 0x3E4678
    bool PickUpShouldBeInvisible();                  // 0x3E73E4
    static int32 FindTextIndexForString(char* text); // 0x3E67F4
    static char* FindStringForTextIndex(int32 index); // 0x3E7374
};

VALIDATE_SIZE(CPickup, 0x24);
VALIDATE_OFFSET(CPickup, CurrentValue, 0x00);
VALIDATE_OFFSET(CPickup, pObject, 0x04);
VALIDATE_OFFSET(CPickup, MonetaryValue, 0x0C);
VALIDATE_OFFSET(CPickup, RegenerationTime, 0x10);
VALIDATE_OFFSET(CPickup, CoorsX, 0x14);
VALIDATE_OFFSET(CPickup, MoneyPerDay, 0x1A);
VALIDATE_OFFSET(CPickup, MI, 0x1C);
VALIDATE_OFFSET(CPickup, ReferenceIndex, 0x1E);
VALIDATE_OFFSET(CPickup, Type, 0x20);

// CPickupMessage (Control/pickups.h, size 0x28, DWARF).
class CPickupMessage {
public:
    float ScreenX;                          // 0x00
    float ScreenY;                          // 0x04
    eWeaponType WeaponType;                 // 0x08
    float ScaleX;                           // 0x0C
    float ScaleY;                           // 0x10
    uint8 R;                                // 0x14
    uint8 G;                                // 0x15
    uint8 B;                                // 0x16
    uint8 A;                                // 0x17
    uint8 bOutOfStock : 1;                  // 0x18 bit 0
    uint8 bInsertAmountInString : 1;        // 0x18 bit 1
    uint8 MessageNumber;                    // 0x19
    // 0x1A..0x1B padding
    uint32 Amount;                          // 0x1C
    uint16* pGxtString;                     // 0x20, GxtChar* in DWARF
};

VALIDATE_SIZE(CPickupMessage, 0x28);
VALIDATE_OFFSET(CPickupMessage, WeaponType, 0x08);
VALIDATE_OFFSET(CPickupMessage, ScaleX, 0x0C);
VALIDATE_OFFSET(CPickupMessage, R, 0x14);
VALIDATE_OFFSET(CPickupMessage, Amount, 0x1C);
VALIDATE_OFFSET(CPickupMessage, pGxtString, 0x20);

class CPickups {
public:
    static CPickup aPickUps[620];           // 0x991AB8
    static CPickupMessage aMessages[16];    // 0x9971E8
    static uint16 NumMessages;              // 0x997468
    static int32 aPickUpsCollected[20];     // 0x99746C
    static uint16 CollectedPickUpIndex;     // 0x9974BC
    static bool bPickUpcamActivated;        // 0x9974BE
    static CEntity* pPlayerVehicle;         // 0x9974C0
    static CVector StaticCamCoors;          // 0x9974C8
    static uint32 StaticCamStartTime;       // 0x9974D4
    static int32 PlayerOnWeaponPickup;      // 0x9974D8
    static uint8 DisplayHelpMessage;        // 0x85F83C, init 10

    static void Init();                     // 0x3E4114
    static void ReInit();                   // 0x3E418C
    static void Update();                   // 0x3E4308
    static int32 GenerateNewOne(CVector pos, uint32 modelId,
                                uint8 type, uint32 value,
                                uint32 moneyPerDay, bool isEmpty,
                                char* message); // 0x3E6488
    static int32 GenerateNewOne_WeaponType(CVector pos,
                                           eWeaponType weaponType,
                                           uint8 type, uint32 ammo,
                                           bool isEmpty,
                                           char* message); // 0x3E6890
    static bool TryToMerge_WeaponType(CVector pos,
                                      eWeaponType weaponType,
                                      uint8 type, uint32 ammo,
                                      bool isEmpty); // 0x3E6924
    static int32 ModelForWeapon(eWeaponType weaponType); // 0x3E6908
    static eWeaponType WeaponForModel(int32 modelId);    // 0x3E6A0C
    static bool IsPickUpPickedUp(int32 index);           // 0x3E6AB4
    static void RemovePickUp(int32 index);               // 0x3E6C0C
    static void UpdateMoneyPerDay(int32 index,
                                  uint16 moneyPerDay);   // 0x3E6CDC
    static void DetonateMinesHitByGunShot(CVector* start,
                                          CVector* end); // 0x3E6D18
    static void DoPickUpEffects(CEntity* entity);        // 0x3E75F4
    static void DoMoneyEffects(CEntity* entity);         // 0x3E8294
    static void DoMineEffects(CEntity* entity);          // 0x3E843C
    static void DoCollectableEffects(CEntity* entity);   // 0x3E7F60
    static void RenderPickUpText();                      // 0x3E8764
    static void CreatePickupCoorsCloseToCoors(float x, float y,
                                              float z, float* outX,
                                              float* outY,
                                              float* outZ); // 0x3E8E4C
    static bool TestForPickupsInBubble(CVector pos,
                                       float radius);    // 0x3E911C
    static bool GivePlayerGoodiesWithPickUpMI(uint16 modelId,
                                              int32 playerIndex); // 0x3E7098
    static void PassTime(uint32 time);                   // 0x3E936C
    static void AddToCollectedPickupsArray(int32 index); // 0x3E6440
    static int32 GetNewUniquePickupIndex(int32 index);   // 0x3E6860
    static int32 GetUniquePickupIndex(int32 index);      // 0x3E73C8
    static int32 GetActualPickupIndex(int32 index);      // 0x3E6CAC
    static bool Save();                                  // 0x57F314
    static bool Load();                                  // 0x57F408
    static void CreateSomeMoney(CVector pos, int32 amount); // 0x3E8AA8
    static CPickup* FindPickUpForThisObject(CObject* object); // 0x3E7F20
    static void RemoveUnnecessaryPickups(const CVector& pos,
                                         float radius);  // 0x3E88F8
    static void PictureTaken();                          // 0x3E93BC
    static void PickedUpOyster();                        // 0x3E9198
    static void PickedUpHorseShoe();                     // 0x3E9274
    static void RemovePickupObjects();                   // 0x3E9660
    static bool PlayerCanPickUpThisWeaponTypeAtThisMoment(
        eWeaponType weaponType);                         // 0x3E6EEC
    static void RemovePickUpsInArea(float x1, float x2, float y1,
                                    float y2, float z1,
                                    float z2);           // 0x3E96D8
    static void RemoveMissionPickUps();                  // 0x3E97F8
};
