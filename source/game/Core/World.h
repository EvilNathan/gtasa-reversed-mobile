#pragma once

#include "../../core/Types.h"
#include "../Collision/ColModel.h" // CColModel/CCollisionData/CColSphere...
#include "Entity.h"                // CEntity (real layout, size 0x60)

// CWorld + CSector/CRepeatSector + CPtrList family + partial
// CPlayerInfo — originals in Core/World.cpp, Core/Sector.h,
// Core/PtrList.h, player.h (DWARF decl World.h:65, Sector.h:27/40,
// PtrList.h:18/35/51/71/86/104, player.h:201). All 84 ledger
// CWorld symbols (0x506E28..0x511ED8) are reimplemented in
// World.cpp from the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...c6af11). Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (DWARF/disassembly
// of the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CWorld is static-only (DWARF byte_size 1). Static addresses
// (TERAMATI, nm): Players 0xBDC738, PlayerInFocus 0xBDCAE8,
// bDoingCarCollisions 0xBDCAE9, bNoMoreCollisionTorque 0xBDCAEA,
// bIncludeDeadPeds 0xBDCAEB, bIncludeCarTyres 0xBDCAEC,
// bIncludeBikers 0xBDCAED, bForceProcessControl 0xBDCAEE,
// bProcessCutsceneOnly 0xBDCAEF, bSecondShift 0xBDCAF0,
// pIgnoreEntity 0xBDCAF8, fWeaponSpreadRate 0xBDCB00,
// ms_iProcessLineNumCrossings 0xBDCB04, SnookerTableMax 0xBDCB08,
// SnookerTableMin 0xBDCB14, ms_aSectors 0xBDCB20,
// ms_aRepeatSectors 0xC14F20, ms_aLodPtrLists 0xC16720,
// ms_listMovingEntityPtrs 0xC18340,
// ms_listObjectsWithControlCode 0xC18348, ms_nCurrentScanCode
// 0xC18350, m_aTempColPts 0xC18354. bool8 statics are uint8
// (DWARF bool8; same ABI/mangling as the original).
//
// Sector grid (TERAMATI): 120x120 sectors of 50 units, index
// clamp(floor(v/50)+60, 0, 119); repeat sectors 16x16 keyed by
// (rawX&15)|((rawY&15)<<4); LOD lists 30x30 of 200 units.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/Physical.h defines placeholder CWorld/CSector/
//   CRepeatSector/CPtrNode/CPtrNodeDoubleLink plus minimal
//   CPed/CObject/CVehicle/CBike/CCollision; Objects/Object.h and
//   Buildings/Building.h carry their own CPhysical stand-ins.
//   This header therefore does NOT include Physical.h; World.cpp
//   reaches derived-class fields by raw offset (names for those
//   offsets are BELUM TERBUKTI where noted) and declares the
//   external methods it calls with their original mangled names.
// - Collision/Collision.h defines a stub CEntity/CVehicle/CPed,
//   its own CSector/CRepeatSector/CPtrNode/CWorld/CModelInfo and
//   enum eLevelName; it cannot be included with Entity.h. The
//   eLevelName below is a forward declaration only (values BELUM
//   TERBUKTI); CCollision entry points are redeclared minimally
//   in World.cpp.
// - Collision/ColModel.h defines a minimal CPools; World.cpp
//   uses asm-labelled aliases for the pool statics instead.

class CPhysical;       // Entities/Physical.h (forward in Entity.h)
class CVehicle;
class CPed;
class CObject;
class CStoredCollPoly; // Collision/Collision.h
enum eLevelName : int32; // values BELUM TERBUKTI

// CPtrNode (PtrList.h:18, size 0x10, DWARF).
class CPtrNode {
public:
    void* m_pVoid;     // 0x00
    CPtrNode* m_pNext; // 0x08
};
VALIDATE_SIZE(CPtrNode, 0x10);
VALIDATE_OFFSET(CPtrNode, m_pVoid, 0x0);
VALIDATE_OFFSET(CPtrNode, m_pNext, 0x8);

// CPtrNodeSingleLink (PtrList.h:35, size 0x10). operator new
// 0x4F27F0 / delete 0x4F2870 are external (PtrList.cpp, not yet
// reversed); only the layout is needed here.
class CPtrNodeSingleLink : public CPtrNode {};
VALIDATE_SIZE(CPtrNodeSingleLink, 0x10);

// CPtrNodeDoubleLink (PtrList.h:51, size 0x18). operator new
// 0x4F28AC / delete 0x4F2930 external.
class CPtrNodeDoubleLink : public CPtrNode {
public:
    CPtrNodeDoubleLink* m_pPrevious; // 0x10
};
VALIDATE_SIZE(CPtrNodeDoubleLink, 0x18);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CPtrNodeDoubleLink, m_pPrevious, 0x10);
#pragma GCC diagnostic pop

// CPtrList (PtrList.h:71, size 0x08). CountElements 0x4F2AA0 and
// IsMemberOfList 0x4F2AC4 are external; GetHeadPtr/SetHeadPtr/
// Add/Remove were inlined in the original (no symbol) — bodies
// here are INFERENSI from the DWARF declarations and from how
// World.cpp's original walks the lists (head node, then
// m_pNext; entity in m_pVoid).
class CPtrList {
public:
    CPtrNode* m_pHead = nullptr; // 0x00

    CPtrNode* GetHeadPtr() const { return m_pHead; }
    void SetHeadPtr(CPtrNode* head) { m_pHead = head; }
    uint32 CountElements() const;               // 0x4F2AA0
    bool IsMemberOfList(void* item) const;      // 0x4F2AC4
};
VALIDATE_SIZE(CPtrList, 0x8);
VALIDATE_OFFSET(CPtrList, m_pHead, 0x0);

// CPtrListSingleLink (PtrList.h:86, size 0x08). Flush 0x4F2978
// external.
class CPtrListSingleLink : public CPtrList {
public:
    void Flush(); // 0x4F2978
};
VALIDATE_SIZE(CPtrListSingleLink, 0x8);

// CPtrListDoubleLink (PtrList.h:104, size 0x08). Flush 0x4F29FC,
// weak dtor 0x512054, both external.
class CPtrListDoubleLink : public CPtrList {
public:
    void Flush(); // 0x4F29FC
};
VALIDATE_SIZE(CPtrListDoubleLink, 0x8);

// CSector (Sector.h:27, size 0x10, DWARF).
class CSector {
public:
    CPtrListSingleLink m_buildingPtrListArray; // 0x00
    CPtrListDoubleLink m_dummyPtrListArray;    // 0x08

    // Inline-only in DWARF (no symbol); INFERENSI bodies.
    CPtrListSingleLink& GetOverlapBuildingPtrList() {
        return m_buildingPtrListArray;
    }
    CPtrListDoubleLink& GetOverlapDummyPtrList() {
        return m_dummyPtrListArray;
    }
};
VALIDATE_SIZE(CSector, 0x10);
VALIDATE_OFFSET(CSector, m_buildingPtrListArray, 0x0);
VALIDATE_OFFSET(CSector, m_dummyPtrListArray, 0x8);

// CRepeatSector (Sector.h:40, size 0x18, DWARF). List order
// TERAMATI from use: [0] vehicles, [1] peds, [2] objects.
class CRepeatSector {
public:
    CPtrListDoubleLink m_ptrListArray[3]; // 0x00
};
VALIDATE_SIZE(CRepeatSector, 0x18);
VALIDATE_OFFSET(CRepeatSector, m_ptrListArray, 0x0);

// CPlayerInfo (player.h:201, size 0x1D8, DWARF) — partial:
// only the fields CWorld touches are named; the rest is padding
// so Players[2] has the right stride. pPed at +0x00 (TERAMATI),
// CPlayerPedData object at +0x08 (DeAllocateData 0x4F131C is
// called on Players[i]+8; layout BELUM TERBUKTI), remote-vehicle
// pointer at +0xE0 (TERAMATI from
// FindPlayerSlotWithRemoteVehiclePointer; name INFERENSI).
class CPlayerInfo {
public:
    CPed* pPed = nullptr;        // 0x00
    uint8 m_playerPedData[0xD8]; // 0x08, CPlayerPedData (opaque)
    CVehicle* pRemoteVehicle;    // 0xE0, name INFERENSI
    uint8 m_padE8[0x1D8 - 0xE8]; // 0xE8

    void Process(int32 playerIndex); // 0x4ED8B0, external
};
VALIDATE_SIZE(CPlayerInfo, 0x1D8);
VALIDATE_OFFSET(CPlayerInfo, pPed, 0x0);
VALIDATE_OFFSET(CPlayerInfo, pRemoteVehicle, 0xE0);

class CWorld {
public:
    static CPlayerInfo Players[2];
    static uint8 PlayerInFocus;
    static uint8 bDoingCarCollisions;
    static uint8 bNoMoreCollisionTorque;
    static uint8 bIncludeDeadPeds;
    static uint8 bIncludeCarTyres;
    static uint8 bIncludeBikers;
    static uint8 bForceProcessControl;
    static uint8 bProcessCutsceneOnly;
    static uint8 bSecondShift;
    static CEntity* pIgnoreEntity;
    static float fWeaponSpreadRate;
    static uint32 ms_iProcessLineNumCrossings;
    static CVector SnookerTableMax;
    static CVector SnookerTableMin;
    static CSector ms_aSectors[14400];
    static CRepeatSector ms_aRepeatSectors[256];
    static CPtrListSingleLink ms_aLodPtrLists[900];
    static CPtrListDoubleLink ms_listMovingEntityPtrs;
    static CPtrListDoubleLink ms_listObjectsWithControlCode;
    static uint16 ms_nCurrentScanCode;
    static CColPoint m_aTempColPts[32];

    // --- Ledger symbols (address in comment) ---
    static void ResetLineTestOptions();        // 0x506E28
    static void Initialise();                  // 0x506E68
    static void ShutDown();                    // 0x506EE4
    static void Remove(CEntity* entity);       // 0x5073A0
    static void ClearForRestart();             // 0x5073F0
    static void Add(CEntity* entity);          // 0x507518
    // Bool order TERAMATI: buildings, vehicles, peds, objects,
    // dummies, seeThrough, shootThrough.
    static bool GetIsLineOfSightClear(const CVector& start,
                                      const CVector& end,
                                      bool buildings, bool vehicles,
                                      bool peds, bool objects,
                                      bool dummies, bool seeThrough,
                                      bool shootThrough); // 0x5075A4
    static bool GetIsLineOfSightSectorClear(
        CSector& sector, CRepeatSector& repeatSector,
        const CColLine& line, bool buildings, bool vehicles,
        bool peds, bool objects, bool dummies, bool seeThrough,
        bool shootThrough); // 0x508B70
    // Eighth bool forwarded to the sector-list test; its meaning
    // is BELUM TERBUKTI (CCollision::ProcessLineOfSight's last
    // bool).
    static bool ProcessLineOfSight(const CVector& start,
                                   const CVector& end,
                                   CColPoint& colPoint,
                                   CEntity*& entity, bool buildings,
                                   bool vehicles, bool peds,
                                   bool objects, bool dummies,
                                   bool seeThrough, bool shootThrough,
                                   bool extra); // 0x508C7C
    static bool ProcessLineOfSightSector(
        CSector& sector, CRepeatSector& repeatSector,
        const CColLine& line, CColPoint& colPoint, float& dist,
        CEntity*& entity, bool buildings, bool vehicles, bool peds,
        bool objects, bool dummies, bool seeThrough,
        bool shootThrough, bool extra); // 0x509DD0
    static bool ProcessLineOfSightSectorList(
        CPtrList& list, const CColLine& line, CColPoint& colPoint,
        float& dist, CEntity*& entity, bool seeThrough,
        bool shootThrough, bool extra); // 0x50A01C
    static bool CameraToIgnoreThisObject(CEntity* entity); // 0x50A688
    // Bool order: buildings, vehicles, peds, objects, dummies,
    // seeThrough.
    static bool ProcessVerticalLine(const CVector& pos, float distZ,
                                    CColPoint& colPoint,
                                    CEntity*& entity, bool buildings,
                                    bool vehicles, bool peds,
                                    bool objects, bool dummies,
                                    bool seeThrough,
                                    CStoredCollPoly* storedPoly); // 0x50A700
    static bool ProcessVerticalLineSector(
        CSector& sector, CRepeatSector& repeatSector,
        const CColLine& line, CColPoint& colPoint, CEntity*& entity,
        bool buildings, bool vehicles, bool peds, bool objects,
        bool dummies, bool seeThrough,
        CStoredCollPoly* storedPoly); // 0x50A87C
    static bool ProcessVerticalLine_FillGlobeColPoints(
        const CVector& pos, float distZ, CEntity*& entity,
        bool buildings, bool vehicles, bool peds, bool objects,
        bool dummies, bool seeThrough,
        CStoredCollPoly* storedPoly); // 0x50A9C8
    static bool ProcessVerticalLineSector_FillGlobeColPoints(
        CSector& sector, CRepeatSector& repeatSector,
        const CColLine& line, CEntity*& entity, bool buildings,
        bool vehicles, bool peds, bool objects, bool dummies,
        bool seeThrough, CStoredCollPoly* storedPoly); // 0x50AB3C
    static bool ProcessVerticalLineSectorList_FillGlobeColPoints(
        CPtrList& list, const CColLine& line, CEntity*& entity,
        bool seeThrough, CStoredCollPoly* storedPoly); // 0x50AC28
    static bool ProcessVerticalLineSectorList(
        CPtrList& list, const CColLine& line, CColPoint& colPoint,
        float& dist, CEntity*& entity, bool seeThrough,
        CStoredCollPoly* storedPoly); // 0x50AE14
    // Float roles TERAMATI: radius, then a threshold compared
    // against an object-info field, then a damage/force scale;
    // original parameter names BELUM TERBUKTI. entityA is the
    // "victim" compared per entity, entityB the attacker passed
    // to damage calls (INFERENSI).
    static void TriggerExplosion(const CVector& pos, float radius,
                                 float threshold, CEntity* entityA,
                                 CEntity* entityB, bool flag,
                                 float scale); // 0x50AF60
    static void TriggerExplosionSectorList(
        CPtrList& list, const CVector& pos, float radius,
        float threshold, CEntity* entityA, CEntity* entityB,
        bool flag, float scale); // 0x50B0F4
    static void CastShadow(float x1, float y1, float x2,
                           float y2); // 0x50BC5C
    static void CastShadowSectorList(CPtrList& list, float x1,
                                     float y1, float x2,
                                     float y2); // 0x50BD98
    static void ProcessForAnimViewer();        // 0x50BDD0
    static void Process();                     // 0x50BE40
    static void RemoveEntityInsteadOfProcessingIt(
        CEntity* entity); // 0x50C6BC
    static void ProcessAttachedEntities();     // 0x50C788
    static void RemoveFallenPeds();            // 0x50C984
    static void RemoveFallenCars();            // 0x50CB64
    static void ProcessPedsAfterPreRender();   // 0x50CDC8
    static void ClearScanCodes();              // 0x50CE20
    static bool GetIsLineOfSightSectorListClear(
        CPtrList& list, const CColLine& line, bool seeThrough,
        bool checkCamera); // 0x50CEE8
    // FindObjects family: bool after radius is "2D distance
    // only" (TERAMATI); then count/max/array and the five list
    // bools (buildings, vehicles, peds, objects, dummies).
    static void FindObjectsInRange(const CVector& pos, float radius,
                                   bool dist2D, int16* count,
                                   int16 maxCount, CEntity** entities,
                                   bool buildings, bool vehicles,
                                   bool peds, bool objects,
                                   bool dummies); // 0x50D01C
    static void FindObjectsInRangeSectorList(
        CPtrList& list, const CVector& pos, float radius, bool dist2D,
        int16* count, int16 maxCount, CEntity** entities); // 0x50D4E4
    static void FindObjectsOfTypeInRange(
        uint32 modelIndex, const CVector& pos, float radius,
        bool dist2D, int16* count, int16 maxCount,
        CEntity** entities, bool buildings, bool vehicles, bool peds,
        bool objects, bool dummies); // 0x50D594
    static void FindObjectsOfTypeInRangeSectorList(
        uint32 modelIndex, CPtrList& list, const CVector& pos,
        float radius, bool dist2D, int16* count, int16 maxCount,
        CEntity** entities); // 0x50DAA0
    static void FindLodOfTypeInRange(uint32 modelIndex,
                                     const CVector& pos, float radius,
                                     bool dist2D, int16* count,
                                     int16 maxCount,
                                     CEntity** entities); // 0x50DB5C
    static void FindObjectsKindaColliding(
        const CVector& pos, float radius, bool dist2D, int16* count,
        int16 maxCount, CEntity** entities, bool buildings,
        bool vehicles, bool peds, bool objects, bool dummies); // 0x50DD40
    static void FindObjectsKindaCollidingSectorList(
        CPtrList& list, const CVector& pos, float radius, bool dist2D,
        int16* count, int16 maxCount, CEntity** entities); // 0x50E2B0
    static void FindObjectsIntersectingCube(
        const CVector& min, const CVector& max, int16* count,
        int16 maxCount, CEntity** entities, bool buildings,
        bool vehicles, bool peds, bool objects, bool dummies); // 0x50E3BC
    static void FindObjectsIntersectingCubeSectorList(
        CPtrList& list, const CVector& min, const CVector& max,
        int16* count, int16 maxCount, CEntity** entities); // 0x50E660
    // Float order TERAMATI: minX, minY, maxX, maxY (sector rect).
    static void FindObjectsIntersectingAngledCollisionBox(
        const CBox& box, const CMatrix& matrix, const CVector& pos,
        float minX, float minY, float maxX, float maxY, int16* count,
        int16 maxCount, CEntity** entities, bool buildings,
        bool vehicles, bool peds, bool objects, bool dummies); // 0x50E74C
    static void FindObjectsIntersectingAngledCollisionBoxSectorList(
        CPtrList& list, const CBox& box, const CMatrix& matrix,
        const CVector& pos, int16* count, int16 maxCount,
        CEntity** entities); // 0x50EA14
    // Bool order TERAMATI: vehicles, peds, objects.
    static void FindMissionEntitiesIntersectingCube(
        const CVector& min, const CVector& max, int16* count,
        int16 maxCount, CEntity** entities, bool vehicles, bool peds,
        bool objects); // 0x50EB50
    static void FindMissionEntitiesIntersectingCubeSectorList(
        CPtrList& list, const CVector& min, const CVector& max,
        int16* count, int16 maxCount, CEntity** entities,
        bool vehicles, bool peds, bool objects); // 0x50ED54
    // modelIndex < 0 matches any model (TERAMATI). Bools: dist2D
    // then the five list bools.
    static CEntity* FindNearestObjectOfType(int32 modelIndex,
                                            const CVector& pos,
                                            float radius, bool dist2D,
                                            bool buildings, bool vehicles,
                                            bool peds, bool objects,
                                            bool dummies); // 0x50EE78
    static void FindNearestObjectOfTypeSectorList(
        int32 modelIndex, CPtrList& list, const CVector& pos,
        float radius, bool dist2D, CEntity** entity,
        float* dist); // 0x50F2F8
    static float FindGroundZForCoord(float x, float y); // 0x50F3A0
    static float FindGroundZFor3DCoord(float x, float y, float z,
                                       bool* found,
                                       CEntity** entity); // 0x50F408
    static float FindRoofZFor3DCoord(float x, float y, float z,
                                     bool* found); // 0x50F4A4
    static float FindLowestZForCoord(float x, float y); // 0x50F528
    static void CheckBlockListIntegrity(); // 0x50F590, bare ret
    static void RemoveReferencesToDeletedObject(
        CEntity* entity); // 0x50F594
    static void SetPedsOnFire(float x, float y, float z, float radius,
                              CEntity* creator); // 0x50F738
    static void SetPedsChoking(float x, float y, float z, float radius,
                               CEntity* creator); // 0x50F8E0
    static void SetCarsOnFire(float x, float y, float z, float radius,
                              CEntity* creator); // 0x50FA40
    static void SetWorldOnFire(float x, float y, float z, float radius,
                               CEntity* creator); // 0x50FB8C
    // Bools: buildings, vehicles, peds, objects, dummies,
    // checkCamera (forwarded only to the objects list, TERAMATI).
    static CEntity* TestSphereAgainstWorld(CVector pos, float radius,
                                           CEntity* ignore,
                                           bool buildings, bool vehicles,
                                           bool peds, bool objects,
                                           bool dummies,
                                           bool checkCamera); // 0x50FC18
    static int32 SprayPaintWorld(CVector& pos, CVector& outUp,
                                 float radius, bool increaseAlpha); // 0x50FEA4
    static void RepositionCertainDynamicObjects(); // 0x50FFE4
    static void RepositionOneObject(CEntity* entity); // 0x510058
    static void UseDetonator(CEntity* entity);        // 0x510798
    static CEntity* TestSphereAgainstSectorList(
        CPtrList& list, CVector pos, float radius, CEntity* ignore,
        bool checkCamera); // 0x510858
    static void PrintCarChanges();        // 0x510A7C
    static void RemoveStaticObjects();    // 0x510B18
    static void TestForBuildingsOnTopOfEachOther(); // 0x510CA4, bare ret
    static void TestForBuildingsOnTopOfEachOther(
        CPtrList& list); // 0x510CA8, walks list, no effect
    static void TestForUnusedModels();    // 0x510CC8
    static void TestForUnusedModels(CPtrList& list,
                                    int32* counts); // 0x510DE8
    static void ClearExcitingStuffFromArea(const CVector& pos,
                                           float radius,
                                           uint8 removeProjectiles); // 0x510E34
    static void ExtinguishAllCarFiresInArea(CVector pos,
                                            float radius); // 0x511280
    // Float order TERAMATI: minX, minY, minZ, maxX, maxY, maxZ.
    static void ClearCarsFromArea(float minX, float minY, float minZ,
                                  float maxX, float maxY,
                                  float maxZ); // 0x511348
    static void ClearPedsFromArea(float minX, float minY, float minZ,
                                  float maxX, float maxY,
                                  float maxZ); // 0x511568
    static void SetAllCarsCanBeDamaged(bool canBeDamaged); // 0x511680
    static void CallOffChaseForArea(float minX, float minY, float maxX,
                                    float maxY); // 0x5116E8
    // Floats: inner rect then rect expanded by 10 (TERAMATI).
    static void CallOffChaseForAreaSectorListVehicles(
        CPtrList& list, float minX, float minY, float maxX, float maxY,
        float extMinX, float extMinY, float extMaxX,
        float extMaxY); // 0x511874
    static void CallOffChaseForAreaSectorListPeds(
        CPtrList& list, float minX, float minY, float maxX, float maxY,
        float extMinX, float extMinY, float extMaxX,
        float extMaxY); // 0x511AC8
    static void HandleCollisionZoneChange(eLevelName oldLevel,
                                          eLevelName newLevel); // 0x511CAC, bare ret
    static void DoZoneTestForChaser(CPhysical* physical); // 0x511CB0, bare ret
    static void StopAllLawEnforcersInTheirTracks();       // 0x511CB4
    static int32 FindPlayerSlotWithPedPointer(void* ped); // 0x511D28
    static int32 FindPlayerSlotWithRemoteVehiclePointer(
        void* vehicle); // 0x511D58
    static int32 FindPlayerSlotWithVehiclePointer(
        CEntity* vehicle); // 0x511D88
    static CEntity* FindUnsuspectingTargetCar(CVector pos,
                                              CVector dir); // 0x511DC8
    static CEntity* FindUnsuspectingTargetPed(CVector pos,
                                              CVector dir); // 0x511ED8

    // --- Inline-only in DWARF (no symbol in the binary) ---
    // Declarations only; bodies were inlined at call sites.
    // AdvanceCurrentScanCode's body is TERAMATI from its inlined
    // expansions; the rest are INFERENSI from the declarations.
    static CSector& GetSector(int32 x, int32 y);
    static CRepeatSector& GetRepeatSector(int32 x, int32 y);
    static CPtrListSingleLink& GetLodPtrList(int32 x, int32 y);
    static CPtrListDoubleLink& GetMovingEntityPtrList();
    static CPtrListDoubleLink& GetObjectsWithControlCodePtrList();
    static void AdvanceCurrentScanCode();
    static uint16 GetCurrentScanCode();
    static float GetLightingAtPoint(const CVector& pos, float radius);
    static void Render();
    static void CheckBuildingOrientations();
    static bool FindZoneRespawnPoint(eLevelName level,
                                     eLevelName respawnLevel,
                                     CVector* pos);
    static bool IsPointInWorld(float x, float y);
};

VALIDATE_SIZE(CWorld, 0x1);
