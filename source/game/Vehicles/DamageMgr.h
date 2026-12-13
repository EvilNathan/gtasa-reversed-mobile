#pragma once

#include "../../core/Types.h"

// CDamageManager — original in Vehicles/DamageMgr.cpp, declared
// in Vehicles/DamageMgr.h:148 (DWARF). All 25 ledger rows
// (0x6908A0..0x6910F8) are reimplemented in DamageMgr.cpp from
// the arm64 disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly of
// the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// No vtable (plain struct-like class, size 0x18). The default
// constructor (DamageMgr.h:172) and DisplayDamageData
// (DamageMgr.h:202) have no out-of-line body in the locked
// build (no symbols; the ctor is inlined into CAutomobile's
// ctor as ResetDamageStatus() + fWheelDamageEffect = 0.5f,
// TERAMATI in Automobile.cpp), so neither is declared here.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Automobile.h carries its own CDamageManager layout plus
//   ePanels/eWheels/eLights/tComponent definitions, and
//   Vehicle.h its own eDoors; they cannot be included next to
//   this header. This header is the owning definition.
// - CAutomobile is only forward-declared here; DamageMgr.cpp
//   reaches its bCanBeVisiblyDamaged flag (0xA84 bit 4) and
//   Door[6] array (0x770, CDoor size 0x18) by raw offset and
//   calls CAutomobile::SetPanelDamage/SetBumperDamage/
//   SetDoorDamage and CDoor::Open through asm-label externals
//   with the original mangled names.

class CAutomobile;

// tComponentGroup (Vehicles/component.h:16, DWARF values
// TERAMATI; originally a typedef of an anonymous enum).
enum tComponentGroup : int32 {
    CG_BUMPER = 0,
    CG_WHEEL = 1,
    CG_DOOR = 2,
    CG_BONNET = 3,
    CG_BOOT = 4,
    CG_PANEL = 5,
    CG_ENGINE = 6,
    CG_MAX = 7,
};

// tComponent (Vehicles/component.h:44, DWARF values TERAMATI).
enum tComponent : int32 {
    CT_ENGINE = 0,
    CT_WHEEL_FRONT_LEFT = 1,
    CT_WHEEL_FRONT_RIGHT = 2,
    CT_WHEEL_REAR_LEFT = 3,
    CT_WHEEL_REAR_RIGHT = 4,
    CT_DOOR_BONNET = 5,
    CT_DOOR_BOOT = 6,
    CT_DOOR_FRONT_LEFT = 7,
    CT_DOOR_FRONT_RIGHT = 8,
    CT_DOOR_REAR_LEFT = 9,
    CT_DOOR_REAR_RIGHT = 10,
    CT_PANEL_FRONT_LEFT = 11,
    CT_PANEL_FRONT_RIGHT = 12,
    CT_PANEL_REAR_LEFT = 13,
    CT_PANEL_REAR_RIGHT = 14,
    CT_PANEL_WINDSCREEN = 15,
    CT_PANEL_FRONT_BUMPER = 16,
    CT_PANEL_REAR_BUMPER = 17,
    CT_MAX = 18,
};

// eWheels (DamageMgr.h:99, DWARF values TERAMATI).
enum eWheels : int32 {
    FRONT_LEFT_WHEEL = 0,
    REAR_LEFT_WHEEL = 1,
    FRONT_RIGHT_WHEEL = 2,
    REAR_RIGHT_WHEEL = 3,
    MAX_WHEELS = 4,
};

// eDoors (DamageMgr.h:112, DWARF values TERAMATI).
enum eDoors : int32 {
    BONNET = 0,
    BOOT = 1,
    FRONT_LEFT_DOOR = 2,
    FRONT_RIGHT_DOOR = 3,
    REAR_LEFT_DOOR = 4,
    REAR_RIGHT_DOOR = 5,
    MAX_DOORS = 6,
};

// ePanels (DamageMgr.h:126, DWARF values TERAMATI).
enum ePanels : int32 {
    FRONT_LEFT_PANEL = 0,
    FRONT_RIGHT_PANEL = 1,
    REAR_LEFT_PANEL = 2,
    REAR_RIGHT_PANEL = 3,
    WINDSCREEN_PANEL = 4,
    FRONT_BUMPER = 5,
    REAR_BUMPER = 6,
    MAX_PANELS = 7,
};

// eLights (DamageMgr.h:144, DWARF values TERAMATI).
enum eLights : int32 {
    LEFT_HEADLIGHT = 0,
    RIGHT_HEADLIGHT = 1,
    LEFT_TAIL_LIGHT = 2,
    RIGHT_TAIL_LIGHT = 3,
    MAX_LIGHTS = 4,
};

class CDamageManager {
public:
    float fWheelDamageEffect; // 0x00
    uint8 m_Engine;           // 0x04
    uint8 m_Wheel[MAX_WHEELS]; // 0x05
    uint8 m_Door[MAX_DOORS];   // 0x09
    // 0x0F padding (never written by ResetDamageStatus)
    uint32 m_Lights; // 0x10, 2 bits per light
    uint32 m_Panels; // 0x14, 4 bits per panel; aeroplane
                     // component status lives in the same
                     // word at 2 bits per component

    bool GetComponentGroup(tComponent component,
                           tComponentGroup* group,
                           uint8* index);              // 0x6908A0
    void ResetDamageStatus();                          // 0x690934
    void SetLightStatus(eLights light, uint32 status); // 0x690948
    uint32 GetLightStatus(eLights light) const;        // 0x69096C
    void SetPanelStatus(int32 panel, uint32 status);   // 0x690980
    uint32 GetPanelStatus(int32 panel) const;          // 0x6909A4
    void SetWheelStatus(int32 wheel, uint32 status);   // 0x6909B8
    uint32 GetWheelStatus(int32 wheel) const;          // 0x6909C4
    void SetDoorStatus(eDoors door, uint32 status);    // 0x6909D0
    void SetDoorStatus(int32 door, uint32 status);     // 0x6909E4
    uint32 GetDoorStatus(eDoors door) const;           // 0x690A08
    uint32 GetDoorStatus(int32 door) const;            // 0x690A24
    void SetEngineStatus(uint32 status);               // 0x690A50
    uint32 GetEngineStatus() const;                    // 0x690A64
    void SetAeroplaneCompStatus(int32 component,
                                uint32 status);        // 0x690A6C
    uint32 GetAeroplaneCompStatus(int32 component) const; // 0x690A98
    bool ProgressDoorDamage(uint8 door,
                            CAutomobile* automobile);  // 0x690AB4
    bool ProgressEngineDamage(float impulse);          // 0x690B44
    bool ProgressPanelDamage(uint8 panel);             // 0x690B4C
    bool ProgressWheelDamage(uint8 wheel);             // 0x690BD8
    bool ProgressAeroplaneDamage(uint8 component);     // 0x690C04
    bool ApplyDamage(CAutomobile* automobile,
                     tComponent component, float impulse,
                     float multiplier);                // 0x690C50
    void FuckCarCompletely(bool dontKillWheels);       // 0x690EAC
    static int32 GetCarNodeIndexFromPanel(ePanels panel); // 0x6910BC
    static int32 GetCarNodeIndexFromDoor(eDoors door);    // 0x6910DC
};
VALIDATE_SIZE(CDamageManager, 0x18);
VALIDATE_OFFSET(CDamageManager, fWheelDamageEffect, 0x0);
VALIDATE_OFFSET(CDamageManager, m_Engine, 0x4);
VALIDATE_OFFSET(CDamageManager, m_Wheel, 0x5);
VALIDATE_OFFSET(CDamageManager, m_Door, 0x9);
VALIDATE_OFFSET(CDamageManager, m_Lights, 0x10);
VALIDATE_OFFSET(CDamageManager, m_Panels, 0x14);
