#pragma once

#include "../../core/Types.h"
#include "../Maths/Quaternion.h" // RwV3d, RwMatrixTag
#include "Entity.h"              // CEntity, CVector
#include "Vector.h"

// Interior_c + InteriorGroup_c + InteriorPool_c +
// InteriorGroupPool_c — originals in Interiors/Interior.cpp,
// InteriorGroup.cpp and the Interior{Bedroom,Kitchen,Lounge,
// Office,Shop}.cpp furnishers (DWARF decl Interior.h:138,
// InteriorGroup.h:43). All 58 Interior_c and 29
// InteriorGroup_c ledger symbols are reimplemented in
// Interior.cpp from the arm64 disassembly of the locked target
// build (libGTASA.so SHA-256 12527bfd...), 0x52ADD4..0x536C7C.
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The two pools have NO symbols of their own in the binary
// (TERAMATI: no InteriorPool_c/InteriorGroupPool_c in the
// symbol table or DWARF): InteriorManager_c (not in this
// batch) embeds a plain List_c free-list for interiors at
// +0x4200 and one for groups at +0x4DD8, constructed with
// List_c::List_c (0x43D7C4) and drained with
// List_c::RemoveHead/AddItem (GetInteriorFromPool 0x534220,
// ReturnInteriorToPool 0x534CE4). The pool names are therefore
// aliases for List_c here (INFERENSI naming, TERAMATI layout).
//
// Neither class has a vtable: both derive from ListItem_c
// (m_prev/m_next only, DWARF size 0x10) and InteriorGroup_c
// has no ctor/dtor symbol at all — the manager's array
// elements are constructed with ListItem_c::ListItem_c alone
// (TERAMATI InteriorManager_c ctor 0x534CF0), so every other
// member starts uninitialised until Init. Interior_c's ctor
// only sets m_exitAddr/m_doorAddr to -1 (0x52ADD4).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - List_c/ListItem_c/Furniture_c/FurnitureEntity_c/
//   CInteriorAttr/CNodeAddress/CEntryExit/CPed are declared
//   minimally below (their own batches own the full layouts);
//   Physical.h already defines a full CPed — including both
//   headers in one TU will collide on CPed. This header only
//   forward-declares CPed/CEntryExit.
// - g_interiorMan/g_furnitureMan/TheCamera/ThePaths are
//   reached by offset in Interior.cpp; Camera.h owns
//   TheCamera's real type.

class CPed;
class CEntryExit;
class Furniture_c;
class FurnitureEntity_c;
class Interior_c;
class InteriorGroup_c;

// ListItem_c (Interiors/List.h in the original, DWARF size
// 0x10, decl line 70). Ctor 0x43D7B8 / dtor 0x43D7C0 are
// externals (List batch); declared here so the derived
// classes below construct/destruct exactly as the original.
class ListItem_c {
public:
    ListItem_c* m_prev; // 0x00
    ListItem_c* m_next; // 0x08

    ListItem_c();  // 0x43D7B8
    ~ListItem_c(); // 0x43D7C0
};

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_SIZE(ListItem_c, 0x10);
VALIDATE_OFFSET(ListItem_c, m_prev, 0x0);
VALIDATE_OFFSET(ListItem_c, m_next, 0x8);

// List_c (DWARF size 0x18, decl line 102). Only the methods
// this batch calls; all externals (List batch).
class List_c {
public:
    ListItem_c* m_head; // 0x00
    ListItem_c* m_tail; // 0x08
    int32 m_numItems;   // 0x10
    // 0x14..0x17 tail padding

    List_c();  // 0x43D7C4
    ~List_c(); // 0x43D7D0

    int32 AddItem(ListItem_c* item);    // 0x43D7D4
    int32 RemoveItem(ListItem_c* item); // 0x43D804
    ListItem_c* RemoveHead();           // 0x43D840
    int32 RemoveAll();                  // 0x43D884
    int32 GetNumItems();                // 0x43D894
};

VALIDATE_SIZE(List_c, 0x18);
VALIDATE_OFFSET(List_c, m_head, 0x0);
VALIDATE_OFFSET(List_c, m_tail, 0x8);
VALIDATE_OFFSET(List_c, m_numItems, 0x10);

// The pools are plain List_c free-lists (see header note).
using InteriorPool_c = List_c;
using InteriorGroupPool_c = List_c;

// CNodeAddress (DWARF size 0x04): packed path node address.
// Field split INFERENSI from CPathFind usage elsewhere; this
// batch only copies/compares whole values and stores -1.
class CNodeAddress {
public:
    uint32 m_value;
};

VALIDATE_SIZE(CNodeAddress, 0x4);

// CInteriorAttr (Interior.h:238, DWARF size 0x24): the static
// per-interior-type attribute record m_box points at. The
// no-go arrays are int8[3] (DWARF); m_rot is the only float.
struct CInteriorAttr {
    uint8 m_type;         // 0x00
    int8 m_group;         // 0x01
    uint8 m_width;        // 0x02, tiles
    uint8 m_depth;        // 0x03, tiles
    uint8 m_height;       // 0x04
    int8 m_door;          // 0x05
    int8 m_lDoorStart;    // 0x06
    int8 m_lDoorEnd;      // 0x07
    int8 m_rDoorStart;    // 0x08
    int8 m_rDoorEnd;      // 0x09
    int8 m_tDoorStart;    // 0x0A
    int8 m_tDoorEnd;      // 0x0B
    int8 m_lWindowStart;  // 0x0C
    int8 m_lWindowEnd;    // 0x0D
    int8 m_rWindowStart;  // 0x0E
    int8 m_rWindowEnd;    // 0x0F
    int8 m_tWindowStart;  // 0x10
    int8 m_tWindowEnd;    // 0x11
    int8 m_noGoLeft[3];   // 0x12
    int8 m_noGoBottom[3]; // 0x15
    int8 m_noGoWidth[3];  // 0x18
    int8 m_noGoDepth[3];  // 0x1B
    uint8 m_seed;         // 0x1E
    uint8 m_status;       // 0x1F
    float m_rot;          // 0x20
};

VALIDATE_SIZE(CInteriorAttr, 0x24);
VALIDATE_OFFSET(CInteriorAttr, m_width, 0x2);
VALIDATE_OFFSET(CInteriorAttr, m_noGoLeft, 0x12);
VALIDATE_OFFSET(CInteriorAttr, m_seed, 0x1E);
VALIDATE_OFFSET(CInteriorAttr, m_rot, 0x20);

// GotoPt_t (Interior.h:114, DWARF size 0x10).
struct GotoPt_t {
    int8 tileX;   // 0x00
    int8 tileY;   // 0x01
    int8 link1;   // 0x02
    int8 link2;   // 0x03
    RwV3d pos;    // 0x04
};

VALIDATE_SIZE(GotoPt_t, 0x10);
VALIDATE_OFFSET(GotoPt_t, pos, 0x4);

// InteriorInfo_t (Interior.h:117, DWARF size 0x28).
struct InteriorInfo_t {
    int8 type;                    // 0x00
    uint8 beingUsed;              // 0x01, bool8
    // 0x02..0x03 padding
    RwV3d pos;                    // 0x04
    RwV3d dir;                    // 0x10
    // 0x1C..0x1F padding
    CEntity* pNoCollisionEntity;  // 0x20
};

VALIDATE_SIZE(InteriorInfo_t, 0x28);
VALIDATE_OFFSET(InteriorInfo_t, pos, 0x4);
VALIDATE_OFFSET(InteriorInfo_t, dir, 0x10);
VALIDATE_OFFSET(InteriorInfo_t, pNoCollisionEntity, 0x20);

// Tile status values written by ResetTiles/SetTilesStatus
// (TERAMATI values; names INFERENSI): 0 empty, 2 marker,
// 3 goto/path, 4 goto used, 5/6 furniture, 7 door area,
// 8 door, 9 window, 10 blocked window, 11 no-go.
class Interior_c : public ListItem_c {
public:
    int32 m_id;                        // 0x10
    // 0x14..0x17 padding
    InteriorGroup_c* m_pInteriorGroup; // 0x18
    int32 m_areaCode;                  // 0x20
    // 0x24..0x27 padding
    CInteriorAttr* m_box;              // 0x28
    RwMatrixTag m_mat;                 // 0x30
    float m_distSq;                    // 0x70
    // 0x74..0x77 padding
    List_c m_furnitureEntityList;      // 0x78
    uint8 m_tiles[30][30];             // 0x90, [x][y]
    CNodeAddress m_exitAddr;           // 0x414
    CNodeAddress m_doorAddr;           // 0x418
    RwV3d m_exitPos;                   // 0x41C
    RwV3d m_doorPos;                   // 0x428
    int8 m_numGotoPts;                 // 0x434
    int8 m_numInteriorInfos;           // 0x435
    // 0x436..0x437 padding
    GotoPt_t m_gotoPts[16];            // 0x438
    GotoPt_t m_exitPts[8];             // 0x538
    InteriorInfo_t m_interiorInfos[16];// 0x5B8
    int8 m_shopSubType;                // 0x838
    int8 m_style;                      // 0x839
    int8 m_style2;                     // 0x83A
    // 0x83B..0x83F tail padding

    Interior_c();  // 0x52ADD4
    ~Interior_c(); // 0x52AE08

    int32 Init(RwV3d* pos);       // 0x52AE30, always returns 1
    void Exit();                  // 0x52C5A8
    FurnitureEntity_c* GetFurnitureEntity(CEntity* entity); // 0x52C704
    uint8 GetBoundingBox(FurnitureEntity_c* furniture,
                         CVector* corners); // 0x52C724, bool8
    void FindBoundingBox(int32 x, int32 y, int32* minX,
                         int32* maxX, int32* minY, int32* maxY,
                         int32* visited); // 0x52CA1C
    uint8 IsPtInside(RwV3d* pt, float x, float y, float z); // 0x52CDEC
    void CalcMatrix(RwV3d* pos);  // 0x52AFF4
    void CalcExitPts();           // 0x52BBC8
    uint8 IsVisible();            // 0x52CEB8, bool8
    void Furnish();               // 0x52BB88
    void Unfurnish();             // 0x52C5FC
    CEntity* PlaceFurniture(Furniture_c* furniture, int32 x,
                            int32 y, float z, int32 mode,
                            int32 dir, int32* outWidth,
                            int32* outDepth, uint8 flag); // 0x52CFDC
    CEntity* PlaceFurnitureOnWall(int32 group, int32 subGroup,
                                  int32 id, float z,
                                  int32 mode, int32 wall,
                                  int32 along, int32 offset,
                                  int32* outDir, int32* outAlong,
                                  int32* outX, int32* outY,
                                  int32* outWidth,
                                  int32* outDepth); // 0x52D810
    CEntity* PlaceFurnitureInCorner(int32 group, int32 subGroup,
                                    int32 id, float z,
                                    int32 mode, int32 corner,
                                    int32 offset, int32* outDir,
                                    int32* outX, int32* outY,
                                    int32* outWidth,
                                    int32* outDepth); // 0x52DA70
    CEntity* PlaceObject(uint8 stealable, Furniture_c* furniture,
                         float x, float y, float z,
                         float rotDeg); // 0x52DC48
    void ResetTiles();               // 0x52B0E0
    uint8 CheckTilesEmpty(int32 x, int32 y, int32 width,
                          int32 depth, uint8 allowWindow); // 0x52D658
    void SetTilesStatus(int32 x, int32 y, int32 width,
                        int32 depth, int32 status,
                        uint8 flag); // 0x52D724
    void SetCornerTiles(int32 corner, int32 length,
                        int32 status, uint8 flag); // 0x52DFD8
    int32 GetTileStatus(int32 x, int32 y); // 0x52CDB0
    int32 GetNumEmptyTiles(int32 x, int32 y, int32 dir,
                           int32 count); // 0x52E570
    int32 FindFirstEmptyTile(int32 x, int32 y, int32 dir); // 0x52E698
    void GetRandomTile(int32 status, int32* outX,
                       int32* outY); // 0x52E760
    void GetTileCentre(float x, float y, RwV3d* out); // 0x52CD4C
    uint8 FindEmptyTiles(int32 width, int32 depth, int32* outX,
                         int32* outY); // 0x52E840, bool8
    void AddGotoPt(int32 x, int32 y, float dx, float dy); // 0x52E9B0
    uint8 AddInteriorInfo(int32 type, float x, float y,
                          int32 dir, CEntity* entity); // 0x52EB3C
    void AddPickups(); // 0x52C2CC

    void FurnishShop(int32 subType);   // 0x535C44
    int32 Shop_PlaceCounter(uint8 leftSide); // 0x53698C
    void Shop_PlaceFixedUnits();       // 0x535D40
    void Shop_FurnishEdges();          // 0x535E2C
    int32 Shop_GetRandomUnitType();    // 0x536B60
    int32 Shop_PlaceEdgeUnits(int32 unitType, int32 x, int32 y,
                              int32 dir); // 0x53688C
    uint8 Shop_Place3PieceUnit(int32 unitType, int32 x, int32 y,
                               int32 dir, int32 length); // 0x536668
    void Shop_FurnishAisles();         // 0x536314
    void Shop_FurnishCeiling();        // 0x536664, empty
    void Shop_AddShelfInfo(int32 x, int32 y, int32 dir); // 0x536BD0

    void FurnishOffice();              // 0x534EEC
    void Office_FurnishEdges();        // 0x5350D0
    void Office_FurnishCenter();       // 0x535404
    int32 Office_PlaceEdgeDesks(int32 unused, int32 x, int32 y,
                                int32 dir, int32 deskDir); // 0x535504
    int32 Office_PlaceEdgeFillers(int32 subGroup, int32 x,
                                  int32 y, int32 dir,
                                  int32 unused); // 0x5358A8
    int32 Office_PlaceDeskQuad(int32 unused, int32 x, int32 y,
                               int32 style); // 0x535B20
    int32 Office_PlaceDesk(int32 x, int32 y, int32 dir,
                           int32 unused1, uint8 unused2,
                           int32 style); // 0x5356C4

    void FurnishLounge();              // 0x53288C
    void Lounge_AddTV(int32 corner, int32 unused1, int32 unused2,
                      int32 unused3); // 0x5333E4
    void Lounge_AddHifi(int32 dir, int32 x, int32 y,
                        int32 unused); // 0x533824
    void Lounge_AddChairInfo(int32 dir, int32 along,
                             CEntity* entity); // 0x53377C
    void Lounge_AddSofaInfo(int32 dir, int32 along,
                            CEntity* entity); // 0x5335F8

    void FurnishKitchen();             // 0x531DE0
    void Kitchen_FurnishEdges();       // 0x532014

    void FurnishBedroom();             // 0x52ECCC
    void Bedroom_AddTableItem(int32 group, int32 subGroup,
                              int32 dir, int32 x, int32 y,
                              int32 rotDir); // 0x52F738
};

VALIDATE_SIZE(Interior_c, 0x840);
VALIDATE_OFFSET(Interior_c, m_id, 0x10);
VALIDATE_OFFSET(Interior_c, m_pInteriorGroup, 0x18);
VALIDATE_OFFSET(Interior_c, m_areaCode, 0x20);
VALIDATE_OFFSET(Interior_c, m_box, 0x28);
VALIDATE_OFFSET(Interior_c, m_mat, 0x30);
VALIDATE_OFFSET(Interior_c, m_distSq, 0x70);
VALIDATE_OFFSET(Interior_c, m_furnitureEntityList, 0x78);
VALIDATE_OFFSET(Interior_c, m_tiles, 0x90);
VALIDATE_OFFSET(Interior_c, m_exitAddr, 0x414);
VALIDATE_OFFSET(Interior_c, m_doorAddr, 0x418);
VALIDATE_OFFSET(Interior_c, m_exitPos, 0x41C);
VALIDATE_OFFSET(Interior_c, m_doorPos, 0x428);
VALIDATE_OFFSET(Interior_c, m_numGotoPts, 0x434);
VALIDATE_OFFSET(Interior_c, m_numInteriorInfos, 0x435);
VALIDATE_OFFSET(Interior_c, m_gotoPts, 0x438);
VALIDATE_OFFSET(Interior_c, m_exitPts, 0x538);
VALIDATE_OFFSET(Interior_c, m_interiorInfos, 0x5B8);
VALIDATE_OFFSET(Interior_c, m_shopSubType, 0x838);
VALIDATE_OFFSET(Interior_c, m_style, 0x839);
VALIDATE_OFFSET(Interior_c, m_style2, 0x83A);

class InteriorGroup_c : public ListItem_c {
public:
    CEntity* m_pEntity;          // 0x10
    int8 m_id;                   // 0x18
    int8 m_groupId;              // 0x19
    int8 m_groupType;            // 0x1A
    int8 m_numInteriors;         // 0x1B
    // 0x1C..0x1F padding
    Interior_c* m_pInteriors[8]; // 0x20
    CEntryExit* m_pEntryExit;    // 0x60
    uint8 m_isVisible;           // 0x68, bool8
    uint8 m_lastIsVisible;       // 0x69, bool8
    int8 m_numPeds;              // 0x6A
    // 0x6B..0x6F padding
    CPed* m_pPeds[16];           // 0x70
    CPed* m_pPedsToRemove[16];   // 0xF0
    uint8 m_pathsSetup;          // 0x170, bool8
    uint8 m_pedsSetup;           // 0x171, bool8
    uint8 m_animsReferenced;     // 0x172, bool8
    // 0x173..0x177 tail padding

    // No ctor/dtor symbol (see header note); the implicit ones
    // only construct/destruct the ListItem_c base, matching
    // the manager's array construction.
    InteriorGroup_c() = default;
    ~InteriorGroup_c() = default;

    void Init(CEntity* entity, int32 groupId); // 0x52F7CC
    void Exit();                               // 0x52F82C
    void Update();                             // 0x52FA1C
    void AddInterior(Interior_c* interior);    // 0x530A6C
    uint8 RemoveInterior(Interior_c* interior); // 0x530AE0, bool8
    Interior_c* GetRandomInterior();           // 0x530BC0
    int32 GetNumInteriorInfos(int32 type);     // 0x530CB4
    uint8 FindInteriorInfo(int32 type, InteriorInfo_t** info,
                           Interior_c** interior); // 0x530DF4
    uint8 FindClosestInteriorInfo(int32 type, CVector pos,
                                  float maxDist,
                                  InteriorInfo_t** info,
                                  Interior_c** interior,
                                  float* dist); // 0x530F30
    CPed* GetPed(int32 index);                 // 0x531100
    void MarkPedForRemoval(CPed* ped);         // 0x53110C
    CEntity* GetEntity();                      // 0x531208
    CEntryExit* GetEntryExitPtr();             // 0x531210
    void Setup();                              // 0x531218
    uint8 ArePathsLoaded();                    // 0x5313DC, bool8
    void SetupPaths();                         // 0x52FC60
    void SetupPeds();                          // 0x5308E4
    void SetupHousePeds();                     // 0x531510
    void SetupShopPeds();                      // 0x531764
    void SetupOfficePeds();                    // 0x531938
    void RemovePed(CPed* ped);                 // 0x531968
    void UpdatePeds();                         // 0x530968
    void UpdateHousePeds();                    // 0x531ADC, empty
    void UpdateShopPeds();                     // 0x531DDC, empty
    void UpdateOfficePeds();                   // 0x531AE0
    void ReferenceAnims();                     // 0x5309EC
    void DereferenceAnims();                   // 0x52F9D4
    uint8 ContainsInteriorType(int32 type);    // 0x53130C, bool8
    void CalcIsVisible();                      // 0x52FBF0
};

VALIDATE_SIZE(InteriorGroup_c, 0x178);
VALIDATE_OFFSET(InteriorGroup_c, m_pEntity, 0x10);
VALIDATE_OFFSET(InteriorGroup_c, m_id, 0x18);
VALIDATE_OFFSET(InteriorGroup_c, m_groupId, 0x19);
VALIDATE_OFFSET(InteriorGroup_c, m_groupType, 0x1A);
VALIDATE_OFFSET(InteriorGroup_c, m_numInteriors, 0x1B);
VALIDATE_OFFSET(InteriorGroup_c, m_pInteriors, 0x20);
VALIDATE_OFFSET(InteriorGroup_c, m_pEntryExit, 0x60);
VALIDATE_OFFSET(InteriorGroup_c, m_isVisible, 0x68);
VALIDATE_OFFSET(InteriorGroup_c, m_lastIsVisible, 0x69);
VALIDATE_OFFSET(InteriorGroup_c, m_numPeds, 0x6A);
VALIDATE_OFFSET(InteriorGroup_c, m_pPeds, 0x70);
VALIDATE_OFFSET(InteriorGroup_c, m_pPedsToRemove, 0xF0);
VALIDATE_OFFSET(InteriorGroup_c, m_pathsSetup, 0x170);
VALIDATE_OFFSET(InteriorGroup_c, m_pedsSetup, 0x171);
VALIDATE_OFFSET(InteriorGroup_c, m_animsReferenced, 0x172);
#pragma GCC diagnostic pop
