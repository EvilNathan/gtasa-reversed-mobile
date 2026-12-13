#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"

// Fx_c — original in Effects/fx.cpp (DWARF decl fx.h:84, size 0xA8).
// All 38 ledger Fx_c symbols reimplemented in Fx.cpp from the arm64
// disassembly at 0x433AA4..0x436C48 of the locked target build.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// QUIRKS preserved (TERAMATI):
// - Most Add* methods read the particle systems from the GLOBAL
//   g_fx, not from `this` (AddBlood/AddWood/AddSparks/AddTyreBurst/
//   AddBulletImpact/AddPunchImpact/AddDebris/AddGlass/AddWheel*).
//   Only m_randomizer (AddBlood) and m_fxQuality (AddWheelSand/
//   AddWheelDust) come from `this`.
// - AddWood emits into m_fxSysBlood, AddWheelDust into m_fxSysSand.
// - Update/Render/Reset/Init/Exit forward to the global g_fxMan.
// - Reset destroys all systems and re-creates the static ones but
//   does NOT clear m_entityFxList (stale items, as in original).
// - AddBulletImpact calls AddSparks/AddWood with a garbage `this`
//   register in the original (compiler proved it unused); here the
//   calls go through `this`, which those callees ignore anyway.
// - AddWheelSpray's near-camera exemption only checks that a player
//   vehicle EXISTS, not that it is the emitting vehicle.
//
// CONFLICTS / DEDUPE for the coordinator (do not include together):
// - Partial local Fx_c declarations + `extern Fx_c g_fx` exist in
//   Core/Entity.cpp, Core/Physical.h, Core/World.cpp and
//   Objects/ProcObjects.cpp (the latter calls the +0x48 member
//   m_dustSystem; DWARF name is m_fxSysSmoke2). Replace with this
//   header at integration; g_fx is defined in Fx.cpp.
// - RwRGBA is also defined in ModelInfo/VehicleModelInfo.h,
//   Objects/ProcObjects.h and Renderer/PostEffects.h. FxPrtMult_c
//   is also declared in Vehicles/Automobile.h (m_values[7]) and
//   Objects/ProcObjects.cpp. List_c/ListItem_c belong to
//   Effects/fxList.h (not yet reversed) and are defined minimally
//   here. Dedupe into shared headers at integration time.
// - FxSystem_c is only forward-declared here (parallel work);
//   Fx.cpp reaches its methods through asm labels.

class FxSystem_c;
class FxManager_c;
class CVehicle;
class CEntity;
struct RwCamera;
struct RwMatrixTag;
struct RwV3d;

struct RwRGBA { // DWARF size 0x4
    uint8 r, g, b, a;
};
VALIDATE_SIZE(RwRGBA, 0x4);

// FxQuality_e (DWARF fx.h:52).
enum FxQuality_e {
    FX_QUALITY_LOW = 0,
    FX_QUALITY_MEDIUM = 1,
    FX_QUALITY_HIGH = 2,
    FX_QUALITY_VERY_HIGH = 3,
};

// ListItem_c / List_c — Effects/fxList.h:70 / :102 (DWARF sizes
// 0x10 / 0x18). Methods are external (fxList.cpp, not reversed).
class ListItem_c {
public:
    ListItem_c* m_prev; // 0x00
    ListItem_c* m_next; // 0x08

    ListItem_c();  // 0x43D7B8
    ~ListItem_c(); // 0x43D7C0 (D1/D2)
};
VALIDATE_SIZE(ListItem_c, 0x10);
VALIDATE_OFFSET(ListItem_c, m_next, 0x8);

class List_c {
public:
    ListItem_c* m_head; // 0x00
    ListItem_c* m_tail; // 0x08
    int32 m_numItems;   // 0x10

    List_c();  // 0x43D7C4
    ~List_c(); // 0x43D7D0 (D1/D2)
    int32 AddItem(ListItem_c* item);
    int32 RemoveItem(ListItem_c* item);
};
VALIDATE_SIZE(List_c, 0x18);
VALIDATE_OFFSET(List_c, m_numItems, 0x10);

// Item stored in Fx_c::m_entityFxList: 0x20 bytes allocated in
// CreateEntityFx, FxSystem_c* at +0x10, CEntity* at +0x18
// (TERAMATI). The original class name is BELUM TERBUKTI (no DWARF
// type found); member names are INFERENSI.
class EntityFx_c : public ListItem_c {
public:
    FxSystem_c* m_fxSystem; // 0x10
    CEntity* m_entity;      // 0x18
};
VALIDATE_SIZE(EntityFx_c, 0x20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(EntityFx_c, m_fxSystem, 0x10);
VALIDATE_OFFSET(EntityFx_c, m_entity, 0x18);
#pragma GCC diagnostic pop

// FxPrtMult_c — Effects/fxUtils.h:119, size 0x1C (DWARF). Ctors
// external (fxUtils.cpp, not reversed).
class FxPrtMult_c {
public:
    float m_red;   // 0x00
    float m_green; // 0x04
    float m_blue;  // 0x08
    float m_alpha; // 0x0C
    float m_size;  // 0x10
    float m_rot;   // 0x14
    float m_life;  // 0x18

    FxPrtMult_c();
    FxPrtMult_c(float red, float green, float blue, float alpha,
                float size, float rot, float life);
};
VALIDATE_SIZE(FxPrtMult_c, 0x1C);
VALIDATE_OFFSET(FxPrtMult_c, m_size, 0x10);
VALIDATE_OFFSET(FxPrtMult_c, m_life, 0x18);

class Fx_c {
public:
    FxSystem_c* m_fxSysBlood;       // 0x00
    FxSystem_c* m_fxSysBoatSplash;  // 0x08
    FxSystem_c* m_fxSysBubble;      // 0x10
    FxSystem_c* m_fxSysDebris;      // 0x18
    FxSystem_c* m_fxSysSmoke;       // 0x20
    FxSystem_c* m_fxSysGunshell;    // 0x28
    FxSystem_c* m_fxSysSand;        // 0x30
    FxSystem_c* m_fxSysSand2;       // 0x38
    FxSystem_c* m_fxSysSmokeHuge;   // 0x40
    FxSystem_c* m_fxSysSmoke2;      // 0x48
    FxSystem_c* m_fxSysSpark;       // 0x50
    FxSystem_c* m_fxSysSpark2;      // 0x58
    FxSystem_c* m_fxSysSplash;      // 0x60
    FxSystem_c* m_fxSysWake;        // 0x68
    FxSystem_c* m_fxSysWaterSplash; // 0x70
    FxSystem_c* m_fxSysWheelDirt;   // 0x78
    FxSystem_c* m_fxSysGlass;       // 0x80
    List_c m_entityFxList;          // 0x88
    int32 m_randomizer;             // 0xA0
    FxQuality_e m_fxQuality;        // 0xA4

    // Ctor/dtor only construct/destroy m_entityFxList; every other
    // member is left uninitialised (TERAMATI, 0x433AA4/0x433AAC).
    Fx_c();
    ~Fx_c();

    bool Init(); // 0x433AB4, DWARF return bool8
    void InitStaticSystems();  // 0x433B18
    void InitEntitySystems();  // 0x433D6C, empty
    void Exit();               // 0x433D70
    void ExitEntitySystems();  // 0x433DF4
    void ExitStaticSystems();  // 0x433E5C
    void Update(RwCamera* camera, float timeStep);    // 0x433F48
    void Render(RwCamera* camera, uint8 renderStage); // 0x433F54
    void Reset();                                     // 0x433F60

    void AddBlood(CVector& position, CVector& direction, int32 count,
                  float brightness); // 0x433F8C
    void AddWood(CVector& position, CVector& direction, int32 count,
                 float brightness); // 0x434334
    void AddSparks(CVector& position, CVector& direction, float power,
                   int32 count, CVector velocity, uint8 sparkType,
                   float spread, float lifeScale); // 0x434614
    void AddTyreBurst(CVector& position,
                      CVector& direction); // 0x43486C
    void AddBulletImpact(CVector& position, CVector& direction,
                         int32 surfaceId, int32 count,
                         float brightness); // 0x4349F8
    void AddPunchImpact(CVector& position, CVector& direction,
                        int32 count); // 0x434D00, count unused
    void AddDebris(CVector& position, RwRGBA& colour, float scale,
                   int32 count); // 0x434E30
    void AddGlass(CVector& position, RwRGBA& colour, float scale,
                  int32 count); // 0x435094
    void AddWheelSpray(CVehicle* vehicle, CVector position,
                       uint8 moving, uint8 sprayType,
                       float brightness); // 0x435294
    void AddWheelGrass(CVehicle* vehicle, CVector position,
                       uint8 unused, float brightness); // 0x4355D8
    void AddWheelGravel(CVehicle* vehicle, CVector position,
                        uint8 unused, float brightness); // 0x43587C
    void AddWheelMud(CVehicle* vehicle, CVector position,
                     uint8 unused, float brightness); // 0x435B20
    void AddWheelSand(CVehicle* vehicle, CVector position,
                      uint8 moving, float brightness); // 0x435DCC
    FxQuality_e GetFxQuality();                        // 0x436160
    void AddWheelDust(CVehicle* vehicle, CVector position,
                      uint8 moving, float brightness); // 0x436168

    void TriggerWaterHydrant(CVector& position); // 0x436504
    void TriggerGunshot(CEntity* entity, CVector& position,
                        CVector& direction, bool flash); // 0x436594
    void CreateMatFromVec(RwMatrixTag* matrix, CVector* position,
                          CVector* direction); // 0x436774
    void TriggerTankFire(CVector& position,
                         CVector& direction);    // 0x4368A0
    void TriggerWaterSplash(CVector& position);  // 0x436994
    void TriggerBulletSplash(CVector& position); // 0x436A24
    void TriggerFootSplash(CVector& position);   // 0x436AB4
    void SetFxQuality(FxQuality_e quality);      // 0x436B44
    void CreateEntityFx(CEntity* entity, char* fxName, RwV3d* position,
                        RwMatrixTag* matrix); // 0x436B4C
    void DestroyEntityFx(CEntity* entity);    // 0x436BD0
};
VALIDATE_SIZE(Fx_c, 0xA8);
VALIDATE_OFFSET(Fx_c, m_fxSysSmoke2, 0x48);
VALIDATE_OFFSET(Fx_c, m_fxSysGlass, 0x80);
VALIDATE_OFFSET(Fx_c, m_entityFxList, 0x88);
VALIDATE_OFFSET(Fx_c, m_randomizer, 0xA0);
VALIDATE_OFFSET(Fx_c, m_fxQuality, 0xA4);

extern Fx_c g_fx;           // 0xA062A8, defined in Fx.cpp
extern FxManager_c g_fxMan; // 0xA06380, defined by FxManager work
