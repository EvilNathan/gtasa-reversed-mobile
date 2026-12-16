// CBulletTraces bodies, reversed from the arm64 disassembly
// of the locked target (see BulletTraces.h). Status:
// reversed, NOT yet verified on device. TERAMATI unless
// marked otherwise.
//
// Canonical headers reused: Mirrors.h (RxObjSpace3DVertex),
// Core/Camera.h (TheCamera/CCam::Mode/m_cameraMatrix),
// Core/Timer.h (CTimer::m_snTimeInMilliseconds; its
// placeholder CSpecialFX is unused here and conflicts with
// Renderer/SpecialFX.h, which is not included),
// Audio/AudioEngine.h (AudioEngine +
// ReportFrontendAudioEvent), Maths/Maths.h (CrossProduct).
// Core/Physical.h cannot be included next to
// Audio/AudioEngine.h (competing minimal CAudioEngine), so
// FindPlayerPed/FindPlayerVehicle are reached through
// asm-labelled externals returning void*; the speed vector
// is read at +0x68 (CPhysical::m_vecMoveSpeed, validated in
// Physical.h). RenderWare functions likewise (pattern from
// Mirrors.cpp).

#include "BulletTraces.h"

#include "../Audio/AudioEngine.h" // AudioEngine (canonical)
#include "../Core/Camera.h"       // TheCamera (canonical)
#include "../Core/Timer.h"        // CTimer (canonical)
#include "../Maths/Maths.h"       // CrossProduct (canonical)
#include "Mirrors.h"              // RxObjSpace3DVertex

#include <cmath>
#include <cstdlib>

CBulletTrace CBulletTraces::aTraces[16]; // 0xCFA500

// ---- externals ------------------------------------------------------
// FindPlayerPed 0x4EFAE0 / FindPlayerVehicle 0x4EFDEC; the
// bool argument is false at every call site here (TERAMATI,
// mangling ...ib, so bool not uint8).
void* ext_FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void* ext_FindPlayerVehicle(int32 player, bool arg)
    asm("_Z17FindPlayerVehicleib");

enum RwRenderState : int32;   // values passed numerically
enum RwPrimitiveType : int32; // 3 at the call site here
int32 ext_RwRenderStateSet(RwRenderState state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv"); // 0x27D668
void* ext_RwIm3DTransform(RxObjSpace3DVertex* vertices,
                          uint32 numVertices,
                          RwMatrixTag* matrix, uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
int32 ext_RwIm3DRenderIndexedPrimitive(RwPrimitiveType type,
                                       uint16* indices,
                                       int32 numIndices)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 ext_RwIm3DEnd() asm("_Z9RwIm3DEndv");

namespace {

// bIsUsed is read as a raw byte in the original (ldrb), so a
// stored byte other than 0/1 is observable (quirk).
uint8 usedByte(const CBulletTrace& trace) {
    return reinterpret_cast<const uint8*>(&trace.bIsUsed)[0];
}

// CPlaceable position, inlined in the original (TERAMATI):
// m_pMat->t when a matrix is allocated, else the simple
// transform translation (Core/Placeable.h layout).
CVector CameraPosition() {
    if (TheCamera.m_pMat)
        return CVector(TheCamera.m_pMat->tx,
                       TheCamera.m_pMat->ty,
                       TheCamera.m_pMat->tz);
    return TheCamera.m_transform.m_translate;
}

float Magnitude(const CVector& v) {
    return std::sqrt(v.x * v.x + v.y * v.y + v.z * v.z);
}

} // namespace

// 0x6E4154. Only bIsUsed is cleared (unrolled in the
// original); all other fields stay stale.
void CBulletTraces::Init() {
    for (auto& trace : aTraces)
        trace.bIsUsed = false;
}

// 0x6E4D30. CBulletTrace::Update inlined with an extra
// bIsUsed check; expiry is unsigned elapsed >= LifeTime.
void CBulletTraces::Update() {
    const uint32 now = CTimer::m_snTimeInMilliseconds;
    for (auto& trace : aTraces) {
        if (usedByte(trace) &&
            now - trace.TimeCreated >= trace.LifeTime)
            trace.bIsUsed = false;
    }
}

// 0x6E5274. One 6-vertex ribbon per used trace: a shrinking
// segment from P = End - frac*(End-Start) to End, widened
// sideways by frac*Size (geometry INFERENSI from the
// arithmetic; every constant/offset TERAMATI). Only vertex
// 3 (End itself) carries the faded alpha; the other five
// keep colour 0x0080FFFF. Normals/UVs are never written.
// The index list is copied from .rodata 0x764E10 on every
// call. Render states are reset at the end but never set
// here (the caller, CSpecialFX::Render, sets blend etc.).
void CBulletTraces::Render() {
    uint16 indices[12] = {4, 1, 3, 1, 0, 3, 0, 2, 3, 3, 2, 5};

    for (auto& trace : aTraces) {
        if (!usedByte(trace))
            continue;

        CVector camPos = CameraPosition();
        CVector toStart(trace.Start.x - camPos.x,
                        trace.Start.y - camPos.y,
                        trace.Start.z - camPos.z);
        toStart.Normalise();

        CVector dir(trace.End.x - trace.Start.x,
                    trace.End.y - trace.Start.y,
                    trace.End.z - trace.Start.z);
        const float shotLength = Magnitude(dir);
        dir.Normalise();

        CVector side = CrossProduct(toStart, dir);
        side.Normalise();

        const uint32 now = CTimer::m_snTimeInMilliseconds;
        const float frac =
            1.0f - static_cast<float>(now - trace.TimeCreated) /
                       static_cast<float>(trace.LifeTime);
        // fcvtzs in the original (truncation; saturation on
        // overflow is not reproduced, BELUM TERBUKTI edge).
        const int32 alpha = static_cast<int32>(
            frac * static_cast<float>(trace.Opaqueness));
        const uint32 fadedColour =
            0x0080FFFFu |
            (static_cast<uint32>(alpha) & 0xFFu) << 24;
        const float halfWidth = frac * trace.Size;
        const CVector sideScaled(side.x * halfWidth,
                                 side.y * halfWidth,
                                 side.z * halfWidth);
        const CVector p(
            trace.End.x - frac * (dir.x * shotLength),
            trace.End.y - frac * (dir.y * shotLength),
            trace.End.z - frac * (dir.z * shotLength));

        RxObjSpace3DVertex verts[6];
        verts[0].pos = p;
        verts[1].pos = CVector(p.x + sideScaled.x,
                               p.y + sideScaled.y,
                               p.z + sideScaled.z);
        verts[2].pos = CVector(p.x - sideScaled.x,
                               p.y - sideScaled.y,
                               p.z - sideScaled.z);
        verts[3].pos = trace.End;
        verts[4].pos = CVector(trace.End.x + sideScaled.x,
                               trace.End.y + sideScaled.y,
                               trace.End.z + sideScaled.z);
        verts[5].pos = CVector(trace.End.x - sideScaled.x,
                               trace.End.y - sideScaled.y,
                               trace.End.z - sideScaled.z);
        for (auto& vert : verts)
            vert.colour = 0x0080FFFFu;
        verts[3].colour = fadedColour;

        if (ext_RwIm3DTransform(verts, 6, nullptr, 0x10)) {
            ext_RwIm3DRenderIndexedPrimitive(
                static_cast<RwPrimitiveType>(3), indices, 12);
            ext_RwIm3DEnd();
        }
    }

    // State numbers/values TERAMATI; names per
    // Renderer/PostEffects.h (8 zWrite, 10 blendSrc,
    // 11 blendDst, 20 cullMode).
    ext_RwRenderStateSet(static_cast<RwRenderState>(8),
                         reinterpret_cast<void*>(uintptr_t(1)));
    ext_RwRenderStateSet(static_cast<RwRenderState>(10),
                         reinterpret_cast<void*>(uintptr_t(5)));
    ext_RwRenderStateSet(static_cast<RwRenderState>(11),
                         reinterpret_cast<void*>(uintptr_t(6)));
    ext_RwRenderStateSet(static_cast<RwRenderState>(20),
                         reinterpret_cast<void*>(uintptr_t(2)));
}

// 0x6E612C. WeaponType is never read. When the shooter is
// the player ped or the player's vehicle and the active
// camera is in one of ten aiming modes (mask TERAMATI;
// mode names from Core/Camera.h eCamMode: 7 SNIPER,
// 8 ROCKETLAUNCHER, 34 M16_1STPERSON, 39/40/42 *_RUNABOUT,
// 45 HELICANNON_1STPERSON, 46 CAMERA, 51/52
// ROCKETLAUNCHER*_HS), the trace is suppressed while the
// player vehicle (or ped, when on foot) moves slower than
// 0.05f. FindPlayerPed/FindPlayerVehicle are re-called at
// every step instead of cached (TERAMATI call count).
// Otherwise a random sub-segment of pStart->pEnd is stored
// via the other AddTrace with Size 0.01f, LifeTime 300,
// Opaqueness 70 (constants TERAMATI). Local names
// shotVec/startDist/traceLength/newStart/newEnd and the
// Speed local are DWARF TERAMATI.
void CBulletTraces::AddTrace(CVector* pStart, CVector* pEnd,
                             int32 /*WeaponType*/,
                             CEntity* pFiredByEntity) {
    bool playerShooter;
    if (ext_FindPlayerPed(-1) == pFiredByEntity) {
        playerShooter = true;
    } else if (!ext_FindPlayerVehicle(-1, false)) {
        playerShooter = false;
    } else {
        playerShooter =
            ext_FindPlayerVehicle(-1, false) == pFiredByEntity;
    }

    if (playerShooter) {
        // Mode is int16 in CCam but loaded unsigned (ldrh)
        // and range-checked before the mask shift.
        const uint16 mode = static_cast<uint16>(
            TheCamera.Cams[TheCamera.ActiveCam].Mode);
        if (mode <= 52 &&
            ((uint64(0x0018658400000180ull) >> mode) & 1u)) {
            void* who;
            if (ext_FindPlayerVehicle(-1, false))
                who = ext_FindPlayerVehicle(-1, false);
            else
                who = ext_FindPlayerPed(-1);
            // CPhysical::m_vecMoveSpeed at +0x68; who is
            // dereferenced unchecked (quirk).
            const CVector& speed = *reinterpret_cast<CVector*>(
                static_cast<uint8*>(who) + 0x68);
            const float Speed = Magnitude(speed);
            if (Speed < 0.05f)
                return;
        }
    }

    CVector shotVec(pEnd->x - pStart->x, pEnd->y - pStart->y,
                    pEnd->z - pStart->z);
    const float shotLength = Magnitude(shotVec);
    shotVec.Normalise();

    // rand() * 2^-31 (constant bits 0x30000000 TERAMATI).
    const float startDist =
        shotLength *
        (static_cast<float>(std::rand()) *
         (1.0f / 2147483648.0f));
    CVector newStart(pStart->x + shotVec.x * startDist,
                     pStart->y + shotVec.y * startDist,
                     pStart->z + shotVec.z * startDist);

    float traceLength =
        2.0f + 3.0f * (static_cast<float>(std::rand()) *
                       (1.0f / 2147483648.0f));
    if (traceLength < shotLength - startDist) {
        // Re-rolled once, never clamped (quirk): the new
        // segment can overshoot pEnd.
        traceLength =
            2.0f + 3.0f * (static_cast<float>(std::rand()) *
                           (1.0f / 2147483648.0f));
    } else {
        traceLength = shotLength - startDist;
    }
    CVector newEnd(newStart.x + shotVec.x * traceLength,
                   newStart.y + shotVec.y * traceLength,
                   newStart.z + shotVec.z * traceLength);

    AddTrace(&newStart, &newEnd, 0.01f, 300, 70);
}

// 0x6E633C. Stores into the first free slot (none free:
// nothing stored, audio below still runs). LifeTimeArg is
// scaled by the raw bIsUsed byte sum NumUsed (DWARF name):
// >= 10 -> *0.25f, >= 5 -> *0.5f via float, truncated
// (fcvtzu; saturation not reproduced).
//
// Audio (TERAMATI arithmetic; interpretation INFERENSI):
// when Start/End lie on opposite sides of the camera up
// plane (dot with m_cameraMatrix up row, sign change), the
// crossing point is interpolated in right/at coordinates;
// if it passes within 2.0f of the camera axis, a frontend
// audio event 27..30 is reported with volume
// log10f(1 - 0.5f*dist) * 20 and factor 1.0f. Event picks
// by crossing side: right >= 0 -> 27/28, right < 0 ->
// 29/30, the higher of each pair when Start is above the
// plane. The volume == 0 -> -100.0f branch is dead for
// dist < 2 (only dist == 2 gives 0, already excluded) but
// kept as written.
void CBulletTraces::AddTrace(CVector* pStart, CVector* pEnd,
                             float SizeArg,
                             uint32 LifeTimeArg,
                             uint8 OpaquenessArg) {
    int32 NumUsed = 0;
    for (auto& trace : aTraces)
        NumUsed += usedByte(trace);
    if (NumUsed >= 10) {
        LifeTimeArg = static_cast<uint32>(
            static_cast<float>(LifeTimeArg) * 0.25f);
    } else if (NumUsed >= 5) {
        LifeTimeArg = static_cast<uint32>(
            static_cast<float>(LifeTimeArg) * 0.5f);
    }

    for (auto& trace : aTraces) {
        if (usedByte(trace))
            continue;
        trace.Start = *pStart;
        trace.End = *pEnd;
        trace.bIsUsed = true;
        trace.Opaqueness = OpaquenessArg;
        trace.Size = SizeArg;
        trace.TimeCreated = CTimer::m_snTimeInMilliseconds;
        trace.LifeTime = LifeTimeArg;
        break;
    }

    const CVector camPos = CameraPosition();
    const CMatrix& camMat = TheCamera.m_cameraMatrix;
    // Matrix rows (Core/Matrix.h field order): right
    // (xx,yx,zx), up (xy,yy,zy), at (xz,yz,zz).
    const CVector startRel(pStart->x - camPos.x,
                           pStart->y - camPos.y,
                           pStart->z - camPos.z);
    const CVector endRel(pEnd->x - camPos.x, pEnd->y - camPos.y,
                         pEnd->z - camPos.z);
    const float startUp = startRel.x * camMat.xy +
                          startRel.y * camMat.yy +
                          startRel.z * camMat.zy;
    const float endUp = endRel.x * camMat.xy +
                        endRel.y * camMat.yy +
                        endRel.z * camMat.zy;
    if (startUp * endUp >= 0.0f)
        return;

    const float t = std::fabs(startUp) /
                    (std::fabs(startUp) + std::fabs(endUp));
    const float startRight = startRel.x * camMat.xx +
                             startRel.y * camMat.yx +
                             startRel.z * camMat.zx;
    const float endRight = endRel.x * camMat.xx +
                           endRel.y * camMat.yx +
                           endRel.z * camMat.zx;
    const float startAt = startRel.x * camMat.xz +
                          startRel.y * camMat.yz +
                          startRel.z * camMat.zz;
    const float endAt = endRel.x * camMat.xz +
                        endRel.y * camMat.yz +
                        endRel.z * camMat.zz;
    const float crossRight =
        startRight + t * (endRight - startRight);
    const float crossAt = startAt + t * (endAt - startAt);
    const float dist =
        std::sqrt(crossAt * crossAt + crossRight * crossRight);
    if (dist >= 2.0f)
        return;

    const float v = 1.0f - 0.5f * dist;
    const float volume =
        v == 0.0f ? -100.0f : std::log10(v) * 20.0f;
    int32 event;
    if (crossRight >= 0.0f)
        event = startUp > 0.0f ? 28 : 27;
    else
        event = startUp > 0.0f ? 30 : 29;
    AudioEngine.ReportFrontendAudioEvent(event, volume, 1.0f);
}
