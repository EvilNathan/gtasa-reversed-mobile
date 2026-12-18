#pragma once

#include "../Fx/FxList.h" // List_c/ListItem_c (canonical owner)

// FurnitureManager_c + FurnitureGroup_c + FurnitureSubGroup_c +
// Furniture_c + FurnitureEntity_c — originals in
// Interiors/FurnitureManager.h (DWARF decl lines 141/158/200/
// 247/286). The 9 FurnitureManager_c ledger symbols are
// reimplemented in FurnitureManager.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...), 0x52AAF0..0x52ADE4 + 0x561EDC..0x56275C.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// No vtables anywhere. Only the manager has ctor/dtor symbols
// (C2/D2, weak; no C1/D1 aliases, TERAMATI symbol table), so
// the .cpp defines exactly those two via asm labels; declaring
// a plain FurnitureManager_c variable will not link, matching
// the original (g_furnitureMan is constructed through C2). The
// other four classes have no ctor/dtor symbols at all: their
// implicit ctors inline to the ListItem_c/List_c member ctors
// (TERAMATI in the manager ctor), leaving every other member
// uninitialised. Group/SubGroup method bodies are separate
// ledger classes, declared here, external.
//
// DWARF bool8 is a typedef for uint8 (mangles as 'h'), so all
// bool8 members/returns/params are uint8 here. Init and
// GetRandomId return int32 (DWARF), not uint8.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Buildings/InteriorManager.h cannot be included together
//   with this header: it pulls Core/Interior.h, which defines
//   its own List_c/ListItem_c and forward-declares
//   Furniture_c/FurnitureEntity_c. Fx/FxList.h is canonical.
// - Core/Interior.cpp and Buildings/InteriorManager.cpp each
//   declare a minimal FurnitureManager_c; this header
//   supersedes both. InteriorManager.cpp declares Init as
//   returning uint8 — same mangling, wrong return type.
// - tests/collision_stubs.cpp weak-stubs GetFurniture/
//   GetRandomId/Exit/Init; the strong definitions here win.

class CEntity;

// FurnitureEntity_c (FurnitureManager.h:141, DWARF size 0x20).
class FurnitureEntity_c : public ListItem_c {
public:
    CEntity* m_pData; // 0x10
    uint16 m_tileX;   // 0x18
    uint16 m_tileY;   // 0x1A
    // 0x1C..0x1F tail padding
};

// Furniture_c (FurnitureManager.h:158, DWARF size 0x20).
class Furniture_c : public ListItem_c {
public:
    uint16 m_modelIndex;   // 0x10
    int16 m_refId;         // 0x12
    uint8 m_width;         // 0x14
    uint8 m_depth;         // 0x15
    uint8 m_ratingMin;     // 0x16
    uint8 m_ratingMax;     // 0x17
    uint8 m_onWindowTile;  // 0x18, bool8
    uint8 m_isTall;        // 0x19, bool8
    uint8 m_isStealable;   // 0x1A, bool8
    uint8 m_maxAngle;      // 0x1B
    // 0x1C..0x1F tail padding
};

// FurnitureSubGroup_c (FurnitureManager.h:200, DWARF size 0x38).
class FurnitureSubGroup_c : public ListItem_c {
public:
    int32 m_id;               // 0x10
    // 0x14..0x17 padding
    List_c m_furnitureList;   // 0x18
    uint8 m_onWindowTile;     // 0x30, bool8
    uint8 m_isTall;           // 0x31, bool8
    uint8 m_isStealable;      // 0x32, bool8
    // 0x33..0x37 tail padding

    // External bodies (separate ledger class).
    uint8 AddFurniture(uint16 modelIndex, int16 refId,
                       uint8 width, uint8 depth,
                       uint8 rating);        // 0x5627E4, bool8
    Furniture_c* GetFurniture(int16 id,
                              uint8 rating); // 0x52A7A8
    int32 GetRandomId(uint8 rating);         // 0x52A8DC
};

// FurnitureGroup_c (FurnitureManager.h:247, DWARF size 0x18):
// nothing but the subgroup list.
class FurnitureGroup_c {
public:
    List_c m_subGroupList; // 0x00

    // External bodies (separate ledger class).
    int32 Init();  // 0x52A9EC
    void Exit();   // 0x52A9F4
    uint8 AddSubGroup(int32 id, int32 a, int32 b, int32 c,
                      int32 d, uint8 e, uint8 f,
                      uint8 g); // 0x52AA2C, bool8
    uint8 AddFurniture(int32 subGroupId, uint16 modelIndex,
                       int16 refId, uint8 width, uint8 depth,
                       uint8 rating); // 0x562760, bool8
    Furniture_c* GetFurniture(int32 subGroupId, int16 id,
                              uint8 rating); // 0x52AA94
    int32 GetRandomId(int32 subGroupId,
                      uint8 rating);         // 0x52AAC4
};

// FurnitureManager_c (FurnitureManager.h:286, DWARF size
// 0x40F0).
class FurnitureManager_c {
public:
    FurnitureGroup_c m_groups[9];               // 0x0000
    FurnitureEntity_c m_furnitureEntities[512]; // 0x00D8
    List_c m_furnitureEntityPool;               // 0x40D8

    FurnitureManager_c();  // C2 only, 0x52ACC4 (see header note)
    ~FurnitureManager_c(); // D2 only, 0x52AD50

    int32 Init(); // 0x561EDC, always returns 1
    void Exit();  // 0x52AAF0
    Furniture_c* GetFurniture(int32 group, int32 subGroup,
                              int16 id,
                              uint8 rating); // 0x52AC58
    int32 GetRandomId(int32 group, int32 subGroup,
                      uint8 rating);         // 0x52AC90
    void LoadFurniture();                    // 0x561F94
    int32 GetGroupId(char* name);            // 0x562214
    int32 GetSubGroupId(char* name);         // 0x5622D0
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(FurnitureEntity_c, 0x20);
VALIDATE_OFFSET(FurnitureEntity_c, m_pData, 0x10);
VALIDATE_OFFSET(FurnitureEntity_c, m_tileX, 0x18);
VALIDATE_OFFSET(FurnitureEntity_c, m_tileY, 0x1A);
VALIDATE_SIZE(Furniture_c, 0x20);
VALIDATE_OFFSET(Furniture_c, m_modelIndex, 0x10);
VALIDATE_OFFSET(Furniture_c, m_refId, 0x12);
VALIDATE_OFFSET(Furniture_c, m_width, 0x14);
VALIDATE_OFFSET(Furniture_c, m_depth, 0x15);
VALIDATE_OFFSET(Furniture_c, m_ratingMin, 0x16);
VALIDATE_OFFSET(Furniture_c, m_ratingMax, 0x17);
VALIDATE_OFFSET(Furniture_c, m_onWindowTile, 0x18);
VALIDATE_OFFSET(Furniture_c, m_isTall, 0x19);
VALIDATE_OFFSET(Furniture_c, m_isStealable, 0x1A);
VALIDATE_OFFSET(Furniture_c, m_maxAngle, 0x1B);
VALIDATE_SIZE(FurnitureSubGroup_c, 0x38);
VALIDATE_OFFSET(FurnitureSubGroup_c, m_id, 0x10);
VALIDATE_OFFSET(FurnitureSubGroup_c, m_furnitureList, 0x18);
VALIDATE_OFFSET(FurnitureSubGroup_c, m_onWindowTile, 0x30);
VALIDATE_OFFSET(FurnitureSubGroup_c, m_isTall, 0x31);
VALIDATE_OFFSET(FurnitureSubGroup_c, m_isStealable, 0x32);
VALIDATE_SIZE(FurnitureGroup_c, 0x18);
VALIDATE_OFFSET(FurnitureGroup_c, m_subGroupList, 0x0);
VALIDATE_SIZE(FurnitureManager_c, 0x40F0);
VALIDATE_OFFSET(FurnitureManager_c, m_groups, 0x0);
VALIDATE_OFFSET(FurnitureManager_c, m_furnitureEntities, 0xD8);
VALIDATE_OFFSET(FurnitureManager_c, m_furnitureEntityPool,
                0x40D8);
#pragma GCC diagnostic pop

extern FurnitureManager_c g_furnitureMan; // 0xC24888, not
                                          // defined here
extern uint16 g_currSubGroupId asm("g_currSubGroupId");   // 0xC28978, zeroed by Init
extern uint16 g_currFurnitureId asm("g_currFurnitureId"); // 0xC2A580, zeroed by Init
