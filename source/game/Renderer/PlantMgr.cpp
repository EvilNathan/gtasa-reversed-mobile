// CPlantMgr — reimplemented from the arm64 disassembly of the
// locked target (0x38F368..0x390F1C). Reversed, NOT verified.
// All offsets/constants TERAMATI unless marked otherwise.

#include "PlantMgr.h"

#include <cmath>
#include <cstdlib>

#include "../Maths/Maths.h" // operator*(CMatrix, CVector)

// ---- statics (addresses in PlantMgr.h) -----------------------------
CPlantColEntEntry* CPlantMgr::m_UnusedColEntListHead;
CPlantColEntEntry* CPlantMgr::m_CloseColEntListHead;
CPlantColEntEntry CPlantMgr::m_ColEntCacheTab[40];
CPlantLocTri* CPlantMgr::m_UnusedLocTriListHead;
CPlantLocTri* CPlantMgr::m_CloseLocTriListHead[4];
CPlantLocTri CPlantMgr::m_LocTrisTab[256];
uint16 CPlantMgr::m_scanCode;
CRGBA CPlantMgr::m_AmbientColor;
RwTexture* CPlantMgr::PC_PlantTextureTab0[4];
RwTexture* CPlantMgr::PC_PlantTextureTab1[4];
RwTexture* CPlantMgr::PC_PlantTextureTab2[4];
RwTexture* CPlantMgr::PC_PlantTextureTab3[4];
RwTexture** CPlantMgr::PC_PlantSlotTextureTab[4];
RpAtomic* CPlantMgr::PC_PlantModelsTab0[4];
RpAtomic* CPlantMgr::PC_PlantModelsTab1[4];
RpAtomic* CPlantMgr::PC_PlantModelsTab2[4];
RpAtomic* CPlantMgr::PC_PlantModelsTab3[4];
RpAtomic** CPlantMgr::PC_PlantModelSlotTab[4];

// ---- externals (asm-label = original mangled name) -----------------
extern float ext_weatherWind asm("_ZN8CWeather4WindE");
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float ext_windTabel[] asm("WindTabel"); // 16 entries, 0x885CD8
extern int32 ext_currArea asm("_ZN5CGame8currAreaE");
extern CBaseModelInfo* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

void ext_grassSetScanCode(uint16)
    asm("_ZN14CGrassRenderer18SetCurrentScanCodeEt");
void ext_grassSetCameraPos(const CVector&)
    asm("_ZN14CGrassRenderer18SetGlobalCameraPosERK7CVector");
void ext_grassSetWindBending(float)
    asm("_ZN14CGrassRenderer20SetGlobalWindBendingEf");
float ext_ambientRed() asm("_ZN10CTimeCycle13GetAmbientRedEv");
float ext_ambientGreen() asm("_ZN10CTimeCycle15GetAmbientGreenEv");
float ext_ambientBlue() asm("_ZN10CTimeCycle14GetAmbientBlueEv");
bool8 ext_surfPropInitialise()
    asm("_ZN17CPlantSurfPropMgr10InitialiseEv");
int32 ext_findTxdSlot(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
void ext_removeTxdSlot(int32) asm("_ZN9CTxdStore13RemoveTxdSlotEi");
void ext_textureDestroy(RwTexture*) asm("_Z16RwTextureDestroyP9RwTexture");
void ext_atomicDestroy(RpAtomic*) asm("_Z15RpAtomicDestroyP8RpAtomic");
struct RwFrame;
void ext_atomicSetFrame(RpAtomic*, RwFrame*)
    asm("_Z16RpAtomicSetFrameP8RpAtomicP7RwFrame");
void ext_frameDestroy(RwFrame*) asm("_Z14RwFrameDestroyP7RwFrame");
bool ext_testSphereBox(const CSphere&, const CBox&)
    asm("_ZN10CCollision13TestSphereBoxERK7CSphereRK4CBox");
void ext_transformPoint(RwV3d&, const CSimpleTransform&, const RwV3d&)
    asm("_Z14TransformPointR5RwV3dRK16CSimpleTransformRKS_");
void ext_transformPoints(RwV3d*, int32, const CMatrix&, const RwV3d*)
    asm("_Z15TransformPointsP5RwV3diRK7CMatrixPKS_");
CPlantLocTri* ext_locTriAdd(CPlantLocTri*, const RwV3d&, const RwV3d&,
                            const RwV3d&, uint8, uint8, bool8, bool8)
    asm("_ZN12CPlantLocTri3AddERK5RwV3dS2_S2_hhhh");
void ext_locTriRelease(CPlantLocTri*) asm("_ZN12CPlantLocTri7ReleaseEv");

namespace {

// _CalcDistanceSqrToEntity (file-static in the original,
// 0x38FE84): squared distance from cameraPos to the entity's
// bounding sphere surface; inside the sphere the plain squared
// centre distance is returned (quirk, no clamp to 0).
float calcDistanceSqrToEntity(CEntity* entity, const CVector& cameraPos) {
    CColModel& colModel = entity->GetColModel();
    CVector centre = colModel.m_sphereBound.m_vecCentre;
    CVector worldCentre;
    if (entity->m_pMat) {
        worldCentre = *entity->m_pMat * centre;
    } else {
        RwV3d centreRw{centre.x, centre.y, centre.z};
        RwV3d outRw;
        ext_transformPoint(outRw, entity->m_transform, centreRw);
        worldCentre = CVector(outRw.x, outRw.y, outRw.z);
    }
    float dx = cameraPos.x - worldCentre.x;
    float dy = cameraPos.y - worldCentre.y;
    float dz = cameraPos.z - worldCentre.z;
    float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
    float radius = colModel.m_sphereBound.m_fRadius;
    if (dist > radius)
        dist -= radius;
    return dist * dist;
}

float distSqr(const CVector& a, const CVector& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return dx * dx + dy * dy + dz * dz;
}

// Midpoint test exactly as the original computes it: average of
// the two camera-relative vectors, squared.
float midpointDistSqr(const CVector& cameraPos, const CVector& a,
                      const CVector& b) {
    float dx = ((cameraPos.x - a.x) + (cameraPos.x - b.x)) * 0.5f;
    float dy = ((cameraPos.y - a.y) + (cameraPos.y - b.y)) * 0.5f;
    float dz = ((cameraPos.z - a.z) + (cameraPos.z - b.z)) * 0.5f;
    return dx * dx + dy * dy + dz * dz;
}

// A triangle counts as close when any edge midpoint, its centre
// or any vertex is within 100 units (10000 squared) of the
// camera. Check order TERAMATI in both Add and Remove paths.
bool triCloseToCamera(const CVector& cameraPos, const CVector& v1,
                      const CVector& v2, const CVector& v3,
                      const CVector& centre) {
    return midpointDistSqr(cameraPos, v1, v3) < 10000.0f ||
           midpointDistSqr(cameraPos, v2, v3) < 10000.0f ||
           midpointDistSqr(cameraPos, v1, v2) < 10000.0f ||
           distSqr(cameraPos, v3) < 10000.0f ||
           distSqr(cameraPos, v1) < 10000.0f ||
           distSqr(cameraPos, v2) < 10000.0f ||
           distSqr(cameraPos, centre) < 10000.0f;
}

bool skipTri(int32 skipCounter, int32 index) {
    return skipCounter != static_cast<int32>(0xFAFAFAFAu) &&
           (index & 7) != skipCounter;
}

CMatrix& entityMatrix(CEntity* entity) {
    if (!entity->m_pMat) {
        entity->AllocateMatrix();
        entity->m_transform.UpdateMatrix(entity->m_pMat);
    }
    return *entity->m_pMat;
}

uint8 ambientByte(float ambient) {
    int32 value = static_cast<int32>(ambient * 2.5f * 255.0f) + 64;
    if (static_cast<uint16>(value) > 0xFF)
        value = -1; // csinv in the original; stored byte is 0xFF
    return static_cast<uint8>(value);
}

} // namespace

CPlantMgr::CPlantMgr() {}
CPlantMgr::~CPlantMgr() {}

bool8 CPlantMgr::Initialise() {
    ReloadConfig();
    return 1;
}

void CPlantMgr::Shutdown() {
    for (CPlantColEntEntry* entry = m_CloseColEntListHead; entry;) {
        CPlantColEntEntry* next = entry->m_pNextEntry;
        entry->ReleaseEntry();
        entry = next;
    }
    RpAtomic** modelTabs[4] = {PC_PlantModelsTab0, PC_PlantModelsTab1,
                               PC_PlantModelsTab2, PC_PlantModelsTab3};
    for (int32 i = 0; i < 4; i++) {
        for (RpAtomic** tab : modelTabs) {
            RpAtomic* atomic = tab[i];
            if (!atomic)
                continue;
            // RpAtomic frame pointer at +0x08 (TERAMATI).
            RwFrame* frame = *reinterpret_cast<RwFrame**>(
                reinterpret_cast<char*>(atomic) + 0x8);
            if (frame) {
                ext_atomicSetFrame(atomic, nullptr);
                ext_frameDestroy(frame);
                atomic = tab[i];
            }
            ext_atomicDestroy(atomic);
            tab[i] = nullptr;
        }
    }
    RwTexture** textureTabs[4] = {PC_PlantTextureTab0, PC_PlantTextureTab1,
                                  PC_PlantTextureTab2, PC_PlantTextureTab3};
    for (int32 i = 0; i < 4; i++) {
        for (RwTexture** tab : textureTabs) {
            if (tab[i]) {
                ext_textureDestroy(tab[i]);
                tab[i] = nullptr;
            }
        }
    }
    int32 slot = ext_findTxdSlot("grass_pc");
    if (slot != -1)
        ext_removeTxdSlot(slot);
}

bool8 CPlantMgr::ReloadConfig() {
    ext_surfPropInitialise();
    for (CPlantLocTri*& head : m_CloseLocTriListHead)
        head = nullptr;
    m_UnusedLocTriListHead = &m_LocTrisTab[0];
    for (int32 i = 0; i < 256; i++) {
        CPlantLocTri& tri = m_LocTrisTab[i];
        tri.m_V1 = CVector();
        tri.m_V2 = CVector();
        tri.m_V3 = CVector();
        tri.m_Center = CVector();
        tri.m_SphereRadius = 0.0f;
        tri.m_Seed[0] = 0.0f;
        tri.m_Seed[1] = 0.0f;
        tri.m_Seed[2] = 0.0f;
        tri.m_nMaxNumPlants[0] = 0;
        tri.m_nMaxNumPlants[1] = 0;
        tri.m_nMaxNumPlants[2] = 0;
        tri.m_nSurfaceType = 0;
        // m_nLighting and the creates* bits are NOT cleared
        // (quirk TERAMATI: no store to +0x47/+0x48).
        tri.m_pNextTri = i < 255 ? &m_LocTrisTab[i + 1] : nullptr;
        tri.m_pPrevTri = i > 0 ? &m_LocTrisTab[i - 1] : nullptr;
    }
    m_CloseColEntListHead = nullptr;
    m_UnusedColEntListHead = &m_ColEntCacheTab[0];
    for (int32 i = 0; i < 40; i++) {
        CPlantColEntEntry& entry = m_ColEntCacheTab[i];
        entry.m_pEntity = nullptr;
        entry.m_LocTriArray = nullptr;
        entry.m_nNumTris = 0;
        entry.m_pNextEntry = i < 39 ? &m_ColEntCacheTab[i + 1] : nullptr;
        entry.m_pPrevEntry = i > 0 ? &m_ColEntCacheTab[i - 1] : nullptr;
    }
    return 1;
}

void CPlantMgr::UpdateAmbientColor() {
    float red = ext_ambientRed();
    float green = ext_ambientGreen();
    float blue = ext_ambientBlue();
    m_AmbientColor.r = ambientByte(red);
    m_AmbientColor.g = ambientByte(green);
    m_AmbientColor.b = ambientByte(blue);
}

float CPlantMgr::CalculateWindBending() {
    static int32 RandomSeed = std::rand();
    float wind = ext_weatherWind;
    if (wind < 0.5f) {
        float bending =
            std::sin(static_cast<float>(ext_timeMs & 0xFFF) *
                     0.0015332031762227416f);
        return bending * (wind < 0.2f ? 0.005f : 0.008f);
    }
    int32 index = RandomSeed + static_cast<int32>(ext_timeMs << 3);
    float frac = static_cast<float>(index & 0xFFF) * 0.000244140625f;
    int32 slot = (index >> 12) & 0xF;
    int32 nextSlot = ((index >> 12) + 1) & 0xF;
    float interp = 1.0f + ext_windTabel[slot] * (1.0f - frac) +
                   ext_windTabel[nextSlot] * frac;
    return wind * (interp * 0.015f);
}

bool8 CPlantMgr::PreUpdateOnceForNewCameraPos(const CVector& cameraPos) {
    ext_grassSetScanCode(++m_scanCode);
    ext_grassSetCameraPos(cameraPos);
    UpdateAmbientColor();
    ext_grassSetWindBending(CalculateWindBending());
    _ColEntityCache_Update(cameraPos, 0);
    for (CPlantColEntEntry* entry = m_CloseColEntListHead; entry;
         entry = entry->m_pNextEntry)
        _ProcessEntryCollisionDataSections(
            entry, cameraPos, static_cast<int32>(0xFAFAFAFAu));
    return 1;
}

bool8 CPlantMgr::Update(const CVector& cameraPos) {
    ext_grassSetScanCode(++m_scanCode);
    ext_grassSetCameraPos(cameraPos);
    UpdateAmbientColor();
    ext_grassSetWindBending(CalculateWindBending());
    static uint8 nUpdateEntCache;
    if ((++nUpdateEntCache & 0x1F) == 0) {
        _ColEntityCache_Update(cameraPos, 0);
    } else {
        for (CPlantColEntEntry* entry = m_CloseColEntListHead; entry;) {
            CPlantColEntEntry* next = entry->m_pNextEntry;
            if (!entry->m_pEntity)
                entry->ReleaseEntry();
            entry = next;
        }
    }
    static uint8 nLocTriSkipCounter;
    int32 skipCounter = nLocTriSkipCounter++ & 7;
    for (CPlantColEntEntry* entry = m_CloseColEntListHead; entry;
         entry = entry->m_pNextEntry)
        _ProcessEntryCollisionDataSections(entry, cameraPos, skipCounter);
    return 1;
}

void CPlantMgr::Render() {}

bool8 CPlantMgr::_ColEntityCache_Update(const CVector& cameraPos,
                                        bool8 force) {
    if (force) {
        for (CPlantColEntEntry* entry = m_CloseColEntListHead; entry;) {
            CPlantColEntEntry* next = entry->m_pNextEntry;
            if (!entry->m_pEntity)
                entry->ReleaseEntry();
            entry = next;
        }
        return 1;
    }
    for (CPlantColEntEntry* entry = m_CloseColEntListHead; entry;) {
        CPlantColEntEntry* next = entry->m_pNextEntry;
        CEntity* entity = entry->m_pEntity;
        bool keep = entity &&
                    calcDistanceSqrToEntity(entity, cameraPos) <=
                        115600.0f &&
                    (entity->m_areaCode == 13 ||
                     entity->m_areaCode == ext_currArea);
        if (!keep)
            entry->ReleaseEntry();
        entry = next;
    }
    if (!m_UnusedColEntListHead)
        return 1;
    auto sectorCoord = [](float v) {
        return static_cast<int32>(std::floor(v / 50.0f + 60.0f));
    };
    int32 xMax = sectorCoord(cameraPos.x + 340.0f);
    if (xMax > 119)
        xMax = 119;
    int32 yMax = sectorCoord(cameraPos.y + 340.0f);
    if (yMax > 119)
        yMax = 119;
    int32 yStart = sectorCoord(cameraPos.y - 340.0f);
    if (yStart < 0)
        yStart = 0;
    if (CWorld::ms_nCurrentScanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        CWorld::ms_nCurrentScanCode = 1;
    } else {
        CWorld::ms_nCurrentScanCode++;
    }
    if (yStart > yMax)
        return 1;
    int32 xStart = sectorCoord(cameraPos.x - 340.0f);
    if (xStart < 0)
        xStart = 0;
    for (int32 y = yStart; y <= yMax; y++) {
        for (int32 x = xStart; x <= xMax; x++) {
            int32 sectorX = x < 119 ? x : 119;
            int32 sectorY = y < 119 ? y : 119;
            CSector& sector =
                CWorld::ms_aSectors[sectorY * 120 + sectorX];
            for (CPtrNode* node =
                     sector.m_buildingPtrListArray.GetHeadPtr();
                 node; node = node->m_pNext) {
                CEntity* entity = static_cast<CEntity*>(node->m_pVoid);
                if (entity->m_nFlags.bIsProcObject)
                    continue;
                if (entity->m_nScanCode == CWorld::ms_nCurrentScanCode)
                    continue;
                entity->m_nScanCode = CWorld::ms_nCurrentScanCode;
                if (entity->m_areaCode != 13 &&
                    entity->m_areaCode != ext_currArea)
                    continue;
                CBaseModelInfo* modelInfo =
                    ext_modelInfoPtrs[entity->m_nModelIndex];
                uint8 modelType = modelInfo->GetModelType();
                if (!modelInfo) // dead check, after the call (quirk)
                    continue;
                if (modelType != 1)
                    continue;
                if (!(modelInfo->m_flags & 0x200)) // isPlantFriendly
                    continue;
                if (_ColEntityCache_FindInCache(entity))
                    continue;
                if (calcDistanceSqrToEntity(entity, cameraPos) >
                    115600.0f)
                    continue;
                if (!m_UnusedColEntListHead)
                    return 0;
                m_UnusedColEntListHead->AddEntry(entity);
                if (!m_UnusedColEntListHead)
                    return 0;
            }
        }
    }
    return 1;
}

CPlantColEntEntry* CPlantMgr::_ColEntityCache_FindInCache(
    CEntity* entity) {
    for (CPlantColEntEntry* entry = m_CloseColEntListHead; entry;
         entry = entry->m_pNextEntry)
        if (entry->m_pEntity == entity)
            return entry;
    return nullptr;
}

CPlantColEntEntry* CPlantMgr::_ColEntityCache_Add(CEntity* entity,
                                                  bool8 checkExisting) {
    if (checkExisting) {
        if (CPlantColEntEntry* found = _ColEntityCache_FindInCache(entity))
            return found;
    }
    CPlantColEntEntry* entry = m_UnusedColEntListHead;
    if (!entry)
        return nullptr;
    return entry->AddEntry(entity) ? entry : nullptr;
}

void CPlantMgr::_ColEntityCache_Remove(CEntity* entity) {
    if (CPlantColEntEntry* entry = _ColEntityCache_FindInCache(entity))
        entry->ReleaseEntry();
}

bool8 CPlantMgr::_UpdateLocTris(const CVector& cameraPos,
                                int32 skipCounter) {
    for (CPlantColEntEntry* entry = m_CloseColEntListHead; entry;
         entry = entry->m_pNextEntry)
        _ProcessEntryCollisionDataSections(entry, cameraPos, skipCounter);
    return 1;
}

bool8 CPlantMgr::_ProcessEntryCollisionDataSections(
    CPlantColEntEntry* entry, const CVector& cameraPos,
    int32 skipCounter) {
    CEntity* entity = entry->m_pEntity;
    CCollisionData* colData = entity->GetColModel().m_pColData;
    if (!colData)
        return 0;
    if (colData->m_nNoOfTriangles != entry->m_nNumTris)
        return 0;
    int32 lastTri = colData->m_nNoOfTriangles - 1;
    _ProcessEntryCollisionDataSections_RemoveLocTris(
        entry, cameraPos, skipCounter, 0, lastTri);
    if (!colData->m_useColModelSections) {
        _ProcessEntryCollisionDataSections_AddLocTris(
            entry, cameraPos, skipCounter, 0, lastTri);
        return 1;
    }
    // Section records (0x1C bytes: box min/max, int16 first/last
    // triangle) sit *before* the count word m_modelSec points at,
    // last section first (TERAMATI pointer arithmetic; the
    // allocation convention behind it is BELUM TERBUKTI).
    struct Section {
        CVector m_vecMin;
        CVector m_vecMax;
        int16 m_firstTri;
        int16 m_lastTri;
    };
    VALIDATE_SIZE(Section, 0x1C);
    int32 numSections = *colData->m_modelSec;
    const char* sectionsEnd =
        reinterpret_cast<const char*>(colData->m_modelSec);
    for (int32 i = numSections - 1; i >= 0; i--) {
        const Section& section = *reinterpret_cast<const Section*>(
            sectionsEnd - (numSections - i) * 0x1C);
        CVector local[2] = {section.m_vecMin, section.m_vecMax};
        CVector world[2];
        ext_transformPoints(reinterpret_cast<RwV3d*>(world), 2,
                            entityMatrix(entity),
                            reinterpret_cast<const RwV3d*>(local));
        CBox box;
        box.Set(world[0], world[1]);
        box.Recalc();
        CSphere sphere;
        sphere.Set(100.0f, cameraPos);
        if (ext_testSphereBox(sphere, box))
            _ProcessEntryCollisionDataSections_AddLocTris(
                entry, cameraPos, skipCounter, section.m_firstTri,
                section.m_lastTri);
    }
    return 1;
}

void CPlantMgr::_ProcessEntryCollisionDataSections_RemoveLocTris(
    CPlantColEntEntry* entry, const CVector& cameraPos,
    int32 skipCounter, int32 firstTri, int32 lastTri) {
    entry->m_pEntity->GetColModel(); // result unused (TERAMATI)
    for (int32 i = firstTri; i <= lastTri; i++) {
        CPlantLocTri* tri = entry->m_LocTriArray[i];
        if (tri && tri->m_createsObjects && !tri->m_createdObjects) {
            if (g_procObjMan.ProcessTriangleAdded(tri))
                tri->m_createdObjects = 1;
        }
        if (skipTri(skipCounter, i))
            continue;
        tri = entry->m_LocTriArray[i];
        if (!tri)
            continue;
        if (triCloseToCamera(cameraPos, tri->m_V1, tri->m_V2, tri->m_V3,
                             tri->m_Center))
            continue;
        ext_locTriRelease(tri);
        entry->m_LocTriArray[i] = nullptr;
    }
}

void CPlantMgr::_ProcessEntryCollisionDataSections_AddLocTris(
    CPlantColEntEntry* entry, const CVector& cameraPos,
    int32 skipCounter, int32 firstTri, int32 lastTri) {
    CEntity* entity = entry->m_pEntity;
    CCollisionData* colData = entity->GetColModel().m_pColData;
    if (!colData)
        return;
    for (int32 i = firstTri; i <= lastTri; i++) {
        if (skipTri(skipCounter, i))
            continue;
        if (entry->m_LocTriArray[i])
            continue;
        if (!m_UnusedLocTriListHead)
            continue;
        const CColTriangle& colTri = colData->m_pTriangleArray[i];
        CVector local[3];
        colData->GetTrianglePoint(local[0], colTri.m_nIndex1);
        colData->GetTrianglePoint(local[1], colTri.m_nIndex2);
        colData->GetTrianglePoint(local[2], colTri.m_nIndex3);
        CVector world[3];
        ext_transformPoints(reinterpret_cast<RwV3d*>(world), 3,
                            entityMatrix(entity),
                            reinterpret_cast<const RwV3d*>(local));
        CVector centre((world[0].x + world[1].x + world[2].x) *
                           0.3333333432674408f,
                       (world[0].y + world[1].y + world[2].y) *
                           0.3333333432674408f,
                       (world[0].z + world[1].z + world[2].z) *
                           0.3333333432674408f);
        if (!triCloseToCamera(cameraPos, world[0], world[1], world[2],
                              centre))
            continue;
        bool8 createsPlants =
            g_surfaceInfos.CreatesPlants(colTri.m_nSurfaceType);
        bool8 createsObjects =
            g_surfaceInfos.CreatesObjects(colTri.m_nSurfaceType);
        if (!createsPlants && !createsObjects)
            continue;
        CPlantLocTri* tri = m_UnusedLocTriListHead;
        RwV3d worldRw[3] = {{world[0].x, world[0].y, world[0].z},
                            {world[1].x, world[1].y, world[1].z},
                            {world[2].x, world[2].y, world[2].z}};
        if (!ext_locTriAdd(
                tri, worldRw[0], worldRw[1], worldRw[2],
                colTri.m_nSurfaceType, colTri.m_nLighting, createsPlants,
                createsObjects))
            continue;
        entry->m_LocTriArray[i] = tri;
        if (!tri->m_createsObjects)
            continue;
        if (g_procObjMan.ProcessTriangleAdded(tri)) {
            tri->m_createdObjects = 1;
        } else if (!tri->m_createsPlants) {
            ext_locTriRelease(tri);
            entry->m_LocTriArray[i] = nullptr;
        }
    }
}

bool8 CPlantMgr::DbgRenderLocTris() { return 1; }
bool8 CPlantMgr::DbgRenderCachedEntities(uint32*) { return 1; }
bool8 CPlantMgr::DbgCountLocTrisAndPlants(uint32, uint32*, uint32*) {
    return 1;
}
bool8 CPlantMgr::DbgCountCachedEntities(uint32*) { return 1; }

CPlantLocTri* CPlantMgr::MoveLocTriToList(CPlantLocTri** fromHead,
                                          CPlantLocTri** toHead,
                                          CPlantLocTri* tri) {
    if (tri->m_pPrevTri) {
        if (tri->m_pNextTri)
            tri->m_pNextTri->m_pPrevTri = tri->m_pPrevTri;
        tri->m_pPrevTri->m_pNextTri = tri->m_pNextTri;
    } else {
        *fromHead = tri->m_pNextTri;
        if (tri->m_pNextTri)
            tri->m_pNextTri->m_pPrevTri = nullptr;
    }
    tri->m_pNextTri = *toHead;
    tri->m_pPrevTri = nullptr;
    *toHead = tri;
    if (tri->m_pNextTri)
        tri->m_pNextTri->m_pPrevTri = tri;
    return tri;
}

CPlantColEntEntry* CPlantMgr::MoveColEntToList(
    CPlantColEntEntry** fromHead, CPlantColEntEntry** toHead,
    CPlantColEntEntry* entry) {
    if (entry->m_pPrevEntry) {
        if (entry->m_pNextEntry)
            entry->m_pNextEntry->m_pPrevEntry = entry->m_pPrevEntry;
        entry->m_pPrevEntry->m_pNextEntry = entry->m_pNextEntry;
    } else {
        *fromHead = entry->m_pNextEntry;
        if (entry->m_pNextEntry)
            entry->m_pNextEntry->m_pPrevEntry = nullptr;
    }
    entry->m_pNextEntry = *toHead;
    entry->m_pPrevEntry = nullptr;
    *toHead = entry;
    if (entry->m_pNextEntry)
        entry->m_pNextEntry->m_pPrevEntry = entry;
    return entry;
}

bool8 CPlantMgr::SetPlantFriendlyFlagInAtomicMI(
    CAtomicModelInfo* modelInfo) {
    modelInfo->m_flags &= static_cast<uint16>(~0x200);
    CCollisionData* colData = modelInfo->m_pColModel->m_pColData;
    if (!colData)
        return 0;
    for (int32 i = 0; i < colData->m_nNoOfTriangles; i++) {
        uint8 surface = colData->m_pTriangleArray[i].m_nSurfaceType;
        if (g_surfaceInfos.CreatesPlants(surface) ||
            g_surfaceInfos.CreatesObjects(surface)) {
            modelInfo->m_flags |= 0x200;
            return 1;
        }
    }
    return 0;
}
