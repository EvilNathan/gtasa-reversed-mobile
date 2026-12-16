#pragma once

#include "../Core/Vector.h"  // CVector (canonical)
#include "../Maths/Matrix.h" // CMatrix (canonical)

// CMovingThings + the Renderer/fluff.h sibling classes it drives
// (CPlaneTrail/CPlaneTrails, CEscalator/CEscalators) — original
// in Renderer/fluff.cpp (DWARF decl fluff.h:73 CMovingThings
// size 0x01 all-static, :273 CPlaneTrail 0x100, :293
// CPlaneTrails 0x01, :349 CEscalator 0x208, :387 CEscalators
// 0x01). All 5 ledger CMovingThings functions reimplemented in
// MovingThings.cpp from the arm64 disassembly of the locked
// target at 0x6C9D0C..0x6CA5D4. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Only CMovingThings is defined in MovingThings.cpp. The sibling
// classes are declared here because CMovingThings operates
// directly on their statics (their Init/Update/Shutdown bodies
// are inlined into CMovingThings, TERAMATI); their own ledger
// functions (CEscalators::{Init,Update,Shutdown,AddOne},
// CEscalator::{Update,SwitchOff,AddThisOne},
// CPlaneTrails::{Init,Update,Render,RegisterPoint}) are NOT
// reimplemented here and remain for their own batches. The
// aArray statics and deletingEscalator are defined in
// MovingThings.cpp so this TU is self-contained; dedupe when
// the sibling batches land.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Entity.cpp carries a minimal local CEscalators
//   (AddOne + char aArray[]) and its own deletingEscalator
//   declaration; Core/Game.cpp reaches CMovingThings::
//   {Init,Shutdown,Update} through asm-label externals. This
//   header is canonical for all of them. Entity.cpp names the
//   AddOne bool "goingUp"; DWARF member bGoingDown suggests
//   the opposite polarity (INFERENSI), mangling is b either
//   way.
// - tests/collision_stubs.cpp weak-stubs CMovingThings::
//   {Init,Update,Shutdown} and CEscalators::{AddOne,aArray};
//   the strong definitions here win where mangling matches.
// - Renderer/PointLights.h cannot be included with
//   Maths/Matrix.h + Core/World.h (RwV3d/CVector2D/CRect
//   redefinitions via Sprite.h, TERAMATI by compiling), so
//   MovingThings.cpp reaches CPointLights::Init through an
//   asm-label external.
//
// Quirks preserved (TERAMATI):
// - Init zeroes only aTimeWhenAdded of the 3 plane trails
//   (aPoints left stale), then calls CPointLights::Init(),
//   then CEscalators::Init() — point lights are initialised
//   from inside CMovingThings. Shutdown/Render have no
//   plane-trail or point-light counterpart at all.
// - Update gates each escalator on bUsed (0x80), Shutdown on
//   bActive (0x81); Shutdown clears bUsed on every entry but
//   bActive only on entries that were active.
// - Shutdown step loop bound is NumNormalStepsNeeded +
//   NumBiggerStepsNeeded1 + NumBiggerStepsNeeded2, re-read
//   only after a step is actually removed/deleted (a null
//   slot keeps the stale bound); pSteps[j] is reloaded after
//   CWorld::Remove, and deletingEscalator is set true around
//   the deleting-destructor call even if Remove nulled the
//   slot. Render() is an empty ret.

class CEntity; // Core/Entity.h (full layout there)
class CObject; // Objects/Object.h (full layout there)

// fluff.cpp:3281, 0xCCC31C. Set true only while Shutdown
// deletes an escalator step object.
extern bool deletingEscalator;

// CPlaneTrail (fluff.h:273, size 0x100). Init/Render/
// RegisterPoint are DWARF-declared (fluff.h:282-284) but have
// no symbol in the locked binary (nm, TERAMATI — inlined);
// declared only, not defined here.
class CPlaneTrail {
public:
    CVector aPoints[16];        // 0x00
    uint32 aTimeWhenAdded[16];  // 0xC0

    void Init();
    void Render(float alpha); // param name INFERENSI
    void RegisterPoint(CVector point); // param name INFERENSI
};

VALIDATE_SIZE(CPlaneTrail, 0x100);
VALIDATE_OFFSET(CPlaneTrail, aPoints, 0x0);
VALIDATE_OFFSET(CPlaneTrail, aTimeWhenAdded, 0xC0);

// CPlaneTrails (fluff.h:293, size 0x01, all-static).
class CPlaneTrails {
public:
    static CPlaneTrail aArray[3]; // 0xCCC01C

    static void Init();   // 0x6C9D44, not defined here
    static void Render(); // 0x6CA4D8, not defined here
    // Param names INFERENSI.
    static void RegisterPoint(CVector point,
                              uint32 trail); // 0x6CA8A8
    static void Update();                    // 0x6CA174
};

VALIDATE_SIZE(CPlaneTrails, 0x1);

// CEscalator (fluff.h:349, size 0x208). The ctor (fluff.h:371)
// has no symbol (inlined into _GLOBAL__sub_I_fluff.cpp,
// TERAMATI): it default-constructs StepMatrix (m_pRwMat null,
// m_owner 0), clears bActive and memsets pSteps to null.
// Everything else is left to .bss zero-initialisation; the
// inline ctor below mirrors exactly that. ~CEscalator is
// DWARF-artificial.
class CEscalator {
public:
    CVector Point1;     // 0x00
    CVector Point2;     // 0x0C
    CVector Point3;     // 0x18
    CVector Point4;     // 0x24
    CMatrix StepMatrix; // 0x30
    bool bUsed;         // 0x80
    bool bActive;       // 0x81
    bool bGoingDown;    // 0x82
    // 0x83 padding
    int32 NumNormalStepsNeeded;  // 0x84 (DWARF Int32)
    int32 NumBiggerStepsNeeded1; // 0x88
    int32 NumBiggerStepsNeeded2; // 0x8C
    float FractionPoint2;        // 0x90
    float FractionPoint3;        // 0x94
    CVector SpriteCenter;        // 0x98
    float SpriteSize;            // 0xA4
    float StepShift;             // 0xA8
    // 0xAC..0xAF padding
    CEntity* pOwnerEntity; // 0xB0
    CObject* pSteps[42];   // 0xB8

    CEscalator() : bActive(false) {
        for (auto& step : pSteps)
            step = nullptr;
    }
    ~CEscalator() = default;

    // Param names INFERENSI. Not defined here.
    void AddThisOne(const CVector& point1, const CVector& point2,
                    const CVector& point3, const CVector& point4,
                    bool goingDown, CEntity* owner); // 0x6CB2D0
    void Update();                                   // 0x6CAAB4
    void SwitchOff();                                // 0x6CA8DC
};

VALIDATE_SIZE(CEscalator, 0x208);
VALIDATE_OFFSET(CEscalator, Point1, 0x0);
VALIDATE_OFFSET(CEscalator, Point2, 0xC);
VALIDATE_OFFSET(CEscalator, Point3, 0x18);
VALIDATE_OFFSET(CEscalator, Point4, 0x24);
VALIDATE_OFFSET(CEscalator, StepMatrix, 0x30);
VALIDATE_OFFSET(CEscalator, bUsed, 0x80);
VALIDATE_OFFSET(CEscalator, bActive, 0x81);
VALIDATE_OFFSET(CEscalator, bGoingDown, 0x82);
VALIDATE_OFFSET(CEscalator, NumNormalStepsNeeded, 0x84);
VALIDATE_OFFSET(CEscalator, NumBiggerStepsNeeded1, 0x88);
VALIDATE_OFFSET(CEscalator, NumBiggerStepsNeeded2, 0x8C);
VALIDATE_OFFSET(CEscalator, FractionPoint2, 0x90);
VALIDATE_OFFSET(CEscalator, FractionPoint3, 0x94);
VALIDATE_OFFSET(CEscalator, SpriteCenter, 0x98);
VALIDATE_OFFSET(CEscalator, SpriteSize, 0xA4);
VALIDATE_OFFSET(CEscalator, StepShift, 0xA8);
VALIDATE_OFFSET(CEscalator, pOwnerEntity, 0xB0);
VALIDATE_OFFSET(CEscalator, pSteps, 0xB8);

// CEscalators (fluff.h:387, size 0x01, all-static).
class CEscalators {
public:
    static CEscalator aArray[32]; // 0xCC7F18

    static void Init();     // 0x6C9D6C, not defined here
    static void Update();   // 0x6CA494, not defined here
    static void Shutdown(); // 0x6CA028, not defined here
    // Param names INFERENSI.
    static void AddOne(const CVector& point1,
                       const CVector& point2,
                       const CVector& point3,
                       const CVector& point4, bool goingDown,
                       CEntity* owner); // 0x6CB278
};

VALIDATE_SIZE(CEscalators, 0x1);

// CMovingThings (fluff.h:73, size 0x01, all-static, no
// statics of its own in DWARF).
class CMovingThings {
public:
    static void Init();               // 0x6C9D0C
    static void Shutdown();           // 0x6C9F20
    static void Update();             // 0x6CA130
    static void Render_BeforeClouds(); // 0x6CA4D4
    static void Render();             // 0x6CA5D0
};

VALIDATE_SIZE(CMovingThings, 0x1);
