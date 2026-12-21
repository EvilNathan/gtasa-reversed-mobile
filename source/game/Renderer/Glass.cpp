// CGlass — reimplemented from the arm64 disassembly of the
// locked target (0x6D0210..0x6D27B8). Reversed, NOT verified.
// All offsets/constants TERAMATI unless marked otherwise.

#include "Glass.h"

#include <cmath>
#include <cstdlib>

#include "../Maths/Maths.h" // CrossProduct, Multiply3x3, operator*

// ---- statics (addresses in Glass.h) --------------------------------
uint32 CGlass::NumGlassEntities;
CEntity* CGlass::apEntitiesToBeRendered[32];
CFallingGlassPane CGlass::aGlassPanes[45];

float CentersWithTriangle[10];
int32 TempBufferIndicesStoredHiLight;
int32 TempBufferVerticesStoredHiLight;
int32 TempBufferIndicesStoredShattered;
int32 TempBufferVerticesStoredShattered;
int32 TempBufferIndicesStoredReflection;
int32 TempBufferVerticesStoredReflection;

// ---- externals (asm-label = original mangled name) -----------------
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char ext_theCamera[] asm("TheCamera"); // +0x980 up row
extern char ext_currentColours[]
    asm("_ZN10CTimeCycle16m_CurrentColoursE"); // sky bottom +0x2A
extern CBaseModelInfo* ext_modelInfoPtrs[]
    asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern char ext_audioEngine[] asm("AudioEngine");
extern char ext_surfaceInfos[] asm("g_surfaceInfos");
extern void* ext_objectPool asm("_ZN6CPools14ms_pObjectPoolE");
extern void* ext_shadowExplosionTex asm("gpShadowExplosionTex");
extern void* ext_crackedGlassTex asm("gpCrackedGlassTex");
extern void* ext_shadowHeadLightsTex asm("gpShadowHeadLightsTex");
extern char ext_tempVertexBuffer[] asm("TempVertexBuffer");
extern uint16 ext_tempIndexList[] asm("TempBufferRenderIndexList");

void ext_reportGlassCollision(void* self, int32 event, CVector& pos)
    asm("_ZN12CAudioEngine25ReportGlassCollisionEventEiR7CVector");
uint8 ext_isGlassSurface(void* self, uint32 surface)
    asm("_ZN14SurfaceInfos_c7IsGlassEj");
void ext_calculateTrianglePlanes(CColModel* model)
    asm("_ZN10CCollision23CalculateTrianglePlanesEP9CColModel");
bool ext_testSphereTriangle(const CColSphere& sphere,
                            const CVector* vertices,
                            const CColTriangle& triangle,
                            const CColTrianglePlane& plane)
    asm("_ZN10CCollision18TestSphereTriangleERK10CColSpherePK7CVector"
        "RK12CColTriangleRK17CColTrianglePlane");
void ext_rwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void* ext_rwIm3DTransform(char* vertices, uint32 count, void* matrix,
                          uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void ext_rwIm3DRenderIndexedPrimitive(int32 type, uint16* indices,
                                      int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void ext_rwIm3DEnd() asm("_Z9RwIm3DEndv");

namespace {

// CObject flags word (Objects/Object.h layout; that header cannot
// be included here, see Glass.h). Bit 4 bGlassShattered, bit 5
// bGlassBrokenAltogether.
uint32& objectFlags(CEntity* entity) {
    return *reinterpret_cast<uint32*>(
        reinterpret_cast<char*>(entity) + 0x1A4);
}
constexpr uint32 kGlassShattered = 0x10;
constexpr uint32 kGlassBrokenAltogether = 0x20;

// The inlined IsObjectGlass test (see Glass.h): object whose
// atomic model type is codeGlass (4) or artistGlass (5).
bool isGlassObject(CEntity* entity) {
    if (entity->GetType() != 4)
        return false;
    CAtomicModelInfo* atomic =
        ext_modelInfoPtrs[entity->m_nModelIndex]
            ->AsAtomicModelInfoPtr();
    if (!atomic)
        return false;
    return ((atomic->m_flags & 0x7000) | 0x800) == 0x2800;
}

// Matrix translation when allocated, else simple transform.
CVector& entityPosRef(CEntity* entity) {
    if (entity->m_pMat)
        return *reinterpret_cast<CVector*>(&entity->m_pMat->tx);
    return entity->m_transform.m_translate;
}

void reportGlass(int32 event, CEntity* entity) {
    ext_reportGlassCollision(ext_audioEngine, event,
                             entityPosRef(entity));
}

float dist(const CVector& a, const CVector& b) {
    float dx = a.x - b.x;
    float dy = a.y - b.y;
    float dz = a.z - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

void renderState(int32 state, uintptr_t value) {
    ext_rwRenderStateSet(state, reinterpret_cast<void*>(value));
}

// Shared shattered-window tail of WindowRespondsToCollision and
// BreakGlassPhysically: audio, panes, broken-altogether flags.
void shatterWindow(CEntity* entity, CCollisionData* colData,
                   uint32 type, CVector velocity, CVector hitPos,
                   bool singlePane) {
    // First four collision vertices (exactly 2 triangles).
    const CVector* verts = colData->m_pTriCompressedVectorArray;
    float minZ = std::fmin(std::fmin(verts[0].z, verts[1].z),
                           std::fmin(verts[2].z, verts[3].z));
    float maxZ = std::fmax(std::fmax(verts[0].z, verts[1].z),
                           std::fmax(verts[2].z, verts[3].z));
    // Farthest vertex from vertex 0 in the XY plane (z ignored,
    // strict >, ties keep the earlier vertex).
    float d1 = std::sqrt((verts[1].x - verts[0].x) *
                             (verts[1].x - verts[0].x) +
                         (verts[1].y - verts[0].y) *
                             (verts[1].y - verts[0].y));
    float d2 = std::sqrt((verts[2].x - verts[0].x) *
                             (verts[2].x - verts[0].x) +
                         (verts[2].y - verts[0].y) *
                             (verts[2].y - verts[0].y));
    float d3 = std::sqrt((verts[3].x - verts[0].x) *
                             (verts[3].x - verts[0].x) +
                         (verts[3].y - verts[0].y) *
                             (verts[3].y - verts[0].y));
    int32 farIdx = d2 > d1 ? 2 : 1;
    if (d3 > std::fmax(d1, d2))
        farIdx = 3;

    CMatrix& mat = entity->GetMatrix();
    CVector worldA = mat * CVector(verts[0].x, verts[0].y, minZ);
    CMatrix& mat2 = entity->GetMatrix();
    CVector worldB =
        mat2 * CVector(verts[farIdx].x, verts[farIdx].y, minZ);

    reportGlass(126, entity);
    CGlass::GeneratePanesForWindow(
        type, worldA, CVector(0.0f, 0.0f, maxZ - minZ),
        CVector(worldB.x - worldA.x, worldB.y - worldA.y,
                worldB.z - worldA.z),
        velocity, hitPos, 0.1f,
        (objectFlags(entity) >> 4) & 1, singlePane, 1, false);
    objectFlags(entity) |= kGlassBrokenAltogether;
    // batch53 TERAMATI disasm 0x6D17E8 mov x10,#-0x82
    // (=~0x81) + A/B batch52 F1+0x28 orig 0 rev 1 dari
    // seed 0x81: clear bit 0 (bUsesCollision) dan
    // bit 7 (bIsVisible), bukan bit 1.
    *reinterpret_cast<uint64*>(
        reinterpret_cast<char*>(entity) + 0x28) &= ~uint64(0x81);
}

} // namespace

void CGlass::Init() {
    for (auto& pane : aGlassPanes)
        pane.Active = false;
    const float centers[10] = {0.13333334f, 0.5f,        0.46666667f,
                               0.83333331f, 0.36666667f, 0.16666667f,
                               0.7f,        0.5f,        0.9f,
                               0.33333334f};
    for (int32 i = 0; i < 10; i++)
        CentersWithTriangle[i] = centers[i];
}

void CGlass::Update() {
    for (auto& pane : aGlassPanes)
        if (pane.Active)
            pane.Update();
}

CFallingGlassPane* CGlass::FindFreePane() {
    for (auto& pane : aGlassPanes)
        if (!pane.Active)
            return &pane;
    return nullptr;
}

void CGlass::Render() {
    TempBufferVerticesStoredShattered = 0x400;
    TempBufferIndicesStoredShattered = 0x800;
    TempBufferVerticesStoredReflection = 0x600;
    TempBufferVerticesStoredHiLight = 0;
    TempBufferIndicesStoredHiLight = 0;
    TempBufferIndicesStoredReflection = 0xC00;

    renderState(8, 0);
    renderState(9, 2);
    renderState(14, 1);
    const uint16* skyBottom =
        reinterpret_cast<const uint16*>(ext_currentColours + 0x2A);
    renderState(15, (uintptr_t(skyBottom[0]) << 16) |
                        (uintptr_t(skyBottom[1]) << 8) |
                        uintptr_t(skyBottom[2]) | 0xFF000000u);
    renderState(10, 2);
    renderState(11, 2);
    renderState(12, 1);

    for (auto& pane : aGlassPanes)
        if (pane.Active)
            pane.Render();

    RenderHiLightPolys();
    RenderShatteredPolys();
    RenderReflectionPolys();

    renderState(8, 1);
    renderState(6, 1);
    renderState(10, 5);
    renderState(11, 6);
    renderState(14, 0);
}

namespace {

// One temp-buffer pass. baseVerts/baseIndices are the segment
// bases the counters were reset to; empty means counter == base.
// textureSlot is the address of the gp*Tex global: the original
// RenderHiLightPolys loads the global only after the two leading
// render states (TERAMATI ab39a4ce 0x6D0D14), so the texture
// pointer must be reloaded at the point of use, not cached by the
// caller. Shattered/Reflection load it before any sink either way.
void renderPolys(void* const* textureSlot, int32& verticesStored,
                 int32& indicesStored, int32 baseVerts,
                 int32 baseIndices, bool hiLightStates) {
    if (verticesStored == baseVerts)
        return;
    if (hiLightStates) {
        renderState(10, 2);
        renderState(11, 2);
    }
    renderState(1, *reinterpret_cast<uintptr_t*>(*textureSlot));
    if (!hiLightStates) {
        renderState(10, 5);
        renderState(11, 6);
    }
    char* verts = ext_tempVertexBuffer + baseVerts * 0x24;
    if (ext_rwIm3DTransform(verts,
                            uint32(verticesStored - baseVerts),
                            nullptr, 1)) {
        ext_rwIm3DRenderIndexedPrimitive(
            3, ext_tempIndexList + baseIndices,
            indicesStored - baseIndices);
        ext_rwIm3DEnd();
    }
    verticesStored = baseVerts;
    indicesStored = baseIndices;
}

} // namespace

void CGlass::RenderHiLightPolys() {
    renderPolys(&ext_shadowExplosionTex,
                TempBufferVerticesStoredHiLight,
                TempBufferIndicesStoredHiLight, 0, 0, true);
}

void CGlass::RenderShatteredPolys() {
    renderPolys(&ext_crackedGlassTex,
                TempBufferVerticesStoredShattered,
                TempBufferIndicesStoredShattered, 0x400, 0x800,
                false);
}

void CGlass::RenderReflectionPolys() {
    renderPolys(&ext_shadowHeadLightsTex,
                TempBufferVerticesStoredReflection,
                TempBufferIndicesStoredReflection, 0x600, 0xC00,
                false);
}

uint8 CGlass::CalcAlphaWithNormal(CVector* normal) {
    const CVector& cam =
        *reinterpret_cast<const CVector*>(ext_theCamera + 0x980);
    float dot2 = 2.0f * (cam.x * normal->x + cam.y * normal->y +
                         cam.z * normal->z);
    CVector reflected(cam.x - normal->x * dot2,
                      cam.y - normal->y * dot2,
                      cam.z - normal->z * dot2);
    float d = reflected.x * 0.57f + reflected.y * 0.57f -
              reflected.z * 0.57f;
    float d6 = d * d;
    d6 = d * d6;
    d6 = d * d6;
    d6 = d * d6;
    d6 = d * d6;
    return uint8(int32(d6 * 235.0f + 20.0f));
}

void CGlass::GeneratePanesForWindow(uint32 type, CVector pos,
                                    CVector up, CVector right,
                                    CVector velocity, CVector hitPos,
                                    float speed, bool shattered,
                                    bool singlePane, int32 multiplier,
                                    bool windScreen) {
    float lenUp = std::sqrt(up.x * up.x + up.y * up.y + up.z * up.z);
    float lenRight = std::sqrt(right.x * right.x + right.y * right.y +
                               right.z * right.z);
    auto paneCount = [multiplier, singlePane](float len) {
        uint32 count = uint32(std::fmax(len + 0.75f, 1.0f)) *
                       uint32(multiplier);
        if (count > 3)
            count = 3;
        if (singlePane)
            count = count ? 1 : 0;
        return count;
    };
    uint32 countUp = paneCount(lenUp);
    uint32 countRight = paneCount(lenRight);

    bool groundFound;
    float groundZ = CWorld::FindGroundZFor3DCoord(
        pos.x, pos.y, pos.z, &groundFound, nullptr);
    if (!groundFound)
        groundZ = pos.z - 2.0f;
    if (countUp == 0)
        return;

    CVector upNorm(up.x / lenUp, up.y / lenUp, up.z / lenUp);
    CVector rightNorm(right.x / lenRight, right.y / lenRight,
                      right.z / lenRight);
    float segUpLen = lenUp / float(countUp);
    float segRightLen = lenRight / float(countRight);
    // Segment vectors exactly as the original scales them.
    CVector segUp(up.x * segUpLen / lenUp, up.y * segUpLen / lenUp,
                  up.z * segUpLen / lenUp);
    CVector segRight(right.x * segRightLen / lenRight,
                     right.y * segRightLen / lenRight,
                     right.z * segRightLen / lenRight);

    auto randCentered = [] {
        return float((std::rand() & 0x7F) - 0x40);
    };

    for (uint32 i = 0; i < countUp; i++) {
        float upOffset = lenUp * float(i) / float(countUp);
        for (uint32 j = 0; j < countRight; j++) {
            float rightOffset =
                lenRight * float(j) / float(countRight);
            for (int32 k = 0; k < 5; k++) {
                CFallingGlassPane* pane = FindFreePane();
                if (!pane)
                    continue;
                pane->TriangleType = uint8(k);
                CMatrix& m = pane->Matrix;
                m.xx = segRight.x;
                m.yx = segRight.y;
                m.zx = segRight.z;
                m.xz = segUp.x;
                m.yz = segUp.y;
                m.zz = segUp.z;
                // batch50 TERAMATI A/B: orig CrossProduct
                // (&paneMat.xx,&paneMat.xz), bukan lokal.
                CVector upCol = CrossProduct(
                    reinterpret_cast<const CVector&>(m.xx),
                    reinterpret_cast<const CVector&>(m.xz));
                upCol.Normalise();
                m.xy = upCol.x;
                m.yy = upCol.y;
                m.zy = upCol.z;
                float alongRight =
                    rightOffset + segRightLen * CentersWithTriangle[2 * k];
                float alongUp =
                    upOffset + segUpLen * CentersWithTriangle[2 * k + 1];
                m.tx = pos.x + upNorm.x * alongUp +
                       rightNorm.x * alongRight;
                m.ty = pos.y + upNorm.y * alongUp +
                       rightNorm.y * alongRight;
                m.tz = pos.z + upNorm.z * alongUp +
                       rightNorm.z * alongRight;

                // batch53 TERAMATI disasm 0x6D12E0..0x6D131C:
                // dua rand dulu, baru MoveSpeed ditulis
                // sekaligus; rev lama menulis x di antara
                // rand (hash aGlassPanes beda di log rand
                // kedua, A/B batch52 glass).
                float moveX =
                    velocity.x + randCentered() * 0.0015f;
                float moveY =
                    velocity.y + randCentered() * 0.0015f;
                pane->MoveSpeed.x = moveX;
                pane->MoveSpeed.y = moveY;
                pane->MoveSpeed.z = velocity.z;
                if (speed != 0.0f) {
                    CVector dir(m.tx - hitPos.x, m.ty - hitPos.y,
                                m.tz - hitPos.z);
                    dir.Normalise();
                    pane->MoveSpeed.x += dir.x * speed;
                    pane->MoveSpeed.y += dir.y * speed;
                    pane->MoveSpeed.z += dir.z * speed;
                }
                // batch53 TERAMATI disasm 0x6D1384..0x6D13D4:
                // tiga rand dulu, baru Spin ditulis sekaligus.
                float spinX = randCentered() * 0.002f;
                float spinY = randCentered() * 0.002f;
                float spinZ = randCentered() * 0.002f;
                pane->Spin.x = spinX;
                pane->Spin.y = spinY;
                pane->Spin.z = spinZ;

                if (type == 0 || type == 2) {
                    pane->TimeOfActivation = ext_timeMs;
                } else if (type == 1) {
                    CVector panePos(m.tx, m.ty, m.tz);
                    pane->TimeOfActivation =
                        ext_timeMs +
                        uint32(dist(panePos, hitPos) * 100.0f);
                }
                // Other types leave TimeOfActivation stale.
                pane->bShattered = shattered;
                pane->ScaleShatteredTexture = segUpLen;
                pane->bWindScreen = windScreen;
                pane->GroundZ = groundZ;
                pane->Active = true;
            }
        }
    }
}

void CGlass::AskForObjectToBeRenderedInGlass(CEntity* entity) {
    if (NumGlassEntities <= 30)
        apEntitiesToBeRendered[NumGlassEntities++] = entity;
}

void CGlass::WindowRespondsToCollision(CEntity* entity, float force,
                                       CVector velocity,
                                       CVector hitPos,
                                       bool singlePane) {
    if (objectFlags(entity) & kGlassBrokenAltogether)
        return;
    objectFlags(entity) |= kGlassShattered;
    // m_pColModel dereferenced unchecked, as in the original.
    CCollisionData* colData =
        ext_modelInfoPtrs[entity->m_nModelIndex]
            ->m_pColModel->m_pColData;
    if (!colData || colData->m_nNoOfTriangles != 2) {
        objectFlags(entity) |= kGlassBrokenAltogether;
        // batch53: mask sama ~0x81 (lihat shatterWindow).
        *reinterpret_cast<uint64*>(
            reinterpret_cast<char*>(entity) + 0x28) &= ~uint64(0x81);
        return;
    }
    shatterWindow(entity, colData, force > 300.0f ? 0 : 1, velocity,
                  hitPos, singlePane);
}

void CGlass::WindowRespondsToSoftCollision(CEntity* entity,
                                           float force) {
    if (force > 50.0f && entity->m_nFlags.bUsesCollision &&
        !(objectFlags(entity) & kGlassShattered)) {
        reportGlass(123, entity);
        objectFlags(entity) |= kGlassShattered;
    }
}

void CGlass::WasGlassHitByBullet(CEntity* entity, CVector hitPos) {
    if (!isGlassObject(entity) || !entity->m_nFlags.bUsesCollision)
        return;
    if (!(objectFlags(entity) & kGlassShattered)) {
        objectFlags(entity) |= kGlassShattered;
        return;
    }
    if ((std::rand() & 3) == 2)
        WindowRespondsToCollision(entity, 0.0f, CVector(0, 0, 0),
                                  hitPos, false);
}

void CGlass::WindowRespondsToExplosion(CEntity* entity,
                                       CVector explosionPos) {
    if (!entity->m_nFlags.bUsesCollision)
        return;
    CVector pos = entityPosRef(entity);
    CVector delta(pos.x - explosionPos.x, pos.y - explosionPos.y,
                  pos.z - explosionPos.z);
    float d = std::sqrt(delta.x * delta.x + delta.y * delta.y +
                        delta.z * delta.z);
    if (d < 10.0f) {
        float scale = 0.3f / d;
        // batch53 TERAMATI disasm 0x6D1970..0x6D19E0:
        // tail-call, s4..s6 tetap pos entitas sebagai
        // hitPos (bukan explosionPos); A/B batch52
        // MoveSpeed pane cocok hitPos=pos.
        WindowRespondsToCollision(
            entity, 10000.0f,
            CVector(delta.x * scale, delta.y * scale,
                    delta.z * scale),
            pos, true);
    } else if (d < 30.0f) {
        objectFlags(entity) |= kGlassShattered;
    }
}

void CGlass::CarWindscreenShatters(CVehicle* vehicle, bool) {
    CEntity* entity = reinterpret_cast<CEntity*>(vehicle);
    CColModel& colModel = entity->GetColModel();
    CCollisionData* colData = colModel.m_pColData;
    if (!colData || colData->m_nNoOfTriangles < 2)
        return;
    int32 firstIdx = -1;
    const CColTriangle* firstTri = nullptr;
    const CColTriangle* secondTri = nullptr;
    for (int32 i = 0; i < colData->m_nNoOfTriangles; i++) {
        const CColTriangle& tri = colData->m_pTriangleArray[i];
        if (!ext_isGlassSurface(ext_surfaceInfos,
                                tri.m_nSurfaceType))
            continue;
        if (!firstTri) {
            firstIdx = i;
            firstTri = &tri;
        } else {
            secondTri = &tri;
            break;
        }
    }
    if (!secondTri)
        return;
    ext_calculateTrianglePlanes(&colModel);
    if (!colData->m_pTrianglePlaneArray)
        return;
    CVector normal =
        colData->m_pTrianglePlaneArray[firstIdx].m_compressedNormal;

    CMatrix& mat = *entity->m_pMat; // unchecked, as in the original
    CVector worldNormal = Multiply3x3(mat, normal);
    // batch50 TERAMATI A/B: orig argumen kolom matriks
    // langsung (&mat.xx / &mat.xz), bukan temporer.
    CVector axis1 = CrossProduct(
        reinterpret_cast<const CVector&>(mat.xx), worldNormal);
    axis1.Normalise();
    CVector axis2 = CrossProduct(
        worldNormal,
        reinterpret_cast<const CVector&>(mat.xz));
    axis2.Normalise();

    const CVector* verts = colData->m_pTriCompressedVectorArray;
    CVector world[6];
    const CColTriangle* tris[2] = {firstTri, secondTri};
    for (int32 t = 0; t < 2; t++) {
        // batch51 TERAMATI A/B: orig MatrixMulVector arg
        // vec temporer stack, rev referensi verts langsung.
        CVector v0 = verts[tris[t]->m_nIndex1];
        CVector v1 = verts[tris[t]->m_nIndex2];
        CVector v2 = verts[tris[t]->m_nIndex3];
        world[t * 3 + 0] = mat * v0;
        world[t * 3 + 1] = mat * v1;
        world[t * 3 + 2] = mat * v2;
    }
    float proj1[6], proj2[6];
    for (int32 i = 0; i < 6; i++) {
        proj1[i] = world[i].x * axis1.x + world[i].y * axis1.y +
                   world[i].z * axis1.z;
        proj2[i] = world[i].x * axis2.x + world[i].y * axis2.y +
                   world[i].z * axis2.z;
    }
    int32 minIdx = 0;
    for (int32 i = 1; i < 6; i++)
        if (proj1[i] + proj2[i] < proj1[minIdx] + proj2[minIdx])
            minIdx = i;
    float range1 = proj1[0], range2 = proj2[0];
    for (int32 i = 1; i < 6; i++) {
        range1 = std::fmax(range1, proj1[i]);
        range2 = std::fmax(range2, proj2[i]);
    }
    range1 -= proj1[minIdx];
    range2 -= proj2[minIdx];

    reportGlass(126, entity);
    CVector centre(world[minIdx].x + axis1.x * (range1 * 0.5f) +
                       axis2.x * (range2 * 0.5f),
                   world[minIdx].y + axis1.y * (range1 * 0.5f) +
                       axis2.y * (range2 * 0.5f),
                   world[minIdx].z + axis1.z * (range1 * 0.5f) +
                       axis2.z * (range2 * 0.5f));
    // CPhysical::m_vecMoveSpeed at +0x68 (raw offset, see header).
    CVector moveSpeed = *reinterpret_cast<const CVector*>(
        reinterpret_cast<const char*>(entity) + 0x68);
    GeneratePanesForWindow(
        2, world[minIdx],
        CVector(axis1.x * range1, axis1.y * range1,
                axis1.z * range1),
        CVector(axis2.x * range2, axis2.y * range2,
                axis2.z * range2),
        moveSpeed, centre, 0.1f, false, false, 2, true);
}

namespace {

// Nearest glass candidate in one list; updates best/dist when a
// candidate beats the current distance. Stamps the scan code on
// glass candidates before the distance test.
void scanList(CPtrList& list, const CVector& pos, float& bestDist,
              CEntity*& best) {
    for (CPtrNode* node = list.m_pHead; node; node = node->m_pNext) {
        CEntity* entity = static_cast<CEntity*>(node->m_pVoid);
        if (!isGlassObject(entity))
            continue;
        if (entity->m_nScanCode == CWorld::ms_nCurrentScanCode)
            continue;
        entity->m_nScanCode = CWorld::ms_nCurrentScanCode;
        float d = dist(pos, entityPosRef(entity));
        if (d < bestDist) {
            bestDist = d;
            best = entity;
        }
    }
}

} // namespace

bool CGlass::HasGlassBeenShatteredAtCoors(float x, float y, float z) {
    auto sectorLo = [](float v) {
        int32 s = int32(std::floor((v - 30.0f) / 50.0f + 60.0f));
        return s < 0 ? 0 : s;
    };
    auto sectorHi = [](float v) {
        int32 s = int32(std::floor((v + 30.0f) / 50.0f + 60.0f));
        return s < 119 ? s : 119;
    };
    int32 startX = sectorLo(x), endX = sectorHi(x);
    int32 startY = sectorLo(y), endY = sectorHi(y);

    if (CWorld::ms_nCurrentScanCode == 0xFFFF) {
        CWorld::ClearScanCodes();
        CWorld::ms_nCurrentScanCode = 1;
    } else {
        CWorld::ms_nCurrentScanCode++;
    }
    if (startY > endY)
        return false;

    CVector pos(x, y, z);
    float bestDist = 20.0f;
    CEntity* best = nullptr;
    for (int32 sy = startY; sy <= endY; sy++) {
        for (int32 sx = startX; sx <= endX; sx++) {
            scanList(CWorld::ms_aRepeatSectors[((sy & 15) << 4) |
                                               (sx & 15)]
                         .m_ptrListArray[2],
                     pos, bestDist, best);
            int32 cx = sx < 119 ? sx : 119;
            int32 cy = sy < 119 ? sy : 119;
            scanList(CWorld::ms_aSectors[cx + cy * 120]
                         .m_dummyPtrListArray,
                     pos, bestDist, best);
        }
    }
    if (!best || best->GetType() == 5)
        return false;
    return (objectFlags(best) >> 5) & 1;
}

void CGlass::FindWindowSectorList(CPtrList& list, float* distance,
                                  CEntity** entity, float x, float y,
                                  float z) {
    scanList(list, CVector(x, y, z), *distance, *entity);
}

void CGlass::BreakGlassPhysically(CVector pos, float radius) {
    static uint32 LastTimeGlassBroken;
    uint32 now = ext_timeMs;
    if (now >= LastTimeGlassBroken &&
        now < LastTimeGlassBroken + 1000)
        return;

    char* pool = static_cast<char*>(ext_objectPool);
    int32 poolSize = *reinterpret_cast<int32*>(pool + 0x10);
    if (poolSize == 0)
        return;
    char* objects = *reinterpret_cast<char**>(pool);
    int8* byteMap = *reinterpret_cast<int8**>(pool + 8);

    for (int32 i = poolSize - 1; i >= 0; i--) {
        if (byteMap[i] < 0)
            continue;
        CEntity* entity =
            reinterpret_cast<CEntity*>(objects + i * 0x220);
        if (!isGlassObject(entity) ||
            !entity->m_nFlags.bUsesCollision)
            continue;
        CColModel* colModel =
            ext_modelInfoPtrs[entity->m_nModelIndex]->m_pColModel;
        CCollisionData* colData = colModel->m_pColData;
        if (!colData || colData->m_nNoOfTriangles < 2)
            continue;

        CVector entityPos = entityPosRef(entity);
        CVector delta(pos.x - entityPos.x, pos.y - entityPos.y,
                      pos.z - entityPos.z);
        CMatrix& mat = *entity->m_pMat; // unchecked, as original
        CColSphere sphere;
        sphere.m_vecCentre = CVector(
            delta.x * mat.xx + delta.y * mat.yx + delta.z * mat.zx,
            delta.x * mat.xy + delta.y * mat.yy + delta.z * mat.zy,
            delta.x * mat.xz + delta.y * mat.yz + delta.z * mat.zz);
        sphere.m_fRadius = radius;
        sphere.m_data.m_nSurfaceType = 0;
        sphere.m_data.m_nPieceType = 0;
        // m_data.m_lighting left uninitialised, as in the original.

        ext_calculateTrianglePlanes(colModel);
        bool hit = false;
        for (int32 t = 0; t < colData->m_nNoOfTriangles; t++)
            hit |= ext_testSphereTriangle(
                sphere, colData->m_pTriCompressedVectorArray,
                colData->m_pTriangleArray[t],
                colData->m_pTrianglePlaneArray[t]);
        if (!hit)
            continue;

        LastTimeGlassBroken = ext_timeMs;
        if (!(objectFlags(entity) & kGlassShattered)) {
            reportGlass(123, entity);
            objectFlags(entity) |= kGlassShattered;
        } else {
            shatterWindow(entity, colData, 1, CVector(0, 0, 0), pos,
                          false);
        }
    }
}
