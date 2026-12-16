// CBirds — reimplemented from the arm64 disassembly of the
// locked target (0x6C13B4..0x6C2710). Reversed, NOT verified.
// All offsets/constants TERAMATI unless marked otherwise.

#include "Birds.h"

#include "../Collision/ColPrimitives.h" // CColLine, CColSphere
#include "../Core/Camera.h"             // TheCamera
#include "../Core/Clock.h"              // CClock
#include "../Core/Game.h"               // CGame::currArea
#include "../Core/Timer.h"              // CTimer
#include "../Core/WaterLevel.h"         // CWaterLevel
#include "../Core/World.h"              // CWorld LOS
#include "Mirrors.h" // Temp buffers, CMatrix, operator*, RwV3d
#include "Weather.h" // CWeather::WeatherRegion

#include <cmath>
#include <cstdlib>

// ---- statics (addresses in Birds.h) ------------------------------
CBird CBirds::aBirds[6];
int32 CBirds::NumberOfBirds;
bool CBirds::bHasBirdBeenShot;
CVector CBirds::BirdShotAt;

// Flock offsets, .rodata 0x762F90/0x762FA8/0x762FC0 (X/Y/Z,
// 6 floats each, contiguous in that order — CreateNumberOfBirds
// indexes past 6 into the next array, TERAMATI, so keep one
// table with the same layout).
static const float BirdOffsetInFlock[18] = {
    0.0f, -1.0f, 2.0f, -3.0f, 1.0f, -2.0f, // X
    0.0f, -1.0f, -2.0f, 1.0f, 1.0f, -2.0f, // Y
    0.0f, 0.5f, 1.0f, 0.7f, 2.0f, 1.2f,    // Z
};

// Render() function-local tables (.rodata, TERAMATI).
static const int32 BirdIndices[30] = {
    0, 3, 1, 0, 2, 3, 2, 4, 5, 2, 5, 3, 0, 1, 3,
    0, 3, 2, 2, 5, 4, 2, 3, 5, 0, 6, 7, 0, 7, 6,
};
static const float YCoors[8] = {0.25f, -0.25f, 0.25f, -0.25f,
                                0.0f,  -0.25f, -0.35f, -0.35f};
static const float UCoors[8] = {0.0f, 1.0f, 0.0f, 1.0f,
                                0.0f, 1.0f, 1.0f, 0.5f};
static const float VCoors[8] = {0.5f, 0.5f, 0.75f, 0.75f,
                                1.0f, 1.0f, 1.0f,  0.5f};

// ---- externals (asm-label = original mangled name) ---------------
// Sprite.h / Collision.h cannot be included with the canonical
// set above (see Birds.h conflict note).
struct RwTexture;
extern RwTexture* gpCloudTex[2] asm("gpCloudTex");
bool ext_calcScreenCoors(const RwV3d& pos, RwV3d* screen, float* w,
                         float* h, bool checkFar, bool checkNear)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
bool ext_testLineSphere(const CColLine& line, const CColSphere& sphere)
    asm("_ZN10CCollision14TestLineSphereERK8CColLineRK10CColSphere");
void ext_renderOutGeometryBuffer()
    asm("_ZN13CBrightLights23RenderOutGeometryBufferEv");
void ext_renderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");

// ---- helpers ------------------------------------------------------
// CPlaceable position: m_pMat->t or m_transform.m_translate
// (inlined in the original, TERAMATI).
static CVector cameraPos() {
    if (TheCamera.m_pMat)
        return {TheCamera.m_pMat->tx, TheCamera.m_pMat->ty,
                TheCamera.m_pMat->tz};
    return TheCamera.m_transform.m_translate;
}
// Camera matrix up column (xy, yy, 0), normalised. The xy==0
// patch to 0.01f happens only where the original does it.
static CVector cameraUpDir(bool patchZeroX) {
    CVector dir{TheCamera.m_cameraMatrix.xy,
                TheCamera.m_cameraMatrix.yy, 0.0f};
    if (patchZeroX && dir.x == 0.0f)
        dir.x = 0.01f;
    dir.Normalise();
    return dir;
}
// ARM udiv/msub by zero yields the dividend; keep that instead
// of C++ UB when FlapTime is 0 (BELUM TERBUKTI reachable).
static uint32 modU32(uint32 a, uint32 b) { return b ? a % b : a; }

// 0x6C13B4
void CBirds::Init() {
    for (auto& bird : aBirds)
        bird.bActive = false;
    NumberOfBirds = 0;
    bHasBirdBeenShot = false;
}

// 0x6C238C — bHasBirdBeenShot is NOT cleared (quirk).
void CBirds::Shutdown() {
    for (auto& bird : aBirds) {
        if (bird.bActive)
            bird.bActive = false;
    }
    NumberOfBirds = 0;
}

// 0x6C1844
void CBirds::CreateNumberOfBirds(CVector coors, CVector target,
                                 int32 number, int32 type,
                                 bool checkLineOfSight) {
    // Range by type; unknown types take the 40.0f slot.
    const float range = type == SEAGULL  ? 45.0f
                        : type == VULTURE ? 80.0f
                                          : 40.0f;
    if (number < 1)
        return;
    for (int32 i = 0; i < number; i++) {
        // First free slot; none free still consumes the attempt
        // (and advances the flock offset index).
        int32 slot = -1;
        for (int32 s = 0; s < 6; s++) {
            if (!aBirds[s].bActive) {
                slot = s;
                break;
            }
        }
        if (slot < 0)
            continue;
        CBird& bird = aBirds[slot];

        CVector dir{target.x - coors.x, target.y - coors.y,
                    target.z - coors.z};
        bird.Coors = coors; // written before the LOS test
        dir.Normalise();
        CVector end{coors.x + dir.x * range * 2.4f,
                    coors.y + dir.y * range * 2.4f,
                    coors.z + dir.z * range * 2.4f};
        if (checkLineOfSight &&
            !CWorld::GetIsLineOfSightClear(coors, end, true, false,
                                           false, false, false,
                                           false, false))
            continue;

        const int32 rand31 = std::rand() % 31;
        bird.bActive = true;
        bird.Activity = 1;
        bird.Orientation = std::atan2(dir.y, dir.x);
        bird.FlapTime = static_cast<uint32>(1000 - rand31 * 12);
        bird.StartMovementTime = 0;
        bird.Coors.x += BirdOffsetInFlock[i];
        bird.Coors.y += BirdOffsetInFlock[i + 6];
        bird.Coors.z += BirdOffsetInFlock[i + 12];
        bird.bCircle = false;
        bird.Range = range;

        const float speedBase = type == PIGEON  ? 5.0f
                                : type == VULTURE ? 3.0f
                                : type == SEAGULL ? 4.0f
                                                  : 0.0f;
        if (type == SEAGULL || type == VULTURE || type == PIGEON) {
            const float mag = speedBase + rand31 * 0.02f;
            bird.DesiredSpeed = {dir.x * mag, dir.y * mag,
                                 dir.z * mag};
            bird.Speed = bird.DesiredSpeed;
        }
        switch (type) {
        case SEAGULL: {
            const uint8 grey =
                static_cast<uint8>((std::rand() & 0x3F) + 0x50);
            bird.R = bird.G = bird.B = grey;
            const uint8 wing =
                static_cast<uint8>((std::rand() & 0x3F) + 0xB4);
            bird.WingR = bird.WingG = bird.WingB = wing;
            bird.Scale = 0.8f + std::rand() * 4.656612873077393e-10f *
                                    0.4f;
            bird.FlapTime = static_cast<uint32>(1000 - rand31 * 12);
            break;
        }
        case VULTURE:
            bird.R = 30;
            bird.G = 15;
            bird.B = 10;
            bird.WingR = 80;
            bird.WingG = 15;
            bird.WingB = 10;
            bird.Scale = 2.0f + std::rand() * 4.656612873077393e-10f *
                                    0.5f;
            bird.FlapTime = static_cast<uint32>(1500 - rand31 * 12);
            if (std::rand() & 4)
                bird.FlapTime = 1000000;
            if (std::rand() & 8)
                bird.bCircle = true;
            break;
        case PIGEON: {
            const uint8 grey =
                static_cast<uint8>(std::rand() | 0x80);
            bird.R = bird.G = bird.B = grey;
            const uint8 wing =
                static_cast<uint8>(std::rand() | 0x80);
            bird.WingR = bird.WingG = bird.WingB = wing;
            bird.Scale = 0.5f + std::rand() * 4.656612873077393e-10f *
                                    0.1f;
            bird.FlapTime = static_cast<uint32>(500 - rand31 * 6);
            break;
        }
        default:
            // Unknown type: activated and counted, rest stale.
            break;
        }
        NumberOfBirds++;
    }
}

// 0x6C13F0
void CBirds::Update() {
    const CVector camPos = cameraPos();

    // Spawn gate (all TERAMATI): outside, room for more,
    // 06:00..21:59, once per 512 frames at counter&0x1FF==6.
    if (CGame::currArea == 0 && NumberOfBirds <= 5 &&
        static_cast<uint32>(CClock::ms_nGameClockHours - 6) <= 15 &&
        (CTimer::m_FrameCounter & 0x1FF) == 6) {
        int32 number = static_cast<int32>(
                           (std::rand() & 0xFFFF) *
                           1.52587890625e-05f * (6 - NumberOfBirds)) +
                       1;
        int32 type;
        if (TheCamera.DistanceToWater < 30.0f) {
            type = SEAGULL;
        } else if (CWeather::WeatherRegion == 4) {
            type = VULTURE;
            if (number >= 3 - NumberOfBirds)
                number = 3 - NumberOfBirds;
        } else {
            type = PIGEON;
        }
        if (number >= 1) {
            std::rand(); // discarded (quirk)
            std::rand(); // discarded (quirk)
            float dist, heightBase, heightSpan;
            if (type == SEAGULL) {
                dist = 45.0f;
                heightBase = 4.0f;
                heightSpan = 9.0f;
            } else if (type == VULTURE) {
                dist = 80.0f;
                heightBase = 15.0f;
                heightSpan = 10.0f;
            } else {
                dist = 40.0f;
                heightBase = 2.0f;
                heightSpan = 8.0f;
            }
            const float z = camPos.z + heightBase +
                            heightSpan * (std::rand() *
                                          4.656612873077393e-10f);
            if (z > 5.0f) {
                float angle;
                if ((std::rand() & 1) == 0) {
                    const CVector dir = cameraUpDir(true);
                    // atan2(x, y): args swapped (quirk).
                    angle = std::atan2(dir.x, dir.y) +
                            ((std::rand() & 0xFF) - 128) * 0.00390625f;
                } else {
                    angle = (std::rand() & 0xFF) * 0.024531250819563866f;
                }
                CVector pos{camPos.x + dist * std::sin(angle),
                            camPos.y + dist * std::cos(angle), z};
                float waterZ;
                const bool hasWater = CWaterLevel::GetWaterLevelNoWaves(
                    pos.x, pos.y, pos.z, &waterZ, nullptr, nullptr);
                if (!hasWater || waterZ + 4.0f < z) {
                    const CVector dir = cameraUpDir(false);
                    CVector target{camPos.x + dir.x * 8.0f,
                                   camPos.y + dir.y * 8.0f, z};
                    CreateNumberOfBirds(pos, target, number, type,
                                        true);
                }
            }
        }
    }

    // Cull one bird per frame (round-robin by frame counter):
    // 2D distance from camera beyond Range deactivates it.
    {
        CBird& bird = aBirds[CTimer::m_FrameCounter % 6];
        if (bird.bActive) {
            const float dx = bird.Coors.x - camPos.x;
            const float dy = bird.Coors.y - camPos.y;
            if (dx * dx + dy * dy > bird.Range * bird.Range) {
                bird.bActive = false;
                NumberOfBirds--;
            }
        }
    }

    // Move Activity==1 birds whose start time has passed.
    const float step = CTimer::ms_fTimeStep / 50.0f;
    const float blend = step * 0.5f < 1.0f ? step * 0.5f : 1.0f;
    const float keep = 1.0f - blend;
    const float circleAngle = CTimer::ms_fTimeStep * 0.002f;
    for (auto& bird : aBirds) {
        if (!bird.bActive || bird.Activity != 1 ||
            CTimer::m_snTimeInMilliseconds <= bird.StartMovementTime)
            continue;
        if (bird.bCircle) {
            const float c = std::cos(circleAngle);
            const float s = std::sin(circleAngle);
            const float dx = bird.DesiredSpeed.x;
            const float dy = bird.DesiredSpeed.y;
            bird.DesiredSpeed.x = dx * c + dy * s;
            bird.DesiredSpeed.y = dx * s - dy * c;
        }
        bird.Speed.x = bird.Speed.x * keep +
                       bird.DesiredSpeed.x * blend;
        bird.Speed.y = bird.Speed.y * keep +
                       bird.DesiredSpeed.y * blend;
        bird.Speed.z = bird.Speed.z * keep +
                       bird.DesiredSpeed.z * blend;
        bird.Coors.x += bird.Speed.x * step;
        bird.Coors.y += bird.Speed.y * step;
        bird.Coors.z += bird.Speed.z * step;
        // atan2(x, y): args swapped (quirk).
        bird.Orientation = std::atan2(bird.Speed.x, bird.Speed.y);
    }
}

// 0x6C1D6C
void CBirds::Render() {
    if (NumberOfBirds == 0)
        return;
    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;

    for (int32 i = 0; i < 6; i++) {
        CBird& bird = aBirds[i];
        if (!bird.bActive)
            continue;
        // Local matrix: SetTranslate only, basis overwritten
        // below; dtor runs on every active-bird path.
        CMatrix matrix;
        matrix.SetTranslate(bird.Coors.x, bird.Coors.y, bird.Coors.z);
        if (bird.Activity == 1 || bird.Activity == 2) {
            const uint32 phase = modU32(
                CTimer::m_snTimeInMilliseconds +
                    static_cast<uint32>(i * 100),
                bird.FlapTime);
            matrix.tz += std::sin(6.28f / bird.FlapTime * phase) *
                         0.1f;
        }
        RwV3d screen;
        float w, h;
        // Original passes &matrix.t (tx,ty,tz) as the point.
        const RwV3d& matPos =
            *reinterpret_cast<const RwV3d*>(&matrix.tx);
        if (ext_calcScreenCoors(matPos, &screen, &w, &h, false,
                                true) &&
            (bird.Activity == 1 || bird.Activity == 2)) {
            const float cosO = std::cos(bird.Orientation);
            const float sinO = std::sin(bird.Orientation);
            matrix.xx = cosO * bird.Scale;
            matrix.yx = -sinO * bird.Scale;
            matrix.zx = 0.0f;
            matrix.xy = sinO * bird.Scale;
            matrix.yy = cosO * bird.Scale;
            matrix.zy = 0.0f;
            matrix.xz = 0.0f;
            matrix.yz = 0.0f;
            matrix.zz = bird.Scale;

            for (int32 j = 0; j < 30; j++) {
                TempBufferRenderIndexList[TempBufferIndicesStored +
                                          j] =
                    static_cast<uint16>(BirdIndices[j] +
                                        TempBufferVerticesStored);
                TempBufferRenderIndexList[TempBufferIndicesStored +
                                          30 + j] =
                    static_cast<uint16>(BirdIndices[j] +
                                        TempBufferVerticesStored + 8);
            }

            // Wing flap phases, FlapTime/6 apart.
            const float flapScale = 6.28f / bird.FlapTime;
            const uint32 base = CTimer::m_snTimeInMilliseconds +
                                static_cast<uint32>(i * 100);
            const float angleA =
                -std::sin(flapScale *
                          modU32(base + bird.FlapTime / 6,
                                 bird.FlapTime));
            const float angleB =
                -std::sin(flapScale * modU32(base, bird.FlapTime));
            const float denom =
                bird.Scale > 1.0f ? bird.Scale : 1.0f;
            const float flapA = angleA / denom;
            const float flapB = angleB / denom;
            const float cosA = std::cos(flapA) * 0.5f;
            const float sinA = std::sin(flapA) * 0.5f;
            const float cosB = std::cos(flapB) * 0.5f;
            const float sinB = std::sin(flapB) * 0.5f;

            // Alpha fades from Range*0.7 to Range (the -0.3f
            // denominator makes it reach 0 at Range).
            const CVector camPos = cameraPos();
            const float dx = bird.Coors.x - camPos.x;
            const float dy = bird.Coors.y - camPos.y;
            const float dz = bird.Coors.z - camPos.z;
            const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
            uint32 alpha;
            if (dist <= bird.Range * 0.7f) {
                alpha = 255;
            } else {
                float fade = 1.0f + (dist - bird.Range * 0.7f) /
                                        (bird.Range * -0.3f);
                if (fade < 0.0f)
                    fade = 0.0f;
                alpha = static_cast<uint32>(fade * 255.0f);
            }

            for (int32 v = 0; v < 8; v++) {
                float offX, offZ;
                uint8 r, g, b;
                switch (v) {
                case 2:
                case 3:
                    offX = cosA;
                    offZ = sinA;
                    r = bird.R;
                    g = bird.G;
                    b = bird.B;
                    break;
                case 4:
                case 5:
                    offX = cosA + cosB;
                    offZ = sinA + sinB;
                    r = bird.WingR;
                    g = bird.WingG;
                    b = bird.WingB;
                    break;
                case 6:
                    offX = 0.1f;
                    offZ = 0.0f;
                    r = bird.R;
                    g = bird.G;
                    b = bird.B;
                    break;
                default: // 0, 1, 7
                    offX = 0.0f;
                    offZ = 0.0f;
                    r = bird.R;
                    g = bird.G;
                    b = bird.B;
                    break;
                }
                CVector local{offX, YCoors[v], offZ};
                CVector world = matrix * local;
                RxObjSpace3DVertex& vert =
                    TempVertexBuffer[TempBufferVerticesStored + v];
                vert.pos = world;
                vert.colour = (alpha << 24) |
                              (static_cast<uint32>(b) << 16) |
                              (static_cast<uint32>(g) << 8) | r;
                vert.u = UCoors[v];
                vert.v = VCoors[v];

                // Mirrored vertex, colour darkened by 0.8f.
                local.x = -local.x;
                world = matrix * local;
                RxObjSpace3DVertex& mirror =
                    TempVertexBuffer[TempBufferVerticesStored + v +
                                     8];
                mirror.pos = world;
                mirror.colour =
                    (alpha << 24) |
                    (static_cast<uint32>(
                         static_cast<int32>(b * 0.8f))
                     << 16) |
                    (static_cast<uint32>(
                         static_cast<int32>(g * 0.8f))
                     << 8) |
                    static_cast<uint32>(static_cast<int32>(r * 0.8f));
                mirror.u = UCoors[v];
                mirror.v = VCoors[v];
            }
            TempBufferIndicesStored += 60;
            TempBufferVerticesStored += 16;
        }
    }

    if (TempBufferIndicesStored == 0)
        return;
    ext_renderStateSet(10, reinterpret_cast<void*>(5));
    ext_renderStateSet(11, reinterpret_cast<void*>(6));
    ext_renderStateSet(2, reinterpret_cast<void*>(3));
    ext_renderStateSet(14, nullptr);
    ext_renderStateSet(12, reinterpret_cast<void*>(1));
    // gpCloudTex[1]->raster (first field, INFERENSI as in
    // Clouds.cpp).
    ext_renderStateSet(
        1, *reinterpret_cast<void**>(gpCloudTex[1]));
    ext_renderOutGeometryBuffer();
}

// 0x6C23EC
void CBirds::HandleGunShot(const CVector* start, const CVector* end) {
    for (auto& bird : aBirds) {
        if (!bird.bActive)
            continue;
        CColLine line(*start, *end); // rebuilt per bird
        CColSphere sphere;
        sphere.m_vecCentre = bird.Coors;
        sphere.m_fRadius = 0.5f;
        if (ext_testLineSphere(line, sphere)) {
            bHasBirdBeenShot = true;
            BirdShotAt = bird.Coors; // last hit wins
            bird.bActive = false;
            NumberOfBirds--;
        }
    }
}
