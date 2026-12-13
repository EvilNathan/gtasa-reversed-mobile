#pragma once

#include "Heli.h" // CHeli (generation), CAutomobile, CVehicle,
                  // CPed stand-in, CWorld, CModelInfo, CPad,
                  // CTimer, FxSystem_c/FxManager_c/g_fx, CHID

// CPlane — original in Vehicles/Planes.cpp (DWARF decl
// Vehicles/Planes.h:11, size 0xC68). All 27 ledger CPlane
// rows (24 unique addresses; C1/C2 ctor and D1/D2 dtor share
// bodies) are reimplemented in Plane.cpp from the arm64
// disassembly + DWARF of the locked target build
// (libGTASA.so SHA-256 12527bfd...); gta-reversed PC was
// logic/name reference only. Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI in Plane.cpp.
//
// File name conflict: DWARF source is Planes.h/.cpp
// (plural); this worker was told to write Plane.h/.cpp.
// Rename on integration if the ledger name wins.
//
// Vtable _ZTV6CPlane @ 0x83C958. Virtual overrides (slots
// TERAMATI from DWARF vtable_elem_location): dtor 0,
// ProcessControl 11, PreRender 18, Render 19,
// ProcessControlInputs 25, OpenDoor 28, BlowUpCar 42,
// SetUpWheelColModel 44, BurstTyre 45, Fix 51,
// SetupDamageAfterLoad 52, VehicleDamage 57,
// ProcessFlyingCarStuff 69 (the CAutomobile new virtual).
// No new virtuals.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Heli.h/Automobile.h are included for CHeli/CAutomobile/
//   CVehicle and their stand-ins (see their header notes);
//   Core/Physical.h and Peds/Ped.h cannot be included next
//   to this header.
// - Conflicting partial declarations in Automobile.h
//   (CWorld without FindGroundZFor3DCoord/
//   GetIsLineOfSightClear/FindUnsuspectingTarget*,
//   FxManager_c without DestroyFxSystem, FxSystem_c without
//   GetCompositeMatrix/SetMatrix/CopyParentMatrix,
//   CDamageManager without the aeroplane trio, CHID without
//   IsPressed/IsReleased, CShadows::StoreShadowForVehicle
//   spelled (CVehicle*, int32) instead of VEH_SHD_TYPE,
//   CStreaming placeholder, CWeather without
//   WeatherRegion/Old/NewWeatherType, CGameLogic without
//   LaRiotsActiveHere) are reached from Plane.cpp through
//   asm-labelled free functions with the original mangled
//   names instead of second class definitions.
// - The minimal external declarations below
//   (CMotionBlurStreaks, operator*(CMatrix, CMatrix))
//   carry the original mangled names so the real classes
//   dedupe against them.

class CMotionBlurStreaks {
public:
    static void RegisterStreak(unsigned long long id, uint8 r, uint8 g,
                               uint8 b, uint8 a, CVector p1,
                               CVector p2); // 0x69BBD0 call site
};

CMatrix operator*(const CMatrix& a, const CMatrix& b);

// Free tuning globals (.data values TERAMATI).
extern float HARRIER_NOZZLE_ROTATERATE;        // 0x88DC38, 25
extern float PLANE_DAMAGE_WAVE_COUNTER_VAR;    // 0x88DC40, 0.75
extern float PLANE_DAMAGE_THRESHHOLD;          // 0x88DC44, 500 (sic)
extern float PLANE_DAMAGE_SCALE_MASS;          // 0x88DC48, 10000
extern float PLANE_DAMAGE_DESTROY_THRESHHOLD;  // 0x88DC4C, 5000 (sic)

class CPlane : public CAutomobile {
public:
    enum ePlaneGenState : int32 {
        PGEN_NOPLANE = 0,
        PGEN_PLANEPENDING = 1,
    };

    float m_fYawControl;            // 0xBC8
    float m_fPitchControl;          // 0xBCC
    float m_fRollControl;           // 0xBD0
    float m_fThrottleControl;       // 0xBD4
    float m_fScriptThrottleControl; // 0xBD8
    float m_fPreviousRoll;          // 0xBDC
    uint32 m_nStallCounter;         // 0xBE0
    float m_TakeOffDirection;       // 0xBE4
    float m_LowestFlightHeight;     // 0xBE8
    float m_DesiredHeight;          // 0xBEC
    float m_MinHeightAboveTerrain;  // 0xBF0
    float m_FlightDirection;        // 0xBF4
    float m_FlightDirectionAvoidingTerrain; // 0xBF8
    float m_OldTilt;                // 0xBFC
    uint32 m_OnGroundTimer;         // 0xC00
    float m_fEngineSpeed;           // 0xC04
    float m_fPropellerAngle;        // 0xC08
    float m_fLGearAngle;            // 0xC0C
    uint32 m_nDamageControlWaveCounter; // 0xC10
    // 0xC14..0xC17 padding
    FxSystem_c** m_GunflashFxPtrs;  // 0xC18
    uint8 m_FiringRateMultiplier;   // 0xC20
    // 0xC21..0xC23 padding
    uint32 m_FireMissilePressedTime; // 0xC24
    CEntity* m_pLastMissileTarget;  // 0xC28
    struct {
        uint32 m_LastHSMissileLOSTime : 31; // 0xC30 bits 0..30
        uint32 m_bLastHSMissileLOS : 1;     // bit 31
    };
    // 0xC34..0xC37 padding
    FxSystem_c* m_fxSysNozzle[4];   // 0xC38
    FxSystem_c* m_fxSysFire;        // 0xC58
    int32 m_fireTime;               // 0xC60
    bool m_fxActive;                // 0xC64 (bool8)
    // 0xC65..0xC67 padding

    static int32 GenPlane_Status;           // 0xCB2FD0
    static int32 GenPlane_ModelIndex;       // 0xCB2FD4
    static uint32 GenPlane_LastTimeGenerated; // 0xCB2FD8
    static bool GenPlane_Active;            // 0x88DC1C (.data, 1)
    static float ANDROM_COL_ANGLE_MULT;     // 0x88DC20, 0.00015
    static int16 HARRIER_NOZZLE_ROTATE_LIMIT; // 0x88DC24, 5000
    static int16 HARRIER_NOZZLE_SWITCH_LIMIT; // 0x88DC26, 3000
    static float PLANE_MIN_PROP_SPEED;      // 0x88DC28, 0.05
    static float PLANE_STD_PROP_SPEED;      // 0x88DC2C, 0.18
    static float PLANE_MAX_PROP_SPEED;      // 0x88DC30, 0.34
    static float PLANE_ROC_PROP_SPEED;      // 0x88DC34, 0.01

    CPlane(int32 modelIndex, uint8 createdBy); // C1/C2 0x698F58
    static void* operator new(std::size_t, void* ptr) {
        return ptr;
    }
    ~CPlane() override; // D1/D2 0x699298, D0 0x699394

    // Virtual overrides (slots in the header note).
    void ProcessControl() override;              // 0x6993B8
    void PreRender() override;                   // 0x69AA14
    void Render() override;                      // 0x69BDE0
    void ProcessControlInputs(uint8 player) override; // 0x699628
    void OpenDoor(CPed* ped, int32 component, eDoors door,
                  float ratio, bool a) override; // 0x69C414
    void BlowUpCar(CEntity* entity, uint8 a) override; // 0x69D5B0
    bool SetUpWheelColModel(CColModel* colModel) override; // 0x69DA08
    bool BurstTyre(uint8 tyre, bool a) override; // 0x69DA10
    void Fix() override;                         // 0x69BE14
    void SetupDamageAfterLoad() override;        // 0x69BE94
    void VehicleDamage(float impulse, uint16 piece,
        CEntity* entity, CVector* pos, CVector* normal,
        eWeaponType weapon) override;            // 0x69BEA4
    void ProcessFlyingCarStuff() override;       // 0x699F40

    // Non-virtual methods (ledger addresses).
    void SetGearDown();                          // 0x699ECC
    void SetGearUp();                            // 0x699EFC
    void IsAlreadyFlying();                      // 0x69BDF8, void (sic)
    static void FindPlaneCreationCoors(CVector* start,
        CVector* end, float* angle, float* height,
        bool big);                               // 0x69C41C
    static int32 CountPlanesAndHelis();          // 0x69C6D0
    static bool AreWeInNoPlaneZone();            // 0x69C768
    static bool AreWeInNoBigPlaneZone();         // 0x69C868
    static void DoPlaneGenerationAndRemoval();   // 0x69C8F4
    static void InitPlaneGenerationAndRemoval(); // 0x69D4B0
    static void SwitchAmbientPlanes(bool active); // 0x69D4DC
};

VALIDATE_SIZE(CPlane, 0xC68);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPlane, m_fYawControl, 0xBC8);
VALIDATE_OFFSET(CPlane, m_fScriptThrottleControl, 0xBD8);
VALIDATE_OFFSET(CPlane, m_nStallCounter, 0xBE0);
VALIDATE_OFFSET(CPlane, m_TakeOffDirection, 0xBE4);
VALIDATE_OFFSET(CPlane, m_FlightDirection, 0xBF4);
VALIDATE_OFFSET(CPlane, m_OnGroundTimer, 0xC00);
VALIDATE_OFFSET(CPlane, m_fEngineSpeed, 0xC04);
VALIDATE_OFFSET(CPlane, m_fLGearAngle, 0xC0C);
VALIDATE_OFFSET(CPlane, m_nDamageControlWaveCounter, 0xC10);
VALIDATE_OFFSET(CPlane, m_GunflashFxPtrs, 0xC18);
VALIDATE_OFFSET(CPlane, m_FiringRateMultiplier, 0xC20);
VALIDATE_OFFSET(CPlane, m_FireMissilePressedTime, 0xC24);
VALIDATE_OFFSET(CPlane, m_pLastMissileTarget, 0xC28);
VALIDATE_OFFSET(CPlane, m_fxSysNozzle, 0xC38);
VALIDATE_OFFSET(CPlane, m_fxSysFire, 0xC58);
VALIDATE_OFFSET(CPlane, m_fireTime, 0xC60);
VALIDATE_OFFSET(CPlane, m_fxActive, 0xC64);
#pragma GCC diagnostic pop
