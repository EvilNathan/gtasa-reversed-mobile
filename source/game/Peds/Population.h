#pragma once

#include "../Core/Streaming.h" // CLoadedCarGroup, CStreaming, CEntity, CVector

// CPopulation -- Peds/Population.cpp in the original (plus
// FindPedRaceFromName in Core/FileLoader_overlay.cpp and
// LoadPedGroups/LoadCarGroups in Core/Init_overlay.cpp).
// All 65 ledger rows reimplemented in Population.cpp from the
// arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (read from the
// binary/DWARF) unless marked INFERENSI / BELUM TERBUKTI.
//
// Static-only class: no instance layout. sizeof is 1 by the
// usual empty-class rule (INFERENSI; no DWARF size was read).

class CPed;
class CVehicle;
class CObject;
class CDummy;
class CDummyObject;
class C2dEffect; // already fwd-declared via Entity.h; harmless
enum ePedType : int32;
enum eLevelName : int32;
enum ePedRace : int32;

class CPopulation {
public:
    // ---- statics (addresses TERAMATI via llvm-nm -S) ----
    static float PedDensityMultiplier;        // 0x88C45C, init 1.0
    static int32 m_AllRandomPedsThisType;     // 0x88C460, init -1
    static int32 MaxNumberOfPedsInUse;        // 0x88C464, init 25
    static int32 NumberOfPedsInUseInterior;    // 0x88C468, init 40
    static int32 m_TranslationArray[33][3];   // 0x88C46C
    static int32 ms_nNumCivMale;              // 0xC90A60
    static int32 ms_nNumCivFemale;            // 0xC90A64
    static int32 ms_nNumCop;                  // 0xC90A68
    static int32 ms_nNumEmergency;            // 0xC90A6C
    static int32 ms_nNumGang[10];             // 0xC90A70
    static int32 ms_nNumDealers;              // 0xC90A98
    static int32 ms_nTotalCarPassengerPeds;   // 0xC90A9C
    static int32 ms_nTotalCivPeds;            // 0xC90AA0
    static int32 ms_nTotalGangPeds;           // 0xC90AA4
    static int32 ms_nTotalPeds;               // 0xC90AA8
    static int32 ms_nTotalMissionPeds;        // 0xC90AAC
    static uint8 m_CountDownToPedsAtStart;    // 0xC90AB0
    static uint8 m_bIsHospital;               // 0xC90AB1
    static uint8 m_bDontCreateRandomGangMembers; // 0xC90AB2
    static uint8 m_bOnlyCreateRandomGangMembers; // 0xC90AB3
    static uint8 m_bDontCreateRandomCops;     // 0xC90AB4
    static uint8 m_bMoreCarsAndFewerPeds;     // 0xC90AB5
    static CVector RegenerationPoint_a;       // 0xC90AB8
    static CVector RegenerationPoint_b;       // 0xC90AC4
    static CVector RegenerationFront;         // 0xC90AD0
    static uint8 bZoneChangeHasHappened;      // 0xC90ADC
    static uint8 bInPoliceStation;            // 0xC90ADD
    static int32 NumMiamiViceCops;            // 0xC90AE0
    static int32 CurrentWorldZone;            // 0xC90AE4
    static uint16 m_PedGroups[57][21];        // 0xC90AE8
    static uint16 m_CarGroups[34][23];        // 0xC91442
    static int16 m_nNumPedsInGroup[57];       // 0xC91A5E
    static int16 m_nNumCarsInGroup[34];       // 0xC91AD0
    static CLoadedCarGroup m_LoadedGangCars[11]; // 0xC91B14 (11, not 10)
    static CLoadedCarGroup m_AppropriateLoadedCars;   // 0xC91D0E
    static CLoadedCarGroup m_InAppropriateLoadedCars; // 0xC91D3C
    static CLoadedCarGroup m_LoadedBoats;     // 0xC91D6A

    // ---- 65 ledger functions ----
    static ePedRace FindPedRaceFromName(char* name);              // 0x5566E0
    static void LoadPedGroups();                                  // 0x561674
    static void LoadCarGroups();                                  // 0x56191C
    static void Initialise();                                     // 0x5CB4A4
    static void Shutdown();                                       // 0x5CB5DC (empty)
    static void Update(bool generatePeds);                        // 0x5CB5E0
    static void ManagePopulation();                               // 0x5CB840
    static void RemovePedsIfThePoolGetsFull();                    // 0x5CBAD4
    static void MoveCarsAndPedsOutOfAbandonedZones();             // 0x5CBD00 (empty)
    static void GeneratePedsAtStartOfGame();                      // 0x5CBD04
    static bool AddToPopulation(float a, float b, float c, float d); // 0x5CBE9C
    static float PedCreationDistMultiplier();                     // 0x5CCF84
    static int32 GeneratePedsAtAttractors(CVector pos, float a, float b,
                                          float c, float d, int32 decision,
                                          int32 num);             // 0x5CD028
    static float FindDummyDistForModel(int32 model);              // 0x5CD354
    static void ManageObject(CObject* object, const CVector& pos); // 0x5CD398
    static void ConvertToDummyObject(CObject* object);            // 0x5CD64C
    static void ManageDummy(CDummy* dummy, const CVector& pos);   // 0x5CD784
    static void ConvertToRealObject(CDummyObject* dummy);         // 0x5CD844
    static void ManagePed(CPed* ped, const CVector& pos);         // 0x5CD970
    static void RemovePed(CPed* ped);                             // 0x5CDC64
    static void ManageAllPopulation();                            // 0x5CDCA0
    static int32 FindNumberOfPedsWeCanPlaceOnBenches();           // 0x5CDED4
    static float FindPedMultiplierMotorway();                     // 0x5CDF94
    static float FindPedDensityMultiplierCullZone();              // 0x5CDF9C
    static void RemoveAllRandomPeds();                            // 0x5CDFC4
    static void ConvertAllObjectsToDummyObjects();                // 0x5CE068
    static bool TestSafeForRealObject(CDummyObject* dummy);       // 0x5CE0F8
    static bool TestRoomForDummyObject(CObject* object);          // 0x5CE384
    static int32 ChoosePolicePedOccupation();                     // 0x5CE408
    static void ChooseCivilianCoupleOccupations(int32& husband,
                                                int32& wife);     // 0x5CE410
    static void PlaceGangMembers(ePedType type, int32 num,
                                 const CVector& pos);             // 0x5CE534
    static void PlaceCouple(ePedType type1, int32 model1,
                            ePedType type2, int32 model2,
                            CVector pos);                         // 0x5CE570
    static bool IsSkateable(const CVector& pos);                  // 0x5CE98C
    static bool IsSunbather(int32 model);                         // 0x5CEA28
    static float FindDistanceToNearestPedOfType(ePedType type,
                                                CVector pos);     // 0x5CEA54
    static CPed* AddPed(ePedType type, uint32 model,
                        const CVector& pos, bool makeWander);     // 0x5CEB40
    static CPed* AddDeadPedInFrontOfCar(const CVector& pos,
                                        CVehicle* vehicle);       // 0x5CF0C0
    static bool ArePedStatsCompatible(int32 a, int32 b);          // 0x5CF34C
    static bool PedMICanBeCreatedAtAttractor(int32 model);        // 0x5CF4BC
    static bool PedMICanBeCreatedAtThisAttractor(int32 model,
                                                 char* scriptName); // 0x5CF4DC
    static bool PedMICanBeCreatedInInterior(int32 model);         // 0x5CF688
    static int32 ChooseCivilianOccupation(bool mustBeMale, bool mustBeFemale,
                                          int32 animGroup, int32 excludeModel,
                                          int32 compatibleStat, bool onlyOnFoot,
                                          bool doTestForUsedOccupations,
                                          bool isAtAttractor,
                                          char* attractorScriptName); // 0x5CF6A8
    static bool IsMale(int32 model);                              // 0x5CF8E0
    static bool IsFemale(int32 model);                            // 0x5CF8FC
    static int32 ChooseCivilianOccupationForVehicle(bool mustBeMale,
                                                    CVehicle* vehicle); // 0x5CF918
    static bool IsSecurityGuard(ePedType type);                   // 0x5CFB0C
    static void CreateWaitingCoppers(CVector pos, float heading); // 0x5CFB14
    static int32 ChooseGangOccupation(int32 gang);                // 0x5D0088
    // arg names INFERENSI from PC; behaviour TERAMATI.
    static CPed* AddPedInCar(CVehicle* vehicle, bool pedAsDriver,
                             int32 carRating, int32 seatNumber,
                             bool mustBeMale, bool isCriminal);   // 0x5D008C
    static int32 FindSpecificDriverModelForCar_ToUse(int32 model); // 0x5D0564
    static void UpdatePedCount(CPed* ped, uint8 remove);          // 0x5D0600
    // Mobile body is a bare ret; x0 (ped) passes through, so the
    // PC return type CPed* is kept (INFERENSI).
    static CPed* AddExistingPedInCar(CPed* ped, CVehicle* vehicle); // 0x5D0744
    static void DealWithZoneChange(eLevelName from, eLevelName to,
                                   bool flag);                    // 0x5D0748 (empty)
    static bool CanSolicitPlayerOnFoot(int32 model);              // 0x5D074C
    static bool CanSolicitPlayerInCar(int32 model);               // 0x5D0754
    static bool CanJeerAtStripper(int32 model);                   // 0x5D0770
    static void PlaceMallPedsAsStationaryGroup(const CVector& pos,
                                               int32 unused);     // 0x5D078C
    static void LoadSpecificDriverModelsForCar(int32 model);      // 0x5D0930
    static void RemoveSpecificDriverModelsForCar(int32 model);    // 0x5D09AC
    static void PopulateInterior(int32 num, CVector pos);         // 0x5D0A70
    static bool IsCorrectTimeOfDayForEffect(const C2dEffect* effect); // 0x5D0D10
    static bool AddPedAtAttractor(int32 model, C2dEffect* effect,
                                  CVector pos, CEntity* entity,
                                  int32 decision);                // 0x5D0D4C
    static int32 PickGangCar(int32 gang);                         // 0x5D0F50
    static int32 PickRiotRoadBlockCar();                          // 0x5D11E8
    static float FindCarMultiplierMotorway();                     // 0x5D134C
};

VALIDATE_SIZE(CPopulation, 1);
