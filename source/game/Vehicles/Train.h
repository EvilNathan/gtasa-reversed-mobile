#pragma once

#include "Automobile.h" // CVehicle, CDoor, CPed, CWorld, CModelInfo,
                        // mod_HandlingManager, FindPlayerPed/Vehicle,
                        // CEventGroup, CTaskManager, cBuoyancy
#include "../Core/FileMgr.h"   // CFileMgr::LoadFile
#include "../Core/Stats.h"     // CStats::GetStatValue (via Automobile.h too)

// CTrain + CTrainNode — original in Vehicles/Train.cpp (DWARF
// decl train.h:57, CTrain size 0x8B8, CTrainNode size 0xA).
// All 48 ledger CTrain rows plus the small same-TU classes
// (CTrainNode::GetLightingFromCollision and the free functions
// TrainHitStuff / MarkSurroundingEntitiesForCollisionWithTrain /
// FindNearestTrain / SetNewTrainPosition) are reimplemented in
// Train.cpp from the arm64 disassembly + DWARF of the locked
// target build (libGTASA.so SHA-256 12527bfd...); gta-reversed
// PC was used as logic/name reference only, every function
// cross-checked against its mobile call list, constants and
// member offsets. Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI in Train.cpp.
//
// Vtable _ZTV6CTrain @ 0x83D048. Virtual overrides (slots in
// the CVehicle vtable, TERAMATI): dtor, SetModelIndex (6),
// ProcessControl (11), Teleport (15), PreRender (18), Render
// (19), OpenDoor, GetDooorAngleOpenRatio(eDoors),
// GetDooorAngleOpenRatio(uint32), IsRoomForPedToLeaveCar.
// GetNearestDoor(CVector) is declared in DWARF but has NO
// symbol in the locked build — declared only, never defined.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Automobile.h is included to reuse its CDoor / CPed
//   stand-in / CWorld / CModelInfo / CTaskManager / cBuoyancy
//   declarations (see its header note); the CPhysical/CPed
//   stand-ins there must dedupe against Core/Physical.h and
//   Peds/Ped.h eventually.
// - The minimal external declarations below (CCullZones,
//   CGameLogic additions, CTheZones, CPedGroups, CCarEnterExit,
//   CPedIntelligence, task classes, CWeather::WeatherRegion,
//   MI_OBJECTFORMAGNOCRANE*, gbModelViewer) carry the original
//   mangled names so the real classes dedupe against them.
// - CGameLogic / CWeather already exist as partial classes in
//   Automobile.h; only the extra members Train.cpp needs are
//   declared here as asm-labelled free functions in Train.cpp.

class CTrain;
class CTask;

// --- CTrainNode (size 0xA, DWARF) ---
// Coordinates are stored x8 (world = stored * 0.125).
class CTrainNode {
public:
    int16 CoorX;              // 0x00
    int16 CoorY;              // 0x02
    int16 CoorZ;              // 0x04
    uint16 LengthFromStart;   // 0x06, world length * 3
    uint8 lighting;           // 0x08
    bool bLightingHasBeenCalculated; // 0x09

    CTrainNode() : bLightingHasBeenCalculated(false) {}

    uint8 GetLightingFromCollision(); // 0x69FD30
};
VALIDATE_SIZE(CTrainNode, 0xA);
VALIDATE_OFFSET(CTrainNode, LengthFromStart, 0x6);
VALIDATE_OFFSET(CTrainNode, lighting, 0x8);

// Track globals (TU statics, TERAMATI via nm/GOT).
extern int32 NumTrackNodes[4];        // 0xCB3000
extern CTrainNode* pTrackNodes[4];    // 0xCB3010
extern float StationDist[6];          // 0xCB3030

// --- Minimal external declarations (original mangled names) ---

class CTheZones {
public:
    static int32 GetLevelFromPosition(const CVector* pos);
};

class CPedGroups {
public:
    static void* GetPedsGroup(const CPed* ped); // CPedGroup*
};

class CCarEnterExit {
public:
    static void GetNearestCarDoor(const CPed& ped,
                                  const CVehicle& vehicle,
                                  CVector& doorPos, int32& doorIndex);
};

class CPedIntelligence {
public:
    CTask* FindTaskByType(int32 type) const;
    void SetPedDecisionMakerType(int32 type);
};

// Task classes constructed in Train.cpp; only the ctors called
// there are declared (layouts reached by offset where the
// original builds the object inline, noted in Train.cpp).
class CTaskComplexLeaveCarAndWander {
public:
    CTaskComplexLeaveCarAndWander(CVehicle* vehicle, int32 a,
                                  int32 b, bool c);
};
class CTaskComplexSequence {
public:
    CTaskComplexSequence();
    void AddTask(CTask* task);
};
class CTaskComplexEnterCarAsPassenger {
public:
    CTaskComplexEnterCarAsPassenger(CVehicle* vehicle, int32 a,
                                    bool b);
};
class CTaskComplexEnterCarAsDriver {
public:
    explicit CTaskComplexEnterCarAsDriver(CVehicle* vehicle);
};

extern uint16 MI_OBJECTFORMAGNOCRANE1;
extern uint16 MI_OBJECTFORMAGNOCRANE2;
extern uint16 MI_OBJECTFORMAGNOCRANE3;
extern bool gbModelViewer; // 0xCB2FE0-ish, GOT TERAMATI

// --- CTrain (size 0x8B8, DWARF train.h:57) ---
class CTrain : public CVehicle {
public:
    // CTrainFlags (size 0x2, DWARF bit order TERAMATI).
    struct CTrainFlags {
        uint8 bDoorsReady : 1;          // byte 0 bit 0
        uint8 bAtStation : 1;           // bit 1
        uint8 bPassengersCanBoard : 1;  // bit 2
        uint8 bEngine : 1;              // bit 3
        uint8 bCaboose : 1;             // bit 4
        uint8 bMissionTrain : 1;        // bit 5
        uint8 bDirection : 1;           // bit 6
        uint8 bStopForStations : 1;     // bit 7
        uint8 bDerailed : 1;            // byte 1 bit 0
        uint8 bIsForcedToSlowDown : 1;  // bit 1
        uint8 bHasPassengerCarriages : 1; // bit 2
    };

    enum ePassengersMode : uint8 {
        EReadyToDisembark = 0,
        EDisembarking = 1,
        EReadyToBoard = 2,
        EBoarding = 3,
        EFinishedBoarding = 4,
    };
    enum eTrainDoorState : int16 {
        DOORS_CLOSED = 0,
        DOORS_OPENING = 1,
        DOORS_OPEN = 2,
        DOORS_CLOSING = 3,
    };
    enum eGenTrainStatus : int32 {
        TGEN_NOTRAINPENDING = 0,
        TGEN_TRAINPENDING = 1,
    };

    uint16 CurrentNode;         // 0x758
    // 0x75A..0x75B padding
    float LinearSpeed;          // 0x75C
    float PositionOnTrack;      // 0x760
    float OffsetFromLeader;     // 0x764
    float Gas;                  // 0x768
    float Brake;                // 0x76C
    CTrainFlags m_nTrainFlags;  // 0x770
    // 0x772..0x773 padding
    uint32 m_StopAtStationTimer; // 0x774
    uint8 TrainType;            // 0x778 (track index 0..3)
    // 0x779..0x77B padding
    uint32 m_nDoorTimer;        // 0x77C
    int16 DoorState;            // 0x780
    uint8 m_PassengersMode;     // 0x782
    uint8 m_NumPassengersOnTrain : 4; // 0x783 low nibble
    uint8 m_NumPassengersToBoard : 4; // 0x783 high nibble
    // 0x784..0x787 padding
    CPed* m_pRandomPedForTrain; // 0x788
    CTrain* pLinkedToForward;   // 0x790
    CTrain* pLinkedToBackward;  // 0x798
    CDoor Door[6];              // 0x7A0
    RwFrame* m_aTrainNodes[17]; // 0x830

    // Statics (addresses TERAMATI via nm/GOT).
    static CVector aStationCoors[6];   // 0x88DC78
    static bool bHelpToSetStations;    // 0xCB2FE8
    static bool bDisableRandomTrains;  // 0xCB2FE9
    static int32 GenTrain_Status;      // 0xCB2FEC
    static int32 GenTrain_GenerationNode; // 0xCB2FF0
    static bool GenTrain_Direction;    // 0xCB2FF4
    static uint32 GenTrain_TrainConfig; // 0xCB2FF8
    static int32 GenTrain_Track;       // 0xCB2FFC

    CTrain(int32 modelIndex, uint8 createdBy); // C1/C2 0x69FDF8
    ~CTrain() override; // D1/D2 0x6A0060, D0 0x6A0098

    // Virtual overrides.
    void SetModelIndex(uint32 index) override;   // 0x6A00D8
    void ProcessControl() override;              // 0x6A0A20
    void Teleport(CVector pos, uint8 resetRotation) override; // 0x6A4698
    void PreRender() override;                   // 0x6A017C
    void Render() override;                      // 0x6A01E0
    void OpenDoor(CPed* ped, int32 component, eDoors door,
                  float ratio, bool playSound) override; // 0x6A2AA0
    float GetDooorAngleOpenRatio(eDoors door) const override; // 0x6A2A90
    float GetDooorAngleOpenRatio(uint32 door) const override; // 0x6A2A28
    bool IsRoomForPedToLeaveCar(uint32 door,
                                CVector* pos) override; // 0x6A4580

    bool IsInTunnel();                  // 0x6A0114
    int32 FindNumCarriagesPulled();     // 0x6A1F70
    bool FindMaximumSpeedToStopAtStations(float* speed); // 0x6A1F88
    void RemoveRandomPassenger();       // 0x6A208C
    void AddNearbyPedAsRandomPassenger(); // 0x6A2250
    void FindPositionOnTrackFromCoors(); // 0x6A3400
    bool FindSideStationIsOn();          // 0x6A2F88
    // Declared in DWARF, no symbol in the locked build.
    int32 GetNearestDoor(CVector pos);

    static void ReadAndInterpretTrackFile(char* name,
        CTrainNode** nodes, int32* numNodes, float* totalLength,
        int32 skipStations);                       // 0x6A01E4
    static void InitTrains();                      // 0x6A0598
    static int32 FindClosestTrackNode(CVector pos,
                                      int32* track); // 0x6A08FC
    static void Shutdown();                        // 0x6A09B4
    static void UpdateTrains();                    // 0x6A0A14, empty
    static void FindCoorsFromPositionOnTrack(float pos, int32 track,
                                             CVector* out); // 0x6A2D88
    static void OpenTrainDoor(float ratio);        // 0x6A2F7C, empty
    static void AddPassenger(CPed* ped);           // 0x6A2F80, empty
    static void RemovePassenger(CPed* ped);        // 0x6A2F84, empty
    static void DisableRandomTrains(bool disable); // 0x6A2F94
    static void CreateMissionTrain(CVector pos, bool direction,
        uint32 trainType, CTrain** outFirst, CTrain** outLast,
        int32 node, int32 track, bool isMission);  // 0x6A2FA8
    static void RemoveMissionTrains();             // 0x6A3860
    static void RemoveOneMissionTrain(CTrain* train); // 0x6A391C
    static void RemoveAllTrains();                 // 0x6A3960
    static void ReleaseMissionTrains();            // 0x6A3A3C
    static void ReleaseOneMissionTrain(CTrain* train); // 0x6A3AF4
    static void SetTrainSpeed(CTrain* train, float speed); // 0x6A3B14
    static void SetTrainCruiseSpeed(CTrain* train,
                                    float speed);  // 0x6A3B38
    static CTrain* FindCaboose(CTrain* train);     // 0x6A3B44
    static CTrain* FindEngine(CTrain* train);      // 0x6A3B58
    static CTrain* FindCarriage(CTrain* train,
                                uint8 carriage);   // 0x6A3B6C
    static void DoTrainGenerationAndRemoval();     // 0x6A3B94
    static bool IsNextStationAllowed(CTrain* train); // 0x6A4764
    static void FindNextStationPositionInDirection(bool direction,
        float pos, float* dist, int32* station);  // 0x6A48A0
    static void SkipToNextAllowedStation(CTrain* train); // 0x6A4990
    static CTrain* FindNearestTrain(CVector pos,
                                    bool mustBeMain); // 0x6A4588
    static void SetNewTrainPosition(CTrain* train,
                                    CVector pos);     // 0x6A466C
};
VALIDATE_SIZE(CTrain, 0x8B8);
VALIDATE_OFFSET(CTrain, CurrentNode, 0x758);
VALIDATE_OFFSET(CTrain, LinearSpeed, 0x75C);
VALIDATE_OFFSET(CTrain, PositionOnTrack, 0x760);
VALIDATE_OFFSET(CTrain, m_nTrainFlags, 0x770);
VALIDATE_OFFSET(CTrain, TrainType, 0x778);
VALIDATE_OFFSET(CTrain, DoorState, 0x780);
VALIDATE_OFFSET(CTrain, m_pRandomPedForTrain, 0x788);
VALIDATE_OFFSET(CTrain, pLinkedToForward, 0x790);
VALIDATE_OFFSET(CTrain, Door, 0x7A0);
VALIDATE_OFFSET(CTrain, m_aTrainNodes, 0x830);

// Free functions (same TU).
void TrainHitStuff(CPtrList& list, CEntity* entity); // 0x6A2EB0
void MarkSurroundingEntitiesForCollisionWithTrain(CVector pos,
    float radius, CEntity* entity, bool onlyVehicles); // 0x6A26DC
void ProcessTrainAnnouncements();       // 0x6A0A18, empty
void PlayAnnouncement(uint8 a, uint8 b); // 0x6A0A1C, empty
