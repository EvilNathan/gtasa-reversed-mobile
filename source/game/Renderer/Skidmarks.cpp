// CSkidmarks — reimplemented from the arm64 disassembly of the
// locked target (0x6E2E1C..0x6E371C). Reversed, NOT verified.
// All offsets/constants TERAMATI unless marked otherwise.

#include "Skidmarks.h"

#include <cmath>

#include "../Core/Timer.h" // CTimer::m_snTimeInMilliseconds
#include "CustomBuildingDNPipeline.h" // m_fDNBalanceParam
#include "Sprite2d.h"                 // CRGBA, RwTexture (canonical)
#include "TxdStore.h"                 // CTxdStore (canonical)

// ---- statics / TU globals (addresses TERAMATI via nm) --------------
CActiveSkidmark CSkidmarks::aSkidmarks[32]; // 0xCF7918

static RwTexture* gpSkidTex;              // 0xCFA428 (_ZL9gpSkidTex)
static uint16 SkidmarkIndexList[96];      // 0xCFA430, filled by Init
// Colour globals (0xCFA418..0xCFA427); ctor values/order from
// _GLOBAL__sub_I_skidmarks.cpp (0x239858, TERAMATI). Render's
// per-channel pointer tables index them DEFAULT/MUD/SAND/BLOOD,
// matching eSkidmarkType (TERAMATI relocations).
CRGBA SKID_COLOR_DEFAULT(0, 0, 0, 255);
CRGBA SKID_COLOR_SAND(0x45, 0x45, 0x3D, 255);
CRGBA SKID_COLOR_MUD(0x2D, 0x1F, 0x04, 255);
CRGBA SKID_COLOR_BLOOD(0x20, 0, 0, 255);
static const CRGBA* const kSkidColours[4] = {
    &SKID_COLOR_DEFAULT, &SKID_COLOR_MUD, &SKID_COLOR_SAND,
    &SKID_COLOR_BLOOD};

// ---- externals ------------------------------------------------------
// TempVertexBuffer (0xCFE6F8) as 0x24-stride vertices. The
// canonical RxObjSpace3DVertex is in Mirrors.h, which cannot be
// included next to Sprite2d.h (both define RwRaster/
// RwOpenGLVertex); local layout copy like Coronas.cpp's
// TempVertex. Normals (+0x0C) are never written here (quirk).
struct SkidmarkVertex {
    CVector pos;    // 0x00
    CVector normal; // 0x0C, untouched
    uint32 colour;  // 0x18
    float u;        // 0x1C
    float v;        // 0x20
};
VALIDATE_SIZE(SkidmarkVertex, 0x24);
VALIDATE_OFFSET(SkidmarkVertex, colour, 0x18);
VALIDATE_OFFSET(SkidmarkVertex, u, 0x1C);
VALIDATE_OFFSET(SkidmarkVertex, v, 0x20);
extern SkidmarkVertex TempVertexBuffer[] asm("TempVertexBuffer");

// TheCamera (0xBBA8D0) + CCamera::IsSphereVisible (0x3C0430,
// reversed in Core/Camera.cpp); Camera.h cannot be included next
// to Sprite2d.h (both define CRect), so asm labels like
// Coronas.cpp.
extern char ext_theCamera[] asm("TheCamera");
bool ext_isSphereVisible(void* camera, const CVector& centre,
                         float radius)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");

RwTexture* ext_textureRead(const char* name, const char* mask)
    asm("_Z13RwTextureReadPKcS0_");
void ext_textureDestroy(RwTexture*) asm("_Z16RwTextureDestroyP9RwTexture");
void ext_renderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void* ext_im3dTransform(SkidmarkVertex* vertices, uint32 numVertices,
                        void* matrix, uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void ext_im3dRenderIndexedPrimitive(int32 type, uint16* indices,
                                    int32 numIndices)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void ext_im3dEnd() asm("_Z9RwIm3DEndv");
void ext_littleTest() asm("_Z10LittleTestv");

// bool* arguments are read as raw bytes in the original (ldrb),
// so a stored byte other than 0/1 is observable (quirk).
static uint8 byteOf(const bool* p) {
    return reinterpret_cast<const uint8*>(p)[0];
}

// 0x6E2E1C. Texture from the "particle" TXD; mask name is null
// (TERAMATI). Then Clear's slot reset plus the index list:
// per point pair k, {2k, 2k+1, 2k+2, 2k+1, 2k+2, 2k+3} for
// k = 0..15 (96 indices, TERAMATI).
void CSkidmarks::Init() {
    CTxdStore::PushCurrentTxd();
    int32 slot = CTxdStore::FindTxdSlot("particle");
    CTxdStore::SetCurrentTxd(slot, nullptr);
    gpSkidTex = ext_textureRead("particleskid", nullptr);
    CTxdStore::PopCurrentTxd();

    Clear();
    for (int32 k = 0; k < 16; k++) {
        uint16 base = static_cast<uint16>(k * 2);
        SkidmarkIndexList[k * 6 + 0] = base;
        SkidmarkIndexList[k * 6 + 1] = static_cast<uint16>(base + 1);
        SkidmarkIndexList[k * 6 + 2] = static_cast<uint16>(base + 2);
        SkidmarkIndexList[k * 6 + 3] = static_cast<uint16>(base + 1);
        SkidmarkIndexList[k * 6 + 4] = static_cast<uint16>(base + 2);
        SkidmarkIndexList[k * 6 + 5] = static_cast<uint16>(base + 3);
    }
}

// 0x6E2EBC. No null check before destroy (TERAMATI).
void CSkidmarks::Shutdown() {
    ext_textureDestroy(gpSkidTex);
    gpSkidTex = nullptr;
}

// 0x6E2EE4. Only Status+bUpdatedThisFrame are zeroed (one 16-bit
// store per slot); everything else stays stale (quirk).
void CSkidmarks::Clear() {
    for (int32 i = 0; i < 32; i++) {
        aSkidmarks[i].Status = CActiveSkidmark::EMPTY;
        aSkidmarks[i].bUpdatedThisFrame = false;
    }
}

// 0x6E2F08. ACTIVE slots not updated this frame go INACTIVE with
// fade/remove deadlines by point count (<4: +2500/+5000,
// 4..8: +5000/+10000, >=9: +10000/+20000); INACTIVE slots past
// RemoveTime (unsigned compare) go EMPTY. bUpdatedThisFrame is
// cleared for every slot, whatever its status (TERAMATI).
void CSkidmarks::Update() {
    uint32 time = CTimer::m_snTimeInMilliseconds;
    for (int32 i = 0; i < 32; i++) {
        CActiveSkidmark& skid = aSkidmarks[i];
        if (skid.Status == CActiveSkidmark::INACTIVE) {
            if (time > skid.RemoveTime)
                skid.Status = CActiveSkidmark::EMPTY;
        } else if (skid.Status == CActiveSkidmark::ACTIVE &&
                   !skid.bUpdatedThisFrame) {
            skid.Status = CActiveSkidmark::INACTIVE;
            if (skid.NumPoints < 4) {
                skid.FadeOutTime = time + 2500;
                skid.RemoveTime = time + 5000;
            } else if (skid.NumPoints < 9) {
                skid.FadeOutTime = time + 5000;
                skid.RemoveTime = time + 10000;
            } else {
                skid.FadeOutTime = time + 10000;
                skid.RemoveTime = time + 20000;
            }
        }
        skid.bUpdatedThisFrame = false;
    }
}

// 0x6E2FB4. Render states (8,0)(12,1)(10,5)(11,6)(14,1) then
// (1, gpSkidTex->raster) — gpSkidTex dereferenced unchecked —
// and (12,0)(8,1)(6,1) on exit; state 6 is only restored, never
// set on entry (quirk). Per drawn slot: colour scaled by
// 0.4 + 0.6*(1 - m_fDNBalanceParam) truncated per channel,
// alpha 255 while ACTIVE or before FadeOutTime, else
// (RemoveTime-time)*255/(RemoveTime-FadeOutTime) in unsigned
// arithmetic truncated to int16. Vertices for points
// 0..NumPoints inclusive, z+0.1, u 0/1 across, v = i*5.01
// along; per-point alpha factor 0 at both ends (last point only
// when INACTIVE) else 0x80, alpha = factor*alpha>>8.
void CSkidmarks::Render() {
    ext_renderStateSet(8, nullptr);
    ext_renderStateSet(12, reinterpret_cast<void*>(1));
    ext_renderStateSet(10, reinterpret_cast<void*>(5));
    ext_renderStateSet(11, reinterpret_cast<void*>(6));
    ext_renderStateSet(14, reinterpret_cast<void*>(1));
    ext_renderStateSet(1, gpSkidTex->raster);

    float colourScale =
        0.4f + 0.6f * (1.0f -
                       CCustomBuildingDNPipeline::m_fDNBalanceParam);

    for (int32 i = 0; i < 32; i++) {
        CActiveSkidmark& skid = aSkidmarks[i];
        if (skid.Status == CActiveSkidmark::EMPTY ||
            skid.NumPoints < 1)
            continue;

        // Type >= 4 keeps the black ctor colour (quirk); the
        // copied alpha byte is never used.
        CRGBA colour(0, 0, 0, 255);
        if (static_cast<uint32>(skid.Type) < 4)
            colour = *kSkidColours[skid.Type];
        uint32 red = static_cast<uint8>(
            static_cast<int32>(colourScale * colour.r));
        uint32 green = static_cast<uint8>(
            static_cast<int32>(colourScale * colour.g));
        uint32 blue = static_cast<uint8>(
            static_cast<int32>(colourScale * colour.b));

        uint32 time = CTimer::m_snTimeInMilliseconds;
        int16 alpha;
        if (skid.Status == CActiveSkidmark::ACTIVE ||
            time < skid.FadeOutTime) {
            alpha = 0xFF;
        } else {
            // arm64 udiv by zero yields 0; mirror that instead
            // of C++ UB for the degenerate FadeOut==Remove state.
            uint32 span = skid.RemoveTime - skid.FadeOutTime;
            uint32 faded = span ? (skid.RemoveTime - time) * 255 / span
                                : 0;
            alpha = static_cast<int16>(faded);
        }

        for (int32 point = 0; point <= skid.NumPoints; point++) {
            int32 factor = 0x80;
            if (point == 0 ||
                (point == skid.NumPoints &&
                 skid.Status == CActiveSkidmark::INACTIVE))
                factor = 0;
            uint32 vertAlpha =
                (static_cast<uint32>(factor * alpha) >> 8) & 0xFF;
            uint32 vertColour = red | (green << 8) | (blue << 16) |
                                (vertAlpha << 24);
            float v = static_cast<float>(point) * 5.01f;
            SkidmarkVertex& v0 = TempVertexBuffer[point * 2];
            SkidmarkVertex& v1 = TempVertexBuffer[point * 2 + 1];
            v0.pos = CVector(skid.aPoints[point].x + skid.SidesX[point],
                             skid.aPoints[point].y + skid.SidesY[point],
                             skid.aPoints[point].z + 0.1f);
            v0.colour = vertColour;
            v0.u = 0.0f;
            v0.v = v;
            v1.pos = CVector(skid.aPoints[point].x - skid.SidesX[point],
                             skid.aPoints[point].y - skid.SidesY[point],
                             skid.aPoints[point].z + 0.1f);
            v1.colour = vertColour;
            v1.u = 1.0f;
            v1.v = v;
        }

        ext_littleTest();
        if (ext_im3dTransform(TempVertexBuffer,
                              static_cast<uint32>(skid.NumPoints * 2 + 2),
                              nullptr, 1)) {
            ext_im3dRenderIndexedPrimitive(3, SkidmarkIndexList,
                                          skid.NumPoints * 6);
            ext_im3dEnd();
        }
    }

    ext_renderStateSet(12, nullptr);
    ext_renderStateSet(8, reinterpret_cast<void*>(1));
    ext_renderStateSet(6, reinterpret_cast<void*>(1));
}

// 0x6E3324. Tail-calls the type overload: BLOODY when *pBloody,
// else the first bool's raw byte as the type (quirk).
void CSkidmarks::RegisterOne(uint32 id, const CVector& pos, float dirX,
                             float dirY, bool* pTypeFlag, bool* pBloody,
                             float width) {
    eSkidmarkType type =
        byteOf(pBloody)
            ? SKIDMARKTYPE_BLOODY
            : static_cast<eSkidmarkType>(byteOf(pTypeFlag));
    RegisterOne(id, pos, dirX, dirY, type, pBloody, width);
}

// 0x6E333C. Existing ACTIVE slot with this ID wins; else the
// first EMPTY slot; else steal the oldest (smallest
// LastPointStoredTime, unsigned) slot that was not updated this
// frame and whose bounding sphere (midpoint of first/last point,
// radius half their distance) is not visible; else give up and
// clear *pBloody. New slots start at NumPoints 0 with
// LastPointStoredTime = time-1000 (so the next point always
// appends) and Type forced to BLOODY when *pBloody, whatever
// type was passed (quirk). Fade/Remove times are not reset on
// creation.
void CSkidmarks::RegisterOne(uint32 id, const CVector& pos, float dirX,
                             float dirY, eSkidmarkType type,
                             bool* pBloody, float width) {
    CActiveSkidmark* skid = nullptr;
    for (int32 i = 0; i < 32; i++) {
        if (aSkidmarks[i].Status == CActiveSkidmark::ACTIVE &&
            aSkidmarks[i].ID == id) {
            skid = &aSkidmarks[i];
            break;
        }
    }

    if (!skid) {
        int32 slot = -1;
        for (int32 i = 0; i < 32; i++) {
            if (aSkidmarks[i].Status == CActiveSkidmark::EMPTY) {
                slot = i;
                break;
            }
        }
        if (slot < 0) {
            uint32 oldest = 0xFFFFFFFFu;
            for (int32 i = 0; i < 32; i++) {
                CActiveSkidmark& cand = aSkidmarks[i];
                if (cand.bUpdatedThisFrame ||
                    cand.LastPointStoredTime >= oldest)
                    continue;
                CVector centre(
                    (cand.aPoints[0].x +
                     cand.aPoints[cand.NumPoints].x) *
                        0.5f,
                    (cand.aPoints[0].y +
                     cand.aPoints[cand.NumPoints].y) *
                        0.5f,
                    (cand.aPoints[0].z +
                     cand.aPoints[cand.NumPoints].z) *
                        0.5f);
                float dx = cand.aPoints[0].x - centre.x;
                float dy = cand.aPoints[0].y - centre.y;
                float dz = cand.aPoints[0].z - centre.z;
                float radius = std::sqrt(dx * dx + dy * dy + dz * dz);
                if (ext_isSphereVisible(ext_theCamera, centre, radius))
                    continue;
                oldest = cand.LastPointStoredTime;
                slot = i;
            }
        }
        if (slot < 0) {
            *pBloody = false;
            return;
        }
        uint32 time = CTimer::m_snTimeInMilliseconds;
        skid = &aSkidmarks[slot];
        skid->Status = CActiveSkidmark::ACTIVE;
        skid->ID = id;
        skid->aPoints[0] = pos;
        skid->SidesX[0] = 0.0f;
        skid->SidesY[0] = 0.0f;
        skid->bUpdatedThisFrame = true;
        skid->NumPoints = 0;
        skid->LastPointStoredTime = time - 1000;
        skid->Type = byteOf(pBloody) ? SKIDMARKTYPE_BLOODY : type;
        return;
    }

    uint32 time = CTimer::m_snTimeInMilliseconds;
    // Bloody-ness must match the slot's type; a mismatch (raw
    // byte compare, quirk) deactivates it with the long
    // fade/remove, without setting bUpdatedThisFrame.
    if ((skid->Type == SKIDMARKTYPE_BLOODY ? 1 : 0) !=
        byteOf(pBloody)) {
        skid->Status = CActiveSkidmark::INACTIVE;
        skid->FadeOutTime = time + 10000;
        skid->RemoveTime = time + 20000;
        return;
    }

    skid->bUpdatedThisFrame = true;
    if (time - skid->LastPointStoredTime < 101) {
        // Too soon: only move the current last point; the
        // timestamp stays, so the window is from the last
        // appended point (quirk).
        skid->aPoints[skid->NumPoints] = pos;
        return;
    }
    skid->LastPointStoredTime = time;
    if (skid->NumPoints > 14) {
        skid->Status = CActiveSkidmark::INACTIVE;
        skid->FadeOutTime = time + 10000;
        skid->RemoveTime = time + 20000;
        *pBloody = false;
        return;
    }

    skid->NumPoints++;
    int32 point = skid->NumPoints;
    skid->aPoints[point] = pos;

    // Side direction: perpendicular of the last segment,
    // (dy, -dx) normalised. A zero-length segment sets dy=1
    // but leaves -dx unnormalised (quirk); same pattern for a
    // zero direction argument (dirX=1, dirY untouched).
    float sideX = skid->aPoints[point].y - skid->aPoints[point - 1].y;
    float sideY = skid->aPoints[point - 1].x - skid->aPoints[point].x;
    float segLen = std::sqrt(sideY * sideY + sideX * sideX);
    if (segLen > 0.0f) {
        sideX /= segLen;
        sideY /= segLen;
    } else {
        sideX = 1.0f;
    }
    float dirLen = std::sqrt(dirX * dirX + dirY * dirY);
    if (dirLen > 0.0f) {
        dirX /= dirLen;
        dirY /= dirLen;
    } else {
        dirX = 1.0f;
    }
    float scale = std::fabs(sideX * dirX + sideY * dirY) + 1.0f;
    skid->SidesX[point] = sideX * scale * width * 0.5f;
    skid->SidesY[point] = sideY * scale * width * 0.5f;

    if (point == 1) {
        skid->SidesX[0] = skid->SidesX[1];
        skid->SidesY[0] = skid->SidesY[1];
    } else if (point >= 9) {
        // Long enough: the wheel stops being bloody.
        *pBloody = false;
    }
}
