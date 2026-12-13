#pragma once

#include "Automobile.h" // CVehicle, CDoor, CPed/CObject stand-ins,
                        // CWorld, CModelInfo, FxManager_c, CExplosion,
                        // CDarkel, CCarAI, CTimer, CCheat, CPad, ...

// CBoat — original in Vehicles/boat.cpp (DWARF decl Boat.h:66,
// size 0x9E0, base CVehicle). All 25 ledger CBoat rows (23 unique
// addresses; C1/C2 ctor and D1/D2 dtor share bodies) are
// reimplemented in Boat.cpp from the arm64 disassembly + DWARF
// of the locked target build (libGTASA.so SHA-256 12527bfd...);
// gta-reversed PC was logic/name reference only. Status:
// reversed, NOT yet verified on device. Claims are TERAMATI
// (DWARF/disassembly of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI in Boat.cpp.
//
// Vtable _ZTV5CBoat @ 0x83C290, address point +0x10. Virtual
// overrides (slots TERAMATI from DWARF vtable_elem_location):
// dtor 0, SetModelIndex 6, ProcessControl 11, Teleport 15,
// PreRender 18, Render 19, ProcessControlInputs 25,
// GetComponentWorldPosition 26, IsComponentPresent 27,
// ProcessOpenDoor 29 (empty), BlowUpCar 42. No new virtuals.
// NextHandlingField/PrevHandlingField are declared in DWARF
// but have NO symbol in the locked build; declared only,
// never defined (same pattern as CTrain::GetNearestDoor).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Automobile.h is included for CVehicle/CDoor and its
//   stand-ins (see its header note); Core/Physical.h and
//   Peds/Ped.h cannot be included next to this header.
// - The minimal external declarations below carry the original
//   mangled names so the real classes dedupe against them.
//   Conflicting partial declarations in Automobile.h
//   (CAEVehicleAudioEntity opaque member, CVisibilityPlugins
//   via ClumpModelInfo.h without SetClumpForAllAtomicsFlag,
//   CCamera partial stand-in, CEventGroup::Add) are reached
//   from Boat.cpp through asm-labelled free functions with
//   the original mangled names instead of second definitions.

class CBoat;
struct RxObjSpace3DVertex;

// --- Minimal external declarations (original mangled names) ---

// CClumpModelInfo::FillFrameArray is declared in
// ModelInfo/ClumpModelInfo.h (pulled in via Automobile.h);
// only the free helpers below are missing there.
RwObject* GetBoatAtomicObjectCB(RwObject* object, void* data);
RpAtomic* GetFirstObject(RwFrame* frame); // 0x6F5108
RwFrame* RwFrameCreate();
RpAtomic* RpAtomicSetFrame(RpAtomic* atomic, RwFrame* frame);
CVector* FindPlayerCentreOfWorld_NoSniperShift(int32 player);

enum RwPrimitiveType : int32;
RxObjSpace3DVertex* RwIm3DTransform(RxObjSpace3DVertex* vertices,
    uint32 count, RwMatrixTag* matrix, uint32 flags);
int32 RwIm3DRenderIndexedPrimitive(RwPrimitiveType type,
    uint16* indices, int32 count);
int32 RwIm3DEnd();

// Wake-shape tuning globals (WaterLevel.cpp scope, TERAMATI
// via GOT in IsSector/IsVertexAffectedByWake).
extern float fShapeLength;
extern float fShapeTime;
extern float fRangeMult;
extern float fTimeMult;

class CBoat : public CVehicle {
public:
    // CBoatFlags (size 0x01, DWARF): 3 bool bitfields.
    struct CBoatFlags {
        uint8 bBoatInWater : 1;       // bit 0
        uint8 bBoatEngineInWater : 1; // bit 1
        uint8 bLockedToXY : 1;        // bit 2
    };

    float m_fScan;              // 0x758
    float m_fEngineSpeed;       // 0x75C
    float m_fPropellerAngle;    // 0x760
    CBoatFlags m_nBoatFlags;    // 0x764
    uint8 nCurrentLOD;          // 0x765
    // 0x766..0x767 padding
    RwFrame* m_aBoatNodes[12];  // 0x768
    CDoor BoatDoor;             // 0x7C8
    tBoatHandlingData* pBoatHandling; // 0x7E0
    float fLockedHeading;       // 0x7E8
    uint32 m_nNextTalkTimer;    // 0x7EC
    uint32 TimeOfLastParticle;  // 0x7F0
    float m_BlowUpTimer;        // 0x7F4
    CEntity* pEntityThatSetUsOnFire; // 0x7F8
    CVector m_vecOldMoveSpeed;  // 0x800
    CVector m_vecOldTurnSpeed;  // 0x80C
    FxSystem_c* m_fxSysProp[2]; // 0x818
    CVector m_fxBuoyancyForce;  // 0x828
    uint8 nCurrentField;        // 0x834
    uint8 nPadNum;              // 0x835
    // 0x836..0x837 padding
    float fPrevVolume;          // 0x838
    uint16 m_nNumWakeCoords;    // 0x83C
    // 0x83E..0x83F padding
    CVector2D m_vecWakeCoords[32]; // 0x840
    float m_fWakePtCounters[32];   // 0x940
    uint8 m_fWakeBoatSpeed[32];    // 0x9C0

    static CBoat* apFrameWakeGeneratingBoats[4]; // 0xCA26E0
    static float MAX_WAKE_LENGTH;   // 0x88CF70, .data 50
    static float MIN_WAKE_INTERVAL; // 0x88CF74, .data 2
    static float WAKE_LIFETIME;     // 0x88CF78, .data 150

    CBoat(int32 modelIndex, uint8 createdBy); // C1/C2 0x68CC18
    static void* operator new(std::size_t, void* ptr) {
        return ptr;
    }
    ~CBoat() override; // D1/D2 0x68CE60, D0 0x68CEC8

    // Virtual overrides (slots in the header note).
    void SetModelIndex(uint32 index) override;   // 0x68CF38
    void ProcessControl() override;              // 0x68DCE8
    void Teleport(CVector pos, uint8 resetRotation) override; // 0x68E558
    void PreRender() override;                   // 0x68CFEC
    void Render() override;                      // 0x68D54C
    void ProcessControlInputs(uint8 player) override; // 0x68DAC0
    void GetComponentWorldPosition(int32 component,
                                   CVector& pos) override; // 0x68CFAC
    bool IsComponentPresent(int32 component) const override; // 0x68CFE4
    void ProcessOpenDoor(CPed* ped, uint32 component,
                         uint32 animGroup, uint32 animId,
                         float time) override;   // 0x68F1C8, empty
    void BlowUpCar(CEntity* entity, uint8 a) override; // 0x68E6DC

    // Non-virtual methods (ledger addresses).
    void SetupModelNodes();                      // 0x68CF74
    void DebugCode();                            // 0x68DC38
    void PruneWakeTrail();                       // 0x68E508
    void DisplayHandlingData();                  // 0x68E624
    void ModifyHandlingValue(const bool& increase); // 0x68E6A8
    void AddWakePoint(CVector pos);              // 0x68EA80
    static void FillBoatList();                  // 0x68EBF4
    static bool IsSectorAffectedByWake(CVector2D pos, float radius,
                                       CBoat** boats); // 0x68EE44
    static float IsVertexAffectedByWake(CVector pos, CBoat* boat,
                                        int16 index, bool reset); // 0x68EF2C
    static void CheckForSkippingCalculations();  // 0x68F088

    // Declared in DWARF, no symbol in the locked build.
    void NextHandlingField();
    void PrevHandlingField();
};

VALIDATE_SIZE(CBoat::CBoatFlags, 0x1);
VALIDATE_SIZE(CBoat, 0x9E0);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CBoat, m_fScan, 0x758);
VALIDATE_OFFSET(CBoat, m_fEngineSpeed, 0x75C);
VALIDATE_OFFSET(CBoat, m_fPropellerAngle, 0x760);
VALIDATE_OFFSET(CBoat, m_nBoatFlags, 0x764);
VALIDATE_OFFSET(CBoat, nCurrentLOD, 0x765);
VALIDATE_OFFSET(CBoat, m_aBoatNodes, 0x768);
VALIDATE_OFFSET(CBoat, BoatDoor, 0x7C8);
VALIDATE_OFFSET(CBoat, pBoatHandling, 0x7E0);
VALIDATE_OFFSET(CBoat, fLockedHeading, 0x7E8);
VALIDATE_OFFSET(CBoat, m_nNextTalkTimer, 0x7EC);
VALIDATE_OFFSET(CBoat, TimeOfLastParticle, 0x7F0);
VALIDATE_OFFSET(CBoat, m_BlowUpTimer, 0x7F4);
VALIDATE_OFFSET(CBoat, pEntityThatSetUsOnFire, 0x7F8);
VALIDATE_OFFSET(CBoat, m_vecOldMoveSpeed, 0x800);
VALIDATE_OFFSET(CBoat, m_vecOldTurnSpeed, 0x80C);
VALIDATE_OFFSET(CBoat, m_fxSysProp, 0x818);
VALIDATE_OFFSET(CBoat, m_fxBuoyancyForce, 0x828);
VALIDATE_OFFSET(CBoat, nCurrentField, 0x834);
VALIDATE_OFFSET(CBoat, nPadNum, 0x835);
VALIDATE_OFFSET(CBoat, fPrevVolume, 0x838);
VALIDATE_OFFSET(CBoat, m_nNumWakeCoords, 0x83C);
VALIDATE_OFFSET(CBoat, m_vecWakeCoords, 0x840);
VALIDATE_OFFSET(CBoat, m_fWakePtCounters, 0x940);
VALIDATE_OFFSET(CBoat, m_fWakeBoatSpeed, 0x9C0);
#pragma GCC diagnostic pop
