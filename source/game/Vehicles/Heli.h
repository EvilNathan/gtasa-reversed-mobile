#pragma once

#include "Automobile.h" // CAutomobile, CVehicle, CPed stand-in,
                        // CWorld, CModelInfo, CCoronas, CShadows,
                        // CCullZones, CHID, CPad, CTimer, ...

// CHeli + HeliSearchLight — original in Vehicles/Heli.cpp
// (DWARF decl Heli.h:29 / Heli.h:14, CHeli size 0xC60,
// HeliSearchLight size 0x4C). All 27 ledger CHeli rows
// (25 unique addresses; C1/C2 ctor and D1/D2 dtor share
// bodies) are reimplemented in Heli.cpp from the arm64
// disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...); gta-reversed PC was
// logic/name reference only. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI in Heli.cpp.
//
// Vtable _ZTV5CHeli @ 0x83C4B8, address point +0x10.
// Virtual overrides (slots TERAMATI from DWARF
// vtable_elem_location): dtor 0, ProcessControl 11,
// PreRender 18, Render 19, ProcessControlInputs 25,
// BlowUpCar 42, SetUpWheelColModel 44, BurstTyre 45,
// Fix 51, SetupDamageAfterLoad 52, ProcessFlyingCarStuff
// 69 (the CAutomobile new virtual). No new virtuals.
// GetNumberOfHeliSearchLights is declared in DWARF but has
// NO symbol in the locked build (INFERENSI: inline
// `return NumberOfSearchLights;`); declared inline below.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Automobile.h is included for CAutomobile/CVehicle and
//   its stand-ins (see its header note); Core/Physical.h
//   and Peds/Ped.h cannot be included next to this header.
// - The minimal external declarations below (CClock,
//   CRopes, CPopulation, task classes, ...) carry the
//   original mangled names so the real classes dedupe
//   against them. Conflicting partial declarations in
//   Automobile.h (CStreaming placeholder, CWorld without
//   GetIsLineOfSightClear/FindGroundZFor3DCoord,
//   FxManager_c without DestroyFxSystem, CAudioEngine
//   without SayPedless, CWaterLevel without
//   GetWaterLevelNoWaves, CCullZones without NoPolice,
//   CHID without IsPressed/HIDMapping, CShadows::
//   StoreShadowForVehicle spelled (CVehicle*, int32)
//   instead of VEH_SHD_TYPE, CWanted without
//   NumOfHelisRequired, CWeather without Old/NewWeatherType)
//   are reached from Heli.cpp through asm-labelled free
//   functions with the original mangled names instead of
//   second class definitions.

class CHeli;
class CWanted;
struct RwTexture;
struct RxObjSpace3DVertex;
struct RwMatrixTag;

// --- Minimal external declarations (original mangled names) ---

class CClock {
public:
    static bool GetIsTimeInRange(uint8 from, uint8 to); // 0x4C2054
};

class CRopes {
public:
    static int32 RegisterRope(unsigned long long id, uint32 type,
        CVector pos, // 0x4F96D8 (y, not uint64=m)
        bool a, uint8 b, bool c, CPhysical* physical,
        int32 time); // 0x4F96D8
    static void SetSpeedOfTopNode(uint32 id, CVector speed); // 0x4F9FC4
};

enum ePedType : int32;
class CPopulation {
public:
    static CPed* AddPed(ePedType type, uint32 model,
                        const CVector& pos, bool a); // 0x5CEB40
};

class CTask {
public:
    static void* operator new(std::size_t size); // 0x5D7414
    static void operator delete(void* ptr); // 0x5D7498
    static void* operator new(std::size_t, void* ptr) {
        return ptr;
    }
};

class CTaskComplexSequence : public CTask {
public:
    CTaskComplexSequence();          // 0x5F4D4C
    void AddTask(CTask* task);       // 0x5F5058
};

class CTaskComplexUseSwatRope : public CTask {
public:
    CTaskComplexUseSwatRope(int32 ropeId, CHeli* heli); // 0x623DCC
};

class CTaskComplexWander : public CTask {
public:
    static float ms_fTargetRadius; // 0x760A48
    // Batch50: only the C2 ctor exists in either lib
    // (nm); the plain declaration emitted a C1 call into
    // a BSS stub (SendDownSwat crash lane).
    CTaskComplexWander(int32 type, uint8 dir, bool a,
                       float radius)
        asm("_ZN18CTaskComplexWanderC2Eihbf"); // 0x636BE8
};

enum AssocGroupId : int32;
enum AnimationId : int32;
struct RpClump;
class CAnimManager {
public:
    static void BlendAnimation(RpClump* clump, AssocGroupId group,
        AnimationId anim, float blend); // 0x466F3C
};

class CWindModifiers {
public:
    static void RegisterOne(CVector pos, int32 type,
                            float strength); // 0x6F2FB8
};

CEntity* FindPlayerEntity(int32 player);   // 0x4F0414
CWanted* FindPlayerWanted(int32 player);   // 0x4F0454
void FireOneInstantHitRound(CVector* start, CVector* end,
                            int32 damage); // 0x707C9C

// RenderWare immediate-mode helpers (original symbols).
enum RwPrimitiveType : int32;
RxObjSpace3DVertex* RwIm3DTransform(RxObjSpace3DVertex* vertices,
    uint32 count, RwMatrixTag* matrix, uint32 flags); // 0x275D54
int32 RwIm3DRenderIndexedPrimitive(RwPrimitiveType type,
    uint16* indices, int32 count); // 0x275E70
int32 RwIm3DEnd();                 // 0x275E20

// HeliSearchLight (Vehicles/Heli.h:14, size 0x4C, DWARF).
struct HeliSearchLight {
    CVector vecSourcePosition; // 0x00
    CVector vecTargetPosition; // 0x0C
    float radius;              // 0x18
    float brightness;          // 0x1C
    uint32 UniqueID;           // 0x20
    uint8 ClipIfColliding;     // 0x24 (bool8)
    uint8 bRenderGroundLight;  // 0x25 (bool8)
    // 0x26..0x27 padding
    CVector vecEllipseCentre;  // 0x28
    CVector vecEllipseForward; // 0x34
    CVector vecEllipseSide;    // 0x40
};
VALIDATE_SIZE(HeliSearchLight, 0x4C);
VALIDATE_OFFSET(HeliSearchLight, radius, 0x18);
VALIDATE_OFFSET(HeliSearchLight, UniqueID, 0x20);
VALIDATE_OFFSET(HeliSearchLight, ClipIfColliding, 0x24);
VALIDATE_OFFSET(HeliSearchLight, vecEllipseCentre, 0x28);
VALIDATE_OFFSET(HeliSearchLight, vecEllipseSide, 0x40);

class CHeli : public CAutomobile {
public:
    // CHeliFlags (size 0x01, DWARF): 3 bool bitfields.
    struct CHeliFlags {
        uint8 bStopFlyingForAWhile : 1;    // bit 0
        uint8 bUseSearchLightOnTarget : 1; // bit 1
        uint8 bWarnTarger : 1;             // bit 2 (sic, DWARF)
    };

    CHeliFlags m_nHeliFlags;          // 0xBC8
    // 0xBC9..0xBCB padding
    float m_fYawControl;              // 0xBCC
    float m_fPitchControl;            // 0xBD0
    float m_fRollControl;             // 0xBD4
    float m_fThrottleControl;         // 0xBD8
    float m_fEngineSpeed;             // 0xBDC
    float m_fMainRotorAngle;          // 0xBE0
    float m_fRearRotorAngle;          // 0xBE4
    float m_LowestFlightHeight;       // 0xBE8
    float m_DesiredHeight;            // 0xBEC
    float m_MinHeightAboveTerrain;    // 0xBF0
    float m_FlightDirection;          // 0xBF4
    bool m_bStopFlyingForAWhile;      // 0xBF8
    uint8 m_nSwatOnBoard;             // 0xBF9
    uint8 m_SwatRopeActive[4];        // 0xBFA
    // 0xBFE..0xBFF padding
    float m_OldSearchLightX[6];       // 0xC00
    float m_OldSearchLightY[6];       // 0xC18
    uint32 m_LastSearchLightSample;   // 0xC30
    float m_SearchLightX;             // 0xC34
    float m_SearchLightY;             // 0xC38
    float m_SearchLightZ;             // 0xC3C
    float m_LightBrightness;          // 0xC40
    uint32 m_LastTimeSearchLightWasTooFarAwayToShoot; // 0xC44
    uint32 m_nNextTalkTimer;          // 0xC48
    // 0xC4C..0xC4F padding
    FxSystem_c** m_GunflashFxPtrs;    // 0xC50
    uint8 m_FiringRateMultiplier;     // 0xC58
    uint8 m_bSearchLightOn;           // 0xC59 (bool8)
    // 0xC5A..0xC5B padding
    float m_crashAndBurnTurnSpeed;    // 0xC5C

    static CHeli* pHelis[2];                    // 0xCB2E68
    static HeliSearchLight HeliSearchLights[4]; // 0xCB2E78
    static uint32 NumberOfSearchLights;         // 0xCB2FA8
    static uint32 TestForNewRandomHelisTimer;   // 0xCB2FAC
    static bool bHeliControlsCheat;             // 0xCB2FB0
    static bool bPoliceHelisAllowed;            // 0x88DC0C (.data, 1)

    CHeli(int32 modelIndex, uint8 createdBy); // C1/C2 0x693764
    static void* operator new(std::size_t, void* ptr) {
        return ptr;
    }
    ~CHeli() override; // D1/D2 0x6938A8, D0 0x693954

    // Virtual overrides (slots in the header note).
    void ProcessControl() override;              // 0x693978
    void PreRender() override;                   // 0x694F64
    void Render() override;                      // 0x69545C
    void ProcessControlInputs(uint8 player) override; // 0x694624
    void BlowUpCar(CEntity* entity, uint8 a) override; // 0x696998
    bool SetUpWheelColModel(CColModel* colModel) override; // 0x697D58
    bool BurstTyre(uint8 tyre, bool a) override; // 0x697D60
    void Fix() override;                         // 0x695584
    void SetupDamageAfterLoad() override;        // 0x6955B4
    void ProcessFlyingCarStuff() override;       // 0x694A84

    // Non-virtual methods (ledger addresses).
    bool SendDownSwat();                         // 0x694284
    CVector FindSwatPositionRelativeToHeli(int32 index); // 0x6945EC
    static void AddHeliSearchLight(const CVector& source,
        const CVector& target, float radius, float brightness,
        uint32 uniqueId, uint8 clipIfColliding,
        uint8 renderGroundLight);                // 0x695400
    static void InitHelis();                     // 0x6955C4
    static void UpdateHelis();                   // 0x695608
    static CHeli* GenerateHeli(CPed* ped, bool police); // 0x6959CC
    static void RenderAllHeliSearchLights();     // 0x695D64
    static void SearchLightCone(int32 uniqueId, CVector source,
        CVector target, float radius, float brightness,
        uint8 clipIfColliding, uint8 renderGroundLight,
        CVector* ellipseCentre, CVector* ellipseForward,
        CVector* ellipseSide, bool a, float startRadius,
        float b, float c, float d);              // 0x695E04
    static bool TestSniperCollision(CVector* start,
                                    CVector* end); // 0x696698
    static void Pre_SearchLightCone();           // 0x6968A8
    static void Post_SearchLightCone();          // 0x69692C
    static void SwitchPoliceHelis(bool allow);   // 0x696D44

    // Declared in DWARF, no symbol in the locked build;
    // body INFERENSI (inlined at every use).
    static uint32 GetNumberOfHeliSearchLights() {
        return NumberOfSearchLights;
    }
};

VALIDATE_SIZE(CHeli::CHeliFlags, 0x1);
VALIDATE_SIZE(CHeli, 0xC60);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CHeli, m_nHeliFlags, 0xBC8);
VALIDATE_OFFSET(CHeli, m_fYawControl, 0xBCC);
VALIDATE_OFFSET(CHeli, m_fPitchControl, 0xBD0);
VALIDATE_OFFSET(CHeli, m_fRollControl, 0xBD4);
VALIDATE_OFFSET(CHeli, m_fThrottleControl, 0xBD8);
VALIDATE_OFFSET(CHeli, m_fEngineSpeed, 0xBDC);
VALIDATE_OFFSET(CHeli, m_fMainRotorAngle, 0xBE0);
VALIDATE_OFFSET(CHeli, m_fRearRotorAngle, 0xBE4);
VALIDATE_OFFSET(CHeli, m_LowestFlightHeight, 0xBE8);
VALIDATE_OFFSET(CHeli, m_DesiredHeight, 0xBEC);
VALIDATE_OFFSET(CHeli, m_MinHeightAboveTerrain, 0xBF0);
VALIDATE_OFFSET(CHeli, m_FlightDirection, 0xBF4);
VALIDATE_OFFSET(CHeli, m_bStopFlyingForAWhile, 0xBF8);
VALIDATE_OFFSET(CHeli, m_nSwatOnBoard, 0xBF9);
VALIDATE_OFFSET(CHeli, m_SwatRopeActive, 0xBFA);
VALIDATE_OFFSET(CHeli, m_OldSearchLightX, 0xC00);
VALIDATE_OFFSET(CHeli, m_OldSearchLightY, 0xC18);
VALIDATE_OFFSET(CHeli, m_LastSearchLightSample, 0xC30);
VALIDATE_OFFSET(CHeli, m_SearchLightX, 0xC34);
VALIDATE_OFFSET(CHeli, m_LightBrightness, 0xC40);
VALIDATE_OFFSET(CHeli, m_LastTimeSearchLightWasTooFarAwayToShoot, 0xC44);
VALIDATE_OFFSET(CHeli, m_nNextTalkTimer, 0xC48);
VALIDATE_OFFSET(CHeli, m_GunflashFxPtrs, 0xC50);
VALIDATE_OFFSET(CHeli, m_FiringRateMultiplier, 0xC58);
VALIDATE_OFFSET(CHeli, m_bSearchLightOn, 0xC59);
VALIDATE_OFFSET(CHeli, m_crashAndBurnTurnSpeed, 0xC5C);
#pragma GCC diagnostic pop
