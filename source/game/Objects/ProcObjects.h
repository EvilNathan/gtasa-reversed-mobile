#pragma once

#include "../../core/Types.h"
#include "../Core/SurfaceInfos.h" // bool8, g_surfaceInfos
#include "../Core/Vector.h"       // CVector
#include "../Maths/Quaternion.h"  // RwV3d, RwMatrixTag

// ProcObjects + BreakObject — originals in Objects/ProcObjects.cpp
// (ProcSurfaceInfo_c, ProcObjectMan_c) and Objects/BreakObject.cpp
// (BreakObject_c, BreakManager_c). All 45 ledger symbols (incl.
// C1/C2, D1/D2 aliases) reimplemented in ProcObjects.cpp from the
// arm64 disassembly of the locked target build (BreakObject
// 0x539844..0x53B1EC, ProcObjects 0x53F718..0x54093C; the two
// ProcObjectMan_c pool helpers sit inside the ProcSurfaceInfo_c
// range at 0x53F8C8 / 0x53FE80). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - List_c/ListItem_c (Core/List.h in the original) are not
//   reversed yet; only their layout (DWARF) and the method
//   declarations used here are given, bodies external
//   (0x43D7B8..0x43D884). The host test stubs them.
// - CPlantLocTri (VU/CustomGrassPipe/PlantsMgr.h) layout is
//   DWARF-exact below; its ctor/Add/Release belong to the
//   PlantsMgr batch.
// - CObject comes from Objects/Object.h (included by the .cpp
//   only); CBuilding creation is reached through asm-label
//   externals because Buildings/Building.h defines its own
//   CPhysical/CObject stand-ins that collide with Object.h.

class CEntity;
class CObject;
struct RwTexture; // RenderWare, incomplete here
struct RwRaster;  // RenderWare, incomplete here

// ListItem_c (Core/List.h, size 0x10, DWARF). Ctor/dtor external
// (0x43D7B8 / 0x43D7C0); the ProcObjectMan_c ctor/dtor call them
// for each of the 512 EntityItem_c pool slots.
class ListItem_c {
public:
    ListItem_c* m_prev; // 0x00
    ListItem_c* m_next; // 0x08

    ListItem_c();
    ~ListItem_c();
};

VALIDATE_SIZE(ListItem_c, 0x10);
VALIDATE_OFFSET(ListItem_c, m_prev, 0x0);
VALIDATE_OFFSET(ListItem_c, m_next, 0x8);

// List_c (Core/List.h, size 0x18, DWARF). Bodies external:
// ctor 0x43D7C4, dtor 0x43D7D0, AddItem 0x43D7D4,
// RemoveItem 0x43D804, RemoveHead 0x43D840, RemoveAll 0x43D884.
// Semantics INFERENSI from the call sites here (head insertion
// order is BELUM TERBUKTI from this batch).
class List_c {
public:
    ListItem_c* m_head;  // 0x00
    ListItem_c* m_tail;  // 0x08
    int32 m_numItems;    // 0x10

    List_c();
    ~List_c();
    int32 AddItem(ListItem_c* item);
    int32 RemoveItem(ListItem_c* item);
    ListItem_c* RemoveHead();
    int32 RemoveAll();
};

VALIDATE_SIZE(List_c, 0x18);
VALIDATE_OFFSET(List_c, m_head, 0x0);
VALIDATE_OFFSET(List_c, m_tail, 0x8);
VALIDATE_OFFSET(List_c, m_numItems, 0x10);

// EntityItem_c (ProcObjects.h:41, size 0x28, DWARF). No ctor
// symbol: the implicit ctor only runs ListItem_c's, leaving
// pData/pLocTri/m_allocatedMatrix uninitialised (TERAMATI from
// ProcObjectMan_c ctor 0x540360).
class EntityItem_c : public ListItem_c {
public:
    CEntity* pData;            // 0x10
    class CPlantLocTri* pLocTri; // 0x18
    bool8 m_allocatedMatrix;   // 0x20
};

VALIDATE_SIZE(EntityItem_c, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(EntityItem_c, pData, 0x10);
VALIDATE_OFFSET(EntityItem_c, pLocTri, 0x18);
VALIDATE_OFFSET(EntityItem_c, m_allocatedMatrix, 0x20);
#pragma GCC diagnostic pop

// CPlantLocTri (PlantsMgr.h, size 0x60, DWARF). Only the fields
// ProcObjects touches are named by the original; the rest keep
// their DWARF names. Bit order at +0x48 TERAMATI from DWARF
// bit_offset (7/6/5 -> LSB 0/1/2).
class CPlantLocTri {
public:
    CVector m_V1;           // 0x00
    CVector m_V2;           // 0x0C
    CVector m_V3;           // 0x18
    CVector m_Center;       // 0x24
    float m_SphereRadius;   // 0x30
    float m_Seed[3];        // 0x34
    uint16 m_nMaxNumPlants[3]; // 0x40
    uint8 m_nSurfaceType;   // 0x46
    uint8 m_nLighting;      // 0x47
    uint8 m_createsPlants : 1;  // 0x48 bit 0
    uint8 m_createsObjects : 1; // 0x48 bit 1
    uint8 m_createdObjects : 1; // 0x48 bit 2
    uint8 m_pad : 5;            // 0x48 bits 3..7
    // 0x49..0x4F padding
    CPlantLocTri* m_pNextTri; // 0x50
    CPlantLocTri* m_pPrevTri; // 0x58
};

VALIDATE_SIZE(CPlantLocTri, 0x60);
VALIDATE_OFFSET(CPlantLocTri, m_V1, 0x0);
VALIDATE_OFFSET(CPlantLocTri, m_V2, 0xC);
VALIDATE_OFFSET(CPlantLocTri, m_V3, 0x18);
VALIDATE_OFFSET(CPlantLocTri, m_Center, 0x24);
VALIDATE_OFFSET(CPlantLocTri, m_nSurfaceType, 0x46);
VALIDATE_OFFSET(CPlantLocTri, m_nLighting, 0x47);
VALIDATE_OFFSET(CPlantLocTri, m_pNextTri, 0x50);
VALIDATE_OFFSET(CPlantLocTri, m_pPrevTri, 0x58);

// ProcSurfaceInfo_c (ProcObjects.h:64, size 0x58, DWARF).
// Quirk TERAMATI: m_useGrid is a float (the bool8 Init argument
// is converted with ucvtf), and AddObjects only tests it != 0.
class ProcSurfaceInfo_c {
public:
    uint8 m_surfaceId;    // 0x00
    // 0x01..0x03 padding
    int32 m_modelIndex;   // 0x04
    float m_spacing;      // 0x08
    float m_density;      // 0x0C, 1 / spacing^2
    float m_minDistSq;    // 0x10, min(minDist, 80)^2
    float m_minRot;       // 0x14, radians
    float m_maxRot;       // 0x18, radians
    float m_minScale;     // 0x1C
    float m_maxScale;     // 0x20
    float m_minScaleZ;    // 0x24
    float m_maxScaleZ;    // 0x28
    float m_zOffMin;      // 0x2C
    float m_zOffMax;      // 0x30
    bool8 m_alignObj;     // 0x34
    // 0x35..0x37 padding
    float m_useGrid;      // 0x38
    // 0x3C..0x3F padding
    List_c m_entityList;  // 0x40

    ProcSurfaceInfo_c();  // 0x53F718, only m_entityList ctor
    ~ProcSurfaceInfo_c(); // 0x53F720, only m_entityList dtor

    // surfaceId/modelIndex are stored even when the model lookup
    // fails; then nothing else is written and 0 is returned
    // (0x53F728). minRotDeg/maxRotDeg are degrees.
    bool8 Init(char* surfaceName, char* modelName, float spacing,
               float minDist, int32 minRotDeg, int32 maxRotDeg,
               float minScale, float maxScale, float minScaleZ,
               float maxScaleZ, float zOffMin, float zOffMax,
               bool8 alignObj, bool8 useGrid);
    // Return every entity item to g_procObjMan's pool (not the
    // owner's — TERAMATI), DeleteRwObject + CWorld::Remove +
    // deleting dtor each entity (0x53F838).
    void Exit();
    // Spawn one object/building at pos with surface normal.
    // lighting is never read (TERAMATI). Returns the pool item,
    // or nullptr on failure — the item taken from the pool is
    // then lost, not returned (quirk TERAMATI 0x53F8D4).
    EntityItem_c* AddObject(CVector pos, CVector normal,
                            uint8 lighting);
    // Spawn over a plant triangle; returns how many spawned.
    // Nothing spawns while the camera is closer than
    // sqrt(m_minDistSq) to the triangle centre (TERAMATI).
    int32 AddObjects(CPlantLocTri* tri);
    // 2D point-in-triangle (edges V3->V1, V1->V2, V2->V3, sign
    // <= 0 is inside) plus plane height through V1 with plane
    // vector v4; the -v4.y*y term is the original's (0x53FE8C).
    bool8 IsPtInTriangle2D(float x, float y, CVector v1,
                           CVector v2, CVector v3, CVector v4,
                           float* outZ);
};

VALIDATE_SIZE(ProcSurfaceInfo_c, 0x58);
VALIDATE_OFFSET(ProcSurfaceInfo_c, m_surfaceId, 0x0);
VALIDATE_OFFSET(ProcSurfaceInfo_c, m_modelIndex, 0x4);
VALIDATE_OFFSET(ProcSurfaceInfo_c, m_spacing, 0x8);
VALIDATE_OFFSET(ProcSurfaceInfo_c, m_density, 0xC);
VALIDATE_OFFSET(ProcSurfaceInfo_c, m_minDistSq, 0x10);
VALIDATE_OFFSET(ProcSurfaceInfo_c, m_minRot, 0x14);
VALIDATE_OFFSET(ProcSurfaceInfo_c, m_alignObj, 0x34);
VALIDATE_OFFSET(ProcSurfaceInfo_c, m_useGrid, 0x38);
VALIDATE_OFFSET(ProcSurfaceInfo_c, m_entityList, 0x40);

// ProcObjectMan_c (ProcObjects.h:138, size 0x7C20, DWARF).
class ProcObjectMan_c {
public:
    int32 m_numAllocatedMatrices;             // 0x0000
    int32 m_numProcSurfaceInfos;              // 0x0004
    ProcSurfaceInfo_c m_procSurfaceInfos[128]; // 0x0008
    EntityItem_c m_entityItems[512];           // 0x2C08
    List_c m_entityPool;                       // 0x7C08

    ProcObjectMan_c();  // 0x540360, list/item ctors only
    ~ProcObjectMan_c(); // 0x5403C8

    // Pool all 512 items (the pool is NOT cleared first),
    // LoadDataFile, zero the matrix counter (0x540438).
    bool8 Init();
    // Exit every surface info (items go to g_procObjMan's pool),
    // then RemoveAll on this pool (0x5406AC).
    void Exit();
    void Update(); // 0x54077C, empty
    // AddObjects on every info whose surface matches the
    // triangle; returns the spawn count truncated to bool8
    // (quirk TERAMATI 0x540780).
    bool8 ProcessTriangleAdded(CPlantLocTri* tri);
    // Remove/destroy every entity spawned from this triangle
    // (0x540808).
    void ProcessTriangleRemoved(CPlantLocTri* tri);
    EntityItem_c* GetEntityFromPool();            // 0x53FE80
    void ReturnEntityToPool(EntityItem_c* item);  // 0x53F8C8
    // data\procobj.dat; inlined ProcSurfaceInfo_c::Init logic,
    // count increments even for unknown models, no 128 cap
    // (quirks TERAMATI 0x54049C).
    void LoadDataFile();
};

VALIDATE_SIZE(ProcObjectMan_c, 0x7C20);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(ProcObjectMan_c, m_numAllocatedMatrices, 0x0);
VALIDATE_OFFSET(ProcObjectMan_c, m_numProcSurfaceInfos, 0x4);
VALIDATE_OFFSET(ProcObjectMan_c, m_procSurfaceInfos, 0x8);
VALIDATE_OFFSET(ProcObjectMan_c, m_entityItems, 0x2C08);
VALIDATE_OFFSET(ProcObjectMan_c, m_entityPool, 0x7C08);
#pragma GCC diagnostic pop

// The one global instance (ProcObjects.cpp, libGTASA+0xC36618).
// Declared, not defined here: its definition belongs to the
// original TU's static init, which this batch does not
// reproduce. Several methods above use it instead of `this`.
extern ProcObjectMan_c g_procObjMan;

// RwTexCoords / RwRGBA (RenderWare, DWARF sizes 0x08 / 0x04).
struct RwTexCoords {
    float u;
    float v;
};
struct RwRGBA {
    uint8 red;
    uint8 green;
    uint8 blue;
    uint8 alpha;
};

VALIDATE_SIZE(RwTexCoords, 0x8);
VALIDATE_SIZE(RwRGBA, 0x4);

// BreakTri_t (BreakObject.h, size 0x48, DWARF).
typedef struct {
    RwV3d m_verts[3];         // 0x00
    RwTexCoords m_texCoords[3]; // 0x24
    RwRGBA m_col[3];          // 0x3C
} BreakTri_t;

VALIDATE_SIZE(BreakTri_t, 0x48);
VALIDATE_OFFSET(BreakTri_t, m_verts, 0x0);
VALIDATE_OFFSET(BreakTri_t, m_texCoords, 0x24);
VALIDATE_OFFSET(BreakTri_t, m_col, 0x3C);

// BreakGroup_t (BreakObject.h:111, size 0x80, DWARF).
typedef struct {
    RwMatrixTag m_mat;     // 0x00
    RwV3d m_vel;           // 0x40
    bool8 m_atRest;        // 0x4C
    // 0x4D padding
    uint16 m_numTris;      // 0x4E
    BreakTri_t* m_tris;    // 0x50
    RwTexture* m_pTexture; // 0x58
    uint8 m_restAxisId;    // 0x60
    // 0x61..0x63 padding
    float m_restHeight;    // 0x64
    float m_spinSpeed;     // 0x68
    RwV3d m_spinAxis;      // 0x6C
    int32 m_timer;         // 0x78
    // 0x7C..0x7F padding
} BreakGroup_t;

VALIDATE_SIZE(BreakGroup_t, 0x80);
VALIDATE_OFFSET(BreakGroup_t, m_mat, 0x0);
VALIDATE_OFFSET(BreakGroup_t, m_vel, 0x40);
VALIDATE_OFFSET(BreakGroup_t, m_atRest, 0x4C);
VALIDATE_OFFSET(BreakGroup_t, m_numTris, 0x4E);
VALIDATE_OFFSET(BreakGroup_t, m_tris, 0x50);
VALIDATE_OFFSET(BreakGroup_t, m_pTexture, 0x58);
VALIDATE_OFFSET(BreakGroup_t, m_restAxisId, 0x60);
VALIDATE_OFFSET(BreakGroup_t, m_restHeight, 0x64);
VALIDATE_OFFSET(BreakGroup_t, m_spinSpeed, 0x68);
VALIDATE_OFFSET(BreakGroup_t, m_spinAxis, 0x6C);
VALIDATE_OFFSET(BreakGroup_t, m_timer, 0x78);

// Name32_t (BreakObject.h; only pointed to here, size
// INFERENSI from the name).
typedef char Name32_t[32];

// BreakInfo_t (BreakObject.h:68, size 0x60, DWARF). The
// breakable-plugin payload attached to a clump.
typedef struct {
    uint32 version;      // 0x00
    uint16 numVerts;     // 0x04
    // 0x06..0x07 padding
    float* verts;        // 0x08, 3 per vertex
    float* texCoords;    // 0x10, 2 per vertex
    uint8* preLitCols;   // 0x18, 4 per vertex
    uint16 numTris;      // 0x20
    // 0x22..0x27 padding
    uint16* vtxIndices;  // 0x28, 3 per tri
    uint16* groupId;     // 0x30, 1 per tri
    uint16 numGroups;    // 0x38
    // 0x3A..0x3F padding
    RwTexture** pTexture;   // 0x40, 1 per group
    Name32_t* texNames;     // 0x48
    Name32_t* texMaskNames; // 0x50
    float* matCols;         // 0x58, 3 per group
} BreakInfo_t;

VALIDATE_SIZE(BreakInfo_t, 0x60);
VALIDATE_OFFSET(BreakInfo_t, version, 0x0);
VALIDATE_OFFSET(BreakInfo_t, numVerts, 0x4);
VALIDATE_OFFSET(BreakInfo_t, verts, 0x8);
VALIDATE_OFFSET(BreakInfo_t, texCoords, 0x10);
VALIDATE_OFFSET(BreakInfo_t, preLitCols, 0x18);
VALIDATE_OFFSET(BreakInfo_t, numTris, 0x20);
VALIDATE_OFFSET(BreakInfo_t, vtxIndices, 0x28);
VALIDATE_OFFSET(BreakInfo_t, groupId, 0x30);
VALIDATE_OFFSET(BreakInfo_t, numGroups, 0x38);
VALIDATE_OFFSET(BreakInfo_t, pTexture, 0x40);
VALIDATE_OFFSET(BreakInfo_t, texNames, 0x48);
VALIDATE_OFFSET(BreakInfo_t, texMaskNames, 0x50);
VALIDATE_OFFSET(BreakInfo_t, matCols, 0x58);

// BreakObject_c (BreakObject.h:141, size 0x28, DWARF).
class BreakObject_c {
public:
    bool8 m_smashed;       // 0x00, actually the Init type byte
    bool8 m_active;        // 0x01
    bool8 m_produceSparks; // 0x02
    bool8 m_drawLast;      // 0x03
    int32 m_numGroups;     // 0x04
    BreakGroup_t* m_groups; // 0x08
    int32 m_age;           // 0x10
    float m_groundZ;       // 0x14
    RwV3d m_groundNormal;  // 0x18

    // Only m_smashed/m_active/m_groups are initialised
    // (0x539844); the rest is left as-is (quirk TERAMATI).
    BreakObject_c();
    ~BreakObject_c(); // 0x539850, empty

    // type 1 = one group per triangle, else info->numGroups
    // groups. Returns 0 without touching anything when the
    // object has no clump/break info (0x53A438).
    bool8 Init(CObject* object, RwV3d* velocity, float velScale,
               int32 type);
    // Free textures/tris/groups, m_active = 0; m_groups and
    // m_numGroups are NOT cleared (0x53A66C).
    void Exit();
    void Update(float timeStep);    // 0x53AA94
    void Render(bool8 drawLast);    // 0x53ADC0
    void DoCollision(BreakGroup_t* group, float timeStep);
    // 0x53AA70
    void DoCollisionResponse(BreakGroup_t* group, float timeStep,
                             RwV3d* normal, float groundZ);
    // 0x53A700
    void CalcGroupCenter(BreakGroup_t* group); // 0x539854
    void SetGroupData(RwMatrixTag* matrix, RwV3d* velocity,
                      float velScale);         // 0x539B24
    void SetBreakInfo(BreakInfo_t* info, int32 type);
    // 0x539D5C
};

VALIDATE_SIZE(BreakObject_c, 0x28);
VALIDATE_OFFSET(BreakObject_c, m_smashed, 0x0);
VALIDATE_OFFSET(BreakObject_c, m_active, 0x1);
VALIDATE_OFFSET(BreakObject_c, m_produceSparks, 0x2);
VALIDATE_OFFSET(BreakObject_c, m_drawLast, 0x3);
VALIDATE_OFFSET(BreakObject_c, m_numGroups, 0x4);
VALIDATE_OFFSET(BreakObject_c, m_groups, 0x8);
VALIDATE_OFFSET(BreakObject_c, m_age, 0x10);
VALIDATE_OFFSET(BreakObject_c, m_groundZ, 0x14);
VALIDATE_OFFSET(BreakObject_c, m_groundNormal, 0x18);

// BreakManager_c (BreakObject.h:209, size 0xA00, DWARF).
class BreakManager_c {
public:
    BreakObject_c m_breakObjects[64]; // 0x000

    BreakManager_c();  // 0x53AFB0
    ~BreakManager_c(); // 0x53AFCC, empty

    bool8 Init(); // 0x53AFD0, returns 1
    void Exit();  // 0x53AFD8, empty
    void Update(float timeStep);  // 0x53AFDC
    void Render(bool8 drawLast);  // 0x53B028
    bool8 Add(CObject* object, RwV3d* velocity, float velScale,
              int32 type);        // 0x53B0B0
    BreakObject_c* GetFirstFreeSlot(); // 0x53B0FC
    void ResetAll();                   // 0x53B120
};

VALIDATE_SIZE(BreakManager_c, 0xA00);
VALIDATE_OFFSET(BreakManager_c, m_breakObjects, 0x0);

// The one global instance (BreakObject.cpp, libGTASA+0xC31CF0);
// declared, not defined here (see g_procObjMan note).
extern BreakManager_c g_breakMan;
