#pragma once

#include "ColPrimitives.h"
#include "../Maths/Matrix.h"
#include "../Maths/Maths.h"

// CCollision — original in Collision/Collision.cpp (DWARF decl
// Collision.h:89, byte_size 0x01: static-only). All 57 ledger
// CCollision symbols plus the two free functions from
// Collision/Collision.cpp (ProcessDiscCollision,
// ResetMadeInvisibleObjects) are reimplemented in Collision.cpp
// from the arm64 disassembly at 0x39C2C0..0x3A3C2C of the locked
// target build. Status: reversed, NOT yet verified on device.
// Claims below are TERAMATI (read from the binary/DWARF) unless
// marked INFERENSI.
//

class CColModel;
class CCollisionData;
class CColTriangle;
class CColTrianglePlane;
class CEntity;
class CVehicle;
class CPed;

// DWARF type name only; values BELUM TERBUKTI (no symbol uses them
// in this batch). ms_collisionInMemory is 4 bytes (TERAMATI).
enum eLevelName : int32 { LEVEL_GENERIC = 0 };

// CStoredCollPoly (Collision/StoredCollPoly.h:20, size 0x2C).
class CStoredCollPoly {
public:
    CVector V1;              // 0x00
    CVector V2;              // 0x0C
    CVector V3;              // 0x18
    bool bValidPolyStored;   // 0x24
    uint32 lighting;         // 0x28
};

VALIDATE_SIZE(CStoredCollPoly, 0x2C);
VALIDATE_OFFSET(CStoredCollPoly, V1, 0x0);
VALIDATE_OFFSET(CStoredCollPoly, V2, 0xC);
VALIDATE_OFFSET(CStoredCollPoly, V3, 0x18);
VALIDATE_OFFSET(CStoredCollPoly, bValidPolyStored, 0x24);
VALIDATE_OFFSET(CStoredCollPoly, lighting, 0x28);

// CColCacheEntry (Collision.h:31, size 0x18). type: 0 = entity
// marker (pEnt set only on the first entry for that entity),
// 1 = triangle, 2 = sphere, 3 = box (TERAMATI in
// SphereCastVsEntity/SphereCastVsCaches). The AddNew* methods have
// no symbol (inlined in the original); the inline bodies below
// reproduce the inlined sequences, including the cap: when
// gNumColCacheEntries > 0x62 nothing is added and the caller
// treats the cast as found (TERAMATI).
class CColCacheEntry {
public:
    uint8 type;        // 0x00
    CEntity* pEnt;     // 0x08
    uint16 triId;      // 0x10 (signed values stored: double-sided
                       // triangles use ~index, TERAMATI)
    uint16 sphId;      // 0x12
    uint16 boxId;      // 0x14

    bool AddNewEnt(CEntity* ent);
    bool AddNewTri(int32 tri);
    bool AddNewSph(int32 sph);
    bool AddNewBox(int32 box);
};

VALIDATE_SIZE(CColCacheEntry, 0x18);
VALIDATE_OFFSET(CColCacheEntry, type, 0x0);
VALIDATE_OFFSET(CColCacheEntry, pEnt, 0x8);
VALIDATE_OFFSET(CColCacheEntry, triId, 0x10);
VALIDATE_OFFSET(CColCacheEntry, sphId, 0x12);
VALIDATE_OFFSET(CColCacheEntry, boxId, 0x14);

// CLink<T> / CLinkList<T> (Templates/LinkList.h; CLink size 0x18,
// CLinkList size 0x68, DWARF). Only the layout and the operations
// CCollision inlines are reproduced here.
template <typename T>
class CLink {
public:
    T item;            // 0x00
    CLink* m_pPrev;    // 0x08
    CLink* m_pNext;    // 0x10
};

VALIDATE_SIZE(CLink<CCollisionData*>, 0x18);
VALIDATE_OFFSET(CLink<CCollisionData*>, item, 0x0);
VALIDATE_OFFSET(CLink<CCollisionData*>, m_pPrev, 0x8);
VALIDATE_OFFSET(CLink<CCollisionData*>, m_pNext, 0x10);

template <typename T>
class CLinkList {
public:
    CLink<T> m_firstLink;      // 0x00 sentinel, used list head
    CLink<T> m_lastLink;       // 0x18 sentinel, used list tail
    CLink<T> m_firstFreeLink;  // 0x30 sentinel, free list head
    CLink<T> m_lastFreeLink;   // 0x48 sentinel, free list tail
    CLink<T>* m_pStore;        // 0x60

    // Unlink a node from whichever list it is in (inlined in the
    // original at every call site, TERAMATI).
    static void RemoveLink(CLink<T>* link) {
        link->m_pPrev->m_pNext = link->m_pNext;
        link->m_pNext->m_pPrev = link->m_pPrev;
    }
    // Insert at the head of the used / free list (TERAMATI).
    void InsertLink(CLink<T>* link) {
        link->m_pPrev = &m_firstLink;
        link->m_pNext = m_firstLink.m_pNext;
        m_firstLink.m_pNext->m_pPrev = link;
        m_firstLink.m_pNext = link;
    }
    void InsertFreeLink(CLink<T>* link) {
        link->m_pPrev = &m_firstFreeLink;
        link->m_pNext = m_firstFreeLink.m_pNext;
        m_firstFreeLink.m_pNext->m_pPrev = link;
        m_firstFreeLink.m_pNext = link;
    }
};

VALIDATE_SIZE(CLinkList<CCollisionData*>, 0x68);
VALIDATE_OFFSET(CLinkList<CCollisionData*>, m_firstLink, 0x0);
VALIDATE_OFFSET(CLinkList<CCollisionData*>, m_lastLink, 0x18);
VALIDATE_OFFSET(CLinkList<CCollisionData*>, m_firstFreeLink, 0x30);
VALIDATE_OFFSET(CLinkList<CCollisionData*>, m_lastFreeLink, 0x48);
VALIDATE_OFFSET(CLinkList<CCollisionData*>, m_pStore, 0x60);

class CCollision {
public:
    static void Init();                    // 0x39C2C0
    static void Shutdown();                // 0x39C374
    static void Update();                  // 0x39C3D8 (empty)
    static void SortOutCollisionAfterLoad();  // 0x39C3DC

    // Declared in DWARF (Collision.h) but no symbol in the binary
    // (inlined/dead/other TU): declared only, NOT implemented.
    static void LoadCollisionScreen(eLevelName level);
    static void LoadCollisionWhenINeedIt(bool arg);
    static void SetCollisionInMemory(eLevelName level);
    static eLevelName GetCollisionInMemory();

    static void CalculateTrianglePlanes(CColModel* model);       // 0x39C40C
    static void CalculateTrianglePlanes(CCollisionData* data);   // 0x39C41C
    static void RemoveTrianglePlanes(CColModel* model);          // 0x39C564
    static void RemoveTrianglePlanes(CCollisionData* data);      // 0x39C5D8

    static bool TestSphereSphere(const CColSphere& a,
                                 const CColSphere& b);           // 0x39C648
    // distSq is the best (smallest) squared distance so far.
    static bool ProcessSphereSphere(const CColSphere& a,
                                    const CColSphere& b,
                                    CColPoint& colPoint,
                                    float& distSq);              // 0x39C68C
    // Declared in DWARF, no symbol: declared only.
    static bool ProcessSphereSphere(const CColSphere& a,
                                    const CVector& pos,
                                    const CColSphere& b,
                                    CColPoint& colPoint, float& distSq);

    static bool TestSphereBox(const CSphere& sphere,
                              const CBox& box);                  // 0x39C8B8
    static bool ProcessSphereBox(const CColSphere& sphere,
                                 const CColBox& box,
                                 CColPoint& colPoint,
                                 float& distSq);                 // 0x39C960

    // NON-static in the original (DWARF artificial this, ignored
    // at runtime, TERAMATI 0x39CD88).
    bool PointInTriangle(const CVector& point,
                         const CVector* vertices);               // 0x39CD88
    static bool TestSphereTriangle(const CColSphere& sphere,
                                   const CVector* vertices,
                                   const CColTriangle& triangle,
                                   const CColTrianglePlane& plane);  // 0x39CE4C
    static bool ProcessSphereTriangle(const CColSphere& sphere,
                                      const CVector* vertices,
                                      const CColTriangle& triangle,
                                      const CColTrianglePlane& plane,
                                      CColPoint& colPoint,
                                      float& distSq);            // 0x39D164

    static bool TestLineSphere(const CColLine& line,
                               const CColSphere& sphere);        // 0x39D5C4
    static float DistToLine(const CVector* start, const CVector* end,
                            const CVector* point);               // 0x39D6D0
    static float DistToLineSqr(const CVector* start,
                               const CVector* end,
                               const CVector* point);            // 0x39D784
    static float DistToMathematicalLine(const CVector* start,
                                        const CVector* end,
                                        const CVector* point);   // 0x39D830
    // Direction (dirX,dirY) is assumed unit length (TERAMATI).
    static float DistToMathematicalLine2D(float x1, float y1,
                                          float dirX, float dirY,
                                          float x2, float y2);   // 0x39D8A4
    static float DistAlongLine2D(float x1, float y1, float dirX,
                                 float dirY, float x2, float y2);  // 0x39D8D4
    // dist is the best (smallest) line parameter t so far.
    static bool ProcessLineSphere(const CColLine& line,
                                  const CColSphere& sphere,
                                  CColPoint& colPoint, float& dist);  // 0x39D8E8
    static bool TestLineBox_DW(const CColLine& line,
                               const CBox& box);                 // 0x39DA3C
    static bool TestLineBox(const CColLine& line,
                            const CBox& box);                    // 0x39DCDC
    static bool TestVerticalLineBox(const CColLine& line,
                                    const CBox& box);            // 0x39DCE0
    static bool ProcessLineBox(const CColLine& line,
                               const CColBox& box,
                               CColPoint& colPoint, float& dist);  // 0x39DD7C
    // Point+direction segments (TERAMATI), not two endpoints.
    static bool Test2DLineAgainst2DLine(float x1, float y1,
                                        float dir1x, float dir1y,
                                        float x3, float y3,
                                        float dir2x, float dir2y); // 0x39E2BC
    static bool TestLineTriangle(const CColLine& line,
                                 const CVector* vertices,
                                 const CColTriangle& triangle,
                                 const CColTrianglePlane& plane);  // 0x39E488
    static bool ProcessLineTriangle(const CColLine& line,
                                    const CVector* vertices,
                                    const CColTriangle& triangle,
                                    const CColTrianglePlane& plane,
                                    CColPoint& colPoint, float& dist,
                                    CStoredCollPoly* storedPoly);  // 0x39E6BC

    // bSeeThrough/bShootThrough: skip surfaces of that kind when
    // true (order TERAMATI, names INFERENSI).
    static bool TestLineOfSight(const CColLine& line,
                                const CMatrix& matrix, CColModel& model,
                                bool bSeeThrough, bool bShootThrough);  // 0x39E998
    static bool ProcessLineOfSight(const CColLine& line,
                                   const CMatrix& matrix, CColModel& model,
                                   CColPoint& colPoint, float& dist,
                                   bool bSeeThrough, bool bShootThrough);  // 0x39EC3C
    static bool ProcessVerticalLineTriangle(
        const CColLine& line, const CVector* vertices,
        const CColTriangle& triangle, const CColTrianglePlane& plane,
        CColPoint& colPoint, float& dist,
        CStoredCollPoly* storedPoly);                            // 0x39EF6C
    // Only bSeeThrough is consulted (TERAMATI); bShootThrough is
    // accepted and ignored.
    static bool ProcessVerticalLine(const CColLine& line,
                                    const CMatrix& matrix, CColModel& model,
                                    CColPoint& colPoint, float& dist,
                                    bool bSeeThrough, bool bShootThrough,
                                    CStoredCollPoly* storedPoly);  // 0x39F24C
    static bool IsStoredPolyStillValidVerticalLine(
        const CVector& point, float endZ, CColPoint& colPoint,
        CStoredCollPoly* storedPoly);                            // 0x39F5C0

    // Declared in DWARF, no symbol: declared only.
    static bool TestPillWithSpheresInColModel(const CColLine& line,
                                              float radius,
                                              const CMatrix& matrix,
                                              CColModel& model);
    static bool TestLineWithSpecificTris(const CColLine& line,
                                         const CMatrix& matrix,
                                         CColModel& model, uint8 arg);

    // Returns the number of collision points written. aColPoints2
    // and aFloats are per-disc outputs (wheel discs of model A);
    // bDoMultiplePoints lets each sphere of A start a fresh point
    // (names INFERENSI, behaviour TERAMATI).
    static int32 ProcessColModels(const CMatrix& matrixA, CColModel& modelA,
                                  const CMatrix& matrixB, CColModel& modelB,
                                  CColPoint* aColPoints,
                                  CColPoint* aColPoints2, float* aFloats,
                                  bool bDoMultiplePoints);       // 0x39F854

    static void GetBoundingBoxFromTwoSpheres(CColBox* box,
                                              CColSphere* sphereA,
                                              CColSphere* sphereB);  // 0x3A1438

    // Camera collision cache. In the Check* functions the CColBox*
    // actually points at the big bounding CColSphere (centre at
    // +0x00, radius at +0x0C overlay box min.x..max.x, TERAMATI).
    static bool CheckCameraCollisionBuildings(int x, int y, CColBox* box,
                                              CColSphere* sphereA,
                                              CColSphere* sphereB,
                                              CColSphere* sphereC);  // 0x3A14C0
    static bool SphereCastVsEntity(CColSphere* sphereA,
                                   CColSphere* sphereB,
                                   CEntity* entity);             // 0x3A1660
    static bool IsThisVehicleSittingOnMe(CVehicle* vehicle,
                                         CVehicle* other);       // 0x3A1DC4
    static bool CheckCameraCollisionVehicles(int x, int y, CColBox* box,
                                             CColSphere* sphereA,
                                             CColSphere* sphereB,
                                             CColSphere* sphereC,
                                             CVector* speed);    // 0x3A1E64
    static bool CheckCameraCollisionObjects(int x, int y, CColBox* box,
                                            CColSphere* sphereA,
                                            CColSphere* sphereB,
                                            CColSphere* sphereC);  // 0x3A20C8
    static bool CheckCameraCollisionPeds(int x, int y, CVector* pos,
                                         CVector* dir, float* arg);  // 0x3A2230
    static bool BuildCacheOfCameraCollision(CColSphere* sphereA,
                                            CColSphere* sphereB);  // 0x3A23D8
    static bool CheckPeds(CVector* pos, CVector* dir, float* arg);  // 0x3A271C
    static bool CameraConeCastVsWorldCollision(CColSphere* sphereA,
                                               CColSphere* sphereB,
                                               float* outRatio,
                                               float startRatio);  // 0x3A2868
    static bool SphereCastVsCaches(CColSphere* sphere, CVector* move,
                                   int numEntries, CColCacheEntry* cache,
                                   int* numOutEntries,
                                   CColCacheEntry* cacheOut);    // 0x3A29E0
    static bool SphereCastVsBBox(CColSphere* sphereA, CColSphere* sphereB,
                                 CColBox* box);                  // 0x3A2DA4
    static bool SphereCastVsSphere(CColSphere* sphereA,
                                   CColSphere* sphereB,
                                   CColSphere* sphere);          // 0x3A2E40
    // point is moved to the plane intersection on success.
    static int32 RayPolyPOP(CVector* point, CVector* dir,
                            CColTriangle* triangle, CVector* normal,
                            CVector* planePoint);                // 0x3A2F1C
    // Returns 0, 2 or 4 only (dominant axis x/y/z, TERAMATI).
    static int32 GetPrincipleAxis(CVector* vec);                 // 0x3A2FA0
    static bool PointInPoly(CVector* point, CColTriangle* triangle,
                            CVector* normal, CVector* vertices);  // 0x3A2FD4
    static void ClosestPointOnLine(CVector* point, CVector* start,
                                   CVector* end, CVector* out);  // 0x3A3140
    // out[3] receives the closest point on each triangle edge.
    static void ClosestPointsOnPoly(CColTriangle* triangle,
                                    CVector* vertices, CVector* point,
                                    CVector* out);               // 0x3A31F0
    // *point is replaced by the closest of points[3].
    static void Closest3(CVector* points, CVector* point);       // 0x3A3400
    // *point is replaced by the closest point on the poly edges.
    static void ClosestPointOnPoly(CColTriangle* triangle,
                                   CVector* vertices,
                                   CVector* point);              // 0x3A34CC
    static bool SphereCastVersusVsPoly(CColSphere* sphereA,
                                       CColSphere* sphereB,
                                       CColTriangle* triangle,
                                       CColTrianglePlane* plane,
                                       CVector* vertices);       // 0x3A3724
    static bool SphereVsEntity(CColSphere* sphere, CEntity* entity);  // 0x3A3934

    static bool bCamCollideWithVehicles;   // 0x85EBEC, init true
    static bool bCamCollideWithObjects;    // 0x85EBED, init true
    static bool bCamCollideWithBuildings;  // 0x85EBEE, init true
    static bool bCamCollideWithPeds;       // 0x85EBEF, init true
    static float relVelCamCollisionVehiclesSqr;  // 0x85EBF0, init 0.01f
    static uint32 ms_iProcessLineNumCrossings;   // 0x972F2C

protected:
    static CLinkList<CCollisionData*> ms_colModelCache;  // 0x972EC0
    static eLevelName ms_collisionInMemory;              // 0x972F28
};

VALIDATE_SIZE(CCollision, 0x1);

// Free functions from Collision/Collision.cpp.
bool ProcessDiscCollision(CColPoint& pointA, const CMatrix& matrix,
                          const CColDisk& disk, CColPoint& pointB,
                          bool& found, float& dist,
                          CColPoint& pointC);                    // 0x39E320
void ResetMadeInvisibleObjects();                                // 0x3A27E8

// Helpers with symbols in the same address range (ledger source
// Maths/Vector.h), implemented here because Collision.cpp is their
// only caller in this batch.
void CalculateColPointInsideBox(const CBox& box, const CVector& point,
                                CColPoint& colPoint);            // 0x39C7A4
float ClosestSquaredDistanceBetweenFiniteLines(CVector* startB,
                                               CVector* startA,
                                               CVector* endA,
                                               CVector* dirB,
                                               float dirBSqr);  // 0x3A35A4

// ---- External dependencies, not yet reversed in this repo -------
// Declared only so Collision.cpp links; move to their own headers
// when those classes are reversed (dedupe then). Addresses are the
// locked target's (TERAMATI from nm).
#include "../Core/Placeable.h" // CPlaceable, CSimpleTransform (reversed)
class CEntity {
public:
    CColModel& GetColModel();                    // 0x4CDCDC
    bool DoesNotCollideWithFlyers();             // 0x4CBD30
    CVector GetBoundCentre() const;              // 0x4CB9F8
    void RegisterReference(CEntity** ref);       // 0x4F3B58
    void CleanUpOldReference(CEntity** ref);     // 0x4F3E0C
};
class CVehicle : public CEntity {};
class CPed : public CEntity {
public:
    bool IsPlayer() const;  // 0x595400
};
class CCamera {
public:
    // Padded to the canonical size (Core/Camera.h
    // VALIDATE_SIZE 0xDB0, TERAMATI): Collision.cpp overlays
    // the camera position at +0x9A0. Extern-only here, the
    // definition is Camera.cpp's.
    char m_pad0[0xDB0];
    bool IsExtraEntityToIgnore(CEntity* entity);  // 0x4BF8B0
};
VALIDATE_SIZE(CCamera, 0xDB0);
extern CCamera TheCamera;  // 0xBBA8D0

// Sector lists (layout TERAMATI from the Check* functions; type
// names INFERENSI). Node: item +0x00, next +0x08.
struct CPtrNode {
    CEntity* item;
    CPtrNode* next;
};
struct CSector {          // element size 0x10
    CPtrNode* buildings;  // 0x00
    CPtrNode* dummy;      // 0x08 (name INFERENSI)
};
struct CRepeatSector {    // element size 0x18
    CPtrNode* vehicles;   // 0x00
    CPtrNode* peds;       // 0x08
    CPtrNode* objects;    // 0x10
};
VALIDATE_SIZE(CSector, 0x10);
VALIDATE_SIZE(CRepeatSector, 0x18);

class CWorld {
public:
    static CSector ms_aSectors[];            // 0xBDCB20, 120x120
    static CRepeatSector ms_aRepeatSectors[];  // 0xC14F20, 16x16
    static CEntity* pIgnoreEntity;           // 0xBDCAF8
    static uint16 ms_nCurrentScanCode;       // 0xC18350
    static void ClearScanCodes();            // 0x50CE20
    static bool CameraToIgnoreThisObject(CEntity* entity);  // 0x50A688
};
class CModelInfo {
public:
    static void* ms_modelInfoPtrs[20000];  // 0xB666E0; entry+0x30 = col model
};
class SurfaceInfos_c {
public:
    bool IsSeeThrough(uint32 surface);    // 0x501B50
    bool IsShootThrough(uint32 surface);  // 0x501B64
};
extern SurfaceInfos_c g_surfaceInfos;  // 0xBD6B6C
class CStreaming {
public:
    static void LoadAllRequestedModels(bool arg);  // 0x396B28
};
class CTask {};
class CTaskManager {
public:
    CTask* FindActiveTaskByType(int type) const;  // 0x649348
};
class CPedIntelligence {
public:
    CTask* GetTaskHold(bool arg) const;  // 0x5BCC40
};
class CTaskComplexEnterCar {
public:
    CEntity* GetCameraAvoidVehicle();  // 0x5FDDB4 (non-static in
                                       // DWARF, called on the task)
};

CPed* FindPlayerPed(int player);                    // 0x4EFAE0
CVehicle* FindPlayerVehicle(int player, bool arg);  // 0x4EFDEC
CVector* FindPlayerSpeed(int player);               // 0x4F0378 (INFERENSI)
float GetNearestDistanceOfPedSphereToCameraNearClip(CPed* ped);  // 0x4C0218

extern CColCacheEntry* gpColCache;    // 0x975FF0
extern CColCacheEntry* gpColCache2;   // 0x975FF8
extern int32 gNumColCacheEntries;     // 0x976000
extern int32 gNumEntitiesSetInvisible;  // 0x976004
extern CEntity** gpMadeInvisibleEntities;  // 0x976008
extern int32 gnLeft;    // 0x976058
extern int32 gnBottom;  // 0x97605C
extern int32 gnRight;   // 0x976060
extern int32 gnTop;     // 0x976064
extern bool gbTryDoubleSidedCollision;  // 0x976080
extern float gLimitPrecisionOfBinarySearch;  // 0x85EBE8, init 0.001f
extern float gPedCylinderWidth;              // 0x885C38, init 1.0f
extern float gLastRadiusUsedInCollisionPreventionOfCamera;  // 0xBBBA2C
