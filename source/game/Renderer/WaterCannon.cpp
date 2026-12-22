// CWaterCannon — reimplemented from the arm64 disassembly of
// the locked target (0x6EF4D0..0x6F01F8). Reversed, NOT
// verified. All offsets/constants TERAMATI unless marked
// otherwise. See WaterCannon.h for quirks/conflicts.

#include "WaterCannon.h"

#include "../Collision/ColPrimitives.h" // CColPoint
#include "../Core/Camera.h"             // TheCamera
#include "../Core/FireManager.h"        // CFireManager
#include "../Core/Pools.h"              // CPools::ms_pPedPool
#include "../Core/Timer.h"              // CTimer
#include "../Events/EventGroup.h"       // CEventGroup::Add
#include "../Events/EventHitByWaterCannon.h"
#include "Mirrors.h" // RxObjSpace3DVertex, CrossProduct, RwV3d

#include <cmath>
#include <cstdint>
#include <cstdlib>

// ---- file statics (watercannon.cpp:39-40, DWARF) -----------------
// RwIm3DVertex[12] @ 0xD21468, RwImVertexIndex[18] @ 0xD21620.
static RxObjSpace3DVertex WaterCannonVertices[12];
static uint16 WaterCannonIndexList[18];

// ---- externals (asm-label = original mangled name) ---------------
// Audio/AEWaterCannonAudioEntity.h, Fx/Fx.h and Core/World.h
// cannot be included with the canonical set above (see header).
extern CFireManager gFireManager asm("gFireManager"); // 0xBC12D8
extern uint8 g_fxStorage[] asm("g_fx");               // 0xA062A8

void ext_audioInitialise(void* entity, CWaterCannon* cannon)
    asm("_ZN25CAEWaterCannonAudioEntity10InitialiseEP12CWaterCannon");
void ext_audioClearSplashInfo(void* entity)
    asm("_ZN25CAEWaterCannonAudioEntity15ClearSplashInfoEv");
void ext_audioSetSplashInfo(void* entity, CVector pos, float strength)
    asm("_ZN25CAEWaterCannonAudioEntity13SetSplashInfoE7CVectorf");
bool ext_processLineOfSight(const CVector& start, const CVector& end,
                            CColPoint& colPoint, CEntity*& entity,
                            bool buildings, bool vehicles, bool peds,
                            bool objects, bool dummies,
                            bool seeThrough, bool shootThrough,
                            bool extra)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7"
        "CEntitybbbbbbbb");
// FxPrtMult_c (size 0x1C, seven floats; Fx/Fx.h is canonical).
struct FxPrtMultStorage {
    float values[7];
};
void ext_fxPrtMultCtor(void* self, float red, float green, float blue,
                       float alpha, float size, float rot, float life)
    asm("_ZN11FxPrtMult_cC1Efffffff");
void ext_fxAddParticle(void* system, const RwV3d* pos, const RwV3d* vel,
                       float rate, void* prtMult, float a, float b,
                       float c, uint8 d)
    asm("_ZN10FxSystem_c11AddParticleEP5RwV3dS1_fP11FxPrtMult_cfffh");
void ext_applyMoveForce(void* physical, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
void ext_rwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void* ext_rwIm3DTransform(RxObjSpace3DVertex* vertices, uint32 count,
                          void* matrix, uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void ext_rwIm3DRenderIndexedPrimitive(int32 type, uint16* indices,
                                      int32 count)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void ext_rwIm3DEnd() asm("_Z9RwIm3DEndv");

// g_fx fields (Fx/Fx.h offsets TERAMATI): m_fxSysSmoke2 0x48,
// m_fxSysWaterSplash 0x70.
static void* fxSystem(int32 offset) {
    return *reinterpret_cast<void**>(g_fxStorage + offset);
}
static const RwV3d* asRwV3d(const CVector& v) {
    return reinterpret_cast<const RwV3d*>(&v);
}
template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// rand() scaled by 2^-31 (rodata 0x70C0E0, TERAMATI).
static float randScaled() {
    return static_cast<float>(std::rand()) * (1.0f / 2147483648.0f);
}

// 0x6EF4D0
void CWaterCannon::Init() {
    ID = 0;
    PointClosestToOrigin = 0;
    LastTimeElementStored = CTimer::m_snTimeInMilliseconds;
    for (bool& used : aPointsUsed)
        used = false;
    // Rewritten on every Init (quirk); values TERAMATI.
    static const uint16 indices[18] = {0, 1, 2, 1, 3, 2, 4, 5, 6,
                                       5, 7, 6, 8, 9, 10, 9, 11, 10};
    for (int32 i = 0; i < 18; i++)
        WaterCannonIndexList[i] = indices[i];
    ext_audioInitialise(m_AEWaterCannonAudioEntity, this);
}

// 0x6EFA88 — index unchecked (quirk).
void CWaterCannon::Update_NewInput(CVector* pos, CVector* speed) {
    aPoints[PointClosestToOrigin] = *pos;
    aSpeed[PointClosestToOrigin] = *speed;
    aPointsUsed[PointClosestToOrigin] = true;
}

// 0x6EF534
void CWaterCannon::Update_OncePerFrame(int16 index) {
    if (CTimer::m_snTimeInMilliseconds >
        LastTimeElementStored + 150) {
        // Original signed-mod-32 formula (TERAMATI), including
        // its behaviour for negative PointClosestToOrigin.
        const int32 p = PointClosestToOrigin;
        const int32 next = p + 1;
        // csinc: the selected operand is incremented.
        const int32 base = (next < 0 ? p + 33 : next) & ~31;
        const int32 slot = next - base;
        PointClosestToOrigin = static_cast<int16>(slot);
        aPointsUsed[slot] = false;
    }
    const float timeStep = CTimer::ms_fTimeStep;
    const float gravity = timeStep * 0.004f; // rodata 0x75D6BC
    for (int32 i = 0; i < 32; i++) {
        if (!aPointsUsed[i])
            continue;
        aSpeed[i].z -= gravity;
        aPoints[i].x += timeStep * aSpeed[i].x;
        aPoints[i].y += timeStep * aSpeed[i].y;
        aPoints[i].z += timeStep * aSpeed[i].z;
    }
    for (int32 i = 0; i < 32; i++) {
        if (aPointsUsed[i])
            gFireManager.ExtinguishPointWithWater(aPoints[i], 2.0f,
                                                  0.5f);
    }
    if (((CTimer::m_FrameCounter + static_cast<uint32>(index)) &
         3) == 0)
        PushPeds();
    for (int32 i = 0; i < 32; i++) {
        if (aPointsUsed[i])
            return;
    }
    ID = 0;
}

// 0x6EF6AC
void CWaterCannon::PushPeds() {
    CVector boxMin{10000.0f, 10000.0f, 10000.0f};
    CVector boxMax{-10000.0f, -10000.0f, -10000.0f};
    for (int32 i = 0; i < 32; i++) {
        if (!aPointsUsed[i])
            continue;
        boxMin.x = std::fmin(boxMin.x, aPoints[i].x);
        boxMax.x = std::fmax(boxMax.x, aPoints[i].x);
        boxMin.y = std::fmin(boxMin.y, aPoints[i].y);
        boxMax.y = std::fmax(boxMax.y, aPoints[i].y);
        boxMin.z = std::fmin(boxMin.z, aPoints[i].z);
        boxMax.z = std::fmax(boxMax.z, aPoints[i].z);
    }
    CPedPool* pool = CPools::ms_pPedPool;
    if (pool->m_nSize == 0)
        return;
    // Pool storage stride is sizeof(CCopPed) = 0x9C8 (TERAMATI
    // madd); ped fields are read by offset (Peds/Ped.h layout:
    // m_transform 0x08, m_pMat 0x18, m_nFlags 0x28,
    // m_vecMoveSpeed 0x68, m_pPedIntelligence 0x538 with
    // m_eventGroup at +0xC8, m_nPedFlags 0x584).
    char* storage = reinterpret_cast<char*>(pool->m_aStorage);
    for (int64 slot = static_cast<int64>(pool->m_nSize) - 1;; slot--) {
        if (static_cast<int8>(pool->m_aFlags[slot]) >= 0) {
            char* ped = storage + slot * 0x9C8;
            if (ped && (fieldAt<uint8>(ped, 0x28) & 1)) {
                void* mat = fieldAt<void*>(ped, 0x18);
                CVector* pos = mat ? &fieldAt<CVector>(mat, 0x30)
                                   : &fieldAt<CVector>(ped, 0x08);
                if (pos->x > boxMin.x && pos->x < boxMax.x &&
                    pos->y > boxMin.y && pos->y < boxMax.y &&
                    pos->z > boxMin.z && pos->z < boxMax.z) {
                    for (int32 i = 0; i < 32; i++) {
                        if (!aPointsUsed[i])
                            continue;
                        const float dx = aPoints[i].x - pos->x;
                        const float dy = aPoints[i].y - pos->y;
                        const float dz = aPoints[i].z - pos->z;
                        if (!(dx * dx + dy * dy + dz * dz < 5.0f))
                            continue;
                        // First hit point only (quirk).
                        CEventHitByWaterCannon event(aPoints[i],
                                                     aSpeed[i]);
                        char* intelligence =
                            fieldAt<char*>(ped, 0x538);
                        reinterpret_cast<CEventGroup*>(
                            intelligence + 0xC8)
                            ->Add(event, false);
                        // Clear bIsStanding/bWasStanding.
                        fieldAt<uint64>(ped, 0x584) &= ~uint64(3);
                        ext_applyMoveForce(
                            ped,
                            CVector{0.0f, 0.0f, CTimer::ms_fTimeStep});
                        float& moveX = fieldAt<float>(ped, 0x68);
                        // batch67 disasm 0x6EF900: fnmsub =
                        // (move - speed*0.1) * 0.1, sign as-is.
                        float deltaX =
                            (moveX - aSpeed[i].x * 0.1f) * 0.1f;
                        if (aSpeed[i].x * deltaX > 0.0f)
                            moveX += deltaX;
                        float& moveY = fieldAt<float>(ped, 0x6C);
                        float deltaY =
                            (moveY - aSpeed[i].y * 0.1f) * 0.1f;
                        if (aSpeed[i].y * deltaY > 0.0f)
                            moveY += deltaY;
                        const CVector moveSpeed =
                            fieldAt<CVector>(ped, 0x68);
                        const CVector vel1{moveSpeed.x * 0.3f,
                                           moveSpeed.y * 0.3f,
                                           moveSpeed.z * 0.3f};
                        const CVector vel2{-moveSpeed.x * 0.3f,
                                           -moveSpeed.y * 0.3f,
                                           0.2f - moveSpeed.z * 0.3f};
                        // Position is re-read after the force
                        // (TERAMATI reload through m_pMat).
                        void* mat2 = fieldAt<void*>(ped, 0x18);
                        const CVector pedPos =
                            mat2 ? fieldAt<CVector>(mat2, 0x30)
                                 : fieldAt<CVector>(ped, 0x08);
                        FxPrtMultStorage prtMult;
                        ext_fxPrtMultCtor(&prtMult, 1.0f, 1.0f, 1.0f,
                                          0.6f, 0.75f, 0.0f, 0.5f);
                        ext_fxAddParticle(fxSystem(0x48),
                                          asRwV3d(pedPos),
                                          asRwV3d(vel1), 0.0f,
                                          &prtMult, -1.0f, 1.2f,
                                          0.6f, 0);
                        ext_fxAddParticle(fxSystem(0x48),
                                          asRwV3d(pedPos),
                                          asRwV3d(vel2), 0.0f,
                                          &prtMult, -1.0f, 1.2f,
                                          0.6f, 0);
                        break;
                    }
                }
            }
        }
        if (slot == 0)
            break;
    }
}

// 0x6EFAD8
void CWaterCannon::Render() {
    auto state = [](int32 id, uintptr_t value) {
        ext_rwRenderStateSet(id, reinterpret_cast<void*>(value));
    };
    state(8, 0);
    state(6, 1);
    state(12, 1);
    state(10, 5);
    state(11, 6);
    state(14, 1);
    state(1, 0);
    state(29, 5);
    state(30, 0);
    std::rand(); // result discarded (quirk)

    // Signed-mod-32 of PointClosestToOrigin (TERAMATI formula),
    // then the previous slot with the original 16-bit wrap
    // arithmetic; both indices are sign-extended from int16 at
    // each use, exactly as the disassembly does (sxth).
    const int32 cur = PointClosestToOrigin;
    const int32 curBase = (cur < 0 ? cur + 31 : cur) & ~31;
    int32 indexA = cur - curBase;
    const uint32 prevRaw = static_cast<uint32>(indexA) + 0xFFFF;
    int32 indexB = (static_cast<int32>(prevRaw << 16) < 0)
                       ? static_cast<int16>(prevRaw) + 32
                       : static_cast<int32>(prevRaw);

    ext_audioClearSplashInfo(m_AEWaterCannonAudioEntity);

    CVector side[3];
    bool sideReady = false;
    for (int32 segment = 0;; segment++) {
        const int32 a = static_cast<int16>(indexA);
        const int32 b = static_cast<int16>(indexB);
        bool splash = false;
        if (aPointsUsed[a] && aPointsUsed[b]) {
            const CVector& pointA = aPoints[a];
            const CVector& pointB = aPoints[b];
            const CVector diff{pointB.x - pointA.x,
                               pointB.y - pointA.y,
                               pointB.z - pointA.z};
            const float distSq = diff.x * diff.x + diff.y * diff.y +
                                 diff.z * diff.z;
            if (!(distSq >= 25.0f)) {
                if (!sideReady) {
                    // Camera matrix up column (xy, yy, zy) at
                    // TheCamera+0x980 (TERAMATI).
                    const CVector up{TheCamera.m_cameraMatrix.xy,
                                     TheCamera.m_cameraMatrix.yy,
                                     TheCamera.m_cameraMatrix.zy};
                    CVector cross = CrossProduct(diff, up);
                    const float mag = std::sqrt(cross.x * cross.x +
                                                cross.y * cross.y +
                                                cross.z * cross.z);
                    const float scale = 0.05f / mag;
                    side[0] = {cross.x * scale, cross.y * scale,
                               cross.z * scale};
                    for (int32 k = 1; k < 3; k++) {
                        side[k] = {randScaled(), randScaled(),
                                   randScaled()};
                        side[k].Normalise();
                        side[k].x *= 0.05f;
                        side[k].y *= 0.05f;
                        side[k].z *= 0.05f;
                    }
                }
                const float frac =
                    static_cast<float>(static_cast<int16>(segment)) *
                    0.03125f;
                const uint32 alpha = static_cast<uint32>(
                    static_cast<uint8>(static_cast<int32>(
                        64.0f - frac * 64.0f)));
                const uint32 colour = 0x00FFC8C8u | (alpha << 24);
                for (auto& vertex : WaterCannonVertices)
                    vertex.colour = colour;
                const float width =
                    3.0f + static_cast<float>(segment * segment) *
                               0.03125f;
                for (int32 k = 0; k < 3; k++) {
                    const CVector offset{side[k].x * width,
                                         side[k].y * width,
                                         side[k].z * width};
                    RxObjSpace3DVertex* v =
                        &WaterCannonVertices[k * 4];
                    v[0].pos = {pointA.x - offset.x,
                                pointA.y - offset.y,
                                pointA.z - offset.z};
                    v[1].pos = {pointA.x + offset.x,
                                pointA.y + offset.y,
                                pointA.z + offset.z};
                    v[2].pos = {pointB.x - offset.x,
                                pointB.y - offset.y,
                                pointB.z - offset.z};
                    v[3].pos = {pointB.x + offset.x,
                                pointB.y + offset.y,
                                pointB.z + offset.z};
                }
                CColPoint colPoint;
                CEntity* hitEntity = nullptr;
                if (ext_processLineOfSight(
                        pointB, pointA, colPoint, hitEntity, true,
                        true, false, false, false, false, false,
                        false)) {
                    FxPrtMultStorage prtMult;
                    ext_fxPrtMultCtor(&prtMult, 1.0f, 1.0f, 1.0f,
                                      0.15f, 0.75f, 1.0f, 0.2f);
                    CVector vel{colPoint.m_vecNormal.x * 3.0f,
                                colPoint.m_vecNormal.y * 3.0f,
                                colPoint.m_vecNormal.z * 3.0f};
                    vel.x *= 0.2f + randScaled() * 1.6f;
                    vel.y *= 0.2f + randScaled() * 1.6f;
                    vel.z *= 0.2f + randScaled() * 1.6f;
                    const CVector vel2{vel.x * 0.6f, vel.y * 0.6f,
                                       vel.z * 0.6f};
                    const CVector& hitPos = colPoint.m_vecPosition;
                    uint32 count = static_cast<uint32>(
                        (CTimer::ms_fTimeStep / 50.0f) * 1000.0f);
                    float rate = 0.0f / static_cast<float>(count);
                    ext_fxAddParticle(fxSystem(0x70), asRwV3d(hitPos),
                                      asRwV3d(vel), rate, &prtMult,
                                      -1.0f, 1.2f, 0.6f, 0);
                    ext_fxAddParticle(fxSystem(0x48), asRwV3d(hitPos),
                                      asRwV3d(vel2), rate, &prtMult,
                                      -1.0f, 1.2f, 0.6f, 0);
                    count = static_cast<uint32>(
                        (CTimer::ms_fTimeStep / 50.0f) * 1000.0f);
                    rate = 1.0f / static_cast<float>(count);
                    ext_fxAddParticle(fxSystem(0x70), asRwV3d(hitPos),
                                      asRwV3d(vel), rate, &prtMult,
                                      -1.0f, 1.2f, 0.6f, 0);
                    ext_fxAddParticle(fxSystem(0x48), asRwV3d(hitPos),
                                      asRwV3d(vel2), rate, &prtMult,
                                      -1.0f, 1.2f, 0.6f, 0);
                    const float strength =
                        std::sqrt(vel.x * vel.x + vel.y * vel.y +
                                  vel.z * vel.z);
                    ext_audioSetSplashInfo(
                        m_AEWaterCannonAudioEntity, hitPos, strength);
                    splash = true;
                }
                if (ext_rwIm3DTransform(WaterCannonVertices, 12,
                                        nullptr, 16)) {
                    ext_rwIm3DRenderIndexedPrimitive(
                        3, WaterCannonIndexList, 18);
                    ext_rwIm3DEnd();
                }
                sideReady = true;
            }
        }
        // Step backwards: A takes B, B decrements with the
        // original 16-bit wrap arithmetic (TERAMATI).
        const uint32 nextRaw =
            0xFFFFu + static_cast<uint16>(indexB);
        const int32 nextB =
            (nextRaw & 0x8000)
                ? static_cast<int32>((nextRaw & 0xFFFF) + 32)
                : static_cast<int32>(nextRaw);
        if (splash)
            break;
        indexA = indexB;
        indexB = nextB;
        if (segment >= 30)
            break;
    }
    state(8, 1);
    state(12, 0);
    state(14, 0);
}
