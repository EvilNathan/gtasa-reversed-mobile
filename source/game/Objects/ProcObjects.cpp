// ProcObjects + BreakObject — see ProcObjects.h. Bodies from
// the arm64 disassembly of the locked target build; addresses
// per function in the header. Status: reversed, NOT verified.
#include "ProcObjects.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../Maths/Maths.h" // CrossProduct, operator*(CMatrix, CVector)
#include "Object.h"         // CObject, CEntity, CBaseModelInfo

// ---- minimal external declarations (original mangled names) ----
// Classes not yet reversed (or whose repo header collides with
// Object.h's stand-ins); only what this TU touches.

struct RwFrame;
enum RwRenderState : int32;
enum RwOpCombineType : int32;

RwMatrixTag* RwFrameGetLTM(RwFrame* frame);              // 0x26FE10
RwMatrixTag* RwMatrixRotate(RwMatrixTag* matrix,
                            const RwV3d* axis, float angle,
                            RwOpCombineType combine);    // 0x27E710
int32 RwRenderStateSet(RwRenderState state, void* value);
                                                         // 0x27D668
void RwTextureDestroy(RwTexture* texture);               // 0x273E2C
float RwV3dLength(const RwV3d* vec);                     // 0x282104
RwV3d* RwV3dNormalize(RwV3d* out, const RwV3d* in);      // 0x281F68
RwV3d* RwV3dTransformPoints(RwV3d* out, const RwV3d* in,
                            int32 count,
                            const RwMatrixTag* matrix);  // 0x28235C
RwV3d* RwV3dTransformVector(RwV3d* out, const RwV3d* in,
                            const RwMatrixTag* matrix);  // 0x28239C

void RenderBegin(RwRaster* raster, RwMatrixTag* matrix,
                 uint32 flags);                          // 0x436C48
void RenderEnd();                                        // 0x436E20
void RenderAddTri(float x1, float y1, float z1, float x2,
                  float y2, float z2, float x3, float y3,
                  float z3, float u1, float v1, float u2,
                  float v2, float u3, float v3, int32 r1,
                  int32 g1, int32 b1, int32 a1, int32 r2,
                  int32 g2, int32 b2, int32 a2, int32 r3,
                  int32 g3, int32 b3, int32 a3);         // 0x436CD8

class CStoredCollPoly;
class CWorld {
public:
    static void Add(CEntity* entity);    // 0x507518
    static void Remove(CEntity* entity); // 0x5073A0
    static bool ProcessVerticalLine(
        const CVector& origin, float distance, CColPoint& colPoint,
        CEntity*& entity, bool a, bool b, bool c, bool d, bool e,
        bool f, CStoredCollPoly* stored); // 0x50A700
};

class CModelInfo {
public:
    static CBaseModelInfo* ms_modelInfoPtrs[20000]; // 0xB666E0
    static CBaseModelInfo* GetModelInfo(const char* name,
                                        int32* index); // 0x45C6CC
};

class CGame {
public:
    static int32 currArea; // 0xBC2418
};

class CDebug {
public:
    static void DebugLog(const char* format, ...); // 0x3C0654
};

// File handle is unsigned long long in the original mangling
// (y), hence asm labels instead of class declarations.
unsigned long long CFileMgr_OpenFile(const char* name,
                                     const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_"); // 0x4D2B74
void CFileMgr_CloseFile(unsigned long long file)
    asm("_ZN8CFileMgr9CloseFileEy"); // 0x4D2F4C
char* CFileLoader_LoadLine(unsigned long long file)
    asm("_ZN11CFileLoader8LoadLineEy"); // 0x4D007C

class CPostEffects {
public:
    static bool IsVisionFXActive(); // 0x6DB0D8
};

// FxPrtMult_c (Effects/fxUtils.h, size 0x1C, DWARF).
class FxPrtMult_c {
public:
    float m_values[7];
    FxPrtMult_c(float a, float b, float c, float d, float e,
                float f, float g); // 0x440764
};

class FxSystem_c {
public:
    void AddParticle(RwV3d* pos, RwV3d* vel, float a,
                     FxPrtMult_c* mult, float b, float c, float d,
                     uint8 e); // 0x43F3C0
};

class Fx_c {
public:
    // g_fx + 0x48 is the dust FxSystem_c* (TERAMATI); layout of
    // the rest is BELUM TERBUKTI from this batch.
    uint8 pad00[0x48];
    FxSystem_c* m_dustSystem; // 0x48
    // Padded to the canonical size (Fx/Fx.h VALIDATE_SIZE
    // 0xA8, TERAMATI); extern-only here, defined in Fx.cpp
    // (batch18 stub consistency).
    char m_pad50[0xA8 - 0x50];
    void AddSparks(CVector& pos, CVector& dir, float power,
                   int32 count, CVector velocity, uint8 a,
                   float b, float c); // 0x434614
};
VALIDATE_SIZE(Fx_c, 0xA8);
extern Fx_c g_fx; // 0xA062A8

extern float AmbientLightColourForFrame[3]; // 0xD282DC
extern int32 g_BreakablePlugin;             // 0xC326F0, plugin offset

// TheCamera (0xBBA8D0) is declared in BaseModelInfo.h (partial
// CCamera); AddObjects reads the matrix pointer at +0x18 and
// the simple-transform position at +0x08 (TERAMATI).

// CBuilding creation + pools through asm labels: Building.h
// defines colliding CPhysical/CObject stand-ins (see header).
void* buildingNew(std::size_t size)
    asm("_ZN9CBuildingnwEm"); // 0x33AB00
void buildingCtor(void* self) asm("_ZN9CBuildingC1Ev");
                                                         // 0x33AAB4
extern void* ms_pBuildingPool asm("_ZN6CPools16ms_pBuildingPoolE");
extern void* ms_pObjectPool asm("_ZN6CPools14ms_pObjectPoolE");

namespace {
// Pool "in use" flag byte at +0x19 (TERAMATI in AddObject).
uint8& poolFlag(void* pool) {
    return reinterpret_cast<uint8*>(pool)[0x19];
}
// rand() scaled to [0, 1] with the original constant
// 4.6566129e-10f (1 / RAND_MAX, rodata 0x70C0E0).
float randUnit() {
    return static_cast<float>(std::rand()) * 4.6566129e-10f;
}
float randRange(float lo, float hi) {
    return lo + (hi - lo) * randUnit();
}
// DeleteRwObject + CWorld::Remove + deleting dtor, the exact
// sequence in ProcSurfaceInfo_c::Exit and friends. The entity
// pointer is re-read after each call in the original.
void destroyEntity(EntityItem_c* item) {
    item->pData->DeleteRwObject();
    CWorld::Remove(item->pData);
    if (item->pData)
        delete item->pData;
    item->pData = nullptr;
}
} // namespace

// ---- BreakObject_c ------------------------------------------------

BreakObject_c::BreakObject_c() {
    m_smashed = 0;
    m_active = 0;
    m_groups = nullptr;
}

BreakObject_c::~BreakObject_c() {}

void BreakObject_c::CalcGroupCenter(BreakGroup_t* group) {
    float maxX = -9999999.0f, minX = 9999999.0f;
    float maxY = -9999999.0f, minY = 9999999.0f;
    float maxZ = -9999999.0f, minZ = 9999999.0f;
    for (int32 i = 0; i < group->m_numTris; ++i) {
        for (int32 v = 0; v < 3; ++v) {
            const RwV3d& vert = group->m_tris[i].m_verts[v];
            if (vert.x < minX) minX = vert.x;
            if (vert.x > maxX) maxX = vert.x;
            if (vert.y < minY) minY = vert.y;
            if (vert.y > maxY) maxY = vert.y;
            if (vert.z < minZ) minZ = vert.z;
            if (vert.z > maxZ) maxZ = vert.z;
        }
    }
    // With no tris the sentinels cancel to a zero centre.
    RwV3d center{(maxX + minX) * 0.5f, (maxY + minY) * 0.5f,
                 (maxZ + minZ) * 0.5f};
    for (int32 i = 0; i < group->m_numTris; ++i) {
        for (int32 v = 0; v < 3; ++v) {
            RwV3d& vert = group->m_tris[i].m_verts[v];
            vert.x -= center.x;
            vert.y -= center.y;
            vert.z -= center.z;
        }
    }
    RwV3d worldCenter;
    RwV3dTransformVector(&worldCenter, &center, &group->m_mat);
    group->m_mat.pos.x += worldCenter.x;
    group->m_mat.pos.y += worldCenter.y;
    group->m_mat.pos.z += worldCenter.z;

    float extentX = (maxX - center.x) - (minX - center.x);
    float extentY = (maxY - center.y) - (minY - center.y);
    float extentZ = (maxZ - center.z) - (minZ - center.z);
    // Smallest extent wins; ties go to the lower axis. The
    // original's fall-through (no axis set) is unreachable
    // without NaNs, which take the first branch.
    if (!(extentX > extentY) && !(extentX > extentZ)) {
        group->m_restAxisId = 0;
        group->m_restHeight = extentX * 0.5f;
    } else if (!(extentY > extentX) && !(extentY > extentZ)) {
        group->m_restAxisId = 1;
        group->m_restHeight = extentY * 0.5f;
    } else if (!(extentZ > extentY) && !(extentZ > extentX)) {
        group->m_restAxisId = 2;
        group->m_restHeight = extentZ * 0.5f;
    }
}

void BreakObject_c::SetGroupData(RwMatrixTag* matrix,
                                 RwV3d* velocity, float velScale) {
    for (int32 i = 0; i < m_numGroups; ++i) {
        BreakGroup_t& group = m_groups[i];
        group.m_mat = *matrix;
        CalcGroupCenter(&group);
        if (velocity) {
            group.m_vel = *velocity;
            if (velScale != 0.0f) {
                group.m_vel.x += velScale - 2.0f * velScale *
                                                randUnit();
                group.m_vel.y += velScale - 2.0f * velScale *
                                                randUnit();
                group.m_vel.z += velScale - 2.0f * velScale *
                                                randUnit();
            }
        } else {
            group.m_vel.x = velScale - 2.0f * velScale * randUnit();
            group.m_vel.y = velScale - 2.0f * velScale * randUnit();
            group.m_vel.z = velScale - 2.0f * velScale * randUnit();
        }
        group.m_spinSpeed = 3.0f + 3.0f * randUnit();
        group.m_spinAxis.x = -1.0f + 2.0f * randUnit();
        group.m_spinAxis.y = -1.0f + 2.0f * randUnit();
        group.m_spinAxis.z = -1.0f + 2.0f * randUnit();
        RwV3dNormalize(&group.m_spinAxis, &group.m_spinAxis);
        group.m_atRest = 0;
    }
}

void BreakObject_c::SetBreakInfo(BreakInfo_t* info, int32 type) {
    // type 1: one group per triangle.
    m_numGroups = (type == 1) ? info->numTris : info->numGroups;
    m_groups = new BreakGroup_t[m_numGroups];
    for (int32 i = 0; i < m_numGroups; ++i) {
        BreakGroup_t& group = m_groups[i];
        group.m_numTris = 0;
        group.m_pTexture = nullptr;
        int32 count = 1;
        if (type != 1) {
            count = 0;
            for (int32 t = 0; t < info->numTris; ++t)
                if (info->groupId[t] == i)
                    ++count;
        }
        group.m_tris = new BreakTri_t[count];
        group.m_timer = 256 + static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            1.5258789e-05f * 32.0f);
    }

    // Ambient colour, cached across vision-FX frames in
    // function statics (0x889E40..0x889E48, TERAMATI).
    static float lastNonFXAmbR = 0.0f;
    static float lastNonFXAmbG = 0.0f;
    static float lastNonFXAmbB = 0.0f;

    for (int32 t = 0; t < info->numTris; ++t) {
        int32 groupIndex = (type == 1) ? t : info->groupId[t];
        int32 texIndex = info->groupId[t];
        BreakGroup_t& group = m_groups[groupIndex];
        BreakTri_t& tri = group.m_tris[group.m_numTris];
        for (int32 v = 0; v < 3; ++v) {
            uint16 index = info->vtxIndices[t * 3 + v];
            tri.m_verts[v].x = info->verts[index * 3 + 0];
            tri.m_verts[v].y = info->verts[index * 3 + 1];
            tri.m_verts[v].z = info->verts[index * 3 + 2];
            tri.m_texCoords[v].u = info->texCoords[index * 2 + 0];
            tri.m_texCoords[v].v = info->texCoords[index * 2 + 1];
        }
        group.m_pTexture = info->pTexture[texIndex];

        float ambR, ambG, ambB;
        if (CPostEffects::IsVisionFXActive()) {
            ambR = lastNonFXAmbR;
            ambG = lastNonFXAmbG;
            ambB = lastNonFXAmbB;
        } else {
            ambR = AmbientLightColourForFrame[0] * 255.0f;
            ambG = AmbientLightColourForFrame[1] * 255.0f;
            ambB = AmbientLightColourForFrame[2] * 255.0f;
            lastNonFXAmbR = ambR;
            lastNonFXAmbG = ambG;
            lastNonFXAmbB = ambB;
        }
        const float* matCol = &info->matCols[texIndex * 3];
        for (int32 v = 0; v < 3; ++v) {
            uint16 index = info->vtxIndices[t * 3 + v];
            const uint8* preLit = &info->preLitCols[index * 4];
            float r = matCol[0] * preLit[0] + ambR;
            float g = matCol[1] * preLit[1] + ambG;
            float b = matCol[2] * preLit[2] + ambB;
            r = std::fmin(r, 255.0f);
            g = std::fmin(g, 255.0f);
            b = std::fmin(b, 255.0f);
            tri.m_col[v].red = static_cast<uint8>(r);
            tri.m_col[v].green = static_cast<uint8>(g);
            tri.m_col[v].blue = static_cast<uint8>(b);
            // alpha is never written (quirk TERAMATI).
        }
        ++group.m_numTris;
    }

    for (int32 i = 0; i < m_numGroups; ++i) {
        if (m_groups[i].m_pTexture) {
            // RwTexture refCount at +0x64 (TERAMATI).
            int32* refCount = reinterpret_cast<int32*>(
                reinterpret_cast<uint8*>(m_groups[i].m_pTexture) +
                0x64);
            ++*refCount;
        }
    }
}

bool8 BreakObject_c::Init(CObject* object, RwV3d* velocity,
                          float velScale, int32 type) {
    // m_pRwObject must be a clump (rwObject type byte 1).
    uint8* rwObject = reinterpret_cast<uint8*>(object->m_pRwObject);
    if (!rwObject || rwObject[0] != 1)
        return 0;
    // Breakable plugin data hangs off the clump at the plugin
    // offset; the BreakInfo_t* is its first word (TERAMATI).
    uint8* pluginData = *reinterpret_cast<uint8**>(rwObject + 0x30);
    BreakInfo_t* info = *reinterpret_cast<BreakInfo_t**>(
        pluginData + g_BreakablePlugin);
    if (!info)
        return 0;

    SetBreakInfo(info, type);
    RwFrame* frame = *reinterpret_cast<RwFrame**>(rwObject + 0x8);
    SetGroupData(RwFrameGetLTM(frame), velocity, velScale);

    m_smashed = static_cast<uint8>(type);
    m_age = 0;
    m_active = 1;
    // CObjectInfo byte at +0x50 (name BELUM TERBUKTI).
    m_produceSparks =
        reinterpret_cast<uint8*>(object->m_pObjectInfo)[0x50];
    m_drawLast = object->m_nFlags.bDrawLast;

    CBaseModelInfo* modelInfo =
        CModelInfo::ms_modelInfoPtrs[object->m_nModelIndex];
    CVector pos;
    if (info->version != 0) {
        const CBox& box = modelInfo->m_pColModel->m_boxBound;
        CVector center{(box.m_vecMax.x - box.m_vecMin.x) * 0.5f +
                           box.m_vecMin.x,
                       (box.m_vecMax.y - box.m_vecMin.y) * 0.5f +
                           box.m_vecMin.y,
                       (box.m_vecMax.z - box.m_vecMin.z) * 0.5f +
                           box.m_vecMin.z + 0.25f};
        pos = *object->m_pMat * center;
    } else {
        RwMatrixTag* ltm = RwFrameGetLTM(frame);
        pos = CVector(ltm->pos.x, ltm->pos.y,
                      ltm->pos.z +
                          modelInfo->m_pColModel->m_boxBound
                                  .m_vecMin.z +
                          0.25f);
    }

    CColPoint colPoint;
    CEntity* hitEntity = nullptr;
    if (CWorld::ProcessVerticalLine(pos, -1000.0f, colPoint,
                                    hitEntity, true, false, false,
                                    false, false, false, nullptr)) {
        m_groundZ = colPoint.m_vecPosition.z;
        m_groundNormal = RwV3d{colPoint.m_vecNormal.x,
                               colPoint.m_vecNormal.y,
                               colPoint.m_vecNormal.z};
        if (std::fabs(m_groundNormal.x) < 0.01f &&
            std::fabs(m_groundNormal.y) < 0.01f &&
            std::fabs(m_groundNormal.z) < 0.01f) {
            m_groundNormal = RwV3d{0.0f, 0.0f, 1.0f};
        }
    } else {
        // rodata 0x754C10: groundZ -1000, normal (0, 0, 1)
        // (INFERENSI for the normal words, TERAMATI -1000).
        m_groundZ = -1000.0f;
        m_groundNormal = RwV3d{0.0f, 0.0f, 1.0f};
    }
    return 1;
}

void BreakObject_c::Exit() {
    if (m_groups) {
        for (int32 i = 0; i < m_numGroups; ++i) {
            BreakGroup_t& group = m_groups[i];
            if (group.m_pTexture) {
                RwTextureDestroy(group.m_pTexture);
                group.m_pTexture = nullptr;
            }
            delete[] group.m_tris;
        }
        delete[] m_groups;
    }
    m_active = 0;
}

void BreakObject_c::DoCollisionResponse(BreakGroup_t* group,
                                        float timeStep,
                                        RwV3d* normal,
                                        float groundZ) {
    RwV3d& vel = group->m_vel;
    float dot = normal->x * vel.x + normal->y * vel.y +
                normal->z * vel.z;
    float scale = 2.0f * dot * 0.85f;
    RwV3d reflected{vel.x - normal->x * scale,
                    vel.y - normal->y * scale,
                    vel.z - normal->z * scale};

    RwV3d jitter{-1.0f + 2.0f * randUnit(),
                 -1.0f + 2.0f * randUnit(),
                 -1.0f + 2.0f * randUnit()};
    RwV3dNormalize(&jitter, &jitter);
    jitter.x *= timeStep * 0.05f;
    jitter.y *= timeStep * 0.05f;
    jitter.z *= timeStep * 0.05f;

    float speed = RwV3dLength(&reflected);
    RwV3d newVel{reflected.x + jitter.x, reflected.y + jitter.y,
                 reflected.z + jitter.z};
    RwV3dNormalize(&newVel, &newVel);
    vel.x = newVel.x * speed * 0.8f;
    vel.y = newVel.y * speed * 0.8f;
    vel.z = newVel.z * speed * 0.8f;

    group->m_mat.pos.z = group->m_restHeight + groundZ;
    group->m_spinSpeed = 0.0f;

    if (speed < 0.05f) {
        group->m_atRest = 1;
        if (m_smashed) {
            group->m_timer = 32 + static_cast<int32>(
                static_cast<float>(std::rand() & 0xFFFF) *
                1.5258789e-05f * 32.0f);
        }
    }

    if (!m_smashed) {
        FxPrtMult_c mult(1.0f, 1.0f, 1.0f, 0.1f, 0.3f, 0.0f,
                         0.15f);
        for (int32 i = 0; i < 4; ++i) {
            RwV3d pos = group->m_mat.pos;
            pos.x += -0.5f + randUnit();
            pos.y += -0.5f + randUnit();
            RwV3d particleVel{-0.15f + 0.3f * randUnit(),
                              -0.15f + 0.3f * randUnit(), 0.0f};
            g_fx.m_dustSystem->AddParticle(&pos, &particleVel,
                                           0.0f, &mult, -1.0f,
                                           1.2f, 0.6f, 0);
        }
    }

    if (m_produceSparks) {
        CVector pos(group->m_mat.pos.x, group->m_mat.pos.y,
                    group->m_mat.pos.z);
        CVector dir(0.0f, 0.0f, 1.0f);
        int32 count = static_cast<int32>(
            RwV3dLength(&group->m_vel) * 100.0f);
        g_fx.AddSparks(pos, dir, 2.0f, count, CVector(0, 0, 0), 1,
                       0.4f, 1.0f);
    }
}

void BreakObject_c::DoCollision(BreakGroup_t* group,
                                float timeStep) {
    if (group->m_mat.pos.z - group->m_restHeight < m_groundZ)
        DoCollisionResponse(group, timeStep, &m_groundNormal,
                            m_groundZ);
}

void BreakObject_c::Update(float timeStep) {
    bool allDone = true;
    if (m_numGroups >= 1) {
        for (int32 i = 0; i < m_numGroups; ++i) {
            BreakGroup_t& group = m_groups[i];
            if (!group.m_atRest) {
                group.m_vel.z -= timeStep * 0.008f;
                group.m_mat.pos.x += group.m_vel.x * timeStep;
                group.m_mat.pos.y += group.m_vel.y * timeStep;
                group.m_mat.pos.z += group.m_vel.z * timeStep;

                if (m_age <= 4) {
                    RwMatrixRotate(&group.m_mat, &group.m_spinAxis,
                                   group.m_spinSpeed * timeStep,
                                   static_cast<RwOpCombineType>(1));
                } else {
                    // Rest axis column; an out-of-range id
                    // dereferences null in the original.
                    const RwV3d* axis = nullptr;
                    if (group.m_restAxisId == 0)
                        axis = &group.m_mat.right;
                    else if (group.m_restAxisId == 1)
                        axis = &group.m_mat.up;
                    else if (group.m_restAxisId == 2)
                        axis = &group.m_mat.at;
                    float dot = m_groundNormal.x * axis->x +
                                m_groundNormal.y * axis->y +
                                m_groundNormal.z * axis->z;
                    float angle = std::acos(dot);
                    if (std::fabs(angle) > 0.01f) {
                        RwV3d cross{
                            m_groundNormal.y * axis->z -
                                m_groundNormal.z * axis->y,
                            m_groundNormal.z * axis->x -
                                m_groundNormal.x * axis->z,
                            m_groundNormal.x * axis->y -
                                m_groundNormal.y * axis->x};
                        RwV3dNormalize(&cross, &cross);
                        float degrees = angle / 3.1415927f *
                                        180.0f * 0.05f * timeStep;
                        RwV3d pos = group.m_mat.pos;
                        RwMatrixRotate(
                            &group.m_mat, &cross, degrees,
                            static_cast<RwOpCombineType>(2));
                        group.m_mat.pos = pos;
                    }
                }

                if (group.m_mat.pos.z - group.m_restHeight <
                    m_groundZ) {
                    DoCollisionResponse(&group, timeStep,
                                        &m_groundNormal,
                                        m_groundZ);
                }
            }
            --group.m_timer;
            if (group.m_timer > 0)
                allDone = false;
            else
                group.m_timer = 0;
        }
    }
    // With no groups this still frees and deactivates (quirk).
    if (allDone)
        Exit();
    ++m_age;
}

void BreakObject_c::Render(bool8 drawLast) {
    if (m_drawLast != drawLast)
        return;
    if (m_numGroups < 1)
        return;
    RwRaster* currentRaster = nullptr;
    for (int32 i = 0; i < m_numGroups; ++i) {
        BreakGroup_t& group = m_groups[i];
        // RwTexture's first word is its raster (TERAMATI).
        RwRaster* raster = group.m_pTexture
            ? *reinterpret_cast<RwRaster**>(group.m_pTexture)
            : nullptr;
        if (raster != currentRaster) {
            RenderEnd();
            RenderBegin(raster, nullptr, 1);
            currentRaster = raster;
        } else if (!raster && !currentRaster) {
            // Untextured groups re-begin every time (quirk).
            RenderEnd();
            RenderBegin(nullptr, nullptr, 1);
            currentRaster = nullptr;
        }
        for (int32 t = 0; t < group.m_numTris; ++t) {
            BreakTri_t& tri = group.m_tris[t];
            RwV3d world[3];
            RwV3dTransformPoints(world, tri.m_verts, 3,
                                 &group.m_mat);
            int32 alpha;
            if (m_smashed)
                alpha = group.m_timer > 127
                    ? 255
                    : ((group.m_timer << 4) & 0xFF);
            else
                alpha = group.m_timer > 31
                    ? 255
                    : (group.m_timer & 0xFF);
            RenderAddTri(
                world[0].x, world[0].y, world[0].z, world[1].x,
                world[1].y, world[1].z, world[2].x, world[2].y,
                world[2].z, tri.m_texCoords[0].u,
                tri.m_texCoords[0].v, tri.m_texCoords[1].u,
                tri.m_texCoords[1].v, tri.m_texCoords[2].u,
                tri.m_texCoords[2].v, tri.m_col[0].red,
                tri.m_col[0].green, tri.m_col[0].blue, alpha,
                tri.m_col[1].red, tri.m_col[1].green,
                tri.m_col[1].blue, alpha, tri.m_col[2].red,
                tri.m_col[2].green, tri.m_col[2].blue, alpha);
        }
    }
    RenderEnd();
}

// ---- BreakManager_c -----------------------------------------------

BreakManager_c::BreakManager_c() {}
// The 64 BreakObject_c members construct themselves, as in the
// original loop.

BreakManager_c::~BreakManager_c() {}

bool8 BreakManager_c::Init() { return 1; }

void BreakManager_c::Exit() {}

void BreakManager_c::Update(float timeStep) {
    for (int32 i = 0; i < 64; ++i)
        if (m_breakObjects[i].m_active)
            m_breakObjects[i].Update(timeStep);
}

void BreakManager_c::Render(bool8 drawLast) {
    RwRenderStateSet(static_cast<RwRenderState>(12),
                     reinterpret_cast<void*>(1));
    RwRenderStateSet(static_cast<RwRenderState>(10),
                     reinterpret_cast<void*>(5));
    RwRenderStateSet(static_cast<RwRenderState>(11),
                     reinterpret_cast<void*>(6));
    RwRenderStateSet(static_cast<RwRenderState>(14),
                     reinterpret_cast<void*>(1));
    RwRenderStateSet(static_cast<RwRenderState>(8), nullptr);
    for (int32 i = 0; i < 64; ++i)
        if (m_breakObjects[i].m_active)
            m_breakObjects[i].Render(drawLast);
}

BreakObject_c* BreakManager_c::GetFirstFreeSlot() {
    for (int32 i = 0; i < 64; ++i)
        if (!m_breakObjects[i].m_active)
            return &m_breakObjects[i];
    return nullptr;
}

bool8 BreakManager_c::Add(CObject* object, RwV3d* velocity,
                          float velScale, int32 type) {
    BreakObject_c* slot = GetFirstFreeSlot();
    if (!slot)
        return 0;
    return slot->Init(object, velocity, velScale, type) ? 1 : 0;
}

void BreakManager_c::ResetAll() {
    for (int32 i = 0; i < 64; ++i)
        if (m_breakObjects[i].m_active)
            m_breakObjects[i].Exit();
}

// ---- ProcSurfaceInfo_c --------------------------------------------

ProcSurfaceInfo_c::ProcSurfaceInfo_c() {}
// Only m_entityList is constructed (member init), as in the
// original tail-call to List_c's ctor.

ProcSurfaceInfo_c::~ProcSurfaceInfo_c() {}

bool8 ProcSurfaceInfo_c::Init(char* surfaceName, char* modelName,
                              float spacing, float minDist,
                              int32 minRotDeg, int32 maxRotDeg,
                              float minScale, float maxScale,
                              float minScaleZ, float maxScaleZ,
                              float zOffMin, float zOffMax,
                              bool8 alignObj, bool8 useGrid) {
    m_surfaceId = static_cast<uint8>(
        g_surfaceInfos.GetSurfaceIdFromName(surfaceName));
    if (!CModelInfo::GetModelInfo(modelName, &m_modelIndex))
        return 0;
    m_spacing = spacing;
    m_density = 1.0f / (spacing * spacing);
    float capped = std::fmin(minDist, 80.0f);
    m_minDistSq = capped * capped;
    m_minRot = static_cast<float>(minRotDeg) / 180.0f *
               3.1415927f;
    m_maxRot = static_cast<float>(maxRotDeg) / 180.0f *
               3.1415927f;
    m_minScale = minScale;
    m_maxScale = maxScale;
    m_minScaleZ = minScaleZ;
    m_maxScaleZ = maxScaleZ;
    m_zOffMin = zOffMin;
    m_zOffMax = zOffMax;
    m_alignObj = alignObj;
    m_useGrid = static_cast<float>(useGrid);
    return 1;
}

void ProcSurfaceInfo_c::Exit() {
    EntityItem_c* item =
        reinterpret_cast<EntityItem_c*>(m_entityList.m_head);
    while (item) {
        EntityItem_c* next =
            reinterpret_cast<EntityItem_c*>(item->m_next);
        m_entityList.RemoveItem(item);
        g_procObjMan.m_entityPool.AddItem(item);
        destroyEntity(item);
        item = next;
    }
}

EntityItem_c* ProcSurfaceInfo_c::AddObject(CVector pos,
                                           CVector normal,
                                           uint8 /*lighting*/) {
    EntityItem_c* item = reinterpret_cast<EntityItem_c*>(
        g_procObjMan.m_entityPool.RemoveHead());
    if (!item)
        return nullptr;

    if (m_alignObj && normal.z < 0.95f &&
        g_procObjMan.m_numAllocatedMatrices >= 200) {
        CDebug::DebugLog("Cannot create procedural object "
                         "aligned to surface - no matrices");
        return nullptr; // item is lost (quirk)
    }

    CBaseModelInfo* modelInfo =
        CModelInfo::ms_modelInfoPtrs[m_modelIndex];
    bool isBuilding = modelInfo->m_dynamicIndex == -1;
    CEntity* entity = nullptr;
    if (isBuilding) {
        poolFlag(ms_pBuildingPool) = 1;
        entity = static_cast<CEntity*>(buildingNew(0x60));
        if (entity)
            buildingCtor(entity);
        item->pData = entity;
        if (!entity) {
            poolFlag(ms_pBuildingPool) = 0;
            return nullptr;
        }
        entity->SetModelIndexNoCreate(
            static_cast<uint32>(m_modelIndex));
        poolFlag(ms_pBuildingPool) = 0;
    } else {
        if (CObject::nNoTempObjects > 149)
            return nullptr; // item is lost (quirk)
        poolFlag(ms_pObjectPool) = 1;
        entity = new CObject(m_modelIndex, false);
        item->pData = entity;
        if (!entity) {
            poolFlag(ms_pObjectPool) = 0;
            return nullptr;
        }
        static_cast<CObject*>(entity)->ObjectCreatedBy = 5;
        // m_vecMoveSpeed + m_vecTurnSpeed.x zeroed (0x68..0x73).
        CPhysical* physical = static_cast<CPhysical*>(entity);
        physical->m_vecMoveSpeed = CVector(0, 0, 0);
        physical->m_vecTurnSpeed.x = 0.0f;
        poolFlag(ms_pObjectPool) = 0;
        ++CObject::nNoTempObjects;
    }

    if (g_surfaceInfos.IsWater(m_surfaceId))
        entity->m_nFlags.bUnderwater = 1;
    entity->m_nFlags.bIsProcObject = 1;

    float scaleRand = static_cast<float>(std::rand());
    float scaleZRand = static_cast<float>(std::rand());
    float rot = randRange(m_minRot, m_maxRot);
    float zOff = randRange(m_zOffMin, m_zOffMax);
    float colMinZ = modelInfo->m_pColModel->m_boxBound.m_vecMin.z;

    if (m_alignObj && normal.z < 0.95f) {
        CVector dir(std::cos(rot), std::sin(rot), 0.0f);
        CVector right = CrossProduct(normal, dir);
        right.Normalise();
        CVector up = CrossProduct(right, normal);
        up.Normalise();
        CMatrix matrix;
        // Column order is the original's: up, right, normal.
        matrix.xx = up.x;
        matrix.yx = up.y;
        matrix.zx = up.z;
        matrix.xy = right.x;
        matrix.yy = right.y;
        matrix.zy = right.z;
        matrix.xz = normal.x;
        matrix.yz = normal.y;
        matrix.zz = normal.z;
        float offset = zOff - colMinZ;
        matrix.tx = pos.x + normal.x * offset;
        matrix.ty = pos.y + normal.y * offset;
        matrix.tz = pos.z + normal.z * offset;
        entity->AllocateStaticMatrix();
        entity->SetMatrix(matrix);
        item->m_allocatedMatrix = 1;
        ++g_procObjMan.m_numAllocatedMatrices;
    } else {
        float z = pos.z + zOff - colMinZ;
        if (entity->m_pMat) {
            entity->m_pMat->tx = pos.x;
            entity->m_pMat->ty = pos.y;
            entity->m_pMat->tz = z;
        } else {
            entity->m_transform.m_translate =
                CVector(pos.x, pos.y, z);
        }
        if (entity->m_pMat) {
            CVector saved(entity->m_pMat->tx, entity->m_pMat->ty,
                          entity->m_pMat->tz);
            entity->m_pMat->SetRotate(0.0f, 0.0f, rot);
            entity->m_pMat->tx += saved.x;
            entity->m_pMat->ty += saved.y;
            entity->m_pMat->tz += saved.z;
        } else {
            entity->m_transform.m_heading = rot;
        }
        item->m_allocatedMatrix = 0;
    }

    entity->m_areaCode = static_cast<uint8>(CGame::currArea);
    entity->SetIsStatic(true);
    entity->CreateRwObject();
    if (entity->m_pRwObject) {
        RwFrame* frame = *reinterpret_cast<RwFrame**>(
            reinterpret_cast<uint8*>(entity->m_pRwObject) + 0x8);
        RwMatrixTag* rwMatrix = reinterpret_cast<RwMatrixTag*>(
            reinterpret_cast<uint8*>(frame) + 0x20);
        if (entity->m_pMat)
            entity->m_pMat->UpdateRwMatrix(rwMatrix);
        else
            entity->m_transform.UpdateRwMatrix(rwMatrix);
    }
    entity->UpdateRwFrame();
    CWorld::Add(entity);
    m_entityList.AddItem(item);

    if (!isBuilding)
        return item;

    float scale = m_minScale +
                  (m_maxScale - m_minScale) * scaleRand *
                      4.6566129e-10f;
    float scaleZ = m_minScaleZ +
                   (m_maxScaleZ - m_minScaleZ) * scaleZRand *
                       4.6566129e-10f;
    if (scale == 1.0f && scaleZ == 1.0f)
        return item;
    if (!entity->m_pRwObject)
        return item;
    RwFrame* frame = *reinterpret_cast<RwFrame**>(
        reinterpret_cast<uint8*>(entity->m_pRwObject) + 0x8);
    RwMatrixTag* rwMatrix = reinterpret_cast<RwMatrixTag*>(
        reinterpret_cast<uint8*>(frame) + 0x20);
    CMatrix matrix(rwMatrix, false);
    matrix.xx *= scale;
    matrix.yx *= scale;
    matrix.zx *= scaleZ;
    matrix.xy *= scale;
    matrix.yy *= scale;
    matrix.zy *= scaleZ;
    matrix.xz *= scale;
    matrix.yz *= scale;
    matrix.zz *= scaleZ;
    matrix.tz -= colMinZ - scaleZ * colMinZ;
    matrix.UpdateRW();
    entity->UpdateRwFrame();
    return item;
}

bool8 ProcSurfaceInfo_c::IsPtInTriangle2D(float x, float y,
                                          CVector v1, CVector v2,
                                          CVector v3, CVector v4,
                                          float* outZ) {
    if ((v3.y - y) * (v3.x - v1.x) +
            (v3.x - x) * (v1.y - v3.y) >
        0.0f)
        return 0;
    if ((v1.y - y) * (v1.x - v2.x) +
            (v1.x - x) * (v2.y - v1.y) >
        0.0f)
        return 0;
    if ((v2.y - y) * (v2.x - v3.x) +
            (v2.x - x) * (v3.y - v2.y) >
        0.0f)
        return 0;
    *outZ = (v4.x * x - v4.y * y + v4.x * v1.x + v4.y * v1.y +
             v4.z * v1.z) /
            v4.z;
    return 1;
}

int32 ProcSurfaceInfo_c::AddObjects(CPlantLocTri* tri) {
    // Camera position: matrix translation, else simple transform.
    CMatrix* cameraMatrix = *reinterpret_cast<CMatrix**>(
        reinterpret_cast<uint8*>(&TheCamera) + 0x18);
    CVector cameraPos;
    if (cameraMatrix)
        cameraPos = CVector(cameraMatrix->tx, cameraMatrix->ty,
                            cameraMatrix->tz);
    else
        cameraPos = *reinterpret_cast<CVector*>(reinterpret_cast<uint8*>(&TheCamera) + 0x8);

    CVector center((tri->m_V1.x + tri->m_V2.x + tri->m_V3.x) *
                       0.3333f,
                   (tri->m_V1.y + tri->m_V2.y + tri->m_V3.y) *
                       0.3333f,
                   (tri->m_V1.z + tri->m_V2.z + tri->m_V3.z) *
                       0.3333f);
    float dx = center.x - cameraPos.x;
    float dy = center.y - cameraPos.y;
    float dz = center.z - cameraPos.z;
    if (dx * dx + dy * dy + dz * dz < m_minDistSq)
        return 0;

    CVector edge1(tri->m_V3.x - tri->m_V1.x,
                  tri->m_V3.y - tri->m_V1.y,
                  tri->m_V3.z - tri->m_V1.z);
    CVector edge2(tri->m_V2.x - tri->m_V1.x,
                  tri->m_V2.y - tri->m_V1.y,
                  tri->m_V2.z - tri->m_V1.z);
    CVector normal = CrossProduct(edge1, edge2);

    int32 count = 0;
    if (m_useGrid != 0.0f) {
        float xMin = std::fmin(
            std::fmin(tri->m_V1.x, tri->m_V2.x), tri->m_V3.x);
        float xMax = std::fmax(
            std::fmax(tri->m_V1.x, tri->m_V2.x), tri->m_V3.x);
        float yMin = std::fmin(
            std::fmin(tri->m_V1.y, tri->m_V2.y), tri->m_V3.y);
        float yMax = std::fmax(
            std::fmax(tri->m_V1.y, tri->m_V2.y), tri->m_V3.y);
        // Grid snap truncates toward zero twice (TERAMATI).
        float xStart = static_cast<float>(static_cast<int32>(
            static_cast<int32>(xMin / m_spacing) * m_spacing));
        float xEnd = static_cast<float>(static_cast<int32>(
            (static_cast<int32>(xMax / m_spacing) + 1) *
            m_spacing));
        float yStart = static_cast<float>(static_cast<int32>(
            static_cast<int32>(yMin / m_spacing) * m_spacing));
        float yEnd = static_cast<float>(static_cast<int32>(
            (static_cast<int32>(yMax / m_spacing) + 1) *
            m_spacing));
        normal.Normalise();
        for (float x = xStart; x < xEnd; x += m_spacing) {
            for (float y = yStart; y < yEnd; y += m_spacing) {
                float z;
                // Inlined IsPtInTriangle2D in the original.
                if (!IsPtInTriangle2D(x, y, tri->m_V1, tri->m_V2,
                                      tri->m_V3, normal, &z))
                    continue;
                EntityItem_c* item = AddObject(
                    CVector(x, y, z), normal, tri->m_nLighting);
                if (item) {
                    ++count;
                    item->pLocTri = tri;
                }
            }
        }
        return count;
    }

    float area2 = std::sqrt(normal.x * normal.x +
                            normal.y * normal.y +
                            normal.z * normal.z);
    float expected = m_density * area2 * 0.5f;
    float seedSum = tri->m_V1.x + tri->m_V1.y + tri->m_V1.z +
                    tri->m_V2.x + tri->m_V2.y + tri->m_V2.z +
                    tri->m_V3.x + tri->m_V3.y + tri->m_V3.z +
                    static_cast<float>(m_modelIndex);
    uint32 seed = static_cast<uint32>(seedSum);
    int32 savedRand = std::rand();
    std::srand(seed);
    while (expected > 0.0f) {
        float r = expected >= 1.0f ? 1.0f : randUnit();
        if (r < expected) {
            float u = randUnit();
            float v = randUnit();
            CVector pos(
                tri->m_V1.x + u * edge2.x +
                    u * v * (tri->m_V3.x - tri->m_V2.x),
                tri->m_V1.y + u * edge2.y +
                    u * v * (tri->m_V3.y - tri->m_V2.y),
                tri->m_V1.z + u * edge2.z +
                    u * v * (tri->m_V3.z - tri->m_V2.z));
            normal.Normalise();
            EntityItem_c* item =
                AddObject(pos, normal, tri->m_nLighting);
            if (item) {
                ++count;
                item->pLocTri = tri;
            }
        }
        expected -= 1.0f;
    }
    std::srand(static_cast<uint32>(savedRand));
    return count;
}

// ---- ProcObjectMan_c ----------------------------------------------

ProcObjectMan_c::ProcObjectMan_c() {}
// Member arrays/pool construct themselves, as in the original.

ProcObjectMan_c::~ProcObjectMan_c() {}

bool8 ProcObjectMan_c::Init() {
    for (int32 i = 0; i < 512; ++i)
        m_entityPool.AddItem(&m_entityItems[i]);
    m_numProcSurfaceInfos = 0;
    LoadDataFile();
    m_numAllocatedMatrices = 0;
    return 1;
}

void ProcObjectMan_c::Exit() {
    for (int32 i = 0; i < m_numProcSurfaceInfos; ++i)
        m_procSurfaceInfos[i].Exit();
    m_entityPool.RemoveAll();
}

void ProcObjectMan_c::Update() {}

bool8 ProcObjectMan_c::ProcessTriangleAdded(CPlantLocTri* tri) {
    int32 count = 0;
    for (int32 i = 0; i < m_numProcSurfaceInfos; ++i) {
        if (m_procSurfaceInfos[i].m_surfaceId ==
            tri->m_nSurfaceType)
            count += m_procSurfaceInfos[i].AddObjects(tri);
    }
    return static_cast<uint8>(count);
}

void ProcObjectMan_c::ProcessTriangleRemoved(CPlantLocTri* tri) {
    for (int32 i = 0; i < m_numProcSurfaceInfos; ++i) {
        ProcSurfaceInfo_c& info = m_procSurfaceInfos[i];
        if (info.m_surfaceId != tri->m_nSurfaceType)
            continue;
        EntityItem_c* item = reinterpret_cast<EntityItem_c*>(
            info.m_entityList.m_head);
        while (item) {
            EntityItem_c* next =
                reinterpret_cast<EntityItem_c*>(item->m_next);
            if (item->pLocTri == tri) {
                if (item->pData->m_info.nType == 4)
                    --CObject::nNoTempObjects;
                info.m_entityList.RemoveItem(item);
                g_procObjMan.m_entityPool.AddItem(item);
                destroyEntity(item);
                if (item->m_allocatedMatrix) {
                    --m_numAllocatedMatrices;
                    item->m_allocatedMatrix = 0;
                }
            }
            item = next;
        }
    }
}

EntityItem_c* ProcObjectMan_c::GetEntityFromPool() {
    return reinterpret_cast<EntityItem_c*>(
        m_entityPool.RemoveHead());
}

void ProcObjectMan_c::ReturnEntityToPool(EntityItem_c* item) {
    m_entityPool.AddItem(item);
}

void ProcObjectMan_c::LoadDataFile() {
    unsigned long long file = CFileMgr_OpenFile("data\\procobj.dat", "r");
    char* line = CFileLoader_LoadLine(file);
    while (line) {
        if (line[0] != '\0' && line[0] != '#') {
            char surfaceName[64];
            char modelName[64];
            float spacing, minDist;
            int32 minRotDeg, maxRotDeg;
            float minScale, maxScale, minScaleZ, maxScaleZ;
            float zOffMin, zOffMax;
            int32 alignObj, useGrid;
            // Return value ignored in the original; buffers are
            // uninitialised on a short line (quirk TERAMATI).
            std::sscanf(line, "%s %s %f %f %d %d %f %f %f %f %f "
                              "%f %d %d",
                        surfaceName, modelName, &spacing, &minDist,
                        &minRotDeg, &maxRotDeg, &minScale,
                        &maxScale, &minScaleZ, &maxScaleZ, &zOffMin,
                        &zOffMax, &alignObj, &useGrid);
            ProcSurfaceInfo_c& info =
                m_procSurfaceInfos[m_numProcSurfaceInfos];
            info.m_surfaceId = static_cast<uint8>(
                g_surfaceInfos.GetSurfaceIdFromName(surfaceName));
            if (CModelInfo::GetModelInfo(modelName,
                                         &info.m_modelIndex)) {
                info.m_spacing = spacing;
                info.m_density = 1.0f / (spacing * spacing);
                float capped = std::fmin(minDist, 80.0f);
                info.m_minDistSq = capped * capped;
                info.m_minRot = static_cast<float>(minRotDeg) /
                                180.0f * 3.1415927f;
                info.m_maxRot = static_cast<float>(maxRotDeg) /
                                180.0f * 3.1415927f;
                info.m_minScale = minScale;
                info.m_maxScale = maxScale;
                info.m_minScaleZ = minScaleZ;
                info.m_maxScaleZ = maxScaleZ;
                info.m_zOffMin = zOffMin;
                info.m_zOffMax = zOffMax;
                info.m_alignObj = static_cast<uint8>(alignObj);
                info.m_useGrid =
                    static_cast<float>(static_cast<uint8>(useGrid));
            }
            ++m_numProcSurfaceInfos;
        }
        line = CFileLoader_LoadLine(file);
    }
    CFileMgr_CloseFile(file);
}
