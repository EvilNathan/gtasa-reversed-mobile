// CPopulation -- reversed from arm64 disassembly of the locked
// libGTASA.so (SHA-256 12527bfd...), 65 ledger symbols.
// Status: reversed, NOT verified on device (no cloudphone used).
// TERAMATI = read from binary; INFERENSI / BELUM TERBUKTI marked.
// Other classes are accessed by raw offset (layout TERAMATI);
// only their mangled-name declarations are repeated locally.
#include "Population.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

// ---------- local external declarations (mangled names exact) ----------
enum eWeaponType : int32;
enum AssocGroupId : int32;
enum AnimationId : int32;
enum eCopType : int32;
enum eBeachToy : int32;
struct RpClump;
class CColModel;
class CStoredCollPoly;
class CPedGenerator;
class CTask;
class CEvent;

class CPed {
public:
    virtual ~CPed();
    char _pad[0x988 - 8];
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
    bool CanBeDeleted();
    bool IsPlayer() const;
    void GiveWeapon(eWeaponType weapon, uint32 ammo, bool flag);
    void GiveDelayedWeapon(eWeaponType weapon, uint32 ammo);
    void SetCurrentWeapon(eWeaponType weapon);
    void SetCurrentWeapon(int32 weapon);
    void SetCharCreatedBy(uint8 createdBy);
    float GetWalkAnimSpeed();
};
class CCivilianPed : public CPed {
public:
    CCivilianPed(ePedType type, uint32 model);
};
class CCopPed : public CPed {
public:
    char _pad2[0x40]; // alloc 0x9C8 TERAMATI
    CCopPed(eCopType type);
};
class CEmergencyPed : public CPed {
public:
    CEmergencyPed(uint32 type, uint32 model);
};

class CVehicle {
public:
    virtual ~CVehicle();
    char _pad[0xBC8 - 8];
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
    bool UsesSiren() const;
};
class CAutomobile : public CVehicle {
public:
    CAutomobile(int32 model, uint8 a, uint8 b);
    void PlaceOnRoadProperly();
};

class CObject {
public:
    virtual ~CObject();
    char _pad[0x1F8 - 8];
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
    CObject(int32 model, bool flag);
    bool CanBeDeleted();
    void SetRelatedDummy(CDummyObject* dummy);
};
class CDummy {
public:
    virtual ~CDummy();
    char _pad[0x60 - 8];
};
class CDummyObject : public CDummy {
public:
    CObject* CreateObject();
    void UpdateFromObject(CObject* object);
};

class CTask {
public:
    virtual ~CTask();
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
};
class CTaskComplexWander : public CTask {
public:
    char _pad[0x44 - 8];
    static float ms_fTargetRadius;
    CTaskComplexWander(int32 type, uint8 dir, bool flag, float radius);
    static CTask* GetWanderTaskByPedType(const CPed& ped);
};
class CTaskComplexWanderCriminal : public CTaskComplexWander {};
class CTaskComplexWanderCop : public CTaskComplexWander {};
class CTaskSimpleStandStill : public CTask {
public:
    char _pad[0x28 - 8];
    CTaskSimpleStandStill(int32 time, bool a, bool b, float c);
};
class CTaskComplexBeInCouple : public CTask {
public:
    char _pad[0x48 - 8];
    CTaskComplexBeInCouple(CPed* partner, uint8 a, uint8 b, uint8 c, float d);
};
class CTaskComplexSunbathe : public CTask {
public:
    char _pad[0x58 - 8];
    CTaskComplexSunbathe(CObject* toy, bool flag);
    static bool CanSunbathe();
};
class CTaskComplexDie : public CTask {
public:
    char _pad[0x38 - 8];
    CTaskComplexDie(eWeaponType weapon, AssocGroupId group, AnimationId anim,
                    float a, float b, bool c, bool d, int32 e, bool f);
};
class CTaskComplexKillPedOnFoot : public CTask {
public:
    char _pad[0x50 - 8];
    CTaskComplexKillPedOnFoot(CPed* target, int32 a, uint32 b, uint32 c,
                              uint32 d, int32 e);
};
class CTaskSimpleHoldEntity : public CTask {
public:
    char _pad[0x50 - 8];
    CTaskSimpleHoldEntity(CEntity* entity, const CVector* offset, uint8 a,
                          uint8 b, AnimationId anim, AssocGroupId group,
                          bool flag);
};
class CTaskComplexFollowLeaderInFormation {
public:
    static CVector ms_offsets[];
};

class CTaskManager {
public:
    void SetTask(CTask* task, int32 slot, bool flag);
    void SetTaskSecondary(CTask* task, int32 slot);
};
class CPedIntelligence {
public:
    void Process();
    void ProcessEventHandler();
    void SetPedDecisionMakerType(int32 type);
    CTask* GetTaskHold(bool flag) const;
};
class CEvent {
public:
    virtual ~CEvent();
    char _pad[0x20 - 8];
};
class CEventGroup {
public:
    void Add(CEvent& event, bool flag);
};
class CEventSexyPed : public CEvent {
public:
    CEventSexyPed(CPed* ped);
    ~CEventSexyPed() override;
};
class CEventAttractor : public CEvent {
public:
    CEventAttractor(C2dEffect* effect, CEntity* entity, uint8 flag);
    ~CEventAttractor() override;
};
class CEventAcquaintancePed : public CEvent {
public:
    CEventAcquaintancePed(CPed* ped);
    ~CEventAcquaintancePed();
};
class CEventAcquaintancePedHate : public CEventAcquaintancePed {};
class CEventScriptCommand : public CEvent {
public:
    CEventScriptCommand(int32 type, CTask* task, bool flag);
    ~CEventScriptCommand() override;
};

struct CColPoint {
    CVector m_pos;        // 0x00
    float _pad0;          // 0x0C
    CVector m_normal;     // 0x10
    float _pad1;          // 0x1C
    uint8 m_dataA;        // 0x20
    uint8 _pad2[2];
    uint8 m_dataB;        // 0x23
    uint8 _pad3[4];
    float m_depth;        // 0x28
};
VALIDATE_SIZE(CColPoint, 0x2C);

struct CNodeAddress {
    uint32 m_value;
    CNodeAddress() : m_value(0xFFFF) {}
};
VALIDATE_SIZE(CNodeAddress, 4);

class CCamera {
public:
    // Padded to the canonical size (Core/Camera.h VALIDATE_SIZE
    // 0xDB0, TERAMATI); extern-only here, defined in
    // Camera.cpp (batch18 stub consistency).
    char m_pad0[0xDB0];
    bool IsSphereVisible(const CVector& pos, float radius);
};
VALIDATE_SIZE(CCamera, 0xDB0);
class CPathFind {
public:
    bool GeneratePedCreationCoors(float x, float y, float a, float b,
                                  float c, float d, CVector* pos,
                                  CNodeAddress* node1, CNodeAddress* node2,
                                  float* orientation, bool wanted,
                                  CMatrix* matrix);
    bool GeneratePedCreationCoors_Interior(float x, float y, CVector* pos,
                                           CNodeAddress* node1,
                                           CNodeAddress* node2,
                                           float* orientation);
    CNodeAddress FindNthNodeClosestToCoors(CVector pos, uint8 type,
                                           float radius, bool a, bool b,
                                           int32 num, bool c, bool d,
                                           CNodeAddress* nodes);
    void TakeWidthIntoAccountForCoors(CNodeAddress node1, CNodeAddress node2,
                                      uint16 randValue, float* x, float* y);
};
class SurfaceInfos_c {
public:
    bool IsSkateable(uint32 surface);
    bool IsBeach(uint32 surface);
};

extern char TheCamera[];
extern char ThePaths[];
extern char g_surfaceInfos[];
extern uint16 MI_SAMSITE, MI_SAMSITE2, MI_BUOY, MI_TELLY, MI_BEACHBALL;
extern uint16 MI_BEACHTOWEL01, MI_BEACHTOWEL04, MI_ROADWORKBARRIER1;
extern uint16 MI_ROADBLOCKFUCKEDCAR1, MI_ROADBLOCKFUCKEDCAR2;

CVector CrossProduct(const CVector& a, const CVector& b);
CVector operator*(const CMatrix& matrix, const CVector& vec);
CPed* FindPlayerPed(int32 player);
CVehicle* FindPlayerVehicle(int32 player, bool flag);
CVector FindPlayerCentreOfWorld(int32 player);
CVector FindPlayerCoors(int32 player);
void* FindPlayerWanted(int32 player); // CWanted* in original

class CPedAttractorManager {
public:
    bool HasQueueTailArrivedAtSlot(const C2dEffect* effect,
                                   const CEntity* entity);
};
CPedAttractorManager* GetPedAttractorManager();
class CPedAttractorPedPlacer {
public:
    static void PlacePedAtEffect(const C2dEffect& effect, CEntity* entity,
                                 CPed* ped, float dist);
};
class CPedGroupPlacer {
public:
    static int32 ms_minGangSize;
    static int32 ms_maxGangSize;
    void PlaceGroup(ePedType type, int32 num, const CVector& pos,
                    int32 mode) const;
};
class CPedPlacement {
public:
    static bool IsPositionClearForPed(const CVector& pos, float radius,
                                      int32 maxEntities, CEntity** entities,
                                      uint8 a, uint8 b, uint8 c);
};

class CPools {
public:
    static void* ms_pPedPool;
    static void* ms_pObjectPool;
    static void* ms_pDummyPool;
};
class CWorld {
public:
    static char Players[]; // stride 0x1D8 TERAMATI
    static int32 PlayerInFocus;
    static char ms_aRepeatSectors[]; // sector stride 0x18 TERAMATI
    static uint16 ms_nCurrentScanCode;
    static void Add(CEntity* entity);
    static void Remove(CEntity* entity);
    static float FindGroundZFor3DCoord(float x, float y, float z, bool* hit,
                                       CEntity** entity);
    static bool ProcessVerticalLine(const CVector& pos, float z,
                                    CColPoint& colPoint, CEntity*& entity,
                                    bool a, bool b, bool c, bool d, bool e,
                                    bool f, CStoredCollPoly* poly);
    static void FindObjectsInRange(const CVector& pos, float radius, bool a,
                                   int16* num, int16 maxNum,
                                   CEntity** entities, bool b, bool c,
                                   bool d, bool e, bool f);
    static void FindObjectsKindaColliding(const CVector& pos, float radius,
                                          bool a, int16* num, int16 maxNum,
                                          CEntity** entities, bool b, bool c,
                                          bool d, bool e, bool f);
    static bool GetIsLineOfSightClear(const CVector& a, const CVector& b,
                                      bool c, bool d, bool e, bool f, bool g,
                                      bool h, bool i);
};
class CTimer {
public:
    static uint32 m_FrameCounter;
    static uint32 m_snTimeInMilliseconds;
};
class CGame {
public:
    static uint32 currArea;
};
class CWeather {
public:
    static float Rain;
    static int16 WeatherRegion;
};
class CClock {
public:
    static uint8 ms_nGameClockHours;
};
class CCheat {
public:
    static uint8 m_aCheatsActive[];
};
class CCutsceneMgr {
public:
    static uint8 ms_cutsceneProcessing;
};
class CCullZones {
public:
    static bool FewerPeds();
};
class CDarkel {
public:
    static bool FrenzyOnGoing();
};
class CGangWars {
public:
    static bool DontCreateCivilians();
    static bool GangWarFightingGoingOn();
};
class CGameLogic {
public:
    static bool LaRiotsActiveHere();
};
class CColStore {
public:
    static void LoadCollision(CVector pos, bool flag);
};
class CAnimManager {
public:
    static int32 ms_numAnimAssocDefinitions;
    static const char* GetAnimGroupName(AssocGroupId group);
};
class MobileSettings {
public:
    static char settings[]; // int at +0x10 TERAMATI
};
class CCarCtrl {
public:
    static int32 NumLawEnforcerCars, NumRandomCars, NumMissionCars;
    static int32 NumParkedCars, NumAmbulancesOnDuty, NumFireTrucksOnDuty;
    static int32 MaxNumberOfCarsInUse;
    static float CarDensityMultiplier;
    static void JoinCarWithRoadSystem(CVehicle* vehicle);
};
class CPopCycle {
public:
    static float m_NumDealers_Peds, m_NumGangs_Peds;
    static float m_NumCops_Peds, m_NumOther_Peds;
    static bool FindNewPedType(ePedType* type, int32* model, bool a, bool b);
    static bool PedIsAcceptableInCurrentZone(int32 model);
};
class CGangs {
public:
    static char Gang[]; // stride 16, weapons at +4/+8/+0xC TERAMATI
    static int32 ChooseGangPedModel(int16 gang);
};
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[];
    static void* GetModelInfo(const char* name, int32* index);
};
class CFileMgr {
public:
    static void ChangeDir(const char* dir);
    static unsigned long long OpenFile(const char* name, const char* mode);
    static bool ReadLine(unsigned long long file, char* buf, int32 size);
    static void CloseFile(unsigned long long file);
};
class CVisibilityPlugins {
public:
    static int32 GetClumpAlpha(RpClump* clump);
    static void SetClumpAlpha(RpClump* clump, int32 alpha);
};
class CWaterLevel {
public:
    static CObject* CreateBeachToy(const CVector& pos, eBeachToy toy);
};
class CWeaponInfo {
public:
    static void* GetWeaponInfo(eWeaponType weapon, int8 skill);
};
class CCollision {
public:
    static int32 ProcessColModels(const CMatrix& mat1, CColModel& col1,
                                  const CMatrix& mat2, CColModel& col2,
                                  CColPoint* points, CColPoint* points2,
                                  float* dist, bool flag);
};
class CCarEnterExit {
public:
    static int32 ComputeTargetDoorToEnterAsPassenger(const CVehicle& vehicle,
                                                     int32 seat);
    static void SetPedInCarDirect(CPed* ped, CVehicle* vehicle, int32 door,
                                  bool asDriver);
};
class CScriptsForBrains {
public:
    void CheckIfNewEntityNeedsScript(CEntity* entity, int8 flag,
                                     CPedGenerator* generator);
};
class CTheScripts {
public:
    static CScriptsForBrains ScriptsForBrains;
};
class CPhysical {
public:
    void AddToMovingList();
};

// ---------- raw-offset helpers ----------
template <typename T>
static T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(reinterpret_cast<char*>(
        const_cast<void*>(base)) + offset);
}
static CVector PosOf(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    if (matrix)
        return At<CVector>(matrix, 0x30);
    return At<CVector>(entity, 0x08);
}
static void SetPosOf(void* entity, const CVector& pos) {
    void* matrix = At<void*>(entity, 0x18);
    if (matrix)
        At<CVector>(matrix, 0x30) = pos;
    else
        At<CVector>(entity, 0x08) = pos;
}
static float Dist(const CVector& a, const CVector& b) {
    float dx = a.x - b.x, dy = a.y - b.y, dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}
static float Dist2D(const CVector& a, const CVector& b) {
    float dx = a.x - b.x, dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}
// Pool: items +0, flags +8 (int8, negative = free), size +0x10.
struct Pool {
    char* items;
    int8* flags;
    int32 size;
    Pool(void* p)
        : items(At<char*>(p, 0)), flags(At<int8*>(p, 8)),
          size(At<int32>(p, 0x10)) {}
    void* AtIndex(int32 i, std::size_t stride) const {
        return items + static_cast<std::size_t>(i) * stride;
    }
    bool Used(int32 i) const { return flags[i] >= 0; }
};
static void* ModelInfo(int32 model) {
    return CModelInfo::ms_modelInfoPtrs[model];
}
static int32 DefaultPedType(int32 model) {
    return At<int32>(ModelInfo(model), 0x54);
}
static int32 PedStatType(int32 model) {
    return At<int32>(ModelInfo(model), 0x58);
}
static bool ModelLoaded(int32 model) {
    return At<uint8>(&CStreaming::ms_aInfoForModel[model], 0x10) == 1;
}
static void DeleteEntity(void* entity) { // vtable slot 1 (D0)
    void** vtable = At<void**>(entity, 0);
    reinterpret_cast<void (*)(void*)>(vtable[1])(entity);
}
static CTaskManager* TaskMgr(CPed* ped) {
    return reinterpret_cast<CTaskManager*>(At<char*>(ped, 0x538) + 8);
}
static CEventGroup* EventGrp(CPed* ped) {
    return reinterpret_cast<CEventGroup*>(At<char*>(ped, 0x538) + 0xC8);
}
static CPedIntelligence* Intel(CPed* ped) {
    return reinterpret_cast<CPedIntelligence*>(At<void*>(ped, 0x538));
}
static bool Cheat(int32 index) { return CCheat::m_aCheatsActive[index] != 0; }
static float Rand01() { // rand() / 2^31 TERAMATI
    return static_cast<float>(std::rand()) * 4.656612873077393e-10f;
}
static float RandFrac16() { // (rand() & 0xFFFF) / 65536 TERAMATI
    return static_cast<float>(std::rand() & 0xFFFF) / 65536.0f;
}
static int32 RandPercent() {
    return static_cast<int32>(RandFrac16() * 100.0f);
}
// C2 ctor symbols in original (compiler would reference C1).
extern "C" void WanderC2(void*, int32, uint8, bool, float)
    __asm__("_ZN18CTaskComplexWanderC2Eihbf");
extern "C" void AcquaintanceC2(void*, CPed*)
    __asm__("_ZN21CEventAcquaintancePedC2EP4CPed");
extern "C" void AcquaintanceD2(void*)
    __asm__("_ZN21CEventAcquaintancePedD2Ev");
static CTaskComplexWander* MakeWander(int32 type, uint8 dir, bool flag,
                                      float radius) {
    void* mem = CTask::operator new(sizeof(CTaskComplexWander));
    WanderC2(mem, type, dir, flag, radius);
    return static_cast<CTaskComplexWander*>(mem);
}
static CCamera* Camera() { return reinterpret_cast<CCamera*>(TheCamera); }
static CPathFind* Paths() { return reinterpret_cast<CPathFind*>(ThePaths); }
static SurfaceInfos_c* Surfaces() {
    return reinterpret_cast<SurfaceInfos_c*>(g_surfaceInfos);
}

// ---------- statics ----------
float CPopulation::PedDensityMultiplier = 1.0f;
int32 CPopulation::m_AllRandomPedsThisType = -1;
int32 CPopulation::MaxNumberOfPedsInUse = 25;
int32 CPopulation::NumberOfPedsInUseInterior = 40;
int32 CPopulation::m_TranslationArray[33][3] = {
    {0,1,2},{3,4,5},{6,7,8},{9,9,9},{10,10,10},{11,12,13},{14,15,16},
    {17,18,19},{20,21,22},{23,24,25},{26,27,28},{29,29,29},{30,31,32},
    {33,34,35},{36,37,38},{39,39,39},{40,40,40},{41,41,41},{42,42,42},
    {43,43,43},{44,44,44},{45,45,45},{46,46,46},{47,47,47},{48,48,48},
    {49,49,49},{50,50,50},{51,51,51},{52,52,52},{53,53,53},{54,54,54},
    {55,55,55},{56,56,56}};
int32 CPopulation::ms_nNumCivMale, CPopulation::ms_nNumCivFemale;
int32 CPopulation::ms_nNumCop, CPopulation::ms_nNumEmergency;
int32 CPopulation::ms_nNumGang[10];
int32 CPopulation::ms_nNumDealers, CPopulation::ms_nTotalCarPassengerPeds;
int32 CPopulation::ms_nTotalCivPeds, CPopulation::ms_nTotalGangPeds;
int32 CPopulation::ms_nTotalPeds, CPopulation::ms_nTotalMissionPeds;
uint8 CPopulation::m_CountDownToPedsAtStart, CPopulation::m_bIsHospital;
uint8 CPopulation::m_bDontCreateRandomGangMembers;
uint8 CPopulation::m_bOnlyCreateRandomGangMembers;
uint8 CPopulation::m_bDontCreateRandomCops;
uint8 CPopulation::m_bMoreCarsAndFewerPeds;
CVector CPopulation::RegenerationPoint_a, CPopulation::RegenerationPoint_b;
CVector CPopulation::RegenerationFront;
uint8 CPopulation::bZoneChangeHasHappened, CPopulation::bInPoliceStation;
int32 CPopulation::NumMiamiViceCops, CPopulation::CurrentWorldZone;
uint16 CPopulation::m_PedGroups[57][21];
uint16 CPopulation::m_CarGroups[34][23];
int16 CPopulation::m_nNumPedsInGroup[57];
int16 CPopulation::m_nNumCarsInGroup[34];
CLoadedCarGroup CPopulation::m_LoadedGangCars[11];
CLoadedCarGroup CPopulation::m_AppropriateLoadedCars;
CLoadedCarGroup CPopulation::m_InAppropriateLoadedCars;
CLoadedCarGroup CPopulation::m_LoadedBoats;

// ---------- small / trivial ----------
void CPopulation::Shutdown() {}                        // 0x5CB5DC
void CPopulation::MoveCarsAndPedsOutOfAbandonedZones() {} // 0x5CBD00
CPed* CPopulation::AddExistingPedInCar(CPed* ped, CVehicle*) { // 0x5D0744
    return ped; // bare ret in original; x0 passes through
}
void CPopulation::DealWithZoneChange(eLevelName, eLevelName, bool) {} // 0x5D0748
float CPopulation::FindPedMultiplierMotorway() { return 1.0f; } // 0x5CDF94
int32 CPopulation::ChoosePolicePedOccupation() { return 0; }    // 0x5CE408
bool CPopulation::IsSecurityGuard(ePedType) { return false; }   // 0x5CFB0C
bool CPopulation::CanSolicitPlayerOnFoot(int32) { return false; } // 0x5D074C
bool CPopulation::CanSolicitPlayerInCar(int32 model) {          // 0x5D0754
    return DefaultPedType(model) == 22;
}
bool CPopulation::CanJeerAtStripper(int32 model) {              // 0x5D0770
    return DefaultPedType(model) == 4;
}
int32 CPopulation::ChooseGangOccupation(int32 gang) {           // 0x5D0088
    return CGangs::ChooseGangPedModel(static_cast<int16>(gang));
}
float CPopulation::FindPedDensityMultiplierCullZone() {         // 0x5CDF9C
    return CCullZones::FewerPeds() ? 0.6f : 1.0f;
}
float CPopulation::FindCarMultiplierMotorway() {                // 0x5D134C
    return m_bMoreCarsAndFewerPeds ? 1.7f : 1.0f;
}
int32 CPopulation::PickGangCar(int32 gang) {                    // 0x5D0F50
    return m_LoadedGangCars[gang].PickRandomCar(false, false);
}
float CPopulation::FindDummyDistForModel(int32 model) {         // 0x5CD354
    return (model == MI_SAMSITE || model == MI_SAMSITE2) ? 750.0f : 80.0f;
}
bool CPopulation::IsSunbather(int32 model) {                    // 0x5CEA28
    int32 stat = PedStatType(model);
    return stat == 38 || stat == 39;
}
bool CPopulation::IsMale(int32 model) {                         // 0x5CF8E0
    return DefaultPedType(model) == 4;
}
bool CPopulation::IsFemale(int32 model) {                       // 0x5CF8FC
    return DefaultPedType(model) == 5;
}
bool CPopulation::PedMICanBeCreatedAtAttractor(int32 model) {   // 0x5CF4BC
    int32 type = DefaultPedType(model);
    return type < 17 || type > 22;
}
bool CPopulation::PedMICanBeCreatedInInterior(int32 model) {    // 0x5CF688
    int32 type = DefaultPedType(model);
    return type < 6 || type > 22;
}
void CPopulation::PlaceGangMembers(ePedType type, int32 num,    // 0x5CE534
                                   const CVector& pos) {
    CPedGroupPlacer placer;
    placer.PlaceGroup(type, num, pos, 5);
}
void CPopulation::RemovePed(CPed* ped) {                        // 0x5CDC64
    CWorld::Remove(reinterpret_cast<CEntity*>(ped));
    if (ped) // null check after Remove: quirk TERAMATI
        DeleteEntity(ped);
}
bool CPopulation::IsSkateable(const CVector& pos) {             // 0x5CE98C
    CColPoint colPoint;
    CEntity* hit = nullptr;
    CVector from(pos.x, pos.y, pos.z + 2.0f);
    if (!CWorld::ProcessVerticalLine(from, pos.z - 2.0f, colPoint, hit,
                                     true, false, false, false, false,
                                     false, nullptr))
        return false;
    return Surfaces()->IsSkateable(colPoint.m_dataB);
}
bool CPopulation::IsCorrectTimeOfDayForEffect(                  // 0x5D0D10
    const C2dEffect* effect) {
    uint8 type = At<uint8>(effect, 0x34);
    if (type <= 8 && ((0x107 >> type) & 1)) {
        uint32 hour = CClock::ms_nGameClockHours;
        return (hour - 9) <= 10; // unsigned, quirk TERAMATI
    }
    return true;
}
ePedRace CPopulation::FindPedRaceFromName(char* name) {         // 0x5566E0
    // Manual toupper of first two chars; a 1-char name reads
    // name[1] (no '\0' case like PC): quirk TERAMATI.
    for (int32 i = 0; i < 2; i++) {
        char c = name[i];
        if (c >= 'a' && c <= 'z')
            c = static_cast<char>(c - 'a' + 'A');
        switch (c) {
        case 'B': return static_cast<ePedRace>(1);
        case 'W': return static_cast<ePedRace>(2);
        case 'I': case 'O': return static_cast<ePedRace>(3);
        case 'H': return static_cast<ePedRace>(4);
        default: break;
        }
        if (i == 0 && c >= 'B' && c <= 'W')
            break; // in B..W but unmatched: no second-char check
    }
    return static_cast<ePedRace>(0);
}
float CPopulation::PedCreationDistMultiplier() {                // 0x5CCF84
    if (!FindPlayerVehicle(-1, false))
        return 1.0f;
    // Five separate calls in the original (no CSE): TERAMATI.
    float vx = At<float>(FindPlayerVehicle(-1, false), 0x68);
    float vy = At<float>(FindPlayerVehicle(-1, false), 0x6C);
    (void)FindPlayerVehicle(-1, false);
    (void)FindPlayerVehicle(-1, false);
    float speed = std::sqrt(vx * vx + vy * vy);
    float result = speed - 0.1f + 1.0f;
    if (result < 1.0f) result = 1.0f;
    if (result > 1.5f) result = 1.5f;
    return result;
}

// ---------- group loading ----------
// Shared shape, but ped/car differ in the empty-group rule
// (TERAMATI), so both bodies are written out like the original.
void CPopulation::LoadPedGroups() {                             // 0x561674
    CFileMgr::ChangeDir("\\DATA\\");
    unsigned long long file = CFileMgr::OpenFile("PEDGRP.DAT", "r");
    CFileMgr::ChangeDir("\\");
    char line[1024];
    int32 group = 0;
    while (CFileMgr::ReadLine(file, line, 1024)) {
        for (char* p = line; ; p++) { // unbounded scan: quirk
            if (*p == '\r' || *p == ',') *p = ' ';
            else if (*p == '\n') { *p = '\0'; break; }
        }
        int32 num = 0;
        bool tried = false;
        const char* p = line;
        while (num < 21) {
            while (*p && static_cast<uint8>(*p) <= 0x20) p++;
            if (!*p || *p == '#') break;
            const char* begin = p;
            while (static_cast<uint8>(*p) > 0x20) p++;
            char name[256];
            std::size_t len = static_cast<std::size_t>(p - begin);
            std::strncpy(name, begin, len);
            name[len] = '\0';
            tried = true;
            int32 index = -1;
            if (CModelInfo::GetModelInfo(name, &index))
                m_PedGroups[group][num++] = static_cast<uint16>(index);
        }
        if (!tried)
            continue;
        for (int32 i = num; i < 21; i++)
            m_PedGroups[group][i] = 2000;
        m_nNumPedsInGroup[group] = static_cast<int16>(num);
        group++; // no bound on group count: quirk TERAMATI
    }
    CFileMgr::CloseFile(file);
}
void CPopulation::LoadCarGroups() {                             // 0x56191C
    CFileMgr::ChangeDir("\\DATA\\");
    unsigned long long file = CFileMgr::OpenFile("CARGRP.DAT", "r");
    CFileMgr::ChangeDir("\\");
    char line[1024];
    int32 group = 0;
    while (CFileMgr::ReadLine(file, line, 1024)) {
        for (char* p = line; ; p++) {
            if (*p == '\r' || *p == ',') *p = ' ';
            else if (*p == '\n') { *p = '\0'; break; }
        }
        int32 num = 0;
        const char* p = line;
        while (num < 23) {
            while (*p && static_cast<uint8>(*p) <= 0x20) p++;
            if (!*p || *p == '#') break;
            const char* begin = p;
            while (static_cast<uint8>(*p) > 0x20) p++;
            char name[256];
            std::size_t len = static_cast<std::size_t>(p - begin);
            std::strncpy(name, begin, len);
            name[len] = '\0';
            int32 index = -1;
            if (CModelInfo::GetModelInfo(name, &index))
                m_CarGroups[group][num++] = static_cast<uint16>(index);
        }
        if (num < 1) // differs from ped version: TERAMATI
            continue;
        for (int32 i = num; i < 23; i++)
            m_CarGroups[group][i] = 2000;
        m_nNumCarsInGroup[group] = static_cast<int16>(num);
        group++;
    }
    CFileMgr::CloseFile(file);
}

void CPopulation::Initialise() {                                // 0x5CB4A4
    m_CountDownToPedsAtStart = 5;
    PedDensityMultiplier = 1.0f;
    m_AllRandomPedsThisType = -1;
    MaxNumberOfPedsInUse = 25;
    NumberOfPedsInUseInterior = 40;
    ms_nNumCivMale = ms_nNumCivFemale = 0;
    ms_nNumCop = ms_nNumEmergency = 0;
    for (int32 i = 0; i < 10; i++)
        ms_nNumGang[i] = 0;
    ms_nTotalCarPassengerPeds = ms_nTotalCivPeds = 0;
    ms_nTotalGangPeds = ms_nTotalPeds = ms_nTotalMissionPeds = 0;
    m_bIsHospital = 0;
    bZoneChangeHasHappened = 0;
    bInPoliceStation = 0;
    m_bDontCreateRandomGangMembers = 0;
    m_bOnlyCreateRandomGangMembers = 0;
    m_bDontCreateRandomCops = 0;
    m_bMoreCarsAndFewerPeds = 0;
    // ms_nNumDealers / NumMiamiViceCops / CurrentWorldZone /
    // Regeneration* are NOT reset: quirk TERAMATI.
    LoadPedGroups();
    LoadCarGroups();
}

static void RecountTotals(bool subtractPassengers) {
    CPopulation::ms_nTotalCivPeds =
        CPopulation::ms_nNumCivMale + CPopulation::ms_nNumCivFemale;
    int32 gang = 0;
    for (int32 i = 0; i < 10; i++)
        gang += CPopulation::ms_nNumGang[i];
    CPopulation::ms_nTotalGangPeds = gang;
    CPopulation::ms_nTotalPeds = CPopulation::ms_nTotalCivPeds + gang +
        CPopulation::ms_nNumCop + CPopulation::ms_nNumEmergency;
    if (subtractPassengers)
        CPopulation::ms_nTotalPeds -= CPopulation::ms_nTotalCarPassengerPeds;
}

void CPopulation::Update(bool generatePeds) {                   // 0x5CB5E0
    static const int32 kZoneForRegion[5] = {0, 0, 1, 2, 0};
    int32 region = CWeather::WeatherRegion;
    if (region >= 0 && region <= 4)
        CurrentWorldZone = kZoneForRegion[region];
    ManagePopulation();
    RemovePedsIfThePoolGetsFull();
    if (m_CountDownToPedsAtStart != 0) {
        if (--m_CountDownToPedsAtStart == 0)
            GeneratePedsAtStartOfGame();
        return;
    }
    RecountTotals(false);
    if (CCutsceneMgr::ms_cutsceneProcessing || !generatePeds)
        return;
    float gdm = At<float>(TheCamera, 0xF8);
    // PedCreationDistMultiplier called per distance: TERAMATI.
    float d0 = gdm * 42.5f * PedCreationDistMultiplier();
    float d1 = gdm * 50.5f * PedCreationDistMultiplier();
    float d2 = PedCreationDistMultiplier() * 25.0f - 10.0f;
    float d3 = PedCreationDistMultiplier() * 25.0f;
    if (AddToPopulation(d0, d1, d2, d3)) {
        float e0 = gdm * 42.5f * PedCreationDistMultiplier();
        float e1 = gdm * 50.5f * PedCreationDistMultiplier();
        float e2 = PedCreationDistMultiplier() * 25.0f - 10.0f;
        float e3 = PedCreationDistMultiplier() * 25.0f;
        GeneratePedsAtAttractors(
            FindPlayerCentreOfWorld(CWorld::PlayerInFocus),
            e0, e1, e2, e3, CGame::currArea != 0 ? 7 : -1, 1);
    }
}

void CPopulation::GeneratePedsAtStartOfGame() {                 // 0x5CBD04
    for (int16 i = 0; i < 100; i++) {
        RecountTotals(true);
        AddToPopulation(10.0f, PedCreationDistMultiplier() * 50.5f,
                        10.0f, PedCreationDistMultiplier() * 50.5f);
    }
    m_bIsHospital = 0;
    GeneratePedsAtAttractors(
        FindPlayerCentreOfWorld(CWorld::PlayerInFocus),
        10.0f, PedCreationDistMultiplier() * 50.5f,
        10.0f, PedCreationDistMultiplier() * 50.5f, -1, 1);
}

// ---------- population management ----------
void CPopulation::ManagePopulation() {                          // 0x5CB840
    int32 batch = static_cast<int32>(CTimer::m_FrameCounter & 31);
    CVector centre = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
    Pool objects(CPools::ms_pObjectPool);
    int32 begin = objects.size * batch / 32;
    int32 end = objects.size * (batch + 1) / 32;
    for (int32 i = begin; i < end; i++)
        if (objects.Used(i))
            ManageObject(static_cast<CObject*>(objects.AtIndex(i, 0x220)),
                         centre);
    Pool dummies(CPools::ms_pDummyPool);
    begin = dummies.size * batch / 32;
    end = dummies.size * (batch + 1) / 32;
    for (int32 i = begin; i < end; i++) {
        if (!dummies.Used(i))
            continue;
        void* dummy = dummies.AtIndex(i, 0x60);
        ManageDummy(static_cast<CDummy*>(dummy), centre);
    }
    Pool peds(CPools::ms_pPedPool);
    for (int32 i = peds.size - 1; i >= 0; i--)
        if (peds.Used(i))
            ManagePed(static_cast<CPed*>(peds.AtIndex(i, 0x9C8)), centre);
}

void CPopulation::RemovePedsIfThePoolGetsFull() {               // 0x5CBAD4
    if ((CTimer::m_FrameCounter & 7) != 5)
        return;
    Pool peds(CPools::ms_pPedPool);
    int32 used = 0;
    for (int32 i = 0; i < peds.size; i++)
        if (peds.Used(i))
            used++;
    if (peds.size - used > 7)
        return;
    CVector camPos = PosOf(TheCamera);
    CPed* best = nullptr;
    float bestDist = 1e7f;
    for (int32 i = peds.size - 1; i >= 0; i--) {
        if (!peds.Used(i))
            continue;
        CPed* ped = static_cast<CPed*>(peds.AtIndex(i, 0x9C8));
        if (!ped->CanBeDeleted()) // mobile-only check: TERAMATI
            continue;
        float dist = Dist(PosOf(ped), camPos);
        if (dist < bestDist) {
            bestDist = dist;
            best = ped;
        }
    }
    if (best) {
        CWorld::Remove(reinterpret_cast<CEntity*>(best));
        DeleteEntity(best);
    }
}

void CPopulation::ManageObject(CObject* object, const CVector& pos) { // 0x5CD398
    if (!object->CanBeDeleted())
        return;
    float dist = Dist(PosOf(object), pos);
    int32 model = At<int16>(object, 0x32);
    if (At<uint8>(object, 0x1A0) == 3) {
        bool remove = false;
        if (model == MI_ROADWORKBARRIER1 ||
            model == MI_ROADBLOCKFUCKEDCAR1 ||
            model == MI_ROADBLOCKFUCKEDCAR2 || model == MI_BEACHBALL) {
            remove = dist > 120.0f;
        } else if (static_cast<uint32>(model - MI_BEACHTOWEL01) <=
                   static_cast<uint32>(MI_BEACHTOWEL04 - MI_BEACHTOWEL01)) {
            remove = dist > 85.5f ||
                (dist > 35.0f &&
                 !reinterpret_cast<CEntity*>(object)->GetIsOnScreen());
        } else {
            remove = dist > 75.5f ||
                (dist > 25.0f &&
                 !reinterpret_cast<CEntity*>(object)->GetIsOnScreen()) ||
                CTimer::m_snTimeInMilliseconds >
                    At<uint32>(object, 0x1B4);
            void* rw = At<void*>(object, 0x20);
            if (!remove && rw && At<uint8>(rw, 0) == 2 &&
                (At<uint8>(object, 0x1A6) & 0x40) &&
                CVisibilityPlugins::GetClumpAlpha(
                    static_cast<RpClump*>(rw)) == 0)
                remove = true;
            if (!remove &&
                !reinterpret_cast<CEntity*>(object)->IsVisible())
                remove = true;
        }
        if (remove) {
            CWorld::Remove(reinterpret_cast<CEntity*>(object));
            DeleteEntity(object);
        }
        return;
    }
    void* dummy = At<void*>(object, 0x1E8);
    float dummyDist = dummy ? Dist(PosOf(dummy), pos) : 100000.0f;
    float dummyRange = FindDummyDistForModel(model);
    if (dist > dummyRange && dummyDist > dummyRange)
        ConvertToDummyObject(object);
}

static bool IsGlassType1(int32 model) {
    // Inlined atomic-model-info test TERAMATI.
    void* info = ModelInfo(model);
    void** vtable = At<void**>(info, 0);
    void* atomic = reinterpret_cast<void* (*)(void*)>(vtable[2])(info);
    uint16 flags = At<uint16>(atomic, 0x2C);
    return ((flags & 0x7000) | 0x800) == 0x2800 &&
           (At<uint16>(info, 0x2C) & 0x7800) != 0x2800;
}
static float ColRadius(int32 model) {
    void* col = At<void*>(ModelInfo(model), 0x30);
    return At<float>(col, 0x24);
}

bool CPopulation::TestRoomForDummyObject(CObject* object) {     // 0x5CE384
    void* dummy = At<void*>(object, 0x1E8); // null derefs: quirk
    CVector centre = PosOf(dummy);
    int16 num = 0;
    CWorld::FindObjectsKindaColliding(
        centre, ColRadius(At<int16>(object, 0x32)), false, &num, 2,
        nullptr, false, true, true, false, false);
    return num == 0;
}

void CPopulation::ConvertToDummyObject(CObject* object) {       // 0x5CD64C
    void* dummy = At<void*>(object, 0x1E8);
    if (dummy) {
        CVector centre = PosOf(dummy);
        int16 num = 0;
        CWorld::FindObjectsKindaColliding(
            centre, ColRadius(At<int16>(object, 0x32)), false, &num, 2,
            nullptr, false, true, true, false, false);
        if (num != 0)
            return;
        At<uint8>(dummy, 0x28) |= 0x80;
        static_cast<CDummyObject*>(dummy)->UpdateFromObject(object);
    }
    if (IsGlassType1(At<int16>(object, 0x32)))
        At<uint8>(dummy, 0x28) &= ~0x80; // null deref if no dummy: quirk
    CWorld::Remove(reinterpret_cast<CEntity*>(object));
    DeleteEntity(object);
    if (dummy)
        CWorld::Add(static_cast<CEntity*>(dummy));
}

void CPopulation::ManageDummy(CDummy* dummy, const CVector& pos) { // 0x5CD784
    uint8 area = At<uint8>(dummy, 0x4B);
    if (area != 13 && area != CGame::currArea)
        return;
    if (!(At<uint8>(dummy, 0x28) & 0x80))
        return;
    if (Dist(PosOf(dummy), pos) <
        FindDummyDistForModel(At<int16>(dummy, 0x32)))
        ConvertToRealObject(static_cast<CDummyObject*>(dummy));
}

void CPopulation::ConvertToRealObject(CDummyObject* dummy) {    // 0x5CD844
    if (!TestSafeForRealObject(dummy))
        return;
    CObject* object = dummy->CreateObject();
    if (!object)
        return;
    CWorld::Remove(reinterpret_cast<CEntity*>(dummy));
    At<uint8>(dummy, 0x28) &= ~0x80;
    reinterpret_cast<CEntity*>(dummy)->ResolveReferences();
    object->SetRelatedDummy(dummy);
    CWorld::Add(reinterpret_cast<CEntity*>(object));
    int32 model = At<int16>(object, 0x32);
    if (IsGlassType1(model)) {
        // type2 check TERAMATI (summary); glass hides the object
        void* info = ModelInfo(model);
        void** vtable = At<void**>(info, 0);
        void* atomic = reinterpret_cast<void* (*)(void*)>(vtable[2])(info);
        uint16 flags = At<uint16>(atomic, 0x2C);
        bool type2 = (flags & 0x7800) == 0x3000; // BELUM TERBUKTI
        if (!type2)
            At<uint8>(object, 0x28) &= ~0x80;
        return;
    }
    if (model == MI_BUOY || (At<uint8>(object, 0x67) & 0x02)) {
        void** vtable = At<void**>(object, 0);
        reinterpret_cast<void (*)(void*, bool)>(vtable[5])(object, false);
        At<uint32>(object, 0x64) |= 0x8000000;
        At<CVector>(object, 0x68) = CVector(0.0f, 0.0f, -0.001f);
        reinterpret_cast<CPhysical*>(object)->AddToMovingList();
    }
}

bool CPopulation::TestSafeForRealObject(CDummyObject* dummy) {  // 0x5CE0F8
    static CColPoint aTempColPoints[32]; // 0xC91D98 TERAMATI
    CVector pos = PosOf(dummy);
    int32 model = At<int16>(dummy, 0x32);
    float radius = ColRadius(model);
    auto sector = [](float coord, float sign) {
        int32 s = static_cast<int32>(std::floor(coord / 50.0f + 60.0f));
        (void)sign;
        if (s < 0) s = 0;
        if (s > 120) s = 120;
        return s;
    };
    int32 x0 = sector(pos.x - radius, -1), x1 = sector(pos.x + radius, 1);
    int32 y0 = sector(pos.y - radius, -1), y1 = sector(pos.y + radius, 1);
    CVector boundCentre;
    reinterpret_cast<CEntity*>(dummy)->GetBoundCentre(boundCentre);
    if (!At<void*>(dummy, 0x18))
        reinterpret_cast<CPlaceable*>(dummy)->AllocateMatrix();
    void* dummyMatrix = At<void*>(dummy, 0x18);
    CColModel* dummyCol = &reinterpret_cast<CEntity*>(dummy)->GetColModel();
    uint16 scan = ++CWorld::ms_nCurrentScanCode;
    for (int32 y = y0; y <= y1; y++) {
        for (int32 x = x0; x <= x1; x++) {
            int32 index = ((y & 15) << 4) | (x & 15);
            char* sectorPtr = CWorld::ms_aRepeatSectors + index * 0x18;
            void* node = At<void*>(sectorPtr, 0);
            while (node) {
                void* entity = At<void*>(node, 0);
                node = At<void*>(node, 8);
                if (At<uint16>(entity, 0x48) == scan)
                    continue;
                if (!reinterpret_cast<CEntity*>(entity)->GetIsTouching(
                        boundCentre, radius))
                    continue;
                At<uint16>(entity, 0x48) = scan;
                if (!At<void*>(entity, 0x18))
                    reinterpret_cast<CPlaceable*>(entity)->AllocateMatrix();
                CColModel* vehCol =
                    &reinterpret_cast<CEntity*>(entity)->GetColModel();
                if (CCollision::ProcessColModels(
                        *static_cast<CMatrix*>(dummyMatrix), *dummyCol,
                        *At<CMatrix*>(entity, 0x18), *vehCol,
                        aTempColPoints, nullptr, nullptr, false) > 0)
                    return false;
            }
        }
    }
    return true;
}

void CPopulation::ManagePed(CPed* ped, const CVector& pos) {    // 0x5CD970
    if (ped->IsPlayer() || !ped->CanBeDeleted())
        return;
    if (At<uint8>(ped, 0x585) & 0x01)
        return; // in vehicle
    void* attached = At<void*>(ped, 0x150);
    if (attached && (At<uint8>(attached, 0x5A) & 7) == 2)
        return;
    uint32 timer = CTimer::m_snTimeInMilliseconds;
    bool dead = At<int32>(ped, 0x54C) == 55;
    if (dead) {
        uint32 delta = timer - At<uint32>(ped, 0x92C);
        bool fade = delta > 30000;
        if (!fade && delta <= 30000 && CDarkel::FrenzyOnGoing() &&
            delta > 15000)
            fade = true;
        if (!fade && CGangWars::GangWarFightingGoingOn() && delta > 8000)
            fade = true;
        if (fade) {
            At<uint8>(ped, 0x588) |= 0x08;
            void* clump = At<void*>(ped, 0x20);
            if (clump && CVisibilityPlugins::GetClumpAlpha(
                             static_cast<RpClump*>(clump)) == 0) {
                CWorld::Remove(reinterpret_cast<CEntity*>(ped));
                DeleteEntity(ped);
                return;
            }
        }
    }
    CVector pedPos = PosOf(ped);
    float dist = Dist2D(pedPos, pos) * At<float>(ped, 0x978);
    int32 type = At<int32>(ped, 0x720);
    if (type >= 7 && type <= 16)
        dist -= 30.0f;
    else if ((At<uint8>(ped, 0x58A) & 0x40) && At<void*>(ped, 0x710))
        dist = 0.0f;
    float genDist = At<float>(TheCamera, 0xF8);
    if (genDist <= 0.0001f)
        return;
    float pcdm = PedCreationDistMultiplier();
    auto fadeOrRemove = [&]() {
        if (reinterpret_cast<CEntity*>(ped)->GetIsOnScreen()) {
            At<uint8>(ped, 0x588) |= 0x08;
        } else {
            CWorld::Remove(reinterpret_cast<CEntity*>(ped));
            DeleteEntity(ped);
        }
    };
    if (dist > genDist * 105.0f * pcdm) {
        fadeOrRemove();
        return;
    }
    if (!(At<uint8>(ped, 0x588) & 0x40) &&
        dist > pcdm * 75.5f * genDist) {
        fadeOrRemove();
        return;
    }
    if (dist <= pcdm * 25.0f) {
        At<uint32>(ped, 0x6B8) = timer + (type == 6 ? 10000 : 4000);
        return;
    }
    if (reinterpret_cast<CEntity*>(ped)->GetIsOnScreen()) {
        At<uint32>(ped, 0x6B8) = timer + (type == 6 ? 10000 : 4000);
        return;
    }
    if (timer <= At<uint32>(ped, 0x6B8))
        return;
    uint8 camIndex = At<uint8>(TheCamera, 0x5F);
    char* cam = TheCamera + 0x174 + camIndex * 0x228; // INFERENSI base
    uint16 mode = At<uint16>(cam, 0x186);
    if (mode < 64 && ((0x4080000080ULL >> mode) & 1))
        return;
    if (At<uint8>(cam, 0x17F) || At<uint8>(cam, 0x180) ||
        At<uint8>(cam, 0x181))
        return;
    fadeOrRemove();
}

void CPopulation::ManageAllPopulation() {                       // 0x5CDCA0
    CVector centre = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
    void* held = nullptr;
    CPed* player = FindPlayerPed(0);
    if (player) {
        CTask* task = Intel(player)->GetTaskHold(false);
        if (task) {
            void** vtable = At<void**>(task, 0);
            int32 taskType = reinterpret_cast<int32 (*)(void*)>(vtable[5])(task);
            if (taskType == 0x133) {
                void* entity = At<void*>(task, 0x10);
                if (entity && (At<uint8>(entity, 0x5A) & 7) == 4)
                    held = entity;
            }
        }
    }
    Pool objects(CPools::ms_pObjectPool);
    for (int32 i = objects.size - 1; i >= 0; i--) {
        if (!objects.Used(i))
            continue;
        void* object = objects.AtIndex(i, 0x220);
        if (object != held)
            ManageObject(static_cast<CObject*>(object), centre);
    }
    Pool dummies(CPools::ms_pDummyPool);
    for (int32 i = dummies.size - 1; i >= 0; i--)
        if (dummies.Used(i))
            ManageDummy(static_cast<CDummy*>(dummies.AtIndex(i, 0x60)),
                        centre);
}

int32 CPopulation::FindNumberOfPedsWeCanPlaceOnBenches() {      // 0x5CDED4
    int32 base;
    if (CGame::currArea == 0) {
        float other = CPopCycle::m_NumOther_Peds;
        float maxPeds = static_cast<float>(MaxNumberOfPedsInUse);
        float capped = other < maxPeds ? other : maxPeds;
        // trunc of min first: quirk TERAMATI
        base = static_cast<int32>(static_cast<float>(
            static_cast<int32>(capped)) * PedDensityMultiplier *
            FindPedDensityMultiplierCullZone());
    } else {
        base = NumberOfPedsInUseInterior;
    }
    return base - ms_nNumCivMale - ms_nNumCivFemale + 2;
}

void CPopulation::RemoveAllRandomPeds() {                       // 0x5CDFC4
    Pool peds(CPools::ms_pPedPool);
    for (int32 i = peds.size - 1; i >= 0; i--) {
        if (!peds.Used(i))
            continue;
        CPed* ped = static_cast<CPed*>(peds.AtIndex(i, 0x9C8));
        if (ped->CanBeDeleted()) {
            CWorld::Remove(reinterpret_cast<CEntity*>(ped));
            DeleteEntity(ped);
        }
    }
}

void CPopulation::ConvertAllObjectsToDummyObjects() {           // 0x5CE068
    Pool objects(CPools::ms_pObjectPool);
    for (int32 i = objects.size - 1; i >= 0; i--) {
        if (!objects.Used(i))
            continue;
        void* object = objects.AtIndex(i, 0x220);
        if (At<uint8>(object, 0x1A0) == 1)
            ConvertToDummyObject(static_cast<CObject*>(object));
    }
}

// ---------- occupation choice ----------
bool CPopulation::ArePedStatsCompatible(int32 a, int32 b) {     // 0x5CF34C
    auto bad = [](int32 s) {
        return (s >= 26 && s <= 42) || s < 4 || (s >= 4 && s <= 10);
    };
    if (bad(a) || bad(b))
        return false;
    if (a != 18 && a != 24)
        return true;
    return b == 18 || b == 24;
}

bool CPopulation::PedMICanBeCreatedAtThisAttractor(             // 0x5CF4DC
    int32 model, char* scriptName) {
    if (!scriptName)
        return true;
    int32 type = DefaultPedType(model);
    auto is = [&](const char* s) { return std::strcmp(scriptName, s) == 0; };
    if (is("COPSIT") || is("COPLOOK") || is("BROWSE"))
        return type == 6;
    if (type == 6)
        return false;
    if (is("DANCER")) {
        static const int32 kModels[] = {12,20,22,40,46,56,58,59,60,91,93,98,101};
        for (int32 m : kModels)
            if (model == m)
                return true;
        return false;
    }
    if (is("BARGUY") || is("PEDROUL") || is("PEDCARD") || is("PEDSLOT")) {
        static const int32 kModels[] = {27,35,50,69,71,72,73,77,134,135,136,
            137,142,153,170,218,225,226,229,230,232,233,236,239};
        for (int32 m : kModels)
            if (model == m)
                return false;
        return true;
    }
    if (is("STRIPW"))
        return model == 244 || model == 246 || model == 256 ||
               model == 257 || model == 87;
    if (is("STRIPM"))
        return type != 5;
    return true;
}

int32 CPopulation::ChooseCivilianOccupation(                    // 0x5CF6A8
    bool mustBeMale, bool mustBeFemale, int32 animGroup, int32 excludeModel,
    int32 compatibleStat, bool onlyOnFoot, bool doTestForUsedOccupations,
    bool isAtAttractor, char* attractorScriptName) {
    int32 limit = 3;
    if (NumberOfPedsInUseInterior > 20 && CGame::currArea != 0)
        limit = 5;
    if (doTestForUsedOccupations)
        limit = 7;
    // refCount outer, slot inner (differs from PC): TERAMATI
    for (int32 i = 0; i < limit; i++) {
        for (int32 slot = 0; slot < 8; slot++) {
            int32 model = CStreaming::ms_pedsLoaded[slot];
            if (model < 0 || !ModelLoaded(model) || model == excludeModel)
                continue;
            void* info = ModelInfo(model);
            if (At<int16>(info, 0x22) != i)
                continue;
            if (!CPopCycle::PedIsAcceptableInCurrentZone(model) &&
                CGame::currArea == 0)
                continue;
            if (onlyOnFoot && !(At<uint16>(info, 0x5C) & 0x1000))
                continue;
            int32 type = At<int32>(info, 0x54);
            if (mustBeMale && type != 4)
                continue;
            if (mustBeFemale && type != 5)
                continue;
            if (animGroup >= 0 && At<int32>(info, 0x50) != animGroup)
                continue;
            if (isAtAttractor) {
                if (type >= 17 && type <= 23)
                    continue;
                if (!PedMICanBeCreatedAtThisAttractor(model,
                                                      attractorScriptName))
                    continue;
            }
            if (CGame::currArea != 0 && type >= 6 && type <= 23)
                continue;
            int32 stat = At<int32>(info, 0x58);
            if (compatibleStat >= 0 &&
                !ArePedStatsCompatible(stat, compatibleStat))
                continue;
            if (CWeather::Rain >= 0.1f && (stat == 38 || stat == 39))
                continue;
            return model;
        }
    }
    return doTestForUsedOccupations ? -1 : 7;
}

int32 CPopulation::ChooseCivilianOccupationForVehicle(          // 0x5CF918
    bool mustBeMale, CVehicle* vehicle) {
    int32 vehicleModel = At<int16>(vehicle, 0x32);
    int8 vehicleClass = At<int8>(ModelInfo(vehicleModel), 0x7D);
    if (vehicleClass == -1)
        return 7;
    uint32 mask = 1u << (vehicleClass & 31);
    static const int32 kBypassCheats[] = {47,48,49,50,52,53,78,83};
    bool bypass = false;
    for (int32 c : kBypassCheats)
        if (Cheat(c))
            bypass = true;
    for (int32 pass = 0; pass < 2; pass++) {
        for (int32 k = 0; k < 5; k++) {
            for (int32 slot = 0; slot < 8; slot++) {
                int32 model = CStreaming::ms_pedsLoaded[slot];
                if (model < 0 || !ModelLoaded(model))
                    continue;
                void* info = ModelInfo(model);
                if (k != 4 && At<int16>(info, 0x22) != k)
                    continue;
                if (!bypass) {
                    if (!CPopCycle::PedIsAcceptableInCurrentZone(model))
                        continue;
                    if (!(At<uint16>(info, 0x5C) & mask))
                        continue;
                }
                if (mustBeMale && At<int32>(info, 0x54) != 4)
                    continue;
                if (pass == 1)
                    return model;
                bool duplicate = false;
                for (int32 s = 0; s < 4; s++) {
                    void* occupant = At<void*>(vehicle, 0x5A0 + s * 8);
                    if (occupant && At<int16>(occupant, 0x32) == model)
                        duplicate = true;
                }
                if (!duplicate)
                    return model;
            }
        }
    }
    return 7;
}

void CPopulation::ChooseCivilianCoupleOccupations(              // 0x5CE410
    int32& husband, int32& wife) {
    bool a = false, b = true;
    if (CWeather::WeatherRegion == 2) {
        if (std::rand() & 16) {
            bool v = (std::rand() >> 5) & 1;
            a = b = v;
        }
    }
    husband = ChooseCivilianOccupation(b, a, -1, -1, -1, false, true,
                                       false, nullptr);
    if (husband >= 0) {
        wife = ChooseCivilianOccupation(a, b, -1, husband,
                                        PedStatType(husband), false, true,
                                        false, nullptr);
    }
    // wife may be uninitialised/old here: quirk TERAMATI
    bool husbandSkater = husband >= 0 && PedStatType(husband) == 40;
    bool wifeSkater = wife >= 0 && PedStatType(wife) == 40;
    if (husbandSkater != wifeSkater)
        husband = wife = -1;
}

float CPopulation::FindDistanceToNearestPedOfType(              // 0x5CEA54
    ePedType type, CVector pos) {
    Pool peds(CPools::ms_pPedPool);
    float best = 1e7f;
    for (int32 i = peds.size - 1; i >= 0; i--) {
        if (!peds.Used(i))
            continue;
        void* ped = peds.AtIndex(i, 0x9C8);
        if (At<int32>(ped, 0x720) != static_cast<int32>(type))
            continue;
        float dist = Dist(PosOf(ped), pos);
        if (dist < best)
            best = dist;
    }
    return best;
}

void CPopulation::UpdatePedCount(CPed* ped, uint8 remove) {     // 0x5D0600
    uint64& flags = At<uint64>(ped, 0x58C);
    bool counted = (flags & 0x04) != 0;
    if (remove != 0) {
        if (!counted)
            return;
        flags &= ~0x04ULL;
    } else {
        if (counted)
            return;
        flags |= 0x04;
    }
    int32 delta = remove != 0 ? -1 : 1;
    int32 type = At<int32>(ped, 0x720);
    switch (type) {
    case 4: case 20: ms_nNumCivMale += delta; break;
    case 5: case 22: ms_nNumCivFemale += delta; break;
    case 6: ms_nNumCop += delta; break;
    case 17: ms_nNumDealers += delta; break;
    case 18: case 19: ms_nNumEmergency += delta; break;
    default:
        if (type >= 7 && type <= 16)
            ms_nNumGang[type - 7] += delta;
        break; // type 21 / others: flag toggles, no counter
    }
}

// ---------- specific driver models ----------
static int32 SpecificDriverModel(int32 vehicleModel, bool* isSpecific) {
    *isSpecific = true;
    switch (vehicleModel) {
    case 409: return 255;
    case 420: case 438: return CStreaming::GetDefaultCabDriverModel();
    case 423: return 264;
    case 428: return 71;
    case 448: return 155;
    case 463: {
        int32 idx = static_cast<int32>(RandFrac16() * 3.0f);
        return idx == 0 ? 247 : idx == 1 ? 248 : -1;
    }
    case 481: return 23;
    default:
        *isSpecific = false;
        return -1;
    }
}
int32 CPopulation::FindSpecificDriverModelForCar_ToUse(         // 0x5D0564
    int32 model) {
    bool specific;
    return SpecificDriverModel(model, &specific);
}
void CPopulation::LoadSpecificDriverModelsForCar(int32 model) { // 0x5D0930
    if (model == 463) {
        CStreaming::RequestModel(247, 10);
        CStreaming::RequestModel(248, 10);
        return;
    }
    bool specific;
    int32 pedModel = SpecificDriverModel(model, &specific);
    if (specific)
        CStreaming::RequestModel(pedModel, 10);
}
void CPopulation::RemoveSpecificDriverModelsForCar(int32 model) { // 0x5D09AC
    if (model == 463) {
        CStreaming::SetModelIsDeletable(247);
        CStreaming::SetModelTxdIsDeletable(247);
        CStreaming::SetModelIsDeletable(248);
        CStreaming::SetModelTxdIsDeletable(248);
        return;
    }
    bool specific;
    int32 pedModel = SpecificDriverModel(model, &specific);
    if (specific) {
        CStreaming::SetModelIsDeletable(pedModel);
        CStreaming::SetModelTxdIsDeletable(pedModel);
    }
}

int32 CPopulation::PickRiotRoadBlockCar() {                     // 0x5D11E8
    int32 start = static_cast<int32>(RandFrac16() * 10.0f);
    for (int32 i = 0; i < 10; i++) {
        int32 model = m_LoadedGangCars[(start + i) % 10]
                          .PickRandomCar(false, false);
        if (model >= 0)
            return model;
    }
    const CLoadedCarGroup* groups[2] = {&m_AppropriateLoadedCars,
                                        &m_InAppropriateLoadedCars};
    for (const CLoadedCarGroup* group : groups) {
        for (int32 i = 0; i < 23; i++) {
            int32 model = group->aMembers[i];
            int8 vehicleClass = At<int8>(ModelInfo(model), 0x7D);
            if (vehicleClass <= 8 &&
                ((0x1A0 >> (vehicleClass & 31)) & 1))
                return model;
        }
    }
    return CStreaming::GetDefaultCopCarModel(1);
}

// ---------- ped creation ----------
static void SetPedPosAndHeading(CPed* ped, const CVector& pos, float heading,
                                bool rotateOnly) {
    void* matrix = At<void*>(ped, 0x18);
    if (matrix) {
        // Original stores pos, rotates (zeroing translation),
        // then adds pos back: net effect below (TERAMATI).
        if (rotateOnly)
            static_cast<CMatrix*>(matrix)->SetRotateZOnly(heading);
        else
            static_cast<CMatrix*>(matrix)->SetRotate(0.0f, 0.0f, heading);
        At<CVector>(matrix, 0x30) = pos;
    } else {
        At<CVector>(ped, 0x08) = pos;
        At<float>(ped, 0x14) = heading;
    }
    At<float>(ped, 0x6C4) = heading;
    At<float>(ped, 0x6C8) = heading;
}

CPed* CPopulation::AddPed(ePedType type, uint32 model,          // 0x5CEB40
                          const CVector& pos, bool makeWander) {
    CPed* ped = nullptr;
    int32 pedType = static_cast<int32>(type);
    if (pedType == 6) {
        ped = new CCopPed(static_cast<eCopType>(model));
    } else if (pedType == 18 || pedType == 19) {
        ped = new CEmergencyPed(static_cast<uint32>(pedType), model);
    } else if (pedType >= 4 && pedType <= 31 && pedType != 21) {
        ped = new CCivilianPed(type, model);
    }
    // type 21 and out-of-range: ped stays null and is dereferenced
    // below, exactly like the original (quirk TERAMATI).
    if (pedType >= 7 && pedType <= 16) {
        int32 weapon = 0;
        if (pedType == 13 && Cheat(52)) {
            weapon = 8;
        } else if (RandPercent() <= 32) {
            char* gang = CGangs::Gang + (pedType - 7) * 16;
            int32 w0 = At<int32>(gang, 4), w1 = At<int32>(gang, 8);
            int32 w2 = At<int32>(gang, 0xC);
            int32 r2 = RandPercent();
            if (w2 == 0)
                weapon = (w1 == 0 || r2 <= 49) ? w0 : w1;
            else
                weapon = r2 <= 32 ? w0 : r2 > 65 ? w2 : w1;
        }
        if (weapon != 0) {
            ped->GiveDelayedWeapon(static_cast<eWeaponType>(weapon), 25001);
            void* info = CWeaponInfo::GetWeaponInfo(
                static_cast<eWeaponType>(weapon), 1);
            ped->SetCurrentWeapon(At<int32>(info, 0x14));
        }
    } else if ((pedType == 4 || pedType == 5) && (Cheat(23) || Cheat(21))) {
        static const int32 kWeapons[4] = {5, 25, 31, 35};
        int32 rem = std::rand() % 5;
        int32 weapon = rem == 0 ? 22 : kWeapons[rem - 1];
        ped->GiveDelayedWeapon(static_cast<eWeaponType>(weapon), 25001);
        void* info = CWeaponInfo::GetWeaponInfo(
            static_cast<eWeaponType>(weapon), 1);
        ped->SetCurrentWeapon(At<int32>(info, 0x14));
    }
    SetPedPosAndHeading(ped, pos, 0.0f, false);
    CWorld::Add(reinterpret_cast<CEntity*>(ped));
    if (!makeWander)
        return ped;
    if (At<int32>(ped, 0x720) == 6) {
        auto* task = MakeWander(
            4, static_cast<uint8>(RandFrac16() * 8.0f), true,
            CTaskComplexWander::ms_fTargetRadius);
        // vtable swapped to WanderCop, extra fields zeroed: TERAMATI
        extern char _ZTV21CTaskComplexWanderCop[];
        At<void*>(task, 0) = _ZTV21CTaskComplexWanderCop + 0x10;
        for (int32 i = 0x34; i < 0x44; i += 4)
            At<uint32>(task, i) = 0;
        TaskMgr(ped)->SetTask(task, 3, false);
        TaskMgr(ped)->SetTask(new CTaskSimpleStandStill(0, true, false, 8.0f),
                              4, false);
    } else {
        TaskMgr(ped)->SetTask(
            CTaskComplexWander::GetWanderTaskByPedType(*ped), 4, false);
    }
    if (pedType == 22 && Cheat(53)) {
        CEventSexyPed event(FindPlayerPed(-1));
        At<uint16>(&event, 0xE) = 1212;
        EventGrp(ped)->Add(event, false);
        int32 weapon = 10 + static_cast<int32>(RandFrac16() * 4.0f);
        ped->GiveDelayedWeapon(static_cast<eWeaponType>(weapon), 0);
        ped->SetCurrentWeapon(static_cast<eWeaponType>(weapon));
    }
    if (Cheat(21)) {
        Pool peds(CPools::ms_pPedPool);
        CPed* closest = nullptr;
        float best = 0.0f;
        for (int32 i = peds.size - 1; i >= 0; i--) {
            if (!peds.Used(i))
                continue;
            CPed* other = static_cast<CPed*>(peds.AtIndex(i, 0x9C8));
            if (other == ped)
                continue;
            CVector d = PosOf(other);
            float dx = d.x - pos.x, dy = d.y - pos.y, dz = d.z - pos.z;
            float distSq = dx * dx + dy * dy + dz * dz;
            if (!closest || distSq < best) {
                best = distSq;
                closest = other;
            }
        }
        alignas(8) char eventBuf[sizeof(CEventAcquaintancePed)];
        AcquaintanceC2(eventBuf, closest);
        extern char _ZTV25CEventAcquaintancePedHate[];
        At<void*>(eventBuf, 0) = _ZTV25CEventAcquaintancePedHate + 0x10;
        At<uint16>(eventBuf, 0xE) = 1000;
        EventGrp(ped)->Add(*reinterpret_cast<CEvent*>(eventBuf), false);
        AcquaintanceD2(eventBuf); // not Hate dtor: TERAMATI
    }
    return ped;
}

void CPopulation::PlaceCouple(ePedType type1, int32 model1,     // 0x5CE570
                              ePedType type2, int32 model2, CVector pos) {
    if (static_cast<int32>(type1) != 4 || static_cast<int32>(type2) != 5)
        return;
    if (CGameLogic::LaRiotsActiveHere())
        return;
    if (Camera()->IsSphereVisible(pos, 1.5f) &&
        Dist2D(pos, PosOf(FindPlayerPed(-1))) <
            PedCreationDistMultiplier() * 42.5f)
        return;
    if (!CPedPlacement::IsPositionClearForPed(pos, ColRadius(model1), -1,
                                              nullptr, 1, 1, 1))
        return;
    bool hit = false;
    float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f,
                                                  &hit, nullptr);
    if (!hit)
        return;
    if (pos.z < groundZ + 1.0f)
        pos.z = groundZ + 1.0f;
    if (!At<void*>(ModelInfo(model1), 0x40))
        return;
    CPed* husband = AddPed(static_cast<ePedType>(4),
                           static_cast<uint32>(model1), pos, true);
    if (!husband)
        return;
    CVisibilityPlugins::SetClumpAlpha(
        static_cast<RpClump*>(At<void*>(husband, 0x20)), 0);
    if (!At<void*>(ModelInfo(model2), 0x40))
        return; // husband left behind: quirk TERAMATI
    CPed* wife = AddPed(static_cast<ePedType>(5),
                        static_cast<uint32>(model2), pos, true);
    if (!wife)
        return;
    float wifeSpeed = wife->GetWalkAnimSpeed();
    float husbandSpeed = husband->GetWalkAnimSpeed();
    if (wifeSpeed < 0.75f || husbandSpeed < 0.75f ||
        std::fabs(wifeSpeed - husbandSpeed) > 0.45f)
        return;
    if (wifeSpeed > husbandSpeed) {
        TaskMgr(husband)->SetTask(
            new CTaskComplexBeInCouple(wife, 0, 1, 1, 10.0f), 3, false);
        TaskMgr(wife)->SetTask(
            new CTaskComplexBeInCouple(husband, 1, 1, 1, 10.0f), 3, false);
    } else {
        TaskMgr(wife)->SetTask(
            new CTaskComplexBeInCouple(husband, 0, 1, 1, 10.0f), 3, false);
        TaskMgr(husband)->SetTask(
            new CTaskComplexBeInCouple(wife, 1, 1, 1, 10.0f), 3, false);
    }
    CVector husbandPos = PosOf(husband);
    CVector offset = CTaskComplexFollowLeaderInFormation::ms_offsets[4];
    CVector newPos(husbandPos.x + offset.x, husbandPos.y + offset.y,
                   husbandPos.z);
    hit = false;
    groundZ = CWorld::FindGroundZFor3DCoord(newPos.x, newPos.y,
                                            newPos.z + 1.0f, &hit, nullptr);
    if (!hit) {
        RemovePed(husband);
        RemovePed(wife);
        return;
    }
    newPos.z = groundZ + 1.0f;
    SetPosOf(wife, newPos); // wife, not husband like PC: TERAMATI
    CEntity* entities[3] = {nullptr, nullptr, nullptr};
    CPedPlacement::IsPositionClearForPed(newPos, ColRadius(model2), 3,
                                         entities, 1, 1, 1); // result ignored
    for (CEntity* e : entities) {
        if (e && e != reinterpret_cast<CEntity*>(husband) &&
            e != reinterpret_cast<CEntity*>(wife)) {
            RemovePed(husband);
            RemovePed(wife);
            return;
        }
    }
    CVisibilityPlugins::SetClumpAlpha(
        static_cast<RpClump*>(At<void*>(wife, 0x20)), 0);
}

CPed* CPopulation::AddDeadPedInFrontOfCar(const CVector& pos,   // 0x5CF0C0
                                          CVehicle* vehicle) {
    if (Camera()->IsSphereVisible(pos, 2.0f) &&
        Dist2D(pos, PosOf(FindPlayerPed(-1))) <
            PedCreationDistMultiplier() * 42.5f)
        return nullptr;
    bool hit = false;
    float groundZ = CWorld::FindGroundZFor3DCoord(pos.x, pos.y, pos.z + 1.0f,
                                                  &hit, nullptr);
    if (!hit)
        return nullptr;
    if (!At<void*>(ModelInfo(7), 0x40))
        return nullptr;
    float z = pos.z < groundZ + 1.0f ? groundZ + 1.0f : pos.z;
    CPed* ped = AddPed(static_cast<ePedType>(4), 7,
                       CVector(pos.x, pos.y, z), false);
    auto* task = new CTaskComplexDie(static_cast<eWeaponType>(0),
                                     static_cast<AssocGroupId>(0),
                                     static_cast<AnimationId>(15),
                                     4.0f, 0.0f, false, false, 0, false);
    CEventScriptCommand event(4, task, false);
    EventGrp(ped)->Add(event, false);
    At<uint16>(ped, 0x932) = 0;
    At<uint64>(ped, 0x584) |= 0x40000000000000ULL;
    At<void*>(ped, 0x710) = vehicle;
    reinterpret_cast<CEntity*>(vehicle)->RegisterReference(
        reinterpret_cast<CEntity**>(&At<void*>(ped, 0x710)));
    CEntity* entities[3] = {nullptr, nullptr, nullptr};
    bool clear = CPedPlacement::IsPositionClearForPed(pos, 2.0f, 3, entities,
                                                      true, true, true);
    if (!clear) {
        for (CEntity* e : entities) {
            if (e && e != reinterpret_cast<CEntity*>(ped) &&
                e != reinterpret_cast<CEntity*>(vehicle)) {
                RemovePed(ped);
                return nullptr;
            }
        }
    }
    if (!At<void*>(vehicle, 0x18))
        reinterpret_cast<CPlaceable*>(vehicle)->AllocateMatrix();
    if (!At<void*>(ped, 0x18))
        reinterpret_cast<CPlaceable*>(ped)->AllocateMatrix();
    CColPoint points[32];
    int32 collisions = CCollision::ProcessColModels(
        *At<CMatrix*>(vehicle, 0x18),
        reinterpret_cast<CEntity*>(vehicle)->GetColModel(),
        *At<CMatrix*>(ped, 0x18),
        *reinterpret_cast<CColModel*>(At<void*>(ModelInfo(7), 0x30)),
        points, nullptr, nullptr, false);
    if (collisions != 0) {
        RemovePed(ped);
        return nullptr;
    }
    CVisibilityPlugins::SetClumpAlpha(
        static_cast<RpClump*>(At<void*>(ped, 0x20)), 0);
    return ped;
}

void CPopulation::CreateWaitingCoppers(CVector pos, float heading) { // 0x5CFB14
    pos.z += 1.0f;
    CPed* player = FindPlayerPed(-1);
    void* wanted = At<void*>(At<void*>(player, 0x540), 0);
    int32 level = At<int32>(wanted, 0x2C);
    int32 numCoppers = 0, numCars = 0;
    switch (level) {
    case 1: numCoppers = 1; break;
    case 2: numCoppers = 2; break;
    case 3: numCoppers = 4; numCars = 1; break;
    case 4: numCoppers = 5; numCars = 1; break;
    case 5: numCoppers = 6; numCars = 2; break;
    case 6: numCoppers = 7; numCars = 2; break;
    default: break;
    }
    if (numCars > 0) {
        int32 model = CStreaming::GetDefaultCopCarModel(1);
        if (model >= 1) {
            CNodeAddress nodes[3];
            nodes[0] = Paths()->FindNthNodeClosestToCoors(
                pos, 0, 30.0f, false, false, 3, true, false, &nodes[1]);
            for (int32 i = 0; i < 3 && numCars > 0; i++) {
                int32 region = static_cast<int32>(nodes[i].m_value & 0xFFFF);
                if (region == 0xFFFF)
                    continue;
                auto* vehicle = new CAutomobile(model, 1, 1);
                At<uint8>(vehicle, 0x5A) =
                    (At<uint8>(vehicle, 0x5A) & 7) | 0x20;
                char* regionPtr = At<char*>(ThePaths, 0x1008 + region * 8);
                char* node = regionPtr +
                    static_cast<int32>(nodes[i].m_value >> 16) * 0x28;
                CVector nodePos(At<int16>(node, 0x10) * 0.125f,
                                At<int16>(node, 0x12) * 0.125f,
                                At<int16>(node, 0x14) * 0.125f);
                SetPosOf(vehicle, nodePos);
                CVector dir(pos.x - nodePos.x, pos.y - nodePos.y, 0.0f);
                dir.Normalise();
                if (!At<void*>(vehicle, 0x18))
                    reinterpret_cast<CPlaceable*>(vehicle)->AllocateMatrix();
                CMatrix* matrix = At<CMatrix*>(vehicle, 0x18);
                matrix->xy = dir.x; matrix->yy = dir.y; matrix->zy = 0.0f;
                matrix->xx = dir.y; matrix->yx = -dir.x; matrix->zx = 0.0f;
                matrix->xz = 0.0f; matrix->yz = 0.0f; matrix->zz = 1.0f;
                vehicle->PlaceOnRoadProperly();
                void** vtable = At<void**>(vehicle, 0);
                // slot 5, name BELUM TERBUKTI (diduga SetIsStatic)
                reinterpret_cast<void (*)(void*, bool)>(vtable[5])(vehicle,
                                                                   false);
                void* rw = At<void*>(vehicle, 0x20);
                if (rw) {
                    void* rwMatrix = At<void*>(rw, 0x10); // INFERENSI offset
                    if (At<void*>(vehicle, 0x18))
                        At<CMatrix*>(vehicle, 0x18)->UpdateRwMatrix(
                            static_cast<RwMatrixTag*>(rwMatrix));
                    else
                        At<CSimpleTransform>(vehicle, 0x08).UpdateRwMatrix(
                            static_cast<RwMatrixTag*>(rwMatrix));
                }
                CCarCtrl::JoinCarWithRoadSystem(vehicle);
                if (vehicle->UsesSiren() && (std::rand() & 1))
                    At<uint64>(vehicle, 0x568) |= (1ULL << 47);
                CWorld::Add(reinterpret_cast<CEntity*>(vehicle));
                numCars--;
            }
        }
    }
    for (int32 attempt = 0; attempt < 20; attempt++) {
        if (numCoppers <= 0)
            continue; // loop still runs: quirk TERAMATI
        float radius = 8.0f + 2.0f * Rand01();
        float angle = heading - 0.2f * attempt -
                      0.4f * attempt * Rand01();
        CVector pos2(pos.x + radius * std::sin(angle),
                     pos.y + radius * std::cos(angle), pos.z);
        if (!CWorld::GetIsLineOfSightClear(pos, pos2, true, true, false,
                                           true, false, false, false))
            continue;
        int16 num = 0;
        CEntity* entities[1] = {nullptr};
        CWorld::FindObjectsInRange(pos2, 1.0f, true, &num, 1, entities,
                                   true, false, true, true, false);
        if (num != 0)
            continue;
        bool hit = false;
        float groundZ = CWorld::FindGroundZFor3DCoord(
            pos2.x, pos2.y, pos2.z + 1.0f, &hit, nullptr);
        pos2.z = groundZ + 1.0f; // stored before hit check: quirk
        if (!hit)
            continue;
        auto* ped = new CCopPed(static_cast<eCopType>(0));
        SetPosOf(ped, pos2);
        CVector dir(pos.x - pos2.x, pos.y - pos2.y, pos.z - pos2.z);
        dir.Normalise();
        float pedHeading = std::atan2(-dir.x, dir.y);
        SetPedPosAndHeading(ped, pos2, pedHeading, true);
        CWorld::Add(reinterpret_cast<CEntity*>(ped));
        if (level >= 2) {
            ped->GiveWeapon(static_cast<eWeaponType>(22), 30000, true);
            ped->SetCurrentWeapon(static_cast<eWeaponType>(22));
        }
        auto* task = new CTaskComplexKillPedOnFoot(player, -1, 0, 0, 0, 2);
        At<uint8>(task, 0x18) |= 0x30;
        CEventScriptCommand event(3, task, false);
        EventGrp(ped)->Add(event, false);
        Intel(ped)->Process();
        numCoppers--;
    }
}

// ---------- vehicles / interior / attractors ----------
static int32 ChooseLoadedCivilian(bool interiorTypeLimit22) {
    int32 limit = (CPopulation::NumberOfPedsInUseInterior > 20 &&
                   (interiorTypeLimit22 || CGame::currArea != 0)) ? 5 : 3;
    for (int32 i = 0; i < limit; i++) {
        for (int32 slot = 0; slot < 8; slot++) {
            int32 model = CStreaming::ms_pedsLoaded[slot];
            if (model < 0 || !ModelLoaded(model))
                continue;
            void* info = ModelInfo(model);
            if (At<int16>(info, 0x22) != i)
                continue;
            if (!CPopCycle::PedIsAcceptableInCurrentZone(model) &&
                CGame::currArea == 0)
                continue;
            int32 type = At<int32>(info, 0x54);
            int32 typeLimit = interiorTypeLimit22 ? 22 : 23;
            if (CGame::currArea != 0 && type >= 6 && type <= typeLimit)
                continue;
            int32 stat = At<int32>(info, 0x58);
            if (CWeather::Rain >= 0.1f && (stat == 38 || stat == 39))
                continue;
            return model;
        }
    }
    return -1;
}

CPed* CPopulation::AddPedInCar(CVehicle* vehicle, bool pedAsDriver, // 0x5D008C
                               int32 carRating, int32 seatNumber,
                               bool mustBeMale, bool isCriminal) {
    (void)FindPlayerCoors(-1); // result discarded: quirk TERAMATI
    CVector vehiclePos = PosOf(vehicle);
    int32 vehicleModel = At<int16>(vehicle, 0x32);
    int32 model = -1, pedType = -1;
    bool specific;
    int32 specificModel = SpecificDriverModel(vehicleModel, &specific);
    if (specific && specificModel >= 0 && pedAsDriver &&
        ModelLoaded(specificModel)) {
        model = specificModel;
        pedType = DefaultPedType(model);
    } else if (vehicleModel == 407) {
        pedType = 19; model = CStreaming::GetDefaultFiremanModel();
    } else if (vehicleModel == 416) {
        pedType = 18; model = CStreaming::GetDefaultMedicModel();
    } else if (vehicleModel == 427) {
        pedType = 6; model = 2;
    } else if (vehicleModel == 430 || vehicleModel == 497 ||
               (vehicleModel >= 596 && vehicleModel <= 599)) {
        pedType = 6; model = 0;
    } else if (vehicleModel == 432 || vehicleModel == 433) {
        pedType = 6; model = 5;
    } else if (vehicleModel == 490) {
        pedType = 6; model = 4;
    } else if (vehicleModel == 523) {
        pedType = 6; model = 1;
    } else if (vehicleModel == 570) {
        model = ChooseLoadedCivilian(true);
        if (model < 0)
            model = 7;
        pedType = DefaultPedType(model);
    } else if (carRating >= 14 && carRating <= 23) {
        pedType = carRating - 7;
        model = CGangs::ChooseGangPedModel(
            static_cast<int16>(carRating - 14));
        int32 checkModel = model < 0 ? 7 : model;
        if (!At<void*>(ModelInfo(checkModel), 0x40)) {
            model = 7;
            pedType = DefaultPedType(7);
        }
    } else {
        model = ChooseCivilianOccupationForVehicle(mustBeMale, vehicle);
        if (model < 0)
            model = 7;
        pedType = DefaultPedType(model);
        if (!At<void*>(ModelInfo(model), 0x40)) {
            model = 7;
            pedType = DefaultPedType(7);
        }
    }
    CPed* ped = AddPed(static_cast<ePedType>(pedType),
                       static_cast<uint32>(model < 0 ? 7 : model),
                       vehiclePos, false);
    int32 door = seatNumber >= 0
        ? CCarEnterExit::ComputeTargetDoorToEnterAsPassenger(*vehicle,
                                                             seatNumber)
        : 0;
    CCarEnterExit::SetPedInCarDirect(ped, vehicle, door, pedAsDriver);
    if (isCriminal) {
        UpdatePedCount(ped, 1);
        At<int32>(ped, 0x720) = 20;
        // flag always set + civMale always incremented: quirk TERAMATI
        At<uint64>(ped, 0x58C) |= 0x04;
        ms_nNumCivMale++;
    }
    return ped;
}

void CPopulation::PlaceMallPedsAsStationaryGroup(               // 0x5D078C
    const CVector& pos, int32) {
    if (CGame::currArea != 4)
        return;
    int32 model = ChooseLoadedCivilian(false);
    // model -1 reads ms_modelInfoPtrs[-1]: quirk TERAMATI
    int32 pedType = DefaultPedType(model);
    int32 count = CPedGroupPlacer::ms_minGangSize +
        static_cast<int32>(RandFrac16() *
            (CPedGroupPlacer::ms_maxGangSize -
             CPedGroupPlacer::ms_minGangSize));
    CPedGroupPlacer placer;
    placer.PlaceGroup(static_cast<ePedType>(pedType), count, pos, 2);
}

void CPopulation::PopulateInterior(int32 num, CVector pos) {    // 0x5D0A70
    if (pos.z < 900.0f)
        return;
    Pool peds(CPools::ms_pPedPool);
    for (int32 i = peds.size - 1; i >= 0; i--) {
        if (!peds.Used(i))
            continue;
        CPed* ped = static_cast<CPed*>(peds.AtIndex(i, 0x9C8));
        if (ped->CanBeDeleted()) {
            CWorld::Remove(reinterpret_cast<CEntity*>(ped));
            DeleteEntity(ped);
        }
    }
    CColStore::LoadCollision(pos, true);
    CStreaming::LoadAllRequestedModels(false);
    if (num < 1)
        return;
    int32 created = GeneratePedsAtAttractors(
        pos, 0.0f, 150.0f, 0.0f, 150.0f, 7,
        static_cast<int32>(num * 0.95f));
    int32 remaining = num - created;
    for (int32 attempt = 0; attempt < 25 && remaining >= 1; attempt++) {
        CVector pedPos;
        CNodeAddress node1, node2;
        float orientation;
        if (!Paths()->GeneratePedCreationCoors_Interior(
                pos.x, pos.y, &pedPos, &node1, &node2, &orientation))
            continue;
        ePedType pedType;
        int32 model;
        if (!CPopCycle::FindNewPedType(&pedType, &model, true, true))
            continue;
        pedPos.z += 0.9f;
        CPed* ped = AddPed(pedType, static_cast<uint32>(model), pedPos, true);
        remaining--;
        Intel(ped)->SetPedDecisionMakerType(7);
        auto findGroup = [](const char* name) {
            int32 count = CAnimManager::ms_numAnimAssocDefinitions;
            for (int32 i = 0; i < count; i++)
                if (strcasecmp(name, CAnimManager::GetAnimGroupName(
                                         static_cast<AssocGroupId>(i))) == 0)
                    return i;
            return count < 1 ? 0 : count;
        };
        if (At<int32>(ped, 0x630) == findGroup("jogger")) {
            int32 man = findGroup("man");
            if (man < CAnimManager::ms_numAnimAssocDefinitions)
                At<int32>(ped, 0x630) = man;
        }
    }
}

bool CPopulation::AddPedAtAttractor(int32 model, C2dEffect* effect, // 0x5D0D4C
                                    CVector pos, CEntity* entity,
                                    int32 decision) {
    Pool peds(CPools::ms_pPedPool);
    if (peds.size > 0) {
        float best = 3.4028235e38f;
        for (int32 i = peds.size - 1; i >= 0; i--) {
            if (!peds.Used(i))
                continue;
            CVector pedPos = PosOf(peds.AtIndex(i, 0x9C8));
            float dx = pedPos.x - pos.x, dy = pedPos.y - pos.y;
            float distSq = dx * dx + dy * dy;
            if (distSq < best)
                best = distSq;
        }
        if (best <= 0.1225f)
            return false;
    }
    if (!GetPedAttractorManager()->HasQueueTailArrivedAtSlot(effect, entity))
        return false;
    CPed* ped = AddPed(static_cast<ePedType>(DefaultPedType(model)),
                       static_cast<uint32>(model), pos, false);
    if (!ped)
        return false;
    ped->SetCharCreatedBy(1);
    Intel(ped)->SetPedDecisionMakerType(decision == -1 ? 2 : decision);
    TaskMgr(ped)->SetTask(CTaskComplexWander::GetWanderTaskByPedType(*ped),
                          4, false);
    CPedAttractorPedPlacer::PlacePedAtEffect(*effect, entity, ped, 0.02f);
    At<uint64>(ped, 0x58C) |= 0x200000;
    CEventAttractor event(effect, entity, 1);
    At<uint16>(&event, 0xE) = 0xE9;
    EventGrp(ped)->Add(event, false);
    Intel(ped)->ProcessEventHandler();
    Intel(ped)->Process();
    return true;
}

int32 CPopulation::GeneratePedsAtAttractors(                    // 0x5CD028
    CVector pos, float minRadius, float maxRadius, float minClose,
    float maxClose, int32 decision, int32 num) {
    if (num == 0)
        return 0;
    CEntity* entities[512];
    int16 numEntities = -1;
    CWorld::FindObjectsInRange(pos, maxRadius, false, &numEntities, 512,
                               entities, true, false, false, true, false);
    if (num < 1)
        return 0;
    int32 created = 0;
    int32 rounds = 0;
    while (rounds < 12 && num > 0) {
        bool madeOne = false;
        for (int32 i = 0; i < numEntities && num > 0; i++) {
            CEntity* entity = entities[i];
            if (!At<void*>(entity, 0x20))
                continue;
            if (At<uint8>(entity, 0x4B) != CGame::currArea)
                continue;
            C2dEffect* effect = entity->GetRandom2dEffect(3, true);
            if (!effect)
                continue;
            if (!IsCorrectTimeOfDayForEffect(effect))
                continue;
            if ((At<uint8>(effect, 0x37) & 1) &&
                ((At<uint8>(entity, 0x5A) & 7) != 4 ||
                 !(At<uint8>(entity, 0x1A7) & 1)))
                continue;
            if (!At<void*>(entity, 0x18))
                entity->AllocateMatrix();
            CVector effectPos = *At<CMatrix*>(entity, 0x18) *
                                At<CVector>(effect, 0);
            float dist = Dist(effectPos, pos);
            float lo, hi;
            if (Camera()->IsSphereVisible(effectPos, 2.0f)) {
                lo = minRadius; hi = maxRadius;
            } else {
                lo = minClose; hi = maxClose;
            }
            if (!(dist > lo && dist < hi))
                continue;
            int32 model;
            char* scriptName = At<char*>(effect, 0x38);
            if (bInPoliceStation &&
                static_cast<int32>(RandFrac16() * 100.0f) <= 70 &&
                PedMICanBeCreatedAtThisAttractor(
                    CStreaming::GetDefaultCopModel(), scriptName)) {
                decision = 1; // persists to later iterations: quirk
                model = CStreaming::GetDefaultCopModel();
            } else {
                model = ChooseCivilianOccupation(false, false, -1, -1, -1,
                                                 true, true, true,
                                                 scriptName);
            }
            if (model < 1 || model == 7)
                continue;
            if (AddPedAtAttractor(model, effect, effectPos, entity,
                                  decision)) {
                created++;
                madeOne = true;
                if (decision == -1)
                    return created;
                num--;
            }
        }
        rounds = madeOne ? 0 : rounds + 1;
    }
    return created;
}

// ---------- AddToPopulation (0x5CBE9C) ----------
bool CPopulation::AddToPopulation(float arg0, float arg1, float arg2,
                                  float arg3) {
    static int32 iter; // 0xC92320 TERAMATI
    bool dontCreate = CGangWars::DontCreateCivilians();
    if (Cheat(82) || dontCreate)
        return false;
    CVector centre = FindPlayerCentreOfWorld(CWorld::PlayerInFocus);
    iter++;
    if ((iter & 1) == 0 && FindPlayerVehicle(-1, false)) {
        centre.x += 1.5f * At<float>(FindPlayerVehicle(-1, false), 0x68);
        centre.y += 1.5f * At<float>(FindPlayerVehicle(-1, false), 0x6C);
    }
    bool returnValue = false;
    // Wanted-level cop pressure.
    char* playerInfo = CWorld::Players + CWorld::PlayerInFocus * 0x1D8;
    CPed* playerPed = At<CPed*>(playerInfo, 0);
    void* wanted = At<void*>(At<void*>(playerPed, 0x540), 0);
    int32 wantedLevel = At<int32>(wanted, 0x2C);
    if (wantedLevel >= 3 && ms_nNumCop < At<uint8>(wanted, 0x19) &&
        !CGangWars::GangWarFightingGoingOn() &&
        !(At<uint8>(playerPed, 0x585) & 1)) {
        int32 totalCars = CCarCtrl::NumLawEnforcerCars +
            CCarCtrl::NumRandomCars + CCarCtrl::NumMissionCars +
            CCarCtrl::NumParkedCars + CCarCtrl::NumAmbulancesOnDuty +
            CCarCtrl::NumFireTrucksOnDuty;
        if (CCarCtrl::NumLawEnforcerCars >= At<uint8>(wanted, 0x1A) ||
            CCarCtrl::CarDensityMultiplier *
                    static_cast<float>(At<uint16>(playerInfo, 0x16C)) <=
                static_cast<float>(CCarCtrl::NumRandomCars) ||
            totalCars >= CCarCtrl::MaxNumberOfCarsInUse) {
            arg0 = PedCreationDistMultiplier() * 42.5f;
            arg1 = PedCreationDistMultiplier() * 50.5f;
            returnValue = true;
        }
    }
    bool riots = CGameLogic::LaRiotsActiveHere();
    bool forceCop = returnValue ||
        (riots && PedDensityMultiplier > 0.1f && ms_nNumCop < 1);
    MaxNumberOfPedsInUse =
        At<int32>(MobileSettings::settings, 0x10) < 3 ? 17 : 25;
    (void)CDarkel::FrenzyOnGoing(); // result discarded: quirk
    float desired;
    if (CGame::currArea == 0) {
        float sum = CPopCycle::m_NumDealers_Peds + CPopCycle::m_NumGangs_Peds +
                    CPopCycle::m_NumCops_Peds + CPopCycle::m_NumOther_Peds;
        float cap = static_cast<float>(MaxNumberOfPedsInUse);
        desired = sum < cap ? sum : cap;
    } else {
        desired = static_cast<float>(NumberOfPedsInUseInterior);
    }
    float density = desired * PedDensityMultiplier *
                    (CCullZones::FewerPeds() ? 0.6f : 1.0f);
    if (!m_bIsHospital)
        density *= 0.42f;
    returnValue = density > static_cast<float>(ms_nTotalPeds);
    if (!forceCop && !returnValue)
        return false;

    int32 pedType, model, count = 1, husband = -1, wife = -1;
    bool wantedFlag = false;
    if (forceCop) {
        pedType = 6;
        model = 0;
        void* playerWanted = FindPlayerWanted(-1);
        wantedFlag = At<int32>(playerWanted, 0x2C) > 0;
    } else {
        ePedType type;
        bool high = centre.z > 950.0f;
        if (!CPopCycle::FindNewPedType(&type, &model, high, high))
            return returnValue;
        pedType = static_cast<int32>(type);
        if ((pedType == 4 || pedType == 5) && Rand01() > 0.9f) {
            ChooseCivilianCoupleOccupations(husband, wife);
            if (husband == -1 || wife == -1)
                return returnValue;
            pedType = DefaultPedType(husband);
        }
        if (m_AllRandomPedsThisType > 0)
            pedType = m_AllRandomPedsThisType;
        if (pedType >= 7 && pedType <= 16) {
            count = CPedGroupPlacer::ms_minGangSize +
                static_cast<int32>(RandFrac16() *
                    (CPedGroupPlacer::ms_maxGangSize -
                     CPedGroupPlacer::ms_minGangSize));
            arg0 += 30.0f;
            arg1 += 30.0f;
        }
        wantedFlag = pedType == 6 &&
            At<int32>(FindPlayerWanted(-1), 0x2C) > 0;
    }

    CVector pos;
    CNodeAddress node1, node2;
    float orientation;
    if (!Paths()->GeneratePedCreationCoors(centre.x, centre.y, arg0, arg1,
                                           arg2, arg3, &pos, &node1, &node2,
                                           &orientation, wantedFlag, nullptr))
        return returnValue;
    auto nodeWidth = [](CNodeAddress node) {
        int32 region = static_cast<int32>(node.m_value & 0xFFFF);
        char* regionPtr = At<char*>(ThePaths, 0x1008 + region * 8);
        char* nodePtr = regionPtr +
            static_cast<int32>(node.m_value >> 16) * 0x28;
        return At<uint8>(nodePtr, 0x22) & 0xF;
    };
    int32 width1 = nodeWidth(node1), width2 = nodeWidth(node2);
    int32 minWidth = width1 < width2 ? width1 : width2;
    if ((std::rand() & 0xF) > minWidth)
        return returnValue;
    Paths()->TakeWidthIntoAccountForCoors(
        node1, node2, static_cast<uint16>(std::rand()), &pos.x, &pos.y);

    if (pedType >= 7 && pedType <= 16 && husband < 0) {
        CPedGroupPlacer placer;
        placer.PlaceGroup(static_cast<ePedType>(pedType), count, pos, 5);
        return returnValue;
    }
    if (husband >= 0 && wife >= 0) {
        PlaceCouple(static_cast<ePedType>(4), husband,
                    static_cast<ePedType>(5), wife, pos);
        return returnValue;
    }

    CPed* prevPed = nullptr;
    for (int32 index = 0; index < count; index++) {
        if (pedType != 6) {
            if (!At<void*>(ModelInfo(model), 0x40))
                return returnValue;
        } else {
            // Cop models 2/4/5 need streaming + weapon models loaded.
            auto weaponLoaded = [](int32 weapon) {
                void* info = CWeaponInfo::GetWeaponInfo(
                    static_cast<eWeaponType>(weapon), 1);
                return ModelLoaded(At<int32>(info, 0xC));
            };
            if (model == 2 && (!ModelLoaded(285) || !weaponLoaded(28)))
                return returnValue;
            if (model == 4 && (!ModelLoaded(286) || !weaponLoaded(29)))
                return returnValue;
            if (model == 5 && (!ModelLoaded(287) || !weaponLoaded(29) ||
                               !weaponLoaded(16)))
                return returnValue;
        }
        pos.z += 0.7f;
        (void)std::rand(); // discarded: quirk TERAMATI
        if (prevPed) {
            // Random offset around previous ped (0x5CC69C..);
            // exact operand order BELUM TERBUKTI.
            float r1 = Rand01();
            float a = (index + 1) * 0.75f - 0.75f * r1;
            float dx = index * 0.75f + a * Rand01();
            if (std::rand() & 1)
                dx = -dx;
            float dy = index * 0.75f + a * Rand01();
            if (std::rand() & 1)
                dy = -dy;
            CVector prevPos = PosOf(prevPed);
            pos.x = prevPos.x + dx;
            pos.y = prevPos.y + dy;
        }
        if (!CPedPlacement::IsPositionClearForPed(pos, -1.0f, 0, nullptr,
                                                  1, 1, 1))
            return returnValue;
        if (index != count - 1) {
            bool hit = false;
            float groundZ = CWorld::FindGroundZFor3DCoord(
                pos.x, pos.y, pos.z + 2.0f, &hit, nullptr);
            if (!hit)
                return returnValue;
            if (pos.z < groundZ + 0.7f)
                pos.z = groundZ + 0.7f;
        }
        bool canCreate;
        if (Camera()->IsSphereVisible(pos, 2.0f) &&
            Dist2D(pos, centre) < PedCreationDistMultiplier() * 42.5f) {
            canCreate = false;
        } else if (PedStatType(model) == 40) {
            canCreate = IsSkateable(pos);
        } else {
            canCreate = true;
        }
        int32 stat = PedStatType(model);
        if (stat == 38 || stat == 39) {
            uint32 hour = CClock::ms_nGameClockHours;
            if ((hour - 8) > 11)
                return returnValue;
        }
        if (pedType == 17 && canCreate &&
            FindDistanceToNearestPedOfType(static_cast<ePedType>(17), pos) <
                20.0f)
            return returnValue;
        if (pedType >= 7 && pedType <= 16 && pedType != 8 && canCreate &&
            pos.x > 2400.0f && pos.x < 2540.0f && pos.y > -1730.0f &&
            pos.y < -1625.0f)
            return returnValue;
        if (!canCreate)
            return returnValue;

        CPed* ped = AddPed(static_cast<ePedType>(pedType),
                           static_cast<uint32>(model), pos, true);
        bool sunbather = (stat == 38 || stat == 39) && (std::rand() & 3) != 0;
        if (sunbather) {
            CColPoint colPoint;
            CEntity* hitEntity = nullptr;
            CVector from(pos.x, pos.y, pos.z + 2.0f);
            bool hit = CWorld::ProcessVerticalLine(
                from, pos.z - 2.0f, colPoint, hitEntity, true, false, false,
                false, false, false, nullptr);
            bool ok = false;
            if (hit) {
                if (Surfaces()->IsBeach(colPoint.m_dataB))
                    ok = CTaskComplexSunbathe::CanSunbathe() || Cheat(49);
                else
                    ok = colPoint.m_dataB == 0x22 ||
                         colPoint.m_dataB == 0xA0 || Cheat(49);
            }
            CEntity* entities[2] = {nullptr, nullptr};
            if (ok && CPedPlacement::IsPositionClearForPed(
                          pos, 3.0f, 2, entities, 1, 1, 1)) {
                for (CEntity* e : entities)
                    if (e && e != reinterpret_cast<CEntity*>(ped))
                        ok = false;
            } else {
                ok = false;
            }
            CColPoint colPoint2;
            CEntity* hit2 = nullptr;
            CVector pedPos = PosOf(ped);
            if (ok) {
                CVector from2(pedPos.x, pedPos.y, pedPos.z + 10.0f);
                ok = CWorld::ProcessVerticalLine(
                         from2, pedPos.z - 10.0f, colPoint2, hit2, true,
                         false, false, false, false, true, nullptr) &&
                     colPoint2.m_normal.z > 0.95f;
            }
            if (ok) {
                float heading = Rand01() * 6.2831855f;
                SetPedPosAndHeading(ped, pedPos, heading, true);
                CObject* toy = nullptr;
                if (colPoint.m_dataB != 0xA0) {
                    CVector toyPos(colPoint.m_pos.x, colPoint.m_pos.y,
                                   colPoint.m_pos.z + 0.04f);
                    toy = CWaterLevel::CreateBeachToy(
                        toyPos, static_cast<eBeachToy>(11));
                    if (!At<void*>(toy, 0x18))
                        reinterpret_cast<CPlaceable*>(toy)->AllocateMatrix();
                    CMatrix* matrix = At<CMatrix*>(toy, 0x18);
                    CVector up = colPoint.m_normal;
                    CVector forward(matrix->xy, matrix->yy, matrix->zy);
                    CVector right = CrossProduct(up, forward);
                    forward = CrossProduct(up, right);
                    matrix->xx = right.x; matrix->yx = right.y;
                    matrix->zx = right.z;
                    matrix->xy = forward.x; matrix->yy = forward.y;
                    matrix->zy = forward.z;
                    matrix->xz = up.x; matrix->yz = up.y; matrix->zz = up.z;
                    void* rw = At<void*>(toy, 0x20);
                    if (rw)
                        matrix->UpdateRwMatrix(static_cast<RwMatrixTag*>(
                            At<void*>(rw, 0x10)));
                    reinterpret_cast<CEntity*>(toy)->UpdateRwFrame();
                    if ((std::rand() & 3) == 0) {
                        CVector pos2 = toyPos;
                        float r = Rand01() - 0.5f;
                        pos2.x += right.x * r;
                        pos2.y += right.y * r;
                        pos2.z += right.z * r;
                        float r2 = Rand01() * 2.0f - 1.0f;
                        pos2.x += forward.x * r2;
                        pos2.y += forward.y * r2;
                        pos2.z += forward.z * r2;
                        (void)CWaterLevel::CreateBeachToy(
                            pos2, static_cast<eBeachToy>(6));
                    }
                }
                auto* task = new CTaskComplexSunbathe(
                    toy, (std::rand() & 3) == 0);
                TaskMgr(ped)->SetTask(task, 3, false);
            }
        } else if (CGameLogic::LaRiotsActiveHere()) {
            if ((std::rand() & 3) != 0) {
                auto* task = MakeWander(
                    6, static_cast<uint8>(RandFrac16() * 8.0f), true,
                    CTaskComplexWander::ms_fTargetRadius);
                extern char _ZTV26CTaskComplexWanderCriminal[];
                At<void*>(task, 0) = _ZTV26CTaskComplexWanderCriminal + 0x10;
                for (int32 i = 0x34; i < 0x44; i += 4)
                    At<uint32>(task, i) = 0;
                TaskMgr(ped)->SetTask(task, 4, false);
            } else if (pedType != 6) {
                auto* object = new CObject(MI_TELLY, true);
                CWorld::Add(reinterpret_cast<CEntity*>(object));
                TaskMgr(ped)->SetTask(
                    CTaskComplexWander::GetWanderTaskByPedType(*ped), 4,
                    false);
                CVector offset(0.0f, 0.45f, 0.35f);
                auto* hold = new CTaskSimpleHoldEntity(
                    reinterpret_cast<CEntity*>(object), &offset, 1, 1,
                    static_cast<AnimationId>(0x13E),
                    static_cast<AssocGroupId>(0x51), false);
                TaskMgr(ped)->SetTaskSecondary(hold, 4);
            }
        } else {
            CTheScripts::ScriptsForBrains.CheckIfNewEntityNeedsScript(
                reinterpret_cast<CEntity*>(ped), 0, nullptr);
        }
        CVisibilityPlugins::SetClumpAlpha(
            static_cast<RpClump*>(At<void*>(ped, 0x20)), 0);
        if (index == 0)
            prevPed = ped;
    }
    return returnValue;
}
