// CWorld — see World.h. Bodies from the arm64 disassembly of
// the locked libGTASA.so (0x506E28..0x511ED8). Original quirks
// are kept and marked QUIRK. Derived-class fields (CPed/
// CVehicle/CObject/CPhysical) are reached by raw offset because
// Physical.h/Object.h/Building.h carry placeholder definitions
// that cannot be included here (see World.h); field names for
// those offsets are BELUM TERBUKTI unless noted. External
// classes below are minimal declarations with the original
// mangled names; addresses are in the comments.

#include "World.h"

#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstring>

#include "Timer.h" // CTimer statics

// --- External enums (values BELUM TERBUKTI; only the mangled
// names matter here) ---
enum eWeaponType : int32;
enum ePedPieceTypes : int32;
enum eCrimeType : int32;
enum ELoadType : int32;

// --- Minimal external declarations ---
class CCollision {
public:
    static uint32 ms_iProcessLineNumCrossings; // 0x972F2C
    static bool TestLineOfSight(const CColLine& line,
                                const CMatrix& matrix,
                                CColModel& colModel, bool seeThrough,
                                bool shootThrough); // 0x39E998
    static bool ProcessLineOfSight(const CColLine& line,
                                   const CMatrix& matrix,
                                   CColModel& colModel,
                                   CColPoint& colPoint, float& dist,
                                   bool seeThrough,
                                   bool extra); // 0x39EC3C
    static bool ProcessVerticalLine(const CColLine& line,
                                    const CMatrix& matrix,
                                    CColModel& colModel,
                                    CColPoint& colPoint, float& dist,
                                    bool seeThrough, bool extra,
                                    CStoredCollPoly* storedPoly); // 0x39F24C
    static bool ProcessColModels(const CMatrix& matrixA,
                                 CColModel& colModelA,
                                 const CMatrix& matrixB,
                                 CColModel& colModelB,
                                 CColPoint* colPointsA,
                                 CColPoint* colPointsB, float* dist,
                                 bool extra); // 0x39F854
    static bool TestSphereBox(const CSphere& sphere,
                              const CBox& box); // 0x39C8B8
    static bool ProcessSphereBox(const CColSphere& sphere,
                                 const CColBox& box,
                                 CColPoint& colPoint,
                                 float& dist); // 0x39C960
};

class CModelInfo {
public:
    static void* ms_modelInfoPtrs[20000]; // 0xB666E0
};

class CPhysical {
public:
    void AddToMovingList();        // 0x4E0BBC
    void RemoveFromMovingList();   // 0x4E0C18
    void ApplyMoveForce(CVector force);   // 0x4E0DE0
    void ApplyTurnForce(CVector force, CVector point); // 0x4E0E28
    void ApplyForce(CVector force, CVector point, bool flag); // 0x4E0F00
    CVector GetSpeed(CVector point);      // 0x4E1038
    void ApplyMoveSpeed();                // 0x4E1104
    void ApplyTurnSpeed();                // 0x4E116C
    void PositionAttachedEntity();        // 0x4EA028
    void RemoveRefsToEntity(CEntity* entity); // 0x4E9C78
};

class CPed {
public:
    bool IsPlayer() const;    // 0x595400
    bool IsAlive() const;     // 0x59AFC8
    bool CanBeDeleted();      // 0x59B0D8
    int32 GetLocalDirection(const CVector2D& dir); // 0x59A714
    void PositionAttachedPed(); // 0x59E844
};

class CVehicle {
public:
    bool CanBeDeleted() const; // 0x6A67F8
    void InflictDamage(CEntity* attacker, eWeaponType weapon,
                       float damage, CVector pos); // 0x6A7848
    void RemovePassenger(CPed* ped);  // 0x6A813C
    void ExtinguishCarFire();         // 0x6A9468
};

class CObject {
public:
    static void DeleteAllTempObjects();       // 0x53EF7C
    static void DeleteAllMissionObjects();    // 0x53F014
    static void DeleteAllTempObjectsInArea(CVector pos,
                                           float radius); // 0x53F0B0
    void TryToExplode();                      // 0x53E9DC
    void ObjectDamage(float damage, CVector* posA, CVector* posB,
                      CEntity* attacker,
                      eWeaponType weapon);    // 0x53CF40
    void ProcessControlLogic();               // 0x53D434
};

class CIplStore {
public:
    static void Initialise(); // 0x33ADC8
    static void Shutdown();   // 0x33AFC8
};

class CCutsceneMgr {
public:
    static int32 ms_cutsceneLoadStatus;        // 0xBA8920
    static uint8 ms_running;                   // 0xBA8925
    static CEntity* ms_pCutsceneObjects[50];   // 0xC436C0
    static void DeleteCutsceneData();          // 0x469CC4
};

class CProjectileInfo {
public:
    static void RemoveAllProjectiles();        // 0x700068
    static void RemoveDetonatorProjectiles();  // 0x6FEEF4
};

class CPopulation {
public:
    static void ConvertAllObjectsToDummyObjects(); // 0x5CE068
    static void RemovePed(CPed* ped);              // 0x5CDC64
};

class CPickups {
public:
    static void ReInit(); // 0x3E418C
    static void RemoveUnnecessaryPickups(const CVector& pos,
                                         float radius); // 0x3E88F8
};

void CheckPoolsEmpty() asm("_ZN6CPools15CheckPoolsEmptyEv"); // 0x4F233C

// Pool layout TERAMATI: items +0x00, occupancy flags +0x08
// (signed byte, negative = free), size +0x10.
struct CPoolStub {
    void* m_pItems;
    int8* m_pFlags;
    int32 m_nSize;
};
extern CPoolStub* g_pPedPool asm("_ZN6CPools11ms_pPedPoolE");
extern CPoolStub* g_pVehiclePool asm("_ZN6CPools15ms_pVehiclePoolE");
extern CPoolStub* g_pObjectPool asm("_ZN6CPools14ms_pObjectPoolE");
extern CPoolStub* g_pDummyPool asm("_ZN6CPools13ms_pDummyPoolE");

class CPlayerPedData {
public:
    void DeAllocateData(); // 0x4F131C
};

class CGarages {
public:
    static bool IsModelIndexADoor(int32 modelIndex); // 0x3DAB58
    static bool IsPointWithinHideOutGarage(CVector& pos); // 0x3DA5DC
    static void StoreCarInNearestImpoundingGarage(
        CVehicle* vehicle); // 0x3DA860
};

class CGlass {
public:
    static void WindowRespondsToExplosion(CEntity* entity,
                                          CVector pos); // 0x6D1970
};

class Fx_c {
public:
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI); extern-only here, defined in
    // Fx.cpp (batch18 stub consistency).
    char m_pad0[0xA8];
    void TriggerWaterHydrant(CVector& pos); // 0x436504
};
VALIDATE_SIZE(Fx_c, 0xA8);
extern Fx_c g_fx; // 0xA062A8

class CCarCtrl {
public:
    static void SwitchVehicleToRealPhysics(CVehicle* vehicle); // 0x3B2D18
    static bool IsThisVehicleInteresting(CVehicle* vehicle);   // 0x3B0B64
    static void RemoveFromInterestingVehicleList(
        CVehicle* vehicle); // 0x3BED00
};

class CCrime {
public:
    static void ReportCrime(eCrimeType type, CEntity* victim,
                            CPed* ped); // 0x4C9E00
};

class CWeapon {
public:
    static void GenerateDamageEvent(CPed* ped, CEntity* attacker,
                                    eWeaponType weapon, int32 damage,
                                    ePedPieceTypes piece,
                                    int32 localDir); // 0x706888
};

// Event/response objects live on the original's stack; sizes
// here are padding only (BELUM TERBUKTI), ctors/dtors external.
class CEvent {
public:
    uint8 m_pad[0x60];
};
class CEventGroup {
public:
    void Add(CEvent& event, bool flag); // 0x4409A4
    void Flush(bool flag);              // 0x440830
};
class CPedGroup;
class CEventGlobalGroup : public CEventGroup {
public:
    void AddEventsToPed(CPed* ped);          // 0x441140
    void AddEventsToGroup(CPedGroup* group); // 0x4411CC
};
CEventGlobalGroup* GetEventGlobalGroup();  // 0x441028

class CEventDamage : public CEvent {
public:
    CEventDamage(CEntity* attacker, uint32 time, eWeaponType weapon,
                 ePedPieceTypes piece, uint8 localDir, bool flagA,
                 bool flagB); // 0x444628
    ~CEventDamage();          // 0x4446C8
    bool AffectsPed(CPed* ped) const; // 0x444BAC
};
class CPedDamageResponse {
public:
    uint8 m_pad[0x40];
};
class CPedDamageResponseCalculator {
public:
    uint8 m_pad[0x40];
    CPedDamageResponseCalculator(const CEntity* attacker, float damage,
                                 eWeaponType weapon,
                                 ePedPieceTypes piece,
                                 bool flag); // 0x443B58
    ~CPedDamageResponseCalculator();         // 0x443B70
    void ComputeDamageResponse(CPed* ped, CPedDamageResponse& response,
                               bool flag);   // 0x443B74
};
class CEventKnockOffBike : public CEvent {
public:
    CEventKnockOffBike(CVehicle* vehicle, const CVector& colSpeed,
                       const CVector& colNormal, float collisionImpulse,
                       float pedDamage, eWeaponType weaponUsed,
                       int8 dirn, int32 downTime, CPed* draggingPed,
                       bool wasDriver, bool force); // 0x448640
    ~CEventKnockOffBike(); // address from PLT in disasm
};
class CTask {
public:
    static void* operator new(std::size_t size); // 0x5D7414
    static void operator delete(void* ptr);
    uint8 m_pad[0x28];
};
class CTaskSimpleStandStill : public CTask {
public:
    CTaskSimpleStandStill(int32 time, bool flagA, bool flagB,
                          float radius); // 0x5EF660
};
class CEventScriptCommand : public CEvent {
public:
    CEventScriptCommand(int32 type, CTask* task, bool flag); // 0x449974
    ~CEventScriptCommand();                                  // 0x4499A0
};
class CTaskManager {
public:
    void* FindActiveTaskByType(int32 type) const; // 0x64E348
    void* GetActiveTask() const;                  // 0x64E274
};

class CPedIntelligence {
public:
    void ProcessAfterPreRender(); // 0x5BDC18
    void ProcessAfterProcCol();   // 0x5BDB00
};

class CPedGroupMembership {
public:
    bool IsFollower(const CPed* ped) const; // 0x5AB598
    CPed* GetLeader() const;                // 0x5AB860
};
class CPedGroups {
public:
    static uint8 ms_activeGroups[8]; // 0xC8C150
    static uint8 ms_groups[];        // 0xC89C20, stride 0x4A0
    static void* GetPedsGroup(const CPed* ped); // 0x5AE408
    static void Process();                      // 0x5B26B0
};

class CInformFriendsEventQueue {
public:
    static void Process(); // 0x4419DC
};
class CInformGroupEventQueue {
public:
    static void Process(); // 0x4421AC
};
class CReferences {
public:
    static void PruneAllReferencesInWorld(); // 0x4F404C
};
class CHID {
public:
    static int32 currentInstanceIndex; // 0x8BE728
};
class CLoadMonitor {
public:
    void StartTimer(ELoadType type); // 0x4D7398
    void EndTimer(ELoadType type);   // 0x4D73C4
};
extern CLoadMonitor g_LoadMonitor; // 0xBC24B0
class CVehicleRecording {
public:
    static void SaveOrRetrieveDataForThisFrame(); // 0x3EBD14
};
class IKChainManager_c {
public:
    void Update(float timeStep); // 0x5D338C
};
extern IKChainManager_c g_ikChainMan; // 0xC98340
class CMessages {
public:
    static void Process(); // 0x66B294
};
class CPedScriptedTaskRecord {
public:
    static void Process(); // 0x5C0080
};
class CPathFind {
public:
    int32 FindNodeClosestToCoors(CVector pos, uint8 type, float radius,
                                 bool a, bool b, bool c, bool d,
                                 bool e); // 0x3DC270
};
extern CPathFind ThePaths; // 0x9869C0
class CFireManager {
public:
    void StartFire(CEntity* entity, CEntity* creator, float strength,
                   uint8 flag, uint32 time, int8 type); // 0x4D48E0
    void StartFire(CVector pos, float strength, uint8 flag,
                   CEntity* creator, uint32 time, int8 type,
                   uint8 flagB); // 0x4D45B0
    int32 GetNumFiresInRange(CVector* pos, float radius); // 0x4D57E8
    void ExtinguishPoint(CVector pos, float radius);      // 0x4D4D8C
};
extern CFireManager gFireManager; // 0xBC12D8
class CExplosion {
public:
    static void RemoveAllExplosionsInArea(CVector pos,
                                          float radius); // 0x6FE3B8
};
class CShadows {
public:
    static void TidyUpShadows(); // 0x6E2528
};
class CTagManager {
public:
    static bool IsTag(const CEntity* entity);      // 0x430D58
    static uint8 GetAlpha(CEntity* entity);        // 0x430F88
    static void SetAlpha(CEntity* entity, uint8 alpha); // 0x430DCC
};
struct RpClump;
class CPedModelInfo {
public:
    // Returns the hit col model (m_pHitColModel).
    CColModel* AnimatePedColModelSkinned(RpClump* clump); // 0x45D8D0
};
class CCopPed;
class CWanted {
public:
    void RemovePursuitCop(CCopPed* cop); // 0x506A80
};
CPed* FindPlayerPed(int32 player);                 // 0x4EFAE0
CVehicle* FindPlayerVehicle(int32 player, bool flag); // 0x4EFDEC
CWanted* FindPlayerWanted(int32 player);           // 0x4F0454
CVector Multiply3x3(const CVector& vec, const CMatrix& matrix); // 0x538F38
CVector Multiply3x3(const CMatrix& matrix, const CVector& vec); // 0x538EF0
CVector operator*(const CMatrix& matrix, const CVector& vec);   // 0x53906C

extern char gString[];                    // 0xBC0CE8
extern uint8 gCurCamColVars;              // 0x8858BC, first byte used
extern int32 FilledColPointIndex;         // 0xC188D4
extern CColPoint gaTempSphereColPoints[]; // 0xC188D8
extern int32 MIs[];                       // 0xC18E58, PrintCarChanges
extern float WORLD_PLAYER_SHIFT_DAMPING;  // 0x8869A4

// Model-index globals (uint16, TERAMATI ldrh).
extern uint16 MI_FENCE, MI_FENCE2, MI_ATM, MI_FIRE_HYDRANT, MI_BUOY;
extern uint16 MI_PARKINGMETER, MI_PARKINGMETER2, MI_PHONEBOOTH1,
    MI_WASTEBIN, MI_BIN, MI_POSTBOX1, MI_NEWSSTAND, MI_TRAFFICCONE,
    MI_DUMP1, MI_ROADWORKBARRIER1, MI_ROADBLOCKFUCKEDCAR1,
    MI_ROADBLOCKFUCKEDCAR2, MI_BUSSIGN1, MI_NOPARKINGSIGN1,
    MI_PHONESIGN, MI_BOLLARDLIGHT, MI_PARKTABLE, MI_TELPOLE02,
    MI_PARKBENCH, MI_BARRIER1, MI_SINGLESTREETLIGHTS1,
    MI_SINGLESTREETLIGHTS2, MI_SINGLESTREETLIGHTS3,
    MI_TRAFFICLIGHTS_MIAMI, MI_TRAFFICLIGHTS_VEGAS,
    MI_TRAFFICLIGHTS_TWOVERTICAL, MI_TRAFFICLIGHTS_3,
    MI_TRAFFICLIGHTS_4, MI_TRAFFICLIGHTS_5, MI_MLAMPPOST,
    MI_STREETLAMP1, MI_STREETLAMP2;

// --- Statics storage ---
CPlayerInfo CWorld::Players[2];
uint8 CWorld::PlayerInFocus;
uint8 CWorld::bDoingCarCollisions;
uint8 CWorld::bNoMoreCollisionTorque;
uint8 CWorld::bIncludeDeadPeds;
uint8 CWorld::bIncludeCarTyres;
uint8 CWorld::bIncludeBikers;
uint8 CWorld::bForceProcessControl;
uint8 CWorld::bProcessCutsceneOnly;
uint8 CWorld::bSecondShift;
CEntity* CWorld::pIgnoreEntity;
float CWorld::fWeaponSpreadRate;
uint32 CWorld::ms_iProcessLineNumCrossings;
CVector CWorld::SnookerTableMax;
CVector CWorld::SnookerTableMin;
CSector CWorld::ms_aSectors[14400];
CRepeatSector CWorld::ms_aRepeatSectors[256];
CPtrListSingleLink CWorld::ms_aLodPtrLists[900];
CPtrListDoubleLink CWorld::ms_listMovingEntityPtrs;
CPtrListDoubleLink CWorld::ms_listObjectsWithControlCode;
uint16 CWorld::ms_nCurrentScanCode;
CColPoint CWorld::m_aTempColPts[32];

namespace {

// Raw field access into derived classes (see file header).
template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
T& Field(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        const_cast<char*>(static_cast<const char*>(base)) + offset);
}

int32 SectorCoord(float v) {
    return static_cast<int32>(std::floor(v / 50.0f + 60.0f));
}
int32 ClampSector(int32 v) { return v < 0 ? 0 : (v > 119 ? 119 : v); }
CSector& SectorAt(int32 x, int32 y) {
    return CWorld::ms_aSectors[ClampSector(y) * 120 + ClampSector(x)];
}
CRepeatSector& RepeatAt(int32 x, int32 y) {
    return CWorld::ms_aRepeatSectors[(x & 15) | ((y & 15) << 4)];
}

CVector Pos(const CEntity* entity) { return entity->GetPosition(); }

// Original inlined GetMatrix pattern.
CMatrix& Mat(CEntity* entity) { return entity->GetMatrix(); }

// Rw matrix sync pattern repeated throughout the original:
// if (m_pRwObject) { frame = rwObject->parent; update
// frame->matrix } UpdateRwFrame();
void UpdateRw(CEntity* entity) {
    if (entity->m_pRwObject) {
        void* frame = Field<void*>(entity->m_pRwObject, 0x8);
        auto* rwMatrix =
            reinterpret_cast<RwMatrixTag*>(static_cast<char*>(frame) + 0x20);
        if (entity->m_pMat)
            entity->m_pMat->UpdateRwMatrix(rwMatrix);
        else
            entity->m_transform.UpdateRwMatrix(rwMatrix);
    }
    entity->UpdateRwFrame();
}

bool IsPhysicalType(const CEntity* entity) {
    const int32 type = entity->GetType();
    return type >= 2 && type <= 4;
}

// Remove + RemoveFromMovingList (physical types) + delete.
void DeleteEntity(CEntity* entity) {
    entity->Remove();
    if (IsPhysicalType(entity))
        reinterpret_cast<CPhysical*>(entity)->RemoveFromMovingList();
    delete entity;
}

template <typename Fn>
void ForEachInList(CPtrList& list, Fn fn) {
    for (CPtrNode* node = list.m_pHead; node;) {
        CPtrNode* next = node->m_pNext;
        fn(static_cast<CEntity*>(node->m_pVoid));
        node = next;
    }
}

// Delete every entity in a list (node next taken first).
void DeleteList(CPtrList& list) {
    ForEachInList(list, [](CEntity* entity) { DeleteEntity(entity); });
}

// Model info helpers: flags +0x2C, col model +0x30 (TERAMATI).
void* ModelInfo(const CEntity* entity) {
    return CModelInfo::ms_modelInfoPtrs[entity->GetModelIndex()];
}
CColModel* ModelColModel(const CEntity* entity) {
    return Field<CColModel*>(ModelInfo(entity), 0x30);
}
float BoundRadius(const CEntity* entity) {
    // CColModel sphere bound radius at +0x24 (TERAMATI).
    return Field<float>(ModelColModel(entity), 0x24);
}

// Camera-ignore test shared by CameraToIgnoreThisObject and its
// inlined copies. Object-info byte at info+0x1E, info pointer
// packed at entity+0x1C4 (TERAMATI).
bool CameraIgnores(CEntity* entity) {
    if (CGarages::IsModelIndexADoor(entity->m_nModelIndex))
        return false;
    const uint8 byte =
        Field<uint8>(Field<void*>(entity, 0x1C4), 0x1E);
    const uint8 g = gCurCamColVars;
    if (byte == 3)
        return g < 10;
    if (byte == 2)
        return false;
    if (byte == 1)
        return g > 9;
    return true;
}

// Pool walk. Strides TERAMATI: ped 0x9C8, vehicle 0xC68,
// object 0x220, dummy 0x60.
template <typename Fn>
void ForEachPoolItem(CPoolStub* pool, std::size_t stride, bool reverse,
                     Fn fn) {
    const int32 size = pool->m_nSize;
    for (int32 i = 0; i < size; ++i) {
        const int32 index = reverse ? (size - 1 - i) : i;
        if (pool->m_pFlags[index] < 0)
            continue;
        void* item =
            static_cast<char*>(pool->m_pItems) + index * stride;
        if (item)
            fn(item);
    }
}

float Dist2D(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    return std::sqrt(dx * dx + dy * dy);
}
float Dist3D(const CVector& a, const CVector& b) {
    const float dx = a.x - b.x;
    const float dy = a.y - b.y;
    const float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

} // namespace

void CWorld::AdvanceCurrentScanCode() {
    if (ms_nCurrentScanCode == 0xFFFF) {
        ClearScanCodes();
        ms_nCurrentScanCode = 1;
    } else {
        ++ms_nCurrentScanCode;
    }
}
uint16 CWorld::GetCurrentScanCode() { return ms_nCurrentScanCode; }
CSector& CWorld::GetSector(int32 x, int32 y) { return SectorAt(x, y); }
CRepeatSector& CWorld::GetRepeatSector(int32 x, int32 y) {
    return RepeatAt(x, y);
}
CPtrListSingleLink& CWorld::GetLodPtrList(int32 x, int32 y) {
    return ms_aLodPtrLists[y * 30 + x];
}
CPtrListDoubleLink& CWorld::GetMovingEntityPtrList() {
    return ms_listMovingEntityPtrs;
}
CPtrListDoubleLink& CWorld::GetObjectsWithControlCodePtrList() {
    return ms_listObjectsWithControlCode;
}

void CWorld::ResetLineTestOptions() {
    bIncludeDeadPeds = 0;
    bIncludeCarTyres = 0;
    bIncludeBikers = 0;
    pIgnoreEntity = nullptr;
    fWeaponSpreadRate = 0.0f;
}

void CWorld::Initialise() {
    bDoingCarCollisions = 0;
    bNoMoreCollisionTorque = 0;
    bIncludeDeadPeds = 0;
    bIncludeCarTyres = 0;
    bIncludeBikers = 0;
    bForceProcessControl = 0;
    bProcessCutsceneOnly = 0;
    bSecondShift = 0;
    pIgnoreEntity = nullptr;
    fWeaponSpreadRate = 0.0f;
    CIplStore::Initialise();
}

void CWorld::ShutDown() {
    CIplStore::Shutdown();
    for (auto& list : ms_aLodPtrLists)
        DeleteList(list);
    for (auto& repeat : ms_aRepeatSectors)
        for (auto& list : repeat.m_ptrListArray)
            DeleteList(list);
    for (auto& sector : ms_aSectors) {
        DeleteList(sector.m_buildingPtrListArray);
        DeleteList(sector.m_dummyPtrListArray);
        sector.m_buildingPtrListArray.Flush();
        sector.m_dummyPtrListArray.Flush();
    }
    // Leftover-overlap diagnostics (strings TERAMATI).
    for (int32 i = 0; i < 14400; ++i) {
        CSector& sector = ms_aSectors[i];
        if (sector.m_buildingPtrListArray.m_pHead) {
            std::sprintf(gString,
                         "Building overlap list %d,%d not empty\n",
                         i % 120, i / 120);
            sector.m_buildingPtrListArray.Flush();
        }
        if (sector.m_dummyPtrListArray.m_pHead) {
            std::sprintf(gString, "Dummy overlap list %d,%d not empty\n",
                         i % 120, i / 120);
            sector.m_dummyPtrListArray.Flush();
        }
    }
    static const char* const kNames[3] = {
        "Vehicle overlap list %d,%d not empty\n",
        "Ped overlap list %d,%d not empty\n",
        "Object overlap list %d,%d not empty\n",
    };
    for (int32 i = 0; i < 256; ++i) {
        for (int32 j = 0; j < 3; ++j) {
            CPtrListDoubleLink& list = ms_aRepeatSectors[i].m_ptrListArray[j];
            if (list.m_pHead) {
                // QUIRK: still %120 and /120 for repeat sectors.
                std::sprintf(gString, kNames[j], i % 120, i / 120);
                list.Flush();
            }
        }
    }
    ms_listMovingEntityPtrs.Flush();
    ms_listObjectsWithControlCode.Flush();
    reinterpret_cast<CPlayerPedData*>(&Players[0].m_playerPedData)
        ->DeAllocateData();
    reinterpret_cast<CPlayerPedData*>(&Players[1].m_playerPedData)
        ->DeAllocateData();
}

void CWorld::Remove(CEntity* entity) {
    entity->Remove();
    if (IsPhysicalType(entity))
        reinterpret_cast<CPhysical*>(entity)->RemoveFromMovingList();
}

void CWorld::ClearForRestart() {
    if (CCutsceneMgr::ms_cutsceneLoadStatus == 2)
        CCutsceneMgr::DeleteCutsceneData();
    CProjectileInfo::RemoveAllProjectiles();
    CObject::DeleteAllTempObjects();
    CObject::DeleteAllMissionObjects();
    CPopulation::ConvertAllObjectsToDummyObjects();
    // Peds first, then vehicles (TERAMATI order).
    for (auto& repeat : ms_aRepeatSectors)
        DeleteList(repeat.m_ptrListArray[1]);
    for (auto& repeat : ms_aRepeatSectors)
        DeleteList(repeat.m_ptrListArray[0]);
    CPickups::ReInit();
    CheckPoolsEmpty();
}

void CWorld::Add(CEntity* entity) {
    if (entity->m_pRwObject) {
        void* frame = Field<void*>(entity->m_pRwObject, 0x8);
        auto* rwMatrix =
            reinterpret_cast<RwMatrixTag*>(static_cast<char*>(frame) + 0x20);
        if (entity->m_pMat)
            entity->m_pMat->UpdateRwMatrix(rwMatrix);
        else
            entity->m_transform.UpdateRwMatrix(rwMatrix);
        entity->UpdateRwFrame();
    }
    entity->Add();
    // QUIRK: predicate is ((type & 3) | 4) == 5 (building/dummy)
    // or static/static-waiting flags.
    const int32 type = entity->GetType();
    if (((type & 3) | 4) == 5 || entity->m_nFlags.bIsStatic ||
        entity->m_nFlags.bIsStaticWaitingForCollision)
        return;
    reinterpret_cast<CPhysical*>(entity)->AddToMovingList();
}

bool CWorld::CameraToIgnoreThisObject(CEntity* entity) {
    return CameraIgnores(entity);
}

void CWorld::ClearScanCodes() {
    for (auto& sector : ms_aSectors) {
        ForEachInList(sector.m_buildingPtrListArray,
                      [](CEntity* e) { e->m_nScanCode = 0; });
        ForEachInList(sector.m_dummyPtrListArray,
                      [](CEntity* e) { e->m_nScanCode = 0; });
    }
    for (auto& repeat : ms_aRepeatSectors)
        for (auto& list : repeat.m_ptrListArray)
            ForEachInList(list, [](CEntity* e) { e->m_nScanCode = 0; });
}

// --- Line of sight ---

bool CWorld::GetIsLineOfSightSectorListClear(CPtrList& list,
                                              const CColLine& line,
                                              bool seeThrough,
                                              bool checkCamera) {
    bool clear = true;
    ForEachInList(list, [&](CEntity* entity) {
        if (!clear || entity->m_nScanCode == ms_nCurrentScanCode)
            return;
        if (!entity->m_nFlags.bUsesCollision)
            return;
        // Scan code is set before the ignore check (TERAMATI).
        entity->m_nScanCode = ms_nCurrentScanCode;
        if (entity == pIgnoreEntity)
            return;
        if (checkCamera && CameraIgnores(entity))
            return;
        if (CCollision::TestLineOfSight(line, Mat(entity),
                                        entity->GetColModel(),
                                        seeThrough, false))
            clear = false;
    });
    return clear;
}

bool CWorld::GetIsLineOfSightSectorClear(CSector& sector,
                                         CRepeatSector& repeatSector,
                                         const CColLine& line,
                                         bool buildings, bool vehicles,
                                         bool peds, bool objects,
                                         bool dummies, bool seeThrough,
                                         bool shootThrough) {
    // shootThrough is forwarded only to the objects list, as its
    // checkCamera argument (TERAMATI).
    if (buildings &&
        !GetIsLineOfSightSectorListClear(sector.m_buildingPtrListArray,
                                         line, seeThrough, false))
        return false;
    if (vehicles &&
        !GetIsLineOfSightSectorListClear(repeatSector.m_ptrListArray[0],
                                         line, seeThrough, false))
        return false;
    if (peds &&
        !GetIsLineOfSightSectorListClear(repeatSector.m_ptrListArray[1],
                                         line, seeThrough, false))
        return false;
    if (objects &&
        !GetIsLineOfSightSectorListClear(repeatSector.m_ptrListArray[2],
                                         line, seeThrough, shootThrough))
        return false;
    if (dummies &&
        !GetIsLineOfSightSectorListClear(sector.m_dummyPtrListArray, line,
                                         seeThrough, false))
        return false;
    return true;
}

namespace {

// Sector DDA shared by GetIsLineOfSightClear/ProcessLineOfSight
// (TERAMATI; the original inlines it in both). Callback returns
// false to stop early.
template <typename Fn>
void TraverseLineSectors(const CVector& start, const CVector& end,
                         Fn fn) {
    const int32 sx1 = SectorCoord(start.x);
    const int32 sy1 = SectorCoord(start.y);
    const int32 sx2 = SectorCoord(end.x);
    const int32 sy2 = SectorCoord(end.y);
    auto visit = [&](int32 x, int32 y) {
        return fn(SectorAt(x, y), RepeatAt(x, y));
    };
    if (sx1 == sx2 && sy1 == sy2) {
        visit(sx1, sy1);
        return;
    }
    if (sx1 == sx2) {
        const int32 step = sy2 > sy1 ? 1 : -1;
        for (int32 y = sy1;; y += step) {
            if (!visit(sx1, y) || y == sy2)
                break;
        }
        return;
    }
    if (sy1 == sy2) {
        const int32 step = sx2 > sx1 ? 1 : -1;
        for (int32 x = sx1;; x += step) {
            if (!visit(x, sy1) || x == sx2)
                break;
        }
        return;
    }
    const float slope = (end.y - start.y) / (end.x - start.x);
    const int32 stepX = sx2 > sx1 ? 1 : -1;
    int32 yPrev = sy1;
    for (int32 x = sx1;; x += stepX) {
        int32 yEnd;
        if (x == sx2) {
            yEnd = sy2;
        } else if (stepX > 0) {
            // Right edge of column x.
            yEnd = SectorCoord(start.y +
                               slope * ((x - 59) * 50.0f - start.x));
        } else {
            // Left edge of column x.
            yEnd = SectorCoord(start.y +
                               slope * ((x - 60) * 50.0f - start.x));
        }
        const int32 stepY = yEnd > yPrev ? 1 : -1;
        for (int32 y = yPrev;; y += stepY) {
            if (!visit(x, y))
                return;
            if (y == yEnd)
                break;
        }
        if (x == sx2)
            break;
        yPrev = yEnd;
    }
}

} // namespace

bool CWorld::GetIsLineOfSightClear(const CVector& start,
                                   const CVector& end, bool buildings,
                                   bool vehicles, bool peds,
                                   bool objects, bool dummies,
                                   bool seeThrough, bool shootThrough) {
    AdvanceCurrentScanCode();
    const CColLine line(start, end);
    bool clear = true;
    TraverseLineSectors(start, end, [&](CSector& sector,
                                        CRepeatSector& repeat) {
        clear = GetIsLineOfSightSectorClear(
            sector, repeat, line, buildings, vehicles, peds, objects,
            dummies, seeThrough, shootThrough);
        return clear;
    });
    return clear;
}

bool CWorld::ProcessLineOfSightSectorList(CPtrList& list,
                                          const CColLine& line,
                                          CColPoint& colPoint,
                                          float& dist, CEntity*& entity,
                                          bool seeThrough,
                                          bool shootThrough, bool extra) {
    // Temporary tyre model, prepared only when the first entity
    // is a vehicle and bIncludeCarTyres is set (TERAMATI).
    CColModel tempModel;
    CCollisionData tempData;
    CColSphere tempSpheres[6];
    bool useTyres = false;
    if (bIncludeCarTyres && list.m_pHead) {
        auto* first = static_cast<CEntity*>(list.m_pHead->m_pVoid);
        if (first->GetType() == 2) {
            useTyres = true;
            tempModel.m_pColData = &tempData;
            tempData.m_pSphereArray = tempSpheres;
            tempData.m_nNoOfSpheres = 6;
            tempData.m_nNoOfBoxes = 0;
            tempData.m_nNoOfTriangles = 0;
        }
    }
    const bool includeDead = bIncludeDeadPeds && list.m_pHead &&
        static_cast<CEntity*>(list.m_pHead->m_pVoid)->GetType() == 3;
    const bool includeBikers = bIncludeBikers && list.m_pHead &&
        static_cast<CEntity*>(list.m_pHead->m_pVoid)->GetType() == 3;
    float localDist = dist;
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode || e == pIgnoreEntity)
            return;
        if (!includeDead && !includeBikers &&
            !e->m_nFlags.bUsesCollision)
            return;
        if (shootThrough && CameraIgnores(e))
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        float entityDist = dist;
        CColModel* colModel = nullptr;
        if (e->GetType() == 3) {
            if (!e->m_nFlags.bUsesCollision &&
                !Field<void*>(e, 0x150)) { // m_pAttachToEntity
                const bool deadOk =
                    includeDead &&
                    !reinterpret_cast<CPed*>(e)->IsAlive();
                const bool bikerOk =
                    includeBikers &&
                    (Field<uint8>(e, 0x592) & 0x10); // name BELUM
                if (!deadOk && !bikerOk)
                    goto tyreCheck;
            }
            colModel = reinterpret_cast<CPedModelInfo*>(ModelInfo(e))
                           ->AnimatePedColModelSkinned(
                               reinterpret_cast<RpClump*>(e->m_pRwObject));
            if (!colModel)
                goto tyreCheck;
        } else {
            if (!e->m_nFlags.bUsesCollision)
                goto tyreCheck;
            colModel = &e->GetColModel();
            if (!colModel->m_pColData)
                goto tyreCheck;
        }
        {
            // Weapon spread expands the bounding volume, then
            // restores it exactly (TERAMATI).
            float spread = 0.0f;
            if (fWeaponSpreadRate > 0.0f) {
                spread = fWeaponSpreadRate *
                         Dist3D(Pos(e), line.m_vecStart);
                colModel->m_boxBound.m_vecMin.x -= spread;
                colModel->m_boxBound.m_vecMin.y -= spread;
                colModel->m_boxBound.m_vecMin.z -= spread;
                colModel->m_boxBound.m_vecMax.x += spread;
                colModel->m_boxBound.m_vecMax.y += spread;
                colModel->m_boxBound.m_vecMax.z += spread;
                colModel->m_sphereBound.m_fRadius += spread;
                if (colModel->m_pColData)
                    for (int32 i = 0;
                         i < colModel->m_pColData->m_nNoOfSpheres; ++i)
                        colModel->m_pColData->m_pSphereArray[i]
                            .m_fRadius += spread;
            }
            const bool hit = CCollision::ProcessLineOfSight(
                line, Mat(e), *colModel, colPoint, entityDist,
                seeThrough, extra);
            if (spread != 0.0f) {
                colModel->m_boxBound.m_vecMin.x += spread;
                colModel->m_boxBound.m_vecMin.y += spread;
                colModel->m_boxBound.m_vecMin.z += spread;
                colModel->m_boxBound.m_vecMax.x -= spread;
                colModel->m_boxBound.m_vecMax.y -= spread;
                colModel->m_boxBound.m_vecMax.z -= spread;
                colModel->m_sphereBound.m_fRadius -= spread;
                if (colModel->m_pColData)
                    for (int32 i = 0;
                         i < colModel->m_pColData->m_nNoOfSpheres; ++i)
                        colModel->m_pColData->m_pSphereArray[i]
                            .m_fRadius -= spread;
            }
            if (hit) {
                entity = e;
                ms_iProcessLineNumCrossings +=
                    CCollision::ms_iProcessLineNumCrossings;
                if (entityDist < localDist)
                    localDist = entityDist;
            }
        }
    tyreCheck:
        if (!useTyres)
            return;
        // Virtual slot 44: fills the temp model with tyre
        // spheres, returns whether to test (name BELUM TERBUKTI).
        using TyreFn = bool (*)(CEntity*, CColModel*);
        auto tyreFn = reinterpret_cast<TyreFn>(
            Field<void*>(Field<void*>(e, 0), 44 * sizeof(void*)));
        if (!tyreFn(e, &tempModel))
            return;
        CColPoint tempColPoint;
        float tempDist = dist;
        if (!CCollision::ProcessLineOfSight(line, Mat(e), tempModel,
                                            tempColPoint, tempDist,
                                            false, extra))
            return;
        ms_iProcessLineNumCrossings +=
            CCollision::ms_iProcessLineNumCrossings;
        if (tempDist < localDist) {
            localDist = tempDist;
            colPoint = tempColPoint;
            entity = e;
            return;
        }
        // Angle acceptance (TERAMATI): hit on the far side of
        // the vehicle centre relative to line direction.
        const CVector dir(line.m_vecEnd.x - line.m_vecStart.x,
                          line.m_vecEnd.y - line.m_vecStart.y,
                          line.m_vecEnd.z - line.m_vecStart.z);
        const CMatrix& mat = Mat(e);
        const float dot1 = dir.x * mat.xx + dir.y * mat.yx +
                           dir.z * mat.zx;
        const CVector rel = [&] {
            const CVector p = Pos(e);
            return CVector(tempColPoint.m_vecPosition.x - p.x,
                           tempColPoint.m_vecPosition.y - p.y,
                           tempColPoint.m_vecPosition.z - p.z);
        }();
        const float dot2 = rel.x * mat.xx + rel.y * mat.yx +
                           rel.z * mat.zx;
        const float dirLen =
            std::sqrt(dir.x * dir.x + dir.y * dir.y + dir.z * dir.z);
        if (((dot1 < 0.0f && dot2 > 0.0f) ||
             (dot1 > 0.0f && dot2 < 0.0f)) &&
            std::fabs(dot1) / dirLen > 0.5f) {
            colPoint = tempColPoint;
            entity = e;
        }
    });
    tempModel.m_pColData = nullptr;
    if (localDist < dist) {
        dist = localDist;
        return true;
    }
    return false;
}

bool CWorld::ProcessLineOfSightSector(
    CSector& sector, CRepeatSector& repeatSector, const CColLine& line,
    CColPoint& colPoint, float& dist, CEntity*& entity, bool buildings,
    bool vehicles, bool peds, bool objects, bool dummies,
    bool seeThrough, bool shootThrough, bool extra) {
    const uint8 savedDead = bIncludeDeadPeds;
    const uint8 savedBikers = bIncludeBikers;
    const float savedSpread = fWeaponSpreadRate;
    bIncludeDeadPeds = 0;
    bIncludeBikers = 0;
    fWeaponSpreadRate = 0.0f;
    float localDist = dist;
    if (buildings)
        ProcessLineOfSightSectorList(sector.m_buildingPtrListArray, line,
                                     colPoint, localDist, entity,
                                     seeThrough, false, extra);
    // QUIRK: a negative spread rate is restored as 0.
    if (savedSpread > 0.0f)
        fWeaponSpreadRate = savedSpread;
    if (vehicles)
        ProcessLineOfSightSectorList(repeatSector.m_ptrListArray[0], line,
                                     colPoint, localDist, entity,
                                     seeThrough, false, extra);
    if (peds) {
        if (savedDead)
            bIncludeDeadPeds = 1;
        if (savedBikers)
            bIncludeBikers = 1;
        ProcessLineOfSightSectorList(repeatSector.m_ptrListArray[1], line,
                                     colPoint, localDist, entity,
                                     seeThrough, false, extra);
        bIncludeDeadPeds = 0;
        bIncludeBikers = 0;
    }
    if (objects)
        ProcessLineOfSightSectorList(repeatSector.m_ptrListArray[2], line,
                                     colPoint, localDist, entity,
                                     seeThrough, shootThrough, extra);
    if (dummies)
        ProcessLineOfSightSectorList(sector.m_dummyPtrListArray, line,
                                     colPoint, localDist, entity,
                                     seeThrough, false, extra);
    // QUIRK: restored as normalised bools.
    bIncludeDeadPeds = savedDead ? 1 : 0;
    bIncludeBikers = savedBikers ? 1 : 0;
    if (localDist < dist) {
        dist = localDist;
        return true;
    }
    return false;
}

bool CWorld::ProcessLineOfSight(const CVector& start, const CVector& end,
                                CColPoint& colPoint, CEntity*& entity,
                                bool buildings, bool vehicles, bool peds,
                                bool objects, bool dummies,
                                bool seeThrough, bool shootThrough,
                                bool extra) {
    AdvanceCurrentScanCode();
    ms_iProcessLineNumCrossings = 0;
    entity = nullptr;
    float dist = 1.0f;
    const CColLine line(start, end);
    TraverseLineSectors(start, end, [&](CSector& sector,
                                        CRepeatSector& repeat) {
        ProcessLineOfSightSector(sector, repeat, line, colPoint, dist,
                                 entity, buildings, vehicles, peds,
                                 objects, dummies, seeThrough,
                                 shootThrough, extra);
        return true;
    });
    return dist < 1.0f;
}

// --- Vertical line ---

bool CWorld::ProcessVerticalLineSectorList(CPtrList& list,
                                           const CColLine& line,
                                           CColPoint& colPoint,
                                           float& dist, CEntity*& entity,
                                           bool seeThrough,
                                           CStoredCollPoly* storedPoly) {
    float localDist = dist;
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode ||
            !e->m_nFlags.bUsesCollision || e == pIgnoreEntity)
            return;
        // Scan code set after the ignore check here (TERAMATI;
        // opposite order to the LOS list).
        e->m_nScanCode = ms_nCurrentScanCode;
        float entityDist = localDist;
        if (CCollision::ProcessVerticalLine(line, Mat(e),
                                            e->GetColModel(), colPoint,
                                            entityDist, seeThrough,
                                            false, storedPoly)) {
            entity = e;
            ms_iProcessLineNumCrossings +=
                CCollision::ms_iProcessLineNumCrossings;
            if (entityDist < localDist)
                localDist = entityDist;
        }
    });
    if (localDist < dist) {
        dist = localDist;
        return true;
    }
    return false;
}

bool CWorld::ProcessVerticalLineSector(
    CSector& sector, CRepeatSector& repeatSector, const CColLine& line,
    CColPoint& colPoint, CEntity*& entity, bool buildings, bool vehicles,
    bool peds, bool objects, bool dummies, bool seeThrough,
    CStoredCollPoly* storedPoly) {
    float dist = 1.0f;
    if (buildings)
        ProcessVerticalLineSectorList(sector.m_buildingPtrListArray, line,
                                      colPoint, dist, entity, seeThrough,
                                      storedPoly);
    if (vehicles)
        ProcessVerticalLineSectorList(repeatSector.m_ptrListArray[0], line,
                                      colPoint, dist, entity, seeThrough,
                                      storedPoly);
    if (peds)
        ProcessVerticalLineSectorList(repeatSector.m_ptrListArray[1], line,
                                      colPoint, dist, entity, seeThrough,
                                      storedPoly);
    if (objects)
        ProcessVerticalLineSectorList(repeatSector.m_ptrListArray[2], line,
                                      colPoint, dist, entity, seeThrough,
                                      storedPoly);
    if (dummies)
        ProcessVerticalLineSectorList(sector.m_dummyPtrListArray, line,
                                      colPoint, dist, entity, seeThrough,
                                      storedPoly);
    return dist < 1.0f;
}

bool CWorld::ProcessVerticalLine(const CVector& pos, float distZ,
                                 CColPoint& colPoint, CEntity*& entity,
                                 bool buildings, bool vehicles, bool peds,
                                 bool objects, bool dummies,
                                 bool seeThrough,
                                 CStoredCollPoly* storedPoly) {
    AdvanceCurrentScanCode();
    ms_iProcessLineNumCrossings = 0;
    const CColLine line(pos, CVector(pos.x, pos.y, distZ));
    return ProcessVerticalLineSector(
        SectorAt(SectorCoord(pos.x), SectorCoord(pos.y)),
        RepeatAt(SectorCoord(pos.x), SectorCoord(pos.y)), line, colPoint,
        entity, buildings, vehicles, peds, objects, dummies, seeThrough,
        storedPoly);
}

bool CWorld::ProcessVerticalLineSectorList_FillGlobeColPoints(
    CPtrList& list, const CColLine& line, CEntity*& entity,
    bool seeThrough, CStoredCollPoly* storedPoly) {
    (void)entity;     // QUIRK: unused in the original
    (void)storedPoly; // QUIRK: unused in the original
    CColLine localLine = line;
    const float dz = line.m_vecEnd.z - line.m_vecStart.z;
    const float step = dz < 0.0f ? -0.1f : 0.1f;
    ForEachInList(list, [&](CEntity* e) {
        bool retry = true;
        while (retry) {
            retry = false;
            if (e->m_nScanCode == ms_nCurrentScanCode ||
                !e->m_nFlags.bUsesCollision)
                return;
            e->m_nScanCode = ms_nCurrentScanCode;
            CColPoint tempColPoint;
            float dist = 1.0f;
            if (!CCollision::ProcessVerticalLine(
                    localLine, Mat(e), e->GetColModel(), tempColPoint,
                    dist, seeThrough, false, nullptr))
                return;
            if (FilledColPointIndex >= 32)
                return;
            localLine.m_vecStart = tempColPoint.m_vecPosition;
            const float remaining =
                localLine.m_vecEnd.z - localLine.m_vecStart.z;
            if ((dz < 0.0f && remaining < 0.0f) ||
                (dz >= 0.0f && remaining > 0.0f)) {
                gaTempSphereColPoints[FilledColPointIndex++] =
                    tempColPoint;
                e->m_nScanCode = ms_nCurrentScanCode - 1;
                retry = true;
            }
            localLine.m_vecStart.z += step;
        }
    });
    return FilledColPointIndex > 0;
}

bool CWorld::ProcessVerticalLineSector_FillGlobeColPoints(
    CSector& sector, CRepeatSector& repeatSector, const CColLine& line,
    CEntity*& entity, bool buildings, bool vehicles, bool peds,
    bool objects, bool dummies, bool seeThrough,
    CStoredCollPoly* storedPoly) {
    bool result = false;
    if (buildings)
        result |= ProcessVerticalLineSectorList_FillGlobeColPoints(
            sector.m_buildingPtrListArray, line, entity, seeThrough,
            storedPoly);
    if (vehicles)
        result |= ProcessVerticalLineSectorList_FillGlobeColPoints(
            repeatSector.m_ptrListArray[0], line, entity, seeThrough,
            storedPoly);
    if (peds)
        result |= ProcessVerticalLineSectorList_FillGlobeColPoints(
            repeatSector.m_ptrListArray[1], line, entity, seeThrough,
            storedPoly);
    if (objects)
        result |= ProcessVerticalLineSectorList_FillGlobeColPoints(
            repeatSector.m_ptrListArray[2], line, entity, seeThrough,
            storedPoly);
    if (dummies)
        result |= ProcessVerticalLineSectorList_FillGlobeColPoints(
            sector.m_dummyPtrListArray, line, entity, seeThrough,
            storedPoly);
    return result;
}

bool CWorld::ProcessVerticalLine_FillGlobeColPoints(
    const CVector& pos, float distZ, CEntity*& entity, bool buildings,
    bool vehicles, bool peds, bool objects, bool dummies, bool seeThrough,
    CStoredCollPoly* storedPoly) {
    AdvanceCurrentScanCode();
    FilledColPointIndex = 0;
    const CColLine line(pos, CVector(pos.x, pos.y, distZ));
    return ProcessVerticalLineSector_FillGlobeColPoints(
        SectorAt(SectorCoord(pos.x), SectorCoord(pos.y)),
        RepeatAt(SectorCoord(pos.x), SectorCoord(pos.y)), line, entity,
        buildings, vehicles, peds, objects, dummies, seeThrough,
        storedPoly);
}

float CWorld::FindGroundZForCoord(float x, float y) {
    CColPoint colPoint;
    CEntity* entity = nullptr;
    const bool hit = ProcessVerticalLine(
        CVector(x, y, 1000.0f), -1000.0f, colPoint, entity, true, false,
        false, false, true, false, nullptr);
    return hit ? colPoint.m_vecPosition.z : 20.0f;
}

float CWorld::FindGroundZFor3DCoord(float x, float y, float z,
                                    bool* found, CEntity** entity) {
    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    const bool hit = ProcessVerticalLine(
        CVector(x, y, z), -1000.0f, colPoint, hitEntity, true, false,
        false, false, false, false, nullptr);
    if (hit) {
        if (found)
            *found = true;
        if (entity)
            *entity = hitEntity;
        return colPoint.m_vecPosition.z;
    }
    if (found)
        *found = false;
    if (entity)
        *entity = nullptr;
    return 0.0f;
}

float CWorld::FindRoofZFor3DCoord(float x, float y, float z,
                                  bool* found) {
    CColPoint colPoint;
    CEntity* entity = nullptr;
    const bool hit = ProcessVerticalLine(
        CVector(x, y, z), 1000.0f, colPoint, entity, true, false, false,
        false, true, false, nullptr);
    if (found)
        *found = hit;
    return hit ? colPoint.m_vecPosition.z : 20.0f;
}

float CWorld::FindLowestZForCoord(float x, float y) {
    CColPoint colPoint;
    CEntity* entity = nullptr;
    const bool hit = ProcessVerticalLine(
        CVector(x, y, -1000.0f), 1000.0f, colPoint, entity, true, false,
        false, false, true, false, nullptr);
    return hit ? colPoint.m_vecPosition.z : 20.0f;
}

// --- Explosion ---

void CWorld::TriggerExplosion(const CVector& pos, float radius,
                              float threshold, CEntity* entityA,
                              CEntity* entityB, bool flag, float scale) {
    const int32 x1 = SectorCoord(pos.x - radius);
    const int32 x2 = SectorCoord(pos.x + radius);
    const int32 y1 = SectorCoord(pos.y - radius);
    const int32 y2 = SectorCoord(pos.y + radius);
    for (int32 y = y1; y <= y2; ++y)
        for (int32 x = x1; x <= x2; ++x)
            for (auto& list : RepeatAt(x, y).m_ptrListArray)
                TriggerExplosionSectorList(list, pos, radius, threshold,
                                           entityA, entityB, flag, scale);
}

void CWorld::TriggerExplosionSectorList(CPtrList& list,
                                        const CVector& pos, float radius,
                                        float threshold, CEntity* entityA,
                                        CEntity* entityB, bool flag,
                                        float scale) {
    ForEachInList(list, [&](CEntity* e) {
        const CVector entityPos = Pos(e);
        const CVector delta(entityPos.x - pos.x, entityPos.y - pos.y,
                            entityPos.z - pos.z);
        const float dist = std::sqrt(delta.x * delta.x +
                                     delta.y * delta.y +
                                     delta.z * delta.z);
        if (dist >= radius)
            return;
        const int32 type = e->GetType();
        if (type == 4)
            reinterpret_cast<CObject*>(e)->TryToExplode();
        // Physical flags +0x64: bit23 bIgnoresExplosions (name
        // from Physical.h placeholder, INFERENSI).
        const uint32 physicalFlags = Field<uint32>(e, 0x64);
        if (physicalFlags & (1u << 23))
            return;
        if (type == 3 && (Field<uint8>(e, 0x585) & 1))
            return;
        float factor = 300.0f;
        const bool isStatic = e->m_nFlags.bIsStatic ||
                              e->m_nFlags.bIsStaticWaitingForCollision;
        if (isStatic) {
            bool handled = false;
            if (type == 4 && !(physicalFlags & (1u << 2))) {
                void* objectInfo = Field<void*>(e, 0x1C4);
                const float infoField = Field<float>(objectInfo, 0x14);
                if (infoField < threshold ||
                    e->m_nModelIndex == MI_FENCE ||
                    e->m_nModelIndex == MI_FENCE2) {
                    // Glass check: model-info vtable slot 2
                    // (AsAtomicModelInfoPtr, INFERENSI), atomic
                    // type bits 11-14 == 4.
                    using AsAtomicFn = void* (*)(void*);
                    void* modelInfo = ModelInfo(e);
                    auto asAtomic = reinterpret_cast<AsAtomicFn>(
                        Field<void*>(Field<void*>(modelInfo, 0),
                                     2 * sizeof(void*)));
                    void* atomic = asAtomic(modelInfo);
                    if (atomic &&
                        ((Field<uint16>(atomic, 0x2C) & 0x7000) | 0x800) ==
                            0x2800) {
                        CGlass::WindowRespondsToExplosion(e, pos);
                        handled = true;
                    } else {
                        e->SetIsStatic(false);
                        reinterpret_cast<CPhysical*>(e)->AddToMovingList();
                        if (e->m_nModelIndex == MI_FIRE_HYDRANT &&
                            !(Field<uint8>(e, 0x1A4) & 0x40)) {
                            CVector hydrantPos = entityPos;
                            g_fx.TriggerWaterHydrant(hydrantPos);
                        } else if (!Field<uint8>(objectInfo, 0x1F)) {
                            // fallthrough sets the flag below
                        }
                        Field<uint32>(e, 0x1A4) |= 0x40;
                        handled = true;
                    }
                }
            }
            if (!handled && type != 4 && e->m_nFlags.bUsesCollision) {
                e->SetIsStatic(false);
                reinterpret_cast<CPhysical*>(e)->AddToMovingList();
            }
            if (type == 4) {
                if (e->m_nModelIndex == MI_ATM &&
                    reinterpret_cast<CEntity*>(FindPlayerPed(-1)) ==
                        entityB)
                    Field<float>(e, 0x1B8) -= 2.0f * 300.0f; // m_fHealth
                if (e->m_nFlags.bIsStatic ||
                    e->m_nFlags.bIsStaticWaitingForCollision) {
                    factor = std::min(2.0f * (radius - dist) / radius,
                                      1.0f) *
                             300.0f;
                    reinterpret_cast<CObject*>(e)->ObjectDamage(
                        factor, nullptr, nullptr, entityB,
                        static_cast<eWeaponType>(51));
                }
            }
        }
        // Force section: usesCollision and not static/waiting.
        if (!e->m_nFlags.bUsesCollision || e->m_nFlags.bIsStatic ||
            e->m_nFlags.bIsStaticWaitingForCollision)
            return;
        // batch58: fmaxnm/fminnm orig (0x50B3A4/0x50B3C0/
        // 0x50B3D4), bukan std::max/min: NaN dibuang ke
        // operand lain, std::max/min mempertahankannya.
        const float invDist = 1.0f / std::fmax(dist, 0.01f);
        CVector dir(delta.x * invDist, delta.y * invDist,
                    std::fmax(delta.z * invDist, 0.0f));
        const float ratio =
            std::fmin(2.0f * (radius - dist) / radius, 1.0f);
        factor = ratio;
        const float mass = Field<float>(e, 0xB0); // m_fMass
        float forceMag = ratio * scale * (mass / 1400.0f);
        auto* physical = reinterpret_cast<CPhysical*>(e);
        if (type == 4) {
            if (physicalFlags & 0x84) { // bits 2 and 7
                reinterpret_cast<CObject*>(e)->ObjectDamage(
                    ratio * 300.0f, nullptr, nullptr, entityB,
                    static_cast<eWeaponType>(51));
                return;
            }
            if (dir.z < 0.1f)
                dir.z = 0.2f;
            const CVector moveSpeed = Field<CVector>(e, 0x68);
            const float dot = moveSpeed.x * dir.x + moveSpeed.y * dir.y +
                              moveSpeed.z * dir.z;
            // batch58 TERAMATI disasm orig 0x50B510-0x50B52C:
            // yang dibandingkan/dikurangkan mass*dot,
            // bukan dir.z*dot rev lama.
            if (mass * dot > forceMag * 4.0f)
                forceMag = std::fmax(forceMag - mass * dot, 0.0f);
            const CVector moveForce(dir.x * forceMag,
                                    dir.y * forceMag,
                                    dir.z * forceMag);
            physical->ApplyMoveForce(moveForce);
            const float turnMass = Field<float>(e, 0xB4);
            // batch58 TERAMATI disasm orig 0x50B558-0x50B59C:
            // turnForce = moveForce *
            // fminnm(turnMass/mass, scale) (slot stack dir
            // ditimpa moveForce sebelum dibaca lagi), bukan
            // dir*turnRatio rev lama. Batch57 explosion
            // mass=0: orig force (0,0,0), rev NaN
            // (dir.z 0.2 * std::min(0/0,1)=NaN).
            const float turnRatio = std::fmin(turnMass / mass, scale);
            const float sphereRadius = BoundRadius(e);
            physical->ApplyTurnForce(
                CVector(moveForce.x * turnRatio,
                        moveForce.y * turnRatio,
                        moveForce.z * turnRatio),
                CVector(0.0f, 0.0f, sphereRadius * 0.5f));
            reinterpret_cast<CObject*>(e)->ObjectDamage(
                ratio * 300.0f, nullptr, nullptr, entityB,
                static_cast<eWeaponType>(51));
            return;
        }
        if (type == 2) {
            // Bike knock-off: vehicle field +0x738 == 10 and a
            // driver at +0x5A0 (names BELUM TERBUKTI).
            if (Field<int32>(e, 0x738) == 10 && Field<void*>(e, 0x5A0)) {
                auto* driver =
                    static_cast<CEntity*>(Field<void*>(e, 0x5A0));
                CEventKnockOffBike event(
                    reinterpret_cast<CVehicle*>(e),
                    Field<CVector>(e, 0x68), dir, 0.0f, 0.0f,
                    static_cast<eWeaponType>(51), int8(0), 0, nullptr,
                    true, false);
                auto* intelligence = Field<void*>(driver, 0x538);
                reinterpret_cast<CEventGroup*>(
                    static_cast<char*>(intelligence) + 0xC8)
                    ->Add(event, false);
                const CVector2D dir2D(dir.x, dir.y);
                const int32 localDir =
                    reinterpret_cast<CPed*>(driver)->GetLocalDirection(
                        dir2D);
                CWeapon::GenerateDamageEvent(
                    reinterpret_cast<CPed*>(driver), e,
                    static_cast<eWeaponType>(51),
                    static_cast<int32>(ratio * 1100.0f * scale),
                    static_cast<ePedPieceTypes>(3), localDir);
            }
            if (e->GetStatus() == 2)
                CCarCtrl::SwitchVehicleToRealPhysics(
                    reinterpret_cast<CVehicle*>(e));
            reinterpret_cast<CVehicle*>(e)->InflictDamage(
                entityB, static_cast<eWeaponType>(51),
                ratio * 1100.0f * scale, CVector(0.0f, 0.0f, 0.0f));
            if (flag && Field<uint16>(e, 0x666))
                Field<uint16>(e, 0x666) =
                    static_cast<uint16>(Field<uint16>(e, 0x666) / 10 + 1);
            // Sphere/box push (TERAMATI).
            const CMatrix& mat = Mat(e);
            const CVector localDir = Multiply3x3(
                CVector(-delta.x, -delta.y, -delta.z), mat);
            CColSphere sphere;
            sphere.Set(dist, localDir, 255, 0, 0);
            CColModel& colModel = e->GetColModel();
            CColBox box;
            box.Set(colModel.m_boxBound.m_vecMin,
                    colModel.m_boxBound.m_vecMax, 255, 0, 0);
            CColPoint colPoint;
            float sphereDist = 100000.0f;
            CVector worldOffset(0.0f, 0.0f, 0.0f);
            CVector negNormal(0.0f, 0.0f, 0.0f);
            if (CCollision::ProcessSphereBox(sphere, box, colPoint,
                                             sphereDist)) {
                worldOffset =
                    Multiply3x3(mat, colPoint.m_vecPosition);
                negNormal = Multiply3x3(
                    mat, CVector(-colPoint.m_vecNormal.x,
                                 -colPoint.m_vecNormal.y,
                                 -colPoint.m_vecNormal.z));
                if (negNormal.z < -0.2f)
                    negNormal.z = -0.2f;
                else if (negNormal.z < 0.2f && negNormal.z > 0.0f)
                    negNormal.z += 0.2f;
                const CVector hitWorld(entityPos.x + worldOffset.x,
                                       entityPos.y + worldOffset.y,
                                       entityPos.z + worldOffset.z);
                const float dist2 = Dist3D(hitWorld, pos);
                float ratio2 =
                    std::min(2.0f * (radius - dist2) / radius, 1.0f);
                if (e == entityA)
                    ratio2 *= 0.2f;
                float mag = std::min(mass / 3000.0f, 1.0f) * threshold *
                            ratio2;
                const CVector speed = physical->GetSpeed(worldOffset);
                const float dot =
                    mass * (speed.x * negNormal.x +
                            speed.y * negNormal.y +
                            speed.z * negNormal.z);
                if (dot > mag * 3.0f)
                    mag = std::max(mag - dot, 0.0f);
                if (!(physicalFlags & (1u << 2)))
                    physical->ApplyForce(
                        CVector(negNormal.x * mag, negNormal.y * mag,
                                negNormal.z * mag),
                        worldOffset, true);
            }
            if (Field<int32>(e, 0x738) == 4) {
                // Virtual slot 57 (name BELUM TERBUKTI).
                using Fn = void (*)(CEntity*, int32, CEntity*, float,
                                    CVector*, CVector*, int32);
                auto fn = reinterpret_cast<Fn>(
                    Field<void*>(Field<void*>(e, 0),
                                 57 * sizeof(void*)));
                CVector hitPos(entityPos.x + worldOffset.x,
                               entityPos.y + worldOffset.y,
                               entityPos.z + worldOffset.z);
                CVector negLocal(-localDir.x, -localDir.y, -localDir.z);
                fn(e, 0, entityB, 1000.0f, &hitPos, &negLocal, 51);
            }
            return;
        }
        if (type == 3) {
            const CVector2D negDir(-dir.x, -dir.y);
            const int32 localDir =
                reinterpret_cast<CPed*>(e)->GetLocalDirection(negDir);
            void* attach = Field<void*>(e, 0x150);
            const bool attachedToVehicle =
                attach && Field<uint8>(attach, 0x5A) == 0x2A;
            auto damagePed = [&](float damage) {
                CPedDamageResponseCalculator calc(
                    entityB, damage, static_cast<eWeaponType>(51),
                    static_cast<ePedPieceTypes>(3), false);
                CPedDamageResponse response;
                const uint8 pedFlagsByte = Field<uint8>(e, 0x585);
                CEventDamage event(
                    entityB, CTimer::m_snTimeInMilliseconds,
                    static_cast<eWeaponType>(51),
                    static_cast<ePedPieceTypes>(3),
                    static_cast<uint8>(localDir), false,
                    (pedFlagsByte >> 1) & 1);
                if (event.AffectsPed(reinterpret_cast<CPed*>(e)))
                    calc.ComputeDamageResponse(
                        reinterpret_cast<CPed*>(e), response, true);
                else
                    Field<uint8>(&response, 0x22) = 1;
                auto* intelligence = Field<void*>(e, 0x538);
                reinterpret_cast<CEventGroup*>(
                    static_cast<char*>(intelligence) + 0xC8)
                    ->Add(event, false);
            };
            if (attachedToVehicle) {
                damagePed(1000.0f);
            } else if (!attach) {
                const CVector moveSpeed = Field<CVector>(e, 0x68);
                const float dot = moveSpeed.x * dir.x +
                                  moveSpeed.y * dir.y +
                                  moveSpeed.z * dir.z;
                float cap = std::min(forceMag, mass * 0.25f);
                if (mass * dot > 2.0f * cap)
                    cap = std::max(cap - mass * dot, 0.0f);
                CVector force(dir.x * cap, dir.y * cap, dir.z * cap);
                if ((Field<uint8>(e, 0x584) & 1) &&
                    e->m_nFlags.bUsesCollision) {
                    force.z += 4.0f;
                    Field<uint8>(e, 0x584) &= ~1;
                } else {
                    force.z += mass * 0.008f * CTimer::ms_fTimeStep;
                }
                physical->ApplyMoveForce(force);
                damagePed(factor * 250.0f);
            } else {
                damagePed(factor * 250.0f);
            }
            if (entityB && entityB->GetType() == 3)
                CCrime::ReportCrime(
                    static_cast<eCrimeType>(
                        Field<int32>(e, 0x720) == 6 ? 5 : 4),
                    e, reinterpret_cast<CPed*>(entityB));
        }
    });
}

// --- Cast shadow (scan-code marking) ---

void CWorld::CastShadowSectorList(CPtrList& list, float, float, float,
                                  float) {
    ForEachInList(list, [](CEntity* e) {
        if (e->m_nFlags.bUsesCollision &&
            e->m_nScanCode != ms_nCurrentScanCode)
            e->m_nScanCode = ms_nCurrentScanCode;
    });
}

void CWorld::CastShadow(float x1, float y1, float x2, float y2) {
    AdvanceCurrentScanCode();
    const int32 sx1 = std::max(SectorCoord(x1), 0);
    const int32 sx2 = std::min(SectorCoord(x2), 120);
    const int32 sy1 = std::max(SectorCoord(y1), 0);
    const int32 sy2 = std::min(SectorCoord(y2), 120);
    for (int32 y = sy1; y <= sy2; ++y)
        for (int32 x = sx1; x <= sx2; ++x)
            CastShadowSectorList(SectorAt(x, y).m_buildingPtrListArray,
                                 x1, y1, x2, y2);
}

// --- Process ---

void CWorld::ProcessForAnimViewer() {
    ForEachInList(ms_listMovingEntityPtrs, [](CEntity* e) {
        if (e->m_nFlags.bRemoveFromWorld)
            return;
        e->UpdateAnim();
        UpdateRw(e);
    });
}

void CWorld::RemoveEntityInsteadOfProcessingIt(CEntity* entity) {
    if (entity->GetType() == 3 &&
        reinterpret_cast<CEntity*>(FindPlayerPed(-1)) != entity) {
        CPopulation::RemovePed(reinterpret_cast<CPed*>(entity));
        return;
    }
    entity->Remove();
    if (IsPhysicalType(entity))
        reinterpret_cast<CPhysical*>(entity)->RemoveFromMovingList();
    if (entity->GetType() != 3)
        delete entity;
}

void CWorld::Process() {
    ForEachInList(ms_listMovingEntityPtrs, [](CEntity* e) {
        if (e->GetType() == 3)
            GetEventGlobalGroup()->AddEventsToPed(
                reinterpret_cast<CPed*>(e));
    });
    for (int32 i = 0; i < 8; ++i)
        if (CPedGroups::ms_activeGroups[i])
            GetEventGlobalGroup()->AddEventsToGroup(
                reinterpret_cast<CPedGroup*>(CPedGroups::ms_groups +
                                             i * 0x4A0));
    CInformFriendsEventQueue::Process();
    CInformGroupEventQueue::Process();
    GetEventGlobalGroup()->Flush(false);
    if ((CTimer::m_FrameCounter & 0x3F) == 0)
        CReferences::PruneAllReferencesInWorld();

    if (bProcessCutsceneOnly && CCutsceneMgr::ms_running) {
        for (CEntity* e : CCutsceneMgr::ms_pCutsceneObjects) {
            if (!e || !Field<void*>(e, 0xD8))
                continue;
            e->UpdateAnim();
            e->ProcessControl();
            e->ProcessCollision();
            UpdateRw(e);
        }
        return;
    }

    ForEachInList(ms_listMovingEntityPtrs, [](CEntity* e) {
        if (!e->m_nFlags.bRemoveFromWorld)
            e->UpdateAnim();
    });
    ForEachInList(ms_listMovingEntityPtrs, [](CEntity* e) {
        if (e->m_nFlags.bRemoveFromWorld) {
            RemoveEntityInsteadOfProcessingIt(e);
            return;
        }
        if (e->GetType() == 2 && Field<void*>(e, 0x5A0)) {
            const int32 playerNum =
                Field<int32>(Field<void*>(e, 0x5A0), 0x720);
            if (playerNum <= 1)
                CHID::currentInstanceIndex = playerNum;
        }
        e->ProcessControl();
        if (e->GetType() == 2 && Field<void*>(e, 0x5A0) &&
            Field<int32>(Field<void*>(e, 0x5A0), 0x720) <= 1)
            CHID::currentInstanceIndex = 0;
        if (e->m_nFlags.bIsStatic ||
            e->m_nFlags.bIsStaticWaitingForCollision)
            reinterpret_cast<CPhysical*>(e)->RemoveFromMovingList();
    });
    bForceProcessControl = 1;
    ForEachInList(ms_listMovingEntityPtrs, [](CEntity* e) {
        if (!e->m_nFlags.bWasPostponed)
            return;
        if (e->m_nFlags.bRemoveFromWorld) {
            RemoveEntityInsteadOfProcessingIt(e);
            return;
        }
        e->ProcessControl();
        if (e->m_nFlags.bIsStatic ||
            e->m_nFlags.bIsStaticWaitingForCollision)
            reinterpret_cast<CPhysical*>(e)->RemoveFromMovingList();
    });
    bForceProcessControl = 0;
    ForEachInList(ms_listObjectsWithControlCode, [](CEntity* e) {
        reinterpret_cast<CObject*>(e)->ProcessControlLogic();
    });

    g_LoadMonitor.StartTimer(static_cast<ELoadType>(1));
    auto collisionPass = [](bool setStuck) {
        ForEachInList(ms_listMovingEntityPtrs, [&](CEntity* e) {
            if (e->m_nFlags.bIsInSafePosition)
                return;
            if (setStuck)
                e->m_nFlags.bIsStuck = 1;
            e->ProcessCollision();
            UpdateRw(e);
            if (setStuck && !e->m_nFlags.bIsInSafePosition)
                e->m_nFlags.bIsStuck = 1;
        });
    };
    bNoMoreCollisionTorque = 0;
    collisionPass(false);
    bNoMoreCollisionTorque = 1;
    collisionPass(false);
    collisionPass(false);
    collisionPass(false);
    collisionPass(true);
    auto shiftPass = [](bool damp) {
        ForEachInList(ms_listMovingEntityPtrs, [&](CEntity* e) {
            if (e->m_nFlags.bIsInSafePosition)
                return;
            e->ProcessShift();
            UpdateRw(e);
            if (e->m_nFlags.bIsInSafePosition)
                return;
            e->m_nFlags.bIsStuck = 1;
            if (damp && Field<uint8>(e, 0x5A) <= 7) {
                const float factor = std::pow(
                    WORLD_PLAYER_SHIFT_DAMPING, CTimer::ms_fTimeStep);
                CVector& moveSpeed = Field<CVector>(e, 0x68);
                moveSpeed.x *= factor;
                moveSpeed.y *= factor;
                moveSpeed.z *= factor;
                auto* physical = reinterpret_cast<CPhysical*>(e);
                physical->ApplyMoveSpeed();
                physical->ApplyTurnSpeed();
            }
        });
    };
    bSecondShift = 0;
    shiftPass(false);
    bSecondShift = 1;
    shiftPass(true);
    g_LoadMonitor.EndTimer(static_cast<ELoadType>(1));

    CVehicleRecording::SaveOrRetrieveDataForThisFrame();
    g_ikChainMan.Update(CTimer::ms_fTimeStep / 50.0f);
    ProcessAttachedEntities();
    ForEachInList(ms_listMovingEntityPtrs, [](CEntity* e) {
        if (e->GetType() != 3)
            return;
        reinterpret_cast<CPedIntelligence*>(Field<void*>(e, 0x538))
            ->ProcessAfterProcCol();
        if (Field<void*>(e, 0x150)) {
            Field<void*>(e, 0x180) = Field<void*>(e, 0x150);
            reinterpret_cast<CPed*>(e)->PositionAttachedPed();
            UpdateRw(e);
        }
    });
    CMessages::Process();
    for (int32 i = 0; i < 2; ++i) {
        if (Players[i].pPed) {
            CHID::currentInstanceIndex = i;
            Players[i].Process(i);
        }
    }
    CHID::currentInstanceIndex = 0;
    CPedScriptedTaskRecord::Process();
    CPedGroups::Process();
    const uint32 frame = CTimer::m_FrameCounter & 7;
    if (frame == 1)
        RemoveFallenPeds();
    else if (frame == 5)
        RemoveFallenCars();
}

void CWorld::ProcessAttachedEntities() {
    ForEachPoolItem(g_pVehiclePool, 0xC68, true, [](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (!Field<void*>(e, 0x150))
            return;
        Field<void*>(e, 0x180) = Field<void*>(e, 0x150);
        reinterpret_cast<CPhysical*>(e)->PositionAttachedEntity();
        UpdateRw(e);
    });
    ForEachPoolItem(g_pObjectPool, 0x220, true, [](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (!Field<void*>(e, 0x150))
            return;
        e->Remove();
        if (IsPhysicalType(e))
            reinterpret_cast<CPhysical*>(e)->RemoveFromMovingList();
        reinterpret_cast<CPhysical*>(e)->PositionAttachedEntity();
        UpdateRw(e);
        UpdateRw(e); // QUIRK: twice in the original
        e->Add();
        const int32 type = e->GetType();
        if (((type & 3) | 4) != 5 && !e->m_nFlags.bIsStatic &&
            !e->m_nFlags.bIsStaticWaitingForCollision)
            reinterpret_cast<CPhysical*>(e)->AddToMovingList();
    });
}

namespace {

// Path-node position (TERAMATI): node id low16 = area, high16 =
// index; entry stride 0x28, int16 xyz at +0x10 scaled by 0.125.
bool PathNodePos(int32 nodeId, float zAdd, CVector& out) {
    if ((nodeId & 0xFFFF) == 0xFFFF)
        return false;
    void** areas = reinterpret_cast<void**>(
        reinterpret_cast<std::uintptr_t>(&ThePaths) + 0x1008);
    char* entry = static_cast<char*>(areas[nodeId & 0xFFFF]) +
                  ((nodeId >> 16) & 0xFFFF) * 0x28;
    out = CVector(Field<int16>(entry, 0x10) * 0.125f,
                  Field<int16>(entry, 0x12) * 0.125f,
                  Field<int16>(entry, 0x14) * 0.125f + zAdd);
    return true;
}

} // namespace

void CWorld::RemoveFallenPeds() {
    ForEachPoolItem(g_pPedPool, 0x9C8, true, [](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (Pos(e).z >= -100.0f)
            return;
        if (Field<uint8>(e, 0x548) == 1 &&
            !reinterpret_cast<CPed*>(e)->IsPlayer()) {
            CPopulation::RemovePed(reinterpret_cast<CPed*>(e));
            return;
        }
        const int32 node = ThePaths.FindNodeClosestToCoors(
            Pos(e), 1, 999999.875f, false, false, false, false, false);
        CVector nodePos;
        if (!PathNodePos(node, 2.0f, nodePos)) {
            if (e->m_pMat)
                e->m_pMat->tz = -49.0f;
            Field<CVector>(e, 0x68) = CVector(0.0f, 0.0f, 0.0f);
            return;
        }
        e->Teleport(nodePos, 0);
        Field<CVector>(e, 0x68) = CVector(0.0f, 0.0f, 0.0f);
    });
}

void CWorld::RemoveFallenCars() {
    ForEachPoolItem(g_pVehiclePool, 0xC68, true, [](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (Pos(e).z >= -100.0f)
            return;
        const uint8 byte610 = Field<uint8>(e, 0x610);
        // batch50 TERAMATI disasm 0x50CC28 tbz: teleport
        // bila byte610==2 dan flag 0x20 CLEAR; rev lama
        // terbalik.
        bool teleport = byte610 == 2 &&
                        !(Field<uint8>(e, 0x67) & 0x20);
        if (!teleport) {
            if (reinterpret_cast<CEntity*>(FindPlayerVehicle(-1, false)) ==
                e) {
                teleport = true;
            } else if (Field<void*>(e, 0x5A0) &&
                       reinterpret_cast<CPed*>(Field<void*>(e, 0x5A0))
                           ->IsPlayer()) {
                teleport = true;
            }
        }
        if (!teleport) {
            if ((byte610 | 2) == 3)
                DeleteEntity(e);
            return;
        }
        const int32 node = ThePaths.FindNodeClosestToCoors(
            Pos(e), 0, 999999.875f, false, false, false, false, false);
        CVector nodePos;
        if (!PathNodePos(node, 3.0f, nodePos)) {
            nodePos = Pos(e);
            nodePos.z = 0.0f;
        }
        e->Teleport(nodePos, 1);
        Field<CVector>(e, 0x68) = CVector(0.0f, 0.0f, 0.0f);
    });
}

void CWorld::ProcessPedsAfterPreRender() {
    if (CTimer::bSkipProcessThisFrame)
        return;
    ForEachInList(ms_listMovingEntityPtrs, [](CEntity* e) {
        if (e->GetType() == 3)
            reinterpret_cast<CPedIntelligence*>(Field<void*>(e, 0x538))
                ->ProcessAfterPreRender();
    });
}

// --- FindObjects family ---

namespace {

void AddFound(CEntity* e, int16* count, int16 maxCount,
              CEntity** entities) {
    if (*count >= maxCount)
        return;
    if (entities)
        entities[*count] = e;
    ++*count;
}

// Sector-rect walk shared by the FindObjects wrappers: y outer,
// x inner (TERAMATI). Callback gets sector + repeat sector.
template <typename Fn>
void ForEachSectorRect(int32 x1, int32 y1, int32 x2, int32 y2, Fn fn) {
    for (int32 y = y1; y <= y2; ++y)
        for (int32 x = x1; x <= x2; ++x)
            fn(SectorAt(x, y), RepeatAt(x, y));
}

template <typename ListFn>
void FindInRect(int32 x1, int32 y1, int32 x2, int32 y2, bool buildings,
                bool vehicles, bool peds, bool objects, bool dummies,
                ListFn listFn) {
    ForEachSectorRect(x1, y1, x2, y2, [&](CSector& sector,
                                          CRepeatSector& repeat) {
        if (buildings)
            listFn(sector.m_buildingPtrListArray);
        if (vehicles)
            listFn(repeat.m_ptrListArray[0]);
        if (peds)
            listFn(repeat.m_ptrListArray[1]);
        if (objects)
            listFn(repeat.m_ptrListArray[2]);
        if (dummies)
            listFn(sector.m_dummyPtrListArray);
    });
}

bool InRange(const CVector& pos, const CVector& entityPos, float radius,
             bool dist2D) {
    const float dx = pos.x - entityPos.x;
    const float dy = pos.y - entityPos.y;
    float distSq = dx * dx + dy * dy;
    if (!dist2D) {
        const float dz = pos.z - entityPos.z;
        distSq += dz * dz;
    }
    return distSq < radius * radius;
}

} // namespace

void CWorld::FindObjectsInRangeSectorList(CPtrList& list,
                                          const CVector& pos, float radius,
                                          bool dist2D, int16* count,
                                          int16 maxCount,
                                          CEntity** entities) {
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode)
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        if (InRange(pos, Pos(e), radius, dist2D))
            AddFound(e, count, maxCount, entities);
    });
}

void CWorld::FindObjectsInRange(const CVector& pos, float radius,
                                bool dist2D, int16* count, int16 maxCount,
                                CEntity** entities, bool buildings,
                                bool vehicles, bool peds, bool objects,
                                bool dummies) {
    AdvanceCurrentScanCode();
    *count = 0;
    FindInRect(SectorCoord(pos.x - radius), SectorCoord(pos.y - radius),
               SectorCoord(pos.x + radius), SectorCoord(pos.y + radius),
               buildings, vehicles, peds, objects, dummies,
               [&](CPtrList& list) {
                   FindObjectsInRangeSectorList(list, pos, radius, dist2D,
                                                count, maxCount,
                                                entities);
               });
}

void CWorld::FindObjectsOfTypeInRangeSectorList(
    uint32 modelIndex, CPtrList& list, const CVector& pos, float radius,
    bool dist2D, int16* count, int16 maxCount, CEntity** entities) {
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode)
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        if (e->m_nModelIndex != static_cast<int16>(modelIndex))
            return;
        if (InRange(pos, Pos(e), radius, dist2D))
            AddFound(e, count, maxCount, entities);
    });
}

void CWorld::FindObjectsOfTypeInRange(uint32 modelIndex,
                                      const CVector& pos, float radius,
                                      bool dist2D, int16* count,
                                      int16 maxCount, CEntity** entities,
                                      bool buildings, bool vehicles,
                                      bool peds, bool objects,
                                      bool dummies) {
    AdvanceCurrentScanCode();
    *count = 0;
    FindInRect(SectorCoord(pos.x - radius), SectorCoord(pos.y - radius),
               SectorCoord(pos.x + radius), SectorCoord(pos.y + radius),
               buildings, vehicles, peds, objects, dummies,
               [&](CPtrList& list) {
                   FindObjectsOfTypeInRangeSectorList(
                       modelIndex, list, pos, radius, dist2D, count,
                       maxCount, entities);
               });
}

void CWorld::FindLodOfTypeInRange(uint32 modelIndex, const CVector& pos,
                                  float radius, bool dist2D, int16* count,
                                  int16 maxCount, CEntity** entities) {
    AdvanceCurrentScanCode();
    *count = 0;
    // QUIRK: truncating conversion and no clamping (TERAMATI
    // fcvtzs); out-of-range input indexes outside the array.
    auto lodCoord = [](float v) {
        return static_cast<int32>(v / 200.0f + 15.0f);
    };
    const int32 x1 = lodCoord(pos.x - radius);
    const int32 x2 = lodCoord(pos.x + radius);
    const int32 y1 = lodCoord(pos.y - radius);
    const int32 y2 = lodCoord(pos.y + radius);
    for (int32 y = y1; y <= y2; ++y)
        for (int32 x = x1; x <= x2; ++x)
            FindObjectsOfTypeInRangeSectorList(
                modelIndex, ms_aLodPtrLists[y * 30 + x], pos, radius,
                dist2D, count, maxCount, entities);
}

void CWorld::FindObjectsKindaCollidingSectorList(
    CPtrList& list, const CVector& pos, float radius, bool dist2D,
    int16* count, int16 maxCount, CEntity** entities) {
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode)
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        const CVector centre = e->GetBoundCentre();
        const float dist =
            dist2D ? Dist2D(pos, centre) : Dist3D(pos, centre);
        if (dist < BoundRadius(e) + radius)
            AddFound(e, count, maxCount, entities);
    });
}

void CWorld::FindObjectsKindaColliding(const CVector& pos, float radius,
                                       bool dist2D, int16* count,
                                       int16 maxCount, CEntity** entities,
                                       bool buildings, bool vehicles,
                                       bool peds, bool objects,
                                       bool dummies) {
    AdvanceCurrentScanCode();
    *count = 0;
    FindInRect(SectorCoord(pos.x - radius), SectorCoord(pos.y - radius),
               SectorCoord(pos.x + radius), SectorCoord(pos.y + radius),
               buildings, vehicles, peds, objects, dummies,
               [&](CPtrList& list) {
                   FindObjectsKindaCollidingSectorList(
                       list, pos, radius, dist2D, count, maxCount,
                       entities);
               });
}

namespace {

bool IntersectsCube(const CEntity* e, const CVector& min,
                    const CVector& max) {
    const CVector pos = Pos(e);
    const float r = BoundRadius(e);
    return pos.x + r >= min.x && pos.x - r <= max.x &&
           pos.y + r >= min.y && pos.y - r <= max.y &&
           pos.z + r >= min.z && pos.z - r <= max.z;
}

} // namespace

void CWorld::FindObjectsIntersectingCubeSectorList(
    CPtrList& list, const CVector& min, const CVector& max, int16* count,
    int16 maxCount, CEntity** entities) {
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode)
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        if (IntersectsCube(e, min, max))
            AddFound(e, count, maxCount, entities);
    });
}

void CWorld::FindObjectsIntersectingCube(const CVector& min,
                                         const CVector& max, int16* count,
                                         int16 maxCount,
                                         CEntity** entities,
                                         bool buildings, bool vehicles,
                                         bool peds, bool objects,
                                         bool dummies) {
    AdvanceCurrentScanCode();
    *count = 0;
    FindInRect(SectorCoord(min.x), SectorCoord(min.y), SectorCoord(max.x),
               SectorCoord(max.y), buildings, vehicles, peds, objects,
               dummies, [&](CPtrList& list) {
                   FindObjectsIntersectingCubeSectorList(
                       list, min, max, count, maxCount, entities);
               });
}

void CWorld::FindObjectsIntersectingAngledCollisionBoxSectorList(
    CPtrList& list, const CBox& box, const CMatrix& matrix,
    const CVector& pos, int16* count, int16 maxCount,
    CEntity** entities) {
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode)
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        const CVector entityPos = Pos(e);
        CSphere sphere;
        sphere.m_vecCentre = Multiply3x3(
            CVector(entityPos.x - pos.x, entityPos.y - pos.y,
                    entityPos.z - pos.z),
            matrix);
        sphere.m_fRadius = BoundRadius(e);
        if (CCollision::TestSphereBox(sphere, box))
            AddFound(e, count, maxCount, entities);
    });
}

void CWorld::FindObjectsIntersectingAngledCollisionBox(
    const CBox& box, const CMatrix& matrix, const CVector& pos,
    float minX, float minY, float maxX, float maxY, int16* count,
    int16 maxCount, CEntity** entities, bool buildings, bool vehicles,
    bool peds, bool objects, bool dummies) {
    AdvanceCurrentScanCode();
    *count = 0;
    FindInRect(SectorCoord(minX), SectorCoord(minY), SectorCoord(maxX),
               SectorCoord(maxY), buildings, vehicles, peds, objects,
               dummies, [&](CPtrList& list) {
                   FindObjectsIntersectingAngledCollisionBoxSectorList(
                       list, box, matrix, pos, count, maxCount, entities);
               });
}

void CWorld::FindMissionEntitiesIntersectingCubeSectorList(
    CPtrList& list, const CVector& min, const CVector& max, int16* count,
    int16 maxCount, CEntity** entities, bool vehicles, bool peds,
    bool objects) {
    (void)objects; // list kind is encoded by vehicles/peds (TERAMATI)
    const std::size_t offset = vehicles ? 0x610 : 0x548;
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode)
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        if (vehicles || peds) {
            if (Field<uint8>(e, offset) != 2)
                return;
        } else if ((Field<uint8>(e, 0x1A0) | 4) != 6) {
            return;
        }
        if (IntersectsCube(e, min, max))
            AddFound(e, count, maxCount, entities);
    });
}

void CWorld::FindMissionEntitiesIntersectingCube(
    const CVector& min, const CVector& max, int16* count, int16 maxCount,
    CEntity** entities, bool vehicles, bool peds, bool objects) {
    AdvanceCurrentScanCode();
    *count = 0;
    ForEachSectorRect(
        SectorCoord(min.x), SectorCoord(min.y), SectorCoord(max.x),
        SectorCoord(max.y), [&](CSector&, CRepeatSector& repeat) {
            if (vehicles)
                FindMissionEntitiesIntersectingCubeSectorList(
                    repeat.m_ptrListArray[0], min, max, count, maxCount,
                    entities, true, false, false);
            if (peds)
                FindMissionEntitiesIntersectingCubeSectorList(
                    repeat.m_ptrListArray[1], min, max, count, maxCount,
                    entities, false, true, false);
            if (objects)
                FindMissionEntitiesIntersectingCubeSectorList(
                    repeat.m_ptrListArray[2], min, max, count, maxCount,
                    entities, false, false, false);
        });
}

void CWorld::FindNearestObjectOfTypeSectorList(int32 modelIndex,
                                               CPtrList& list,
                                               const CVector& pos,
                                               float radius, bool dist2D,
                                               CEntity** entity,
                                               float* dist) {
    (void)radius; // best distance is carried in *dist (TERAMATI)
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode)
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        if (modelIndex >= 0 && e->m_nModelIndex != modelIndex)
            return;
        const float d =
            dist2D ? Dist2D(pos, Pos(e)) : Dist3D(pos, Pos(e));
        if (d < *dist) {
            *dist = d;
            *entity = e;
        }
    });
}

CEntity* CWorld::FindNearestObjectOfType(int32 modelIndex,
                                         const CVector& pos, float radius,
                                         bool dist2D, bool buildings,
                                         bool vehicles, bool peds,
                                         bool objects, bool dummies) {
    AdvanceCurrentScanCode();
    CEntity* entity = nullptr;
    float dist = radius;
    FindInRect(SectorCoord(pos.x - radius), SectorCoord(pos.y - radius),
               SectorCoord(pos.x + radius), SectorCoord(pos.y + radius),
               buildings, vehicles, peds, objects, dummies,
               [&](CPtrList& list) {
                   FindNearestObjectOfTypeSectorList(
                       modelIndex, list, pos, radius, dist2D, &entity,
                       &dist);
               });
    return entity;
}

// --- References / fire / sphere / spray ---

void CWorld::CheckBlockListIntegrity() {}

void CWorld::RemoveReferencesToDeletedObject(CEntity* entity) {
    ForEachPoolItem(g_pPedPool, 0x9C8, true, [&](void* item) {
        if (item == entity)
            return;
        reinterpret_cast<CPhysical*>(item)->RemoveRefsToEntity(entity);
        if (Field<void*>(item, 0x6D8) == entity)
            Field<void*>(item, 0x6D8) = nullptr;
    });
    ForEachPoolItem(g_pVehiclePool, 0xC68, true, [&](void* item) {
        if (item == entity)
            return;
        reinterpret_cast<CPhysical*>(item)->RemoveRefsToEntity(entity);
        // Virtual slot 41 (name BELUM TERBUKTI).
        using Fn = void (*)(void*, CEntity*);
        auto fn = reinterpret_cast<Fn>(
            Field<void*>(Field<void*>(item, 0), 41 * sizeof(void*)));
        fn(item, entity);
    });
    ForEachPoolItem(g_pObjectPool, 0x220, true, [&](void* item) {
        if (item == entity)
            return;
        reinterpret_cast<CPhysical*>(item)->RemoveRefsToEntity(entity);
    });
}

namespace {

bool InFireBox(const CEntity* e, float x, float y, float z, float radius) {
    const CVector pos = Pos(e);
    return std::fabs(pos.z - z) < 5.0f &&
           std::fabs(pos.x - x) < radius &&
           std::fabs(pos.y - y) < radius;
}

} // namespace

void CWorld::SetPedsOnFire(float x, float y, float z, float radius,
                           CEntity* creator) {
    ForEachPoolItem(g_pPedPool, 0x9C8, true, [&](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (Field<int32>(e, 0x54C) == 55 || (Field<uint8>(e, 0x585) & 1) ||
            Field<void*>(e, 0x900) ||
            (Field<uint32>(e, 0x64) & (1u << 19)))
            return;
        const float effectiveRadius =
            radius * (e == creator ? 0.5f : 1.0f);
        if (!InFireBox(e, x, y, z, effectiveRadius))
            return;
        if (creator && (Field<uint32>(e, 0x64) & (1u << 22)) &&
            !(creator->GetType() == 3 &&
              reinterpret_cast<CPed*>(creator)->IsPlayer()))
            return;
        gFireManager.StartFire(e, creator, 0.8f, 1, 7000, 2);
    });
}

void CWorld::SetPedsChoking(float x, float y, float z, float radius,
                            CEntity* creator) {
    ForEachPoolItem(g_pPedPool, 0x9C8, true, [&](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (Field<int32>(e, 0x54C) == 55 || (Field<uint8>(e, 0x585) & 1) ||
            Field<void*>(e, 0x900) ||
            (Field<uint32>(e, 0x64) & (1u << 19)) ||
            Field<uint8>(e, 0x548) == 2)
            return;
        if (!InFireBox(e, x, y, z, radius))
            return;
        const CVector pos = Pos(e);
        const CVector2D dir(pos.x - x, pos.y - y);
        const int32 localDir =
            reinterpret_cast<CPed*>(e)->GetLocalDirection(dir);
        CWeapon::GenerateDamageEvent(
            reinterpret_cast<CPed*>(e), creator,
            static_cast<eWeaponType>(17), 1,
            static_cast<ePedPieceTypes>(3), localDir);
    });
}

void CWorld::SetCarsOnFire(float x, float y, float z, float radius,
                           CEntity* creator) {
    ForEachPoolItem(g_pVehiclePool, 0xC68, true, [&](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (e->GetStatus() == 5 || Field<void*>(e, 0x5F8) ||
            (Field<uint32>(e, 0x64) & (1u << 19)))
            return;
        if (!InFireBox(e, x, y, z, radius))
            return;
        gFireManager.StartFire(e, creator, 0.8f, 1, 7000, 100);
    });
}

void CWorld::SetWorldOnFire(float x, float y, float z, float radius,
                            CEntity* creator) {
    (void)creator; // QUIRK: creator is dropped, nullptr is passed
    CVector pos(x, y, z);
    if (!TestSphereAgainstWorld(pos, radius, nullptr, true, false, false,
                                true, false, false))
        return;
    if (gFireManager.GetNumFiresInRange(&pos, 2.0f) != 0)
        return;
    gFireManager.StartFire(pos, 0.8f, 1, nullptr, 7000, 100, 1);
}

CEntity* CWorld::TestSphereAgainstSectorList(CPtrList& list, CVector pos,
                                             float radius, CEntity* ignore,
                                             bool checkCamera) {
    CColModel tempModel;
    CCollisionData tempData;
    CColSphere sphere;
    sphere.Set(radius, CVector(0.0f, 0.0f, 0.0f), 0, 0, 0);
    tempModel.m_boxBound.m_vecMin = CVector(-radius, -radius, -radius);
    tempModel.m_boxBound.m_vecMax = CVector(radius, radius, radius);
    tempModel.m_sphereBound.m_vecCentre = CVector(0.0f, 0.0f, 0.0f);
    tempModel.m_sphereBound.m_fRadius = radius;
    tempData.m_nNoOfSpheres = 1;
    tempData.m_pSphereArray = &sphere;
    tempModel.m_pColData = &tempData;
    CMatrix matrix;
    matrix.SetTranslate(pos.x, pos.y, pos.z);
    CEntity* result = nullptr;
    ForEachInList(list, [&](CEntity* e) {
        if (result || e->m_nScanCode == ms_nCurrentScanCode)
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        if (e == ignore || !e->m_nFlags.bUsesCollision)
            return;
        if (checkCamera && CameraIgnores(e))
            return;
        if (Dist3D(pos, e->GetBoundCentre()) >= BoundRadius(e) + radius)
            return;
        if (CCollision::ProcessColModels(matrix, tempModel, Mat(e),
                                         e->GetColModel(),
                                         gaTempSphereColPoints, nullptr,
                                         nullptr, false))
            result = e;
    });
    tempModel.m_pColData = nullptr;
    return result;
}

CEntity* CWorld::TestSphereAgainstWorld(CVector pos, float radius,
                                        CEntity* ignore, bool buildings,
                                        bool vehicles, bool peds,
                                        bool objects, bool dummies,
                                        bool checkCamera) {
    AdvanceCurrentScanCode();
    CEntity* result = nullptr;
    ForEachSectorRect(
        SectorCoord(pos.x - radius), SectorCoord(pos.y - radius),
        SectorCoord(pos.x + radius), SectorCoord(pos.y + radius),
        [&](CSector& sector, CRepeatSector& repeat) {
            if (result)
                return;
            if (buildings)
                result = TestSphereAgainstSectorList(
                    sector.m_buildingPtrListArray, pos, radius, ignore,
                    false);
            if (!result && vehicles)
                result = TestSphereAgainstSectorList(
                    repeat.m_ptrListArray[0], pos, radius, ignore, false);
            if (!result && peds)
                result = TestSphereAgainstSectorList(
                    repeat.m_ptrListArray[1], pos, radius, ignore, false);
            if (!result && objects)
                result = TestSphereAgainstSectorList(
                    repeat.m_ptrListArray[2], pos, radius, ignore,
                    checkCamera);
            if (!result && dummies)
                result = TestSphereAgainstSectorList(
                    sector.m_dummyPtrListArray, pos, radius, ignore,
                    false);
        });
    return result;
}

int32 CWorld::SprayPaintWorld(CVector& pos, CVector& outUp, float radius,
                              bool increaseAlpha) {
    int16 count = 0;
    CEntity* entities[15];
    FindObjectsInRange(pos, radius, false, &count, 15, entities, true,
                       false, false, false, false);
    bool anyTag = false;
    bool completed = false;
    uint8 alpha = 0;
    for (int32 i = 0; i < count; ++i) {
        CEntity* e = entities[i];
        if (!CTagManager::IsTag(e))
            continue;
        const CMatrix& mat = Mat(e);
        outUp = CVector(mat.xy, mat.yy, mat.zy); // up column
        const uint8 oldAlpha = CTagManager::GetAlpha(e);
        if (increaseAlpha)
            alpha = static_cast<uint8>(
                std::min<int32>(oldAlpha + 8, 255));
        // QUIRK: without increaseAlpha, alpha keeps its previous
        // value (0 for the first tag).
        if (oldAlpha < 255 && alpha == 255)
            completed = true;
        CTagManager::SetAlpha(e, alpha);
        anyTag = true;
    }
    if (completed)
        return 2;
    return anyTag ? 1 : 0;
}

// --- Reposition / detonator / misc ---

void CWorld::RepositionOneObject(CEntity* entity) {
    const int16 model = entity->m_nModelIndex;
    static const uint16* const kGroundModels[] = {
        &MI_PARKINGMETER, &MI_PHONEBOOTH1, &MI_WASTEBIN, &MI_BIN,
        &MI_POSTBOX1, &MI_NEWSSTAND, &MI_TRAFFICCONE, &MI_DUMP1,
        &MI_ROADWORKBARRIER1, &MI_ROADBLOCKFUCKEDCAR1,
        &MI_ROADBLOCKFUCKEDCAR2, &MI_BUSSIGN1, &MI_NOPARKINGSIGN1,
        &MI_PHONESIGN, &MI_FIRE_HYDRANT, &MI_BOLLARDLIGHT, &MI_PARKTABLE,
        &MI_PARKINGMETER2, &MI_TELPOLE02, &MI_PARKBENCH, &MI_BARRIER1,
    };
    bool ground = false;
    for (const uint16* mi : kGroundModels)
        if (model == *mi)
            ground = true;
    CColModel* colModel = ModelColModel(entity);
    if (!ground) {
        const uint16 flags = Field<uint16>(ModelInfo(entity), 0x2C);
        const uint16 typeBits = flags & 0x7800;
        // Skip unless atomic type is 1 or 2 (TERAMATI logic).
        if ((typeBits != 0x800) == (typeBits == 0x1000))
            ground = true;
    }
    if (ground) {
        const float height = std::max(
            colModel->m_boxBound.m_vecMax.z -
                colModel->m_boxBound.m_vecMin.z,
            2.0f);
        CVector pos = Pos(entity);
        CColPoint colPoint;
        CEntity* hit = nullptr;
        const bool found = ProcessVerticalLine(
            CVector(pos.x, pos.y, pos.z + height), -1000.0f, colPoint,
            hit, true, false, false, false, false, false, nullptr);
        const float groundZ = found ? colPoint.m_vecPosition.z : 0.0f;
        Mat(entity).tz = groundZ - colModel->m_boxBound.m_vecMin.z;
        UpdateRw(entity);
    } else {
        static const uint16* const kLampModels[] = {
            &MI_SINGLESTREETLIGHTS1, &MI_SINGLESTREETLIGHTS2,
            &MI_SINGLESTREETLIGHTS3, &MI_TRAFFICLIGHTS_MIAMI,
            &MI_TRAFFICLIGHTS_VEGAS, &MI_TRAFFICLIGHTS_TWOVERTICAL,
            &MI_TRAFFICLIGHTS_3, &MI_TRAFFICLIGHTS_4,
            &MI_TRAFFICLIGHTS_5, &MI_MLAMPPOST, &MI_STREETLAMP1,
            &MI_STREETLAMP2,
        };
        bool lamp = false;
        for (const uint16* mi : kLampModels)
            if (model == *mi)
                lamp = true;
        if (!lamp) {
            if (model != MI_BUOY)
                return;
            CVector pos = Pos(entity);
            CColPoint colPoint;
            CEntity* hit = nullptr;
            ProcessVerticalLine(CVector(pos.x, pos.y, pos.z + 2.0f),
                                -1000.0f, colPoint, hit, true, false,
                                false, false, false, false, nullptr);
            const float height = colModel->m_boxBound.m_vecMax.z -
                                 colModel->m_boxBound.m_vecMin.z;
            // QUIRK: result of the line test is ignored.
            Mat(entity).tz =
                6.0f - 0.5f * height + 0.2f * height;
            return;
        }
        // Lamp: probe from the collision-box/sphere centre.
        CVector probe = Pos(entity);
        float height = colModel->m_boxBound.m_vecMax.z -
                       colModel->m_boxBound.m_vecMin.z;
        if (colModel->m_pColData) {
            CCollisionData* data = colModel->m_pColData;
            if (data->m_nNoOfBoxes == 1) {
                const CColBox& box = data->m_pBoxArray[0];
                probe = CVector(
                    (box.m_vecMin.x + box.m_vecMax.x) * 0.5f,
                    (box.m_vecMin.y + box.m_vecMax.y) * 0.5f,
                    box.m_vecMin.z);
                probe = Mat(entity) * probe;
            } else if (data->m_nNoOfSpheres >= 1) {
                CVector lowest(0.0f, 0.0f, 1000.0f);
                for (int32 i = 0; i < data->m_nNoOfSpheres; ++i) {
                    const CColSphere& sphere = data->m_pSphereArray[i];
                    if (sphere.m_vecCentre.z < lowest.z)
                        lowest = sphere.m_vecCentre;
                }
                if (lowest.z < 1000.0f)
                    probe = Mat(entity) * lowest;
            }
        }
        height = std::max(height, 2.0f);
        CColPoint colPoint;
        CEntity* hit = nullptr;
        const bool found = ProcessVerticalLine(
            CVector(probe.x, probe.y, Pos(entity).z + height), -1000.0f,
            colPoint, hit, true, false, false, false, false, false,
            nullptr);
        const float groundZ = found ? colPoint.m_vecPosition.z : 0.0f;
        Mat(entity).tz = groundZ - colModel->m_boxBound.m_vecMin.z;
        UpdateRw(entity);
    }
}

void CWorld::RepositionCertainDynamicObjects() {
    ForEachPoolItem(g_pDummyPool, 0x60, true, [](void* item) {
        RepositionOneObject(static_cast<CEntity*>(item));
    });
}

void CWorld::UseDetonator(CEntity* entity) {
    ForEachPoolItem(g_pVehiclePool, 0xC68, true, [&](void* item) {
        // Offsets TERAMATI; field names BELUM TERBUKTI.
        if (Field<void*>(item, 0x650) != entity)
            return;
        if ((Field<uint8>(item, 0x61A) & 7) != 3)
            return;
        Field<uint8>(item, 0x61A) &= 0xF8;
        Field<CEntity*>(item, 0x668) = entity;
        Field<uint16>(item, 0x666) = 500;
        if (entity)
            entity->RegisterReference(&Field<CEntity*>(item, 0x668));
    });
    CProjectileInfo::RemoveDetonatorProjectiles();
}

void CWorld::PrintCarChanges() {
    // No printing in this build (TERAMATI): records each
    // vehicle's model index (0 when field +0x734 is set).
    int32 index = g_pVehiclePool->m_nSize - 1;
    ForEachPoolItem(g_pVehiclePool, 0xC68, true, [&](void* item) {
        const int32 value = Field<int32>(item, 0x734)
                                ? 0
                                : static_cast<CEntity*>(item)
                                      ->m_nModelIndex;
        if (MIs[index] != value)
            MIs[index] = value;
        --index;
    });
}

void CWorld::RemoveStaticObjects() {
    for (auto& sector : ms_aSectors) {
        DeleteList(sector.m_buildingPtrListArray);
        DeleteList(sector.m_dummyPtrListArray);
        sector.m_buildingPtrListArray.Flush();
        sector.m_dummyPtrListArray.Flush();
    }
    for (auto& repeat : ms_aRepeatSectors)
        DeleteList(repeat.m_ptrListArray[2]);
}

void CWorld::TestForBuildingsOnTopOfEachOther() {}

void CWorld::TestForBuildingsOnTopOfEachOther(CPtrList& list) {
    // Walks the list with no effect (TERAMATI).
    for (CPtrNode* node = list.m_pHead; node; node = node->m_pNext)
        for (CPtrNode* inner = node->m_pNext; inner;
             inner = inner->m_pNext) {
        }
}

void CWorld::TestForUnusedModels(CPtrList& list, int32* counts) {
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode)
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        counts[e->GetModelIndex()]++;
    });
}

void CWorld::TestForUnusedModels() {
    static int32 counts[20000];
    std::memset(counts, 0, sizeof(counts));
    AdvanceCurrentScanCode();
    for (auto& sector : ms_aSectors) {
        TestForUnusedModels(sector.m_buildingPtrListArray, counts);
        TestForUnusedModels(sector.m_dummyPtrListArray, counts);
    }
    // Counts are discarded in the original (TERAMATI).
}

// --- Area clearing ---

namespace {

bool IsFollowerOfGroup(void* group, CEntity* ped) {
    if (!group)
        return false;
    return reinterpret_cast<CPedGroupMembership*>(
               static_cast<char*>(group) + 0x10)
        ->IsFollower(reinterpret_cast<CPed*>(ped));
}

bool IsFollowerOfPlayer(CEntity* ped) {
    void* group = CPedGroups::GetPedsGroup(
        reinterpret_cast<CPed*>(FindPlayerPed(-1)));
    return IsFollowerOfGroup(group, ped);
}

void RemoveDriverAndPassengers(CEntity* vehicle) {
    if (Field<void*>(vehicle, 0x5A0)) {
        auto* driver = static_cast<CEntity*>(Field<void*>(vehicle, 0x5A0));
        CPopulation::RemovePed(reinterpret_cast<CPed*>(driver));
        if (Field<void*>(vehicle, 0x5A0))
            driver->CleanUpOldReference(
                &Field<CEntity*>(vehicle, 0x5A0));
        Field<void*>(vehicle, 0x5A0) = nullptr;
    }
    const uint8 passengerCount = Field<uint8>(vehicle, 0x5EC);
    for (int32 i = 0; i < passengerCount; ++i) {
        void* passenger = Field<void*>(vehicle, 0x5A8 + i * 8);
        if (!passenger)
            continue;
        reinterpret_cast<CVehicle*>(vehicle)->RemovePassenger(
            reinterpret_cast<CPed*>(passenger));
        CPopulation::RemovePed(reinterpret_cast<CPed*>(passenger));
    }
}

void DeleteVehicle(CEntity* vehicle) {
    if (CCarCtrl::IsThisVehicleInteresting(
            reinterpret_cast<CVehicle*>(vehicle)))
        CGarages::StoreCarInNearestImpoundingGarage(
            reinterpret_cast<CVehicle*>(vehicle));
    CCarCtrl::RemoveFromInterestingVehicleList(
        reinterpret_cast<CVehicle*>(vehicle));
    DeleteEntity(vehicle);
}

bool PlayerVehicleProtected(CEntity* vehicle) {
    auto* playerPed = reinterpret_cast<CEntity*>(FindPlayerPed(-1));
    return playerPed && Field<void*>(playerPed, 0x6F8) == vehicle &&
           Field<int32>(vehicle, 0x734) == 5;
}

} // namespace

void CWorld::ClearExcitingStuffFromArea(const CVector& pos, float radius,
                                        uint8 removeProjectiles) {
    const float radiusSq = radius * radius;
    ForEachPoolItem(g_pPedPool, 0x9C8, false, [&](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (reinterpret_cast<CPed*>(e)->IsPlayer() ||
            !reinterpret_cast<CPed*>(e)->CanBeDeleted())
            return;
        if (Dist2D(pos, Pos(e)) * Dist2D(pos, Pos(e)) >= radiusSq)
            return;
        if (IsFollowerOfPlayer(e))
            return;
        CPopulation::RemovePed(reinterpret_cast<CPed*>(e));
    });
    ForEachPoolItem(g_pVehiclePool, 0xC68, false, [&](void* item) {
        auto* e = static_cast<CEntity*>(item);
        // batch57 TERAMATI disasm 0x510F74-0x510F78:
        // grup pemain diambil sekali per vehicle SEBELUM
        // loop penumpang (walau 0 penumpang); rev lama
        // hanya per penumpang -> log GetPedsGroup hilang
        // (batch56 clear area logdiff@7).
        void* group = CPedGroups::GetPedsGroup(
            reinterpret_cast<CPed*>(FindPlayerPed(-1)));
        const uint8 passengerCount = Field<uint8>(e, 0x5EC);
        for (int32 i = 0; i < passengerCount; ++i) {
            void* passenger = Field<void*>(e, 0x5A8 + i * 8);
            if (passenger &&
                IsFollowerOfGroup(
                    group, static_cast<CEntity*>(passenger)))
                return;
        }
        if (PlayerVehicleProtected(e))
            return;
        if (Dist2D(pos, Pos(e)) * Dist2D(pos, Pos(e)) >= radiusSq)
            return;
        if (Field<uint8>(e, 0x568) & 8)
            return;
        if (!reinterpret_cast<CVehicle*>(e)->CanBeDeleted())
            return;
        CVector vehiclePos = Pos(e);
        if (CGarages::IsPointWithinHideOutGarage(vehiclePos))
            return;
        RemoveDriverAndPassengers(e);
        DeleteVehicle(e);
    });
    CObject::DeleteAllTempObjectsInArea(pos, radius);
    gFireManager.ExtinguishPoint(pos, radius);
    ForEachPoolItem(g_pVehiclePool, 0xC68, false, [&](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (Dist3D(pos, Pos(e)) < radius)
            reinterpret_cast<CVehicle*>(e)->ExtinguishCarFire();
    });
    CExplosion::RemoveAllExplosionsInArea(pos, radius);
    if (removeProjectiles) {
        CProjectileInfo::RemoveAllProjectiles();
        CShadows::TidyUpShadows();
    }
    CPickups::RemoveUnnecessaryPickups(pos, radius);
}

void CWorld::ExtinguishAllCarFiresInArea(CVector pos, float radius) {
    ForEachPoolItem(g_pVehiclePool, 0xC68, false, [&](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (Dist3D(pos, Pos(e)) < radius)
            reinterpret_cast<CVehicle*>(e)->ExtinguishCarFire();
    });
}

void CWorld::ClearCarsFromArea(float minX, float minY, float minZ,
                               float maxX, float maxY, float maxZ) {
    ForEachPoolItem(g_pVehiclePool, 0xC68, false, [&](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (PlayerVehicleProtected(e))
            return;
        const CVector pos = Pos(e);
        if (pos.x < minX || pos.x > maxX || pos.y < minY ||
            pos.y > maxY || pos.z < minZ || pos.z > maxZ)
            return;
        if (Field<uint8>(e, 0x568) & 8)
            return;
        if (!reinterpret_cast<CVehicle*>(e)->CanBeDeleted())
            return;
        RemoveDriverAndPassengers(e);
        DeleteVehicle(e);
    });
}

void CWorld::ClearPedsFromArea(float minX, float minY, float minZ,
                               float maxX, float maxY, float maxZ) {
    ForEachPoolItem(g_pPedPool, 0x9C8, false, [&](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (reinterpret_cast<CPed*>(e)->IsPlayer() ||
            !reinterpret_cast<CPed*>(e)->CanBeDeleted())
            return;
        const CVector pos = Pos(e);
        if (pos.x < minX || pos.x > maxX || pos.y < minY ||
            pos.y > maxY || pos.z < minZ || pos.z > maxZ)
            return;
        CPopulation::RemovePed(reinterpret_cast<CPed*>(e));
    });
}

void CWorld::SetAllCarsCanBeDamaged(bool canBeDamaged) {
    ForEachPoolItem(g_pVehiclePool, 0xC68, false, [&](void* item) {
        uint64& flags = Field<uint64>(item, 0x568);
        flags = (flags & ~(1ull << 21)) |
                (canBeDamaged ? (1ull << 21) : 0);
    });
}

// --- Call off chase ---

void CWorld::CallOffChaseForAreaSectorListVehicles(
    CPtrList& list, float minX, float minY, float maxX, float maxY,
    float extMinX, float extMinY, float extMaxX, float extMaxY) {
    const float centreX = (minX + maxX) * 0.5f;
    const float centreY = (minY + maxY) * 0.5f;
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode)
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        if (reinterpret_cast<CEntity*>(FindPlayerVehicle(-1, false)) == e)
            return;
        const CVector pos = Pos(e);
        if (pos.x <= extMinX || pos.x >= extMaxX || pos.y <= extMinY ||
            pos.y >= extMaxY)
            return;
        if (!(Field<uint8>(e, 0x568) & 1))
            return;
        const uint8 modelByte = Field<uint8>(e, 0x4EA);
        // Mask 0x300000000000003C: values {2,3,4,5,52,53}.
        if (modelByte > 61 ||
            !((0x300000000000003Cull >> modelByte) & 1))
            return;
        Field<uint8>(e, 0x4EB) = 1;
        Field<uint32>(e, 0x4EC) =
            CTimer::m_snTimeInMilliseconds + 2000;
        CCollisionData* data = e->GetColModel().m_pColData;
        if (!data || data->m_nNoOfSpheres < 1)
            return;
        bool overlaps = false;
        for (int32 i = 0; i < data->m_nNoOfSpheres; ++i) {
            const CColSphere& sphere = data->m_pSphereArray[i];
            const CVector centre = Mat(e) * sphere.m_vecCentre;
            const float r = sphere.m_fRadius;
            if (centre.x + r > minX && centre.x - r < maxX &&
                centre.y + r > minY && centre.y - r < maxY)
                overlaps = true;
        }
        if (!overlaps)
            return;
        CVector& moveSpeed = Field<CVector>(e, 0x68);
        moveSpeed.x = pos.x > centreX ? std::min(moveSpeed.x, 0.0f)
                                      : std::max(moveSpeed.x, 0.0f);
        moveSpeed.y = pos.y > centreY ? std::min(moveSpeed.y, 0.0f)
                                      : std::max(moveSpeed.y, 0.0f);
    });
}

void CWorld::CallOffChaseForAreaSectorListPeds(
    CPtrList& list, float minX, float minY, float maxX, float maxY,
    float extMinX, float extMinY, float extMaxX, float extMaxY) {
    (void)minX;
    (void)minY;
    (void)maxX;
    (void)maxY;
    ForEachInList(list, [&](CEntity* e) {
        if (e->m_nScanCode == ms_nCurrentScanCode)
            return;
        e->m_nScanCode = ms_nCurrentScanCode;
        CPed* leader = nullptr;
        if (void* group =
                CPedGroups::GetPedsGroup(reinterpret_cast<CPed*>(e)))
            leader = reinterpret_cast<CPedGroupMembership*>(
                         static_cast<char*>(group) + 0x10)
                         ->GetLeader();
        // batch50 TERAMATI disasm 0x511B48/0x511B58:
        // FindPlayerPed dipanggil terpisah untuk e dan
        // leader (bukan cache).
        if (e == reinterpret_cast<CEntity*>(FindPlayerPed(-1)) ||
            reinterpret_cast<CEntity*>(leader) ==
                reinterpret_cast<CEntity*>(FindPlayerPed(-1)))
            return;
        const CVector pos = Pos(e);
        if (pos.x <= extMinX || pos.x >= extMaxX || pos.y <= extMinY ||
            pos.y >= extMaxY)
            return;
        auto* taskManager = reinterpret_cast<CTaskManager*>(
            static_cast<char*>(Field<void*>(e, 0x538)) + 8);
        void* taskA = taskManager->FindActiveTaskByType(1000);
        void* targetA = taskA ? Field<void*>(taskA, 0x20) : nullptr;
        void* taskB = taskManager->FindActiveTaskByType(1003);
        void* targetB = taskB ? Field<void*>(taskB, 0x20) : nullptr;
        // batch49 TERAMATI disasm 0x511AC8: FindPlayerPed
        // dipanggil ulang untuk targetA (panggilan ke-3
        // per ped), bukan cache playerPed di atas.
        const bool chasingPed =
            targetA ==
            reinterpret_cast<void*>(FindPlayerPed(-1));
        // batch50 TERAMATI disasm 0x511BF0: chasingPed
        // -> FindPlayerVehicle tidak dipanggil.
        const bool chasingVehicle =
            !chasingPed && targetB &&
            targetB == reinterpret_cast<void*>(
                           FindPlayerVehicle(-1, false));
        if (!chasingPed && !chasingVehicle)
            return;
        if (!reinterpret_cast<CPed*>(e)->IsAlive())
            return;
        if (Field<int32>(e, 0x720) == 6)
            FindPlayerWanted(-1)->RemovePursuitCop(
                reinterpret_cast<CCopPed*>(e));
        auto* task = new CTaskSimpleStandStill(0, true, false, 8.0f);
        CEventScriptCommand event(3, task, false);
        auto* intelligence = Field<void*>(e, 0x538);
        reinterpret_cast<CEventGroup*>(
            static_cast<char*>(intelligence) + 0xC8)
            ->Add(event, false);
    });
}

void CWorld::CallOffChaseForArea(float minX, float minY, float maxX,
                                 float maxY) {
    AdvanceCurrentScanCode();
    const float extMinX = minX - 10.0f;
    const float extMinY = minY - 10.0f;
    const float extMaxX = maxX + 10.0f;
    const float extMaxY = maxY + 10.0f;
    ForEachSectorRect(
        SectorCoord(extMinX), SectorCoord(extMinY),
        SectorCoord(extMaxX), SectorCoord(extMaxY),
        [&](CSector&, CRepeatSector& repeat) {
            CallOffChaseForAreaSectorListVehicles(
                repeat.m_ptrListArray[0], minX, minY, maxX, maxY,
                extMinX, extMinY, extMaxX, extMaxY);
            CallOffChaseForAreaSectorListPeds(
                repeat.m_ptrListArray[1], minX, minY, maxX, maxY,
                extMinX, extMinY, extMaxX, extMaxY);
        });
}

void CWorld::HandleCollisionZoneChange(eLevelName, eLevelName) {}
void CWorld::DoZoneTestForChaser(CPhysical*) {}

void CWorld::StopAllLawEnforcersInTheirTracks() {
    ForEachPoolItem(g_pVehiclePool, 0xC68, true, [](void* item) {
        if (Field<uint8>(item, 0x568) & 1)
            Field<CVector>(item, 0x68) = CVector(0.0f, 0.0f, 0.0f);
    });
}

int32 CWorld::FindPlayerSlotWithPedPointer(void* ped) {
    if (Players[0].pPed == ped)
        return 0;
    if (Players[1].pPed == ped)
        return 1;
    return -1;
}

int32 CWorld::FindPlayerSlotWithRemoteVehiclePointer(void* vehicle) {
    if (Players[0].pRemoteVehicle == vehicle)
        return 0;
    if (Players[1].pRemoteVehicle == vehicle)
        return 1;
    return -1;
}

int32 CWorld::FindPlayerSlotWithVehiclePointer(CEntity* vehicle) {
    // QUIRK: returns 0 (not -1) when neither slot matches.
    for (int32 i = 0; i < 2; ++i) {
        CPed* ped = Players[i].pPed;
        if (ped && Field<void*>(ped, 0x708) == vehicle)
            return i;
    }
    return 0;
}

CEntity* CWorld::FindUnsuspectingTargetCar(CVector pos, CVector dir) {
    CEntity* result = nullptr;
    float bestDist = 9999.9f;
    ForEachPoolItem(g_pVehiclePool, 0xC68, true, [&](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (Field<int32>(e, 0x738) != 0 || Field<uint8>(e, 0x610) != 1 ||
            e->GetStatus() != 2)
            return;
        const float dist = Dist2D(pos, Pos(e));
        if (dist >= bestDist)
            return;
        // Dot of (dir - pos) with the matrix up column > 0
        // (TERAMATI register flow).
        const CMatrix& mat = Mat(e);
        const CVector entityPos = Pos(e);
        const float dot = (dir.x - entityPos.x) * mat.xy +
                          (dir.y - entityPos.y) * mat.yy +
                          (dir.z - entityPos.z) * mat.zy;
        if (dot > 0.0f) {
            bestDist = dist;
            result = e;
        }
    });
    return result;
}

CEntity* CWorld::FindUnsuspectingTargetPed(CVector pos, CVector dir) {
    CEntity* result = nullptr;
    float bestDist = 9999.9f;
    ForEachPoolItem(g_pPedPool, 0x9C8, true, [&](void* item) {
        auto* e = static_cast<CEntity*>(item);
        if (Field<uint8>(e, 0x548) != 1 ||
            !reinterpret_cast<CPed*>(e)->IsAlive())
            return;
        const int32 pedType = Field<int32>(e, 0x720);
        if (pedType != 4 && (pedType < 7 || pedType > 16))
            return;
        auto* taskManager = reinterpret_cast<CTaskManager*>(
            static_cast<char*>(Field<void*>(e, 0x538)) + 8);
        if (void* task = taskManager->GetActiveTask()) {
            using Fn = int32 (*)(void*);
            auto fn = reinterpret_cast<Fn>(
                Field<void*>(Field<void*>(task, 0), 5 * sizeof(void*)));
            if (fn(task) == 0x390)
                return;
        }
        const float dist = Dist2D(pos, Pos(e));
        if (dist >= bestDist)
            return;
        const CMatrix& mat = Mat(e);
        const CVector entityPos = Pos(e);
        const float dot = (dir.x - entityPos.x) * mat.xy +
                          (dir.y - entityPos.y) * mat.yy +
                          (dir.z - entityPos.z) * mat.zy;
        if (dot > 0.0f) {
            bestDist = dist;
            result = e;
        }
    });
    return result;
}
