#pragma once

#include "../../core/Types.h"
#include "../Audio/AudioEngine.h" // CAEDoorAudioEntity (0xA0)
#include "../Core/Vector.h"       // CVector

// CGarage + CStoredCar + CGarageFlags — originals in
// Control/garages.cpp / garages.h (DWARF decl garages.h:50/120,
// CGarage size 0xF4, CStoredCar size 0x40). All 36 ledger
// CGarage symbols are reimplemented in Garage.cpp from the
// arm64 disassembly of the locked target build
// (0x3D40C0..0x3DA4C8, Update 0x3D4288). Status: reversed,
// NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// CGarages (the manager class, aGarages array of CGarage with
// stride 0xF4) is a separate ledger class, not implemented
// here; its statics are reached through asm labels in
// Garage.cpp. CStoredCar::StoreCar/RestoreCar are likewise
// only declared (own ledger class); the layout below is the
// DWARF one because CGarage pokes ModelIndex/Coor/iFront*
// directly. Dedupe when those classes land.
//
// Integration conflicts (do not edit those files from here):
// - Audio/AudioEngine.h declares CAEDoorAudioEntity::
//   AddAudioEvent(int32, CPhysical*); the garage door code
//   calls the (int, CVector&, float, float) overload, reached
//   via asm label in Garage.cpp. Add the overload there when
//   integrating.
// - Core/Camera.h forward-declares CGarage (pToGarageWeAreIn
//   at 0x7F0); this header is the real definition.
// - Objects/Object.cpp reaches BuildRotatedDoorMatrix through
//   a free-function asm alias with (CEntity*, float); the
//   original is a static member with that signature, so the
//   alias is ABI-identical.

// CAEDoorAudioEntity (Audio/AudioEngine.h) is non-POD, which
// makes GCC ignore CGarage's packed attribute with a warning;
// this POD stand-in keeps the 0xF4 layout warning-free.
// Dedupe: replace with CAEDoorAudioEntity once that class is
// POD/packed in its own header.
struct __attribute__((packed)) CGarageDoorAudioEntity {
    uint8 m_pad[0xA0];
};

class CEntity;
class CVehicle;
class CPed;
class CObject;
class CAutomobile;

// CStoredCar (garages.h:50, size 0x40, DWARF). Only the
// layout lives here; StoreCar (0x3D9914) / RestoreCar
// (0x3D9B60) belong to the CStoredCar ledger class.
class CStoredCar {
public:
    float CoorX;            // 0x00
    float CoorY;            // 0x04
    float CoorZ;            // 0x08
    uint32 FlagsLocal;      // 0x0C
    uint16 Bits;            // 0x10
    uint16 ModelIndex;      // 0x12
    int16 CarMods[15];      // 0x14
    uint8 Colour1;          // 0x32
    uint8 Colour2;          // 0x33
    uint8 Colour3;          // 0x34
    uint8 Colour4;          // 0x35
    uint8 RadioStation;     // 0x36
    int8 Comp1;             // 0x37
    int8 Comp2;             // 0x38
    int8 BombOnBoard;       // 0x39
    int8 PaintJob;          // 0x3A
    int8 m_nNitroBoosts;    // 0x3B
    int8 iFrontX;           // 0x3C
    int8 iFrontY;           // 0x3D
    int8 iFrontZ;           // 0x3E
    // 0x3F tail padding

    void StoreCar(CVehicle* vehicle); // 0x3D9914, not here
    CVehicle* RestoreCar();           // 0x3D9B60, not here
};

VALIDATE_SIZE(CStoredCar, 0x40);
VALIDATE_OFFSET(CStoredCar, ModelIndex, 0x12);
VALIDATE_OFFSET(CStoredCar, iFrontX, 0x3C);

// CGarageFlags (garages.h, size 0x01, DWARF bit order).
struct CGarageFlags {
    uint8 bClosingEmpty : 1;            // bit 0
    uint8 bDeActivated : 1;             // bit 1
    uint8 bResprayHappened : 1;         // bit 2
    uint8 bRotatyDoor : 1;              // bit 3
    uint8 bInvertRotation : 1;          // bit 4
    uint8 bLeaveCameraAlone : 1;        // bit 5
    uint8 bShouldDoorsHaveCollision : 1; // bit 6
    uint8 bFreeResprays : 1;            // bit 7
};

VALIDATE_SIZE(CGarageFlags, 0x1);

// CGarage (garages.h:120, size 0xF4, DWARF). Type/State are
// plain UInt8 in the original (no enum type in DWARF); the
// numeric values are used as-is in Garage.cpp.
// packed: original size/stride is 0xF4 despite the pointer
// member, i.e. alignment 4 (TERAMATI from aGarages stride).
class __attribute__((packed)) CGarage {
public:
    float BaseX;            // 0x00
    float BaseY;            // 0x04
    float BaseZ;            // 0x08
    float Delta1X;          // 0x0C
    float Delta1Y;          // 0x10
    float Delta2X;          // 0x14
    float Delta2Y;          // 0x18
    float CeilingZ;         // 0x1C
    float Delta1Length;     // 0x20
    float Delta2Length;     // 0x24
    float MinX;             // 0x28
    float MaxX;             // 0x2C
    float MinY;             // 0x30
    float MaxY;             // 0x34
    float Openness;         // 0x38
    uint32 TimeOfNextEvent; // 0x3C
    CAutomobile* pCarToCollect; // 0x40
    char Name[8];           // 0x48
    uint8 Type;             // 0x50
    uint8 State;            // 0x51
    CGarageFlags Flags;     // 0x52
    uint8 OriginalType;     // 0x53
    CGarageDoorAudioEntity m_DoorAudioEntity; // 0x54, CAEDoorAudioEntity

    void Update(int32 garageIndex);              // 0x3D4288
    bool RightModTypeForThisGarage(CVehicle* vehicle); // 0x3D8CD8
    void InitDoorsAtStart();                     // 0x3D40C0
    bool SlideDoorOpen();                        // 0x3D6FA8
    bool SlideDoorClosed();                      // 0x3D7228
    bool IsStaticPlayerCarEntirelyInside();      // 0x3D779C
    bool IsEntityEntirelyInside3D(CEntity* entity, float margin); // 0x3D7438
    bool IsEntityEntirelyOutside(CEntity* entity, float margin);  // 0x3D7600
    bool IsGarageEmpty();                        // 0x3D7F54
    bool IsPlayerOutsideGarage(float margin);    // 0x3D7A38
    bool IsPlayerEntirelyInsideGarage();         // 0x3D8FA4
    bool IsEntityTouching3D(CEntity* entity);    // 0x3D7D90
    bool EntityHasASphereWayOutsideGarage(CEntity* entity, float margin); // 0x3D8FF4
    bool IsAnyOtherCarTouchingGarage(CVehicle* vehicle); // 0x3D8D78
    void ThrowCarsNearDoorOutOfGarage(CVehicle* vehicle); // 0x3D7AF0
    bool IsAnyOtherPedTouchingGarage(CPed* ped); // 0x3D9128
    bool IsAnyCarBlockingDoor();                 // 0x3D8024
    int32 CountCarsWithCenterPointWithinGarage(CEntity* entity); // 0x3D8184
    void RemoveCarsBlockingDoorNotInside();      // 0x3D8298
    // Static in the original (DWARF: no this parameter).
    static void BuildRotatedDoorMatrix(CEntity* entity, float openness); // 0x3D955C
    int32 FindMaxNumStoredCarsForGarage();       // 0x3D8280
    void OpenThisGarage();                       // 0x3D9884
    void CloseThisGarage();                      // 0x3D98B0
    float CalcDistToGarageRectangleSquared(float x, float y); // 0x3D7A94
    void StoreAndRemoveCarsForThisHideOut(CStoredCar* cars, int32 maxCars); // 0x3D83F4
    void StoreAndRemoveCarsForThisImpoundingGarage(CStoredCar* cars, int32 maxCars); // 0x3D87FC
    bool RestoreCarsForThisHideOut(CStoredCar* cars);          // 0x3D8714
    bool RestoreCarsForThisImpoundingGarage(CStoredCar* cars);  // 0x3D8B9C
    void NeatlyLineUpStoredCars(CStoredCar* cars); // 0x3D8A58
    void TidyUpGarage();                         // 0x3D6B60
    void TidyUpGarageClose();                    // 0x3D6CB4
    void PlayerArrestedOrDied();                 // 0x3DA314
    void CenterCarInGarage(CVehicle* vehicle);   // 0x3DA388
    bool IsPointInsideGarage(CVector point);     // 0x3D929C
    bool IsPointInsideGarage(CVector point, float margin); // 0x3D8F00
    void FindDoorsWithGarage(CObject** door1, CObject** door2); // 0x3D70D4
};

VALIDATE_SIZE(CGarage, 0xF4);
VALIDATE_OFFSET(CGarage, BaseX, 0x0);
VALIDATE_OFFSET(CGarage, CeilingZ, 0x1C);
VALIDATE_OFFSET(CGarage, Delta1Length, 0x20);
VALIDATE_OFFSET(CGarage, MinX, 0x28);
VALIDATE_OFFSET(CGarage, Openness, 0x38);
VALIDATE_OFFSET(CGarage, TimeOfNextEvent, 0x3C);
VALIDATE_OFFSET(CGarage, pCarToCollect, 0x40);
VALIDATE_OFFSET(CGarage, Name, 0x48);
VALIDATE_OFFSET(CGarage, Type, 0x50);
VALIDATE_OFFSET(CGarage, State, 0x51);
VALIDATE_OFFSET(CGarage, Flags, 0x52);
VALIDATE_OFFSET(CGarage, OriginalType, 0x53);
VALIDATE_OFFSET(CGarage, m_DoorAudioEntity, 0x54);
