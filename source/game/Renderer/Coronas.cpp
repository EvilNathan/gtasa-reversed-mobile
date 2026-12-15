// CCoronas — reimplemented from the arm64 disassembly of the
// locked target (0x6C5BE0..0x6C7844). Reversed, NOT verified.
// All offsets/constants TERAMATI unless marked otherwise.

#include "Coronas.h"

#include <cmath>
#include <cstdlib>

// ---- statics (addresses in Coronas.h) ------------------------------
float CCoronas::LightsMult = 1.0f;
float CCoronas::ScreenMult = 1.0f;
float CCoronas::SunScreenX;
float CCoronas::SunScreenY;
bool CCoronas::SunBlockedByClouds;
int32 CCoronas::bChangeBrightnessImmediately;
uint32 CCoronas::MoonSize = 3;
int32 CCoronas::NumCoronas;
CRegisteredCorona CCoronas::aCoronas[64];
RwTexture* gpCoronaTexture[10];

CFlareDefinition SunFlareDef[27] = {
    {4.0f, 8.0f, 36, 30, 24, 200, 4, 0},
    {3.0f, 11.2f, 24, 18, 15, 200, 4, 0},
    {2.0f, 8.0f, 24, 12, 12, 200, 4, 0},
    {1.5f, 9.6f, 54, 54, 48, 200, 4, 0},
    {1.25f, 8.0f, 24, 24, 18, 200, 4, 0},
    {0.8f, 22.4f, 36, 30, 24, 200, 4, 0},
    {0.6f, 6.4f, 24, 15, 12, 200, 4, 0},
    {0.25f, 16.0f, 36, 30, 30, 200, 4, 0},
    {0.1f, 9.6f, 18, 18, 18, 200, 4, 0},
    {0.05f, 22.4f, 36, 30, 24, 200, 4, 0},
    {-0.03f, 4.8f, 18, 18, 18, 200, 4, 0},
    {-0.1f, 9.6f, 42, 42, 42, 200, 4, 0},
    {-0.3f, 8.0f, 18, 6, 6, 200, 4, 0},
    {-0.4f, 96.0f, 18, 12, 9, 200, 4, 0},
    {-0.55f, 6.4f, 18, 18, 12, 200, 4, 0},
    {-0.75f, 22.4f, 42, 24, 18, 200, 4, 0},
    {-0.9f, 8.32f, 21, 12, 18, 200, 4, 0},
    {-1.0f, 17.6f, 42, 13, 18, 200, 4, 0},
    {-1.2f, 5.6f, 21, 12, 12, 200, 4, 0},
    {-1.35f, 14.4f, 42, 42, 24, 200, 4, 0},
    {-1.7f, 86.88f, 21, 15, 15, 200, 4, 0},
    {-2.0f, 8.0f, 48, 30, 30, 200, 4, 0},
    {-2.5f, 7.2f, 21, 15, 12, 200, 4, 0},
    {-3.0f, 22.4f, 42, 30, 24, 200, 4, 0},
    {-6.0f, 38.4f, 42, 42, 30, 200, 4, 0},
    {-9.0f, 22.4f, 42, 30, 36, 200, 4, 0},
    {0.0f, 0.0f, 255, 255, 255, 255, 0, 0},
};
CFlareDefinition HeadLightsFlareDef[27] = {
    {4.0f, 5.0f, 60, 60, 60, 200, 4, 0},
    {3.0f, 7.0f, 40, 40, 40, 200, 4, 0},
    {2.0f, 5.0f, 40, 40, 40, 200, 4, 0},
    {1.5f, 6.0f, 90, 90, 90, 200, 4, 0},
    {1.25f, 5.0f, 40, 40, 40, 200, 4, 0},
    {0.8f, 14.0f, 60, 60, 60, 200, 4, 0},
    {0.6f, 4.0f, 40, 40, 40, 200, 4, 0},
    {0.25f, 10.0f, 60, 60, 60, 200, 4, 0},
    {0.1f, 6.0f, 30, 30, 30, 200, 4, 0},
    {0.05f, 14.0f, 50, 50, 50, 200, 4, 0},
    {-0.03f, 3.0f, 30, 30, 30, 200, 4, 0},
    {-0.1f, 6.0f, 60, 60, 60, 200, 4, 0},
    {-0.3f, 5.0f, 30, 30, 30, 200, 4, 0},
    {-0.4f, 60.0f, 30, 30, 30, 200, 4, 0},
    {-0.55f, 4.0f, 40, 40, 40, 200, 4, 0},
    {-0.75f, 14.0f, 50, 50, 50, 200, 4, 0},
    {-0.9f, 5.2f, 35, 35, 35, 200, 4, 0},
    {-1.0f, 11.0f, 55, 55, 55, 200, 4, 0},
    {-1.2f, 3.5f, 35, 35, 35, 200, 4, 0},
    {-1.35f, 9.0f, 50, 50, 50, 200, 4, 0},
    {-1.7f, 54.3f, 35, 35, 35, 200, 4, 0},
    {-2.0f, 5.0f, 50, 50, 50, 200, 4, 0},
    {-2.5f, 4.5f, 35, 35, 35, 200, 4, 0},
    {-3.0f, 14.0f, 50, 50, 50, 200, 4, 0},
    {-6.0f, 24.0f, 70, 70, 70, 200, 4, 0},
    {-9.0f, 14.0f, 70, 50, 70, 200, 4, 0},
    {0.0f, 0.0f, 255, 255, 255, 255, 0, 0},
};

// File-scope statics in the original TU.
static const char aCoronaSpriteNames[10][26] = { // 0x88E434
    "coronastar", "coronastar", "coronamoon", "coronareflect",
    "coronaheadlightline", "", "", "", "", "coronaringb",
};
static const char aCoronaSpriteNamesm[10][26] = { // 0x88E538
    "", "", "", "coronareflectm", "", "", "", "", "", "",
};
static int32 LastCamLook; // 0xCC7E80, CCoronas::Update local

// ---- externals (asm-label = original mangled name) -----------------
extern char TheCamera[] asm("TheCamera"); // 0xBBA8D0
extern char Scene[] asm("Scene");         // 0xC9B370

extern float ext_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 ext_frameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float ext_wetRoads asm("_ZN8CWeather8WetRoadsE");
extern float ext_cloudCoverage asm("_ZN8CWeather13CloudCoverageE");
extern float ext_foggyness asm("_ZN8CWeather9FoggynessE");
extern float ext_wind asm("_ZN8CWeather4WindE");
extern float ext_headLightsSpectrum
    asm("_ZN8CWeather18HeadLightsSpectrumE");
extern char ext_colours[] asm("_ZN10CTimeCycle16m_CurrentColoursE");
extern int32 ext_storedValue
    asm("_ZN10CTimeCycle20m_CurrentStoredValueE");
extern CVector ext_vectorToSun[] asm("_ZN10CTimeCycle13m_VectorToSunE");
extern int32 ext_currArea asm("_ZN5CGame8currAreaE");
extern float ext_farClipZ asm("_ZN5CDraw12ms_fFarClipZE");

extern int32 TempBufferIndicesStored asm("TempBufferIndicesStored");
extern int32 TempBufferVerticesStored asm("TempBufferVerticesStored");
extern uint16 TempBufferRenderIndexList[]
    asm("TempBufferRenderIndexList");
// TempVertexBuffer: 0x24-byte vertices (pos, normal, colour, u, v);
// the normal words are never written by this TU (TERAMATI).
struct TempVertex {
    float x, y, z;      // 0x00
    uint32 pad0C[3];    // 0x0C (normal)
    uint32 colour;      // 0x18
    float u;            // 0x1C
    float v;            // 0x20
};
VALIDATE_SIZE(TempVertex, 0x24);
extern TempVertex TempVertexBuffer[] asm("TempVertexBuffer");

int32 ext_getLookDirection(const void*)
    asm("_ZN7CCamera16GetLookDirectionEv");
void ext_allocateMatrix(void*) asm("_ZN10CPlaceable14AllocateMatrixEv");
void ext_updateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
CVector ext_matrixMulVec(const void*, const CVector&)
    asm("_ZmlRK7CMatrixRK7CVector");
void ext_registerReference(void*, CEntity**)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
bool ext_processLineOfSight(const CVector&, const CVector&, void*,
                            CEntity*&, bool, bool, bool, bool, bool,
                            bool, bool, bool)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPointRP7"
        "CEntitybbbbbbbb");
bool ext_processVerticalLine(const CVector&, float, void*, CEntity*&,
                             bool, bool, bool, bool, bool, bool,
                             void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7"
        "CEntitybbbbbbP15CStoredCollPoly");
bool ext_canSeeOutside() asm("_ZN5CGame25CanSeeOutSideFromCurrAreaEv");
void ext_pushTxd() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void ext_popTxd() asm("_ZN9CTxdStore13PopCurrentTxdEv");
int32 ext_findTxdSlot(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
void ext_setCurrentTxd(int32, const char*)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
RwTexture* ext_textureRead(const char*, const char*)
    asm("_Z13RwTextureReadPKcS0_");
void ext_textureDestroy(RwTexture*) asm("_Z16RwTextureDestroyP9RwTexture");
void ext_renderStateSet(int32, void*)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void* ext_im3dTransform(TempVertex*, uint32, void*, uint32)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void ext_im3dRenderIndexedPrimitive(int32, uint16*, int32)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void ext_im3dEnd() asm("_Z9RwIm3DEndv");
float ext_im2dGetNearScreenZ() asm("_Z20RwIm2DGetNearScreenZv");
void ext_littleTest() asm("_Z10LittleTestv");

// ---- helpers ---------------------------------------------------------
template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
static const T& fieldAt(const void* base, int32 offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) +
                                       offset);
}

// Camera world position: matrix translation (TheCamera+0x18 ->
// +0x30) when a matrix exists, else the simple transform at
// TheCamera+0x08 (TERAMATI in every function here).
static const CVector& CamPos() {
    const void* matrix = fieldAt<const void*>(TheCamera, 0x18);
    if (!matrix)
        return fieldAt<const CVector>(TheCamera, 0x08);
    return fieldAt<const CVector>(matrix, 0x30);
}

// Entity matrix, allocating from the simple transform at +0x08
// when +0x18 is null (TERAMATI).
static const void* EntityMatrix(CEntity* entity) {
    void* matrix = fieldAt<void*>(entity, 0x18);
    if (!matrix) {
        ext_allocateMatrix(entity);
        ext_updateMatrix(static_cast<char*>(static_cast<void*>(entity)) +
                             0x08,
                         fieldAt<void*>(entity, 0x18));
        matrix = fieldAt<void*>(entity, 0x18);
    }
    return matrix;
}

// World position of a corona. With trainMatrix, an entity whose
// type field (+0x5A & 7) is 2 and whose +0x738 word is 9 uses
// the embedded matrix at +0x7B0 instead (Render only; field
// names INFERENSI, offsets TERAMATI).
static CVector CoronaWorldPos(const CRegisteredCorona& corona,
                              bool trainMatrix) {
    CEntity* entity = corona.pEntityAttachedTo;
    if (!entity)
        return corona.Coordinates;
    const void* matrix;
    if (trainMatrix &&
        (fieldAt<uint8>(entity, 0x5A) & 7) == 2 &&
        fieldAt<int32>(entity, 0x738) == 9)
        matrix = static_cast<const char*>(static_cast<const void*>(entity)) +
                 0x7B0;
    else
        matrix = EntityMatrix(entity);
    return ext_matrixMulVec(matrix, corona.Coordinates);
}

static void RenderState(int32 state, uintptr_t value) {
    ext_renderStateSet(state, reinterpret_cast<void*>(value));
}

// ---- CCoronas --------------------------------------------------------
void CCoronas::Update() {
    ScreenMult = std::fmin(ScreenMult + ext_timeStep * 0.03f, 1.0f);
    // Active cam (TheCamera+0x5F, stride 0x228); the three flag
    // bytes' names are BELUM TERBUKTI.
    const char* cam = TheCamera + fieldAt<uint8>(TheCamera, 0x5F) * 0x228;
    int32 flags = fieldAt<uint8>(cam, 0x180);
    if (fieldAt<uint8>(cam, 0x181))
        flags |= 2;
    if (fieldAt<uint8>(cam, 0x17F))
        flags |= 4;
    if (ext_getLookDirection(TheCamera) != 0)
        flags |= 8;
    if (flags == LastCamLook) {
        int32 next = bChangeBrightnessImmediately - 1;
        bChangeBrightnessImmediately = next < 0 ? 0 : next;
    } else {
        bChangeBrightnessImmediately = 3;
    }
    LastCamLook = flags;
    for (int32 i = 0; i < 64; i++) {
        if (aCoronas[i].Identifier)
            aCoronas[i].Update();
    }
}

void CCoronas::Render() {
    // Scene camera frame buffer size (Scene+0x08 -> +0x80 raster,
    // width/height at +0x18/+0x1C; INFERENSI names).
    const void* rwCamera = fieldAt<const void*>(Scene, 0x08);
    const void* raster = fieldAt<const void*>(rwCamera, 0x80);
    const int32 width = fieldAt<int32>(raster, 0x18);
    const int32 height = fieldAt<int32>(raster, 0x1C);
    const float halfWidth = static_cast<float>(width / 2);
    const float halfHeight = static_cast<float>(height / 2);

    RenderState(8, 0);
    RenderState(12, 1);
    RenderState(10, 2);
    RenderState(11, 2);
    RenderState(6, 1);

    bool zWrite = true; // render-state 6 tracker (TERAMATI)
    for (int32 i = 0; i < 64; i++) {
        CRegisteredCorona& corona = aCoronas[i];
        if (!corona.Identifier)
            continue;
        if (!corona.FadedIntensity && !corona.Intensity)
            continue;
        CVector worldPos = CoronaWorldPos(corona, true);
        RwV3d screen;
        float w, h;
        const RwV3d worldRw{worldPos.x, worldPos.y, worldPos.z};
        if (!CSprite::CalcScreenCoors(worldRw, &screen, &w, &h, true,
                                      true)) {
            corona.OffScreen = 1;
            continue;
        }
        corona.OffScreen = 0;
        if (screen.x < 0.0f || screen.y > static_cast<float>(height) ||
            screen.x > static_cast<float>(width) || screen.y < 0.0f) {
            corona.OffScreen = 1;
            if (!corona.FadedIntensity)
                continue;
        } else if (!corona.FadedIntensity) {
            continue;
        }
        const float dist = screen.z;
        if (dist >= corona.Range)
            continue;
        float fade = 1.0f;
        if (dist >= corona.Range * 0.5f)
            fade = 1.0f - (dist - corona.Range * 0.5f) /
                              (corona.Range * 0.5f);
        const int32 intensity =
            static_cast<int32>(fade * corona.FadedIntensity);

        if (corona.LOSCheck) {
            if (zWrite) {
                RenderState(6, 0);
                zWrite = false;
            }
        } else if (!zWrite) {
            RenderState(6, 1);
            zWrite = true;
        }

        if (corona.pTex) {
            if (corona.Identifier == 1) {
                // Sun corona pinned to the near plane (field at
                // RwCamera+0xAC, name INFERENSI).
                screen.z = fieldAt<float>(rwCamera, 0xAC) * 0.95f;
            }
            RenderState(6, 1);
            ext_renderStateSet(1, corona.pTex->raster);
            CVector dir = worldPos;
            dir.x -= CamPos().x;
            dir.y -= CamPos().y;
            dir.z -= CamPos().z;
            dir.Normalise();
            CVector pulled = worldPos;
            pulled.x -= corona.PullTowardsCam * dir.x;
            pulled.y -= corona.PullTowardsCam * dir.y;
            pulled.z -= corona.PullTowardsCam * dir.z;
            RwV3d pulledScreen;
            float pw, ph;
            const RwV3d pulledRw{pulled.x, pulled.y, pulled.z};
            if (CSprite::CalcScreenCoors(pulledRw, &pulledScreen, &pw,
                                         &ph, true, true)) {
                const float fog = 1.0f + ext_foggyness *
                                             std::fmin(dist, 40.0f) /
                                             40.0f;
                CSprite::RenderOneXLUSprite_Rotate_Aspect(
                    pulledScreen.x, pulledScreen.y, pulledScreen.z,
                    corona.Size * pw, fog * (corona.Size * ph),
                    static_cast<uint8>(static_cast<int32>(corona.Red / fog)),
                    static_cast<uint8>(
                        static_cast<int32>(corona.Green / fog)),
                    static_cast<uint8>(
                        static_cast<int32>(corona.Blue / fog)),
                    static_cast<int16>(intensity), 20.0f / dist, 0.0f,
                    255);
            }
        }

        if (!corona.FlareType)
            continue;
        // Quirk: other FlareType values leave def null and the
        // original dereferences it below (TERAMATI).
        const CFlareDefinition* def = nullptr;
        if (corona.FlareType == 1)
            def = SunFlareDef;
        else if (corona.FlareType == 2)
            def = HeadLightsFlareDef;
        RenderState(6, 0);
        const int32 randVal = std::rand();
        ext_renderStateSet(1, gpCoronaTexture[0]->raster);
        if (def->Sprite) {
            const float flareScale =
                ((static_cast<float>(randVal) * 4.6566129e-10f) * 0.7f +
                 0.3f) *
                corona.FadedIntensity * (1.0f / 65536.0f);
            for (; def->Sprite; def++) {
                RwRGBA colour;
                colour.r = static_cast<uint8>(static_cast<int32>(
                    flareScale * (def->RedMult * corona.Red)));
                colour.g = static_cast<uint8>(static_cast<int32>(
                    flareScale * (def->GreenMult * corona.Green)));
                colour.b = static_cast<uint8>(static_cast<int32>(
                    flareScale * (def->BlueMult * corona.Blue)));
                colour.a = 255;
                char colPoint[0x30];
                CEntity* hitEntity;
                const CVector& camPos = CamPos();
                if (!ext_processLineOfSight(
                        worldPos, camPos, colPoint, hitEntity, false,
                        true, true, false, false, false, false, true)) {
                    CSprite::RenderBufferedOneXLUSprite2D(
                        halfWidth +
                            def->Position * (screen.x - halfWidth),
                        halfHeight +
                            def->Position * (screen.y - halfHeight),
                        def->Size * 4.0f, def->Size * 4.0f, colour, 255,
                        255);
                }
            }
        }
        RenderState(6, 1);

        // Headlight flare pass; the Sprite re-check runs even
        // for sun flares (TERAMATI).
        if (!HeadLightsFlareDef[0].Sprite)
            continue;
        if (corona.FlareType != 2)
            continue;
        if (ext_headLightsSpectrum == 0.0f)
            continue;
        if (ext_currArea != 0)
            continue;
        for (const CFlareDefinition* hdef = HeadLightsFlareDef;
             hdef->Sprite; hdef++) {
            const int16 hIntensity = static_cast<int16>(
                (hdef->IntensityMult * intensity) >> 8);
            RwRGBA colour;
            colour.r = static_cast<uint8>(static_cast<int32>(
                ext_headLightsSpectrum * (hdef->RedMult * corona.Red) *
                (1.0f / 256.0f)));
            colour.g = 0;
            colour.b = 0;
            colour.a = 255;
            CSprite::RenderBufferedOneXLUSprite2D(
                halfWidth +
                    (hdef->Position + 0.05f) * (screen.x - halfWidth),
                halfHeight +
                    (hdef->Position + 0.05f) * (screen.y - halfHeight),
                hdef->Size, hdef->Size, colour, hIntensity, 255);
            colour.r = 0;
            colour.g = 0;
            colour.b = static_cast<uint8>(static_cast<int32>(
                ext_headLightsSpectrum * (hdef->BlueMult * corona.Blue) *
                (1.0f / 256.0f)));
            colour.a = 255;
            CSprite::RenderBufferedOneXLUSprite2D(
                halfWidth +
                    (hdef->Position - 0.05f) * (screen.x - halfWidth),
                halfHeight +
                    (hdef->Position - 0.05f) * (screen.y - halfHeight),
                hdef->Size, hdef->Size, colour, hIntensity, 255);
        }
    }
    CSprite::FlushSpriteBuffer();
}

void CCoronas::RenderReflections() {
    if (ext_wetRoads <= 0.0f) {
        for (int32 i = 0; i < 64; i++)
            aCoronas[i].bHasValidHeightAboveGround = 0;
        return;
    }
    CSprite::InitSpriteBuffer();
    RenderState(14, 0);
    RenderState(8, 0);
    RenderState(6, 0);
    RenderState(12, 1);
    RenderState(10, 2);
    RenderState(11, 2);
    ext_renderStateSet(1, gpCoronaTexture[3]->raster);

    const void* rwCamera = fieldAt<const void*>(Scene, 0x08);
    for (int32 i = 0; i < 64; i++) {
        CRegisteredCorona& corona = aCoronas[i];
        if (!corona.Identifier)
            continue;
        if (!corona.FadedIntensity && !corona.Intensity)
            continue;
        if (!corona.ReflectionType)
            continue;
        // No train-matrix special case here (quirk, TERAMATI).
        CVector worldPos = CoronaWorldPos(corona, false);

        if (!corona.bHasValidHeightAboveGround) {
            char colPoint[0x30];
            CEntity* hitEntity;
            if (ext_processVerticalLine(worldPos, -1000.0f, colPoint,
                                        hitEntity, true, false, false,
                                        false, true, false, nullptr)) {
                corona.HeightAboveGround =
                    worldPos.z - fieldAt<float>(colPoint, 0x08);
                corona.bHasValidHeightAboveGround = 1;
            }
        } else if (((i + static_cast<int32>(ext_frameCounter)) & 0xF) ==
                   0) {
            char colPoint[0x30];
            CEntity* hitEntity;
            if (ext_processVerticalLine(worldPos, -1000.0f, colPoint,
                                        hitEntity, true, false, false,
                                        false, true, false, nullptr)) {
                corona.HeightAboveGround =
                    worldPos.z - fieldAt<float>(colPoint, 0x08);
            }
        }
        if (!corona.bHasValidHeightAboveGround)
            continue;
        if (corona.HeightAboveGround >= 20.0f)
            continue;
        if (CamPos().z < worldPos.z - corona.HeightAboveGround)
            continue;

        CVector reflected = worldPos;
        reflected.z -= 2.0f * corona.HeightAboveGround;
        RwV3d screen;
        float w, h;
        const RwV3d reflectedRw{reflected.x, reflected.y, reflected.z};
        if (!CSprite::CalcScreenCoors(reflectedRw, &screen, &w, &h,
                                      true, true))
            continue;
        const float range = std::fmin(corona.Range * 0.75f, 55.0f);
        if (screen.z >= range)
            continue;
        float fade = 1.0f;
        if (screen.z >= range * 0.5f) {
            fade = 1.0f - (screen.z - range * 0.5f) / (range * 0.5f);
            fade = std::fmax(std::fmin(fade, 1.0f), 0.0f);
        }
        const int32 intensity = static_cast<int32>(
            fade * ext_wetRoads * 230.0f *
            (20.0f - corona.HeightAboveGround) / 20.0f);
        CSprite::RenderBufferedOneXLUSprite(
            screen.x, screen.y, ext_im2dGetNearScreenZ(),
            corona.Size * w * 0.75f, 2.0f * corona.Size * h,
            static_cast<uint8>((corona.Red * intensity) >> 8),
            static_cast<uint8>((corona.Green * intensity) >> 8),
            static_cast<uint8>((corona.Blue * intensity) >> 8), 128,
            1.0f / fieldAt<float>(rwCamera, 0xA8), 255);
    }
    CSprite::FlushSpriteBuffer();
    RenderState(10, 5);
    RenderState(11, 6);
    RenderState(12, 0);
    RenderState(8, 1);
    RenderState(6, 1);
}

void CCoronas::RenderOutGeometryBufferForReflections() {
    if (!TempBufferIndicesStored)
        return;
    ext_littleTest();
    if (ext_im3dTransform(TempVertexBuffer,
                          static_cast<uint32>(TempBufferVerticesStored),
                          nullptr, 1)) {
        ext_im3dRenderIndexedPrimitive(3, TempBufferRenderIndexList,
                                       TempBufferIndicesStored);
        ext_im3dEnd();
    }
    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;
}

// FadeVectorLocation (0x6C68F0) inlined five times in
// RenderSunReflection: 0 within range of (x, y), 1 at
// range + 100, linear between (TERAMATI).
static float FadeAtLocation(float camX, float camY, float x, float y,
                            float range) {
    const float dx = camX - x;
    const float dy = camY - y;
    const float dist = std::sqrt(dx * dx + dy * dy);
    if (dist >= range + 100.0f)
        return 1.0f;
    if (dist <= range)
        return 0.0f;
    return (dist - range) / 100.0f;
}

void CCoronas::RenderSunReflection() {
    const CVector& sunVec = ext_vectorToSun[ext_storedValue];
    if (sunVec.z <= -0.05f)
        return;
    float strength = (0.3f - std::fabs(sunVec.z - 0.25f)) * 3.333f;
    strength -= ext_cloudCoverage * strength;
    strength -= ext_foggyness * strength;
    strength -= ext_wind * strength;
    if (strength <= 0.0f)
        return;
    const float camX = CamPos().x;
    const float camY = CamPos().y;
    strength *= FadeAtLocation(camX, camY, 611.0f, 875.0f, 250.0f);
    strength *= FadeAtLocation(camX, camY, -929.0f, 2364.0f, 250.0f);
    strength *= FadeAtLocation(camX, camY, -1034.0f, 2640.0f, 250.0f);
    strength *= FadeAtLocation(camX, camY, 2372.0f, -1854.0f, 350.0f);
    strength *= FadeAtLocation(camX, camY, -1633.0f, 106.0f, 250.0f);
    const float scale = strength * 0.25f;

    // Colour sums from m_CurrentColours uint16 pairs (field
    // names INFERENSI); the averaging below is TERAMATI and
    // intentionally not simplified.
    const int32 red = static_cast<int32>(
        scale * (fieldAt<uint16>(ext_colours, 0x30) +
                 fieldAt<uint16>(ext_colours, 0x36)));
    const int32 green = static_cast<int32>(
        scale * (fieldAt<uint16>(ext_colours, 0x32) +
                 fieldAt<uint16>(ext_colours, 0x38)));
    const int32 blue = static_cast<int32>(
        scale * (fieldAt<uint16>(ext_colours, 0x34) +
                 fieldAt<uint16>(ext_colours, 0x3A)));
    const uint32 average =
        (static_cast<uint32>(red + green + blue)) / 3;
    const uint32 w19 = average + static_cast<uint32>(red);
    const uint32 w20 = average + static_cast<uint8>(w19 >> 1);
    const uint32 colour = ((w19 >> 1) & 0xFF) |
                          (((w20 >> 1) & 0xFF) << 8) |
                          (((w20 >> 1) & 0xFF) << 16) | 0xFF000000u;

    CVector sunDir = sunVec;
    sunDir.Normalise();
    const float centreX = camX + 40.0f * sunVec.x;
    const float centreY = camY + 40.0f * sunVec.y;
    const float z = 0.1f + 0.5f * std::fabs(sunVec.z - 0.25f);

    // Initial quad; first triangle is degenerate (2,1,2) in the
    // original index list (quirk, TERAMATI).
    TempBufferRenderIndexList[0] = 2;
    TempBufferRenderIndexList[1] = 1;
    TempBufferRenderIndexList[2] = 2;
    TempBufferRenderIndexList[3] = 2;
    TempBufferRenderIndexList[4] = 3;
    TempBufferRenderIndexList[5] = 1;
    TempBufferIndicesStored = 6;
    TempBufferVerticesStored = 4;
    const float perpX = 30.0f * sunDir.y;
    const float perpY = 30.0f * sunDir.x;
    const float quadX[4] = {centreX + perpX, centreX - perpX,
                            centreX + 60.0f * sunDir.x + perpX,
                            centreX + 60.0f * sunDir.x - perpX};
    const float quadY[4] = {centreY - perpY, centreY + perpY,
                            centreY + 60.0f * sunDir.y - perpY,
                            centreY + 60.0f * sunDir.y + perpY};
    const float quadU[4] = {0.0f, 1.0f, 0.0f, 1.0f};
    const float quadV[4] = {1.0f, 1.0f, 0.5f, 0.5f};
    for (int32 i = 0; i < 4; i++) {
        TempVertexBuffer[i].x = quadX[i];
        TempVertexBuffer[i].y = quadY[i];
        TempVertexBuffer[i].z = z;
        TempVertexBuffer[i].colour = colour;
        TempVertexBuffer[i].u = quadU[i];
        TempVertexBuffer[i].v = quadV[i];
    }

    // Strip segments. The distance counter steps by 72 (the
    // byte offset of two vertices reused as a distance) and the
    // time counter by 900 (quirks, TERAMATI).
    uint32 timeMs = ext_timeMs;
    for (int32 i = 0; i < 20; i++) {
        const float dist = static_cast<float>(60 + i * 72);
        const float width =
            std::sin(static_cast<float>(timeMs & 0x7FF) *
                     0.0030679617f) *
                10.0f +
            (dist + 30.0f);
        timeMs += 900;
        const float segX = centreX + sunDir.x * dist;
        const float segY = centreY + sunDir.y * dist;
        const int32 v = 4 + i * 2;
        TempVertexBuffer[v].x = segX + width * sunDir.y;
        TempVertexBuffer[v].y = segY - width * sunDir.x;
        TempVertexBuffer[v].z = z;
        TempVertexBuffer[v].colour = colour;
        TempVertexBuffer[v].u = 0.0f;
        TempVertexBuffer[v].v = 0.5f;
        TempVertexBuffer[v + 1].x = segX - width * sunDir.y;
        TempVertexBuffer[v + 1].y = segY + width * sunDir.x;
        TempVertexBuffer[v + 1].z = z;
        TempVertexBuffer[v + 1].colour = colour;
        TempVertexBuffer[v + 1].u = 1.0f;
        TempVertexBuffer[v + 1].v = 0.5f;
        uint16* idx = TempBufferRenderIndexList + 6 + i * 6;
        idx[0] = static_cast<uint16>(v);
        idx[1] = static_cast<uint16>(v - 1);
        idx[2] = static_cast<uint16>(v - 2);
        idx[3] = static_cast<uint16>(v);
        idx[4] = static_cast<uint16>(v + 1);
        idx[5] = static_cast<uint16>(v - 1);
    }
    TempBufferVerticesStored = 44;
    TempBufferIndicesStored = 126;

    RenderState(8, 0);
    RenderState(6, 1);
    RenderState(14, 0);
    RenderState(16, 1);
    RenderState(10, 2);
    RenderState(11, 2);
    RenderState(12, 1);
    ext_renderStateSet(1, gpCoronaTexture[4]->raster);
    if (ext_im3dTransform(TempVertexBuffer,
                          static_cast<uint32>(TempBufferVerticesStored),
                          nullptr, 1)) {
        ext_im3dRenderIndexedPrimitive(3, TempBufferRenderIndexList,
                                       TempBufferIndicesStored);
        ext_im3dEnd();
    }
    RenderState(8, 1);
    RenderState(6, 1);
    RenderState(10, 5);
    RenderState(11, 6);
    RenderState(14, 0);
    RenderState(12, 0);
    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;
}

void CCoronas::Init() {
    ext_pushTxd();
    ext_setCurrentTxd(ext_findTxdSlot("particle"), nullptr);
    for (int32 i = 0; i < 10; i++) {
        if (!gpCoronaTexture[i] && aCoronaSpriteNames[i][0]) {
            gpCoronaTexture[i] = ext_textureRead(aCoronaSpriteNames[i],
                                                 aCoronaSpriteNamesm[i]);
        }
    }
    ext_popTxd();
    for (int32 i = 0; i < 64; i++)
        aCoronas[i].Identifier = 0;
    NumCoronas = 0;
}

void CCoronas::Shutdown() {
    for (int32 i = 0; i < 10; i++) {
        if (gpCoronaTexture[i]) {
            ext_textureDestroy(gpCoronaTexture[i]);
            gpCoronaTexture[i] = nullptr;
        }
    }
}

void CCoronas::RegisterCorona(
    unsigned long long id, CEntity* entity, uint8 red, uint8 green,
    uint8 blue, uint8 intensity, const CVector& pos, float size,
    float range, uint8 type, uint8 flareType, uint8 reflectionType,
    uint8 losCheck, uint8 unused, float normalAngle, bool neonFade,
    float pullTowardsCam, bool fadedIntensityInit, float fadeSpeed,
    bool onlyFromBelow, bool whiteCore) {
    // No bounds check on type (TERAMATI).
    RegisterCorona(id, entity, red, green, blue, intensity, pos, size,
                   range, gpCoronaTexture[type], flareType,
                   reflectionType, losCheck, unused, normalAngle,
                   neonFade, pullTowardsCam, fadedIntensityInit,
                   fadeSpeed, onlyFromBelow, whiteCore);
}

void CCoronas::RegisterCorona(
    unsigned long long id, CEntity* entity, uint8 red, uint8 green,
    uint8 blue, uint8 intensity, const CVector& pos, float size,
    float range, RwTexture* texture, uint8 flareType,
    uint8 reflectionType, uint8 losCheck, uint8 /*unused*/,
    float normalAngle, bool neonFade, float pullTowardsCam,
    bool fadedIntensityInit, float fadeSpeed, bool onlyFromBelow,
    bool whiteCore) {
    CVector worldPos = pos;
    if (entity)
        worldPos = ext_matrixMulVec(EntityMatrix(entity), pos);
    const CVector& camPos = CamPos();
    const float dx = camPos.x - worldPos.x;
    const float dy = camPos.y - worldPos.y;
    const float distSq2D = dx * dx + dy * dy;
    if (distSq2D > range * range)
        return;
    if (neonFade) {
        const float dz = camPos.z - worldPos.z;
        const float dist = std::sqrt(distSq2D + dz * dz);
        if (dist < 35.0f)
            return;
        if (dist < 50.0f) {
            intensity = static_cast<uint8>(static_cast<int32>(
                ((dist - 35.0f) / 15.0f) * intensity));
        }
    }

    int32 slot = -1;
    for (int32 i = 0; i < 64; i++) {
        if (aCoronas[i].Identifier == id) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        if (!intensity)
            return;
        for (int32 i = 0; i < 64; i++) {
            if (!aCoronas[i].Identifier) {
                slot = i;
                break;
            }
        }
        if (slot < 0)
            return;
        CRegisteredCorona& corona = aCoronas[slot];
        corona.FadedIntensity = fadedIntensityInit ? 0xFF : 0;
        corona.JustCreated = 1;
        corona.Identifier = id;
        corona.OffScreen = 1;
        corona.bHasValidHeightAboveGround = 0;
        NumCoronas++;
    } else if (((aCoronas[slot].FadedIntensity | intensity) & 0xFF) ==
               0) {
        aCoronas[slot].Identifier = 0;
        NumCoronas--;
        return;
    }

    CRegisteredCorona& corona = aCoronas[slot];
    corona.Red = red;
    corona.Green = green;
    corona.Blue = blue;
    corona.Intensity = intensity;
    corona.Coordinates = pos; // local, untransformed (TERAMATI)
    corona.Size = size;
    corona.NormalAngle = normalAngle;
    corona.Range = range;
    corona.PullTowardsCam = pullTowardsCam;
    corona.pTex = texture;
    corona.FlareType = flareType;
    corona.ReflectionType = reflectionType;
    corona.LOSCheck = losCheck ? 1 : 0;
    corona.RegisteredThisFrame = 1;
    corona.FadeSpeed = fadeSpeed;
    corona.NeonFade = neonFade ? 1 : 0;
    corona.OnlyFromBelow = onlyFromBelow ? 1 : 0;
    corona.WhiteCore = whiteCore ? 1 : 0;
    if (entity) {
        corona.bIsAttachedToEntity = 1;
        corona.pEntityAttachedTo = entity;
        ext_registerReference(entity, &corona.pEntityAttachedTo);
    } else {
        corona.bIsAttachedToEntity = 0;
        corona.pEntityAttachedTo = nullptr;
    }
}

void CCoronas::UpdateCoronaCoors(unsigned int id, const CVector& pos,
                                 float range, float normalAngle) {
    const CVector& camPos = CamPos();
    const float dx = camPos.x - pos.x;
    const float dy = camPos.y - pos.y;
    if (dx * dx + dy * dy > range * range)
        return;
    for (int32 i = 0; i < 64; i++) {
        if (aCoronas[i].Identifier == id) {
            aCoronas[i].Coordinates = pos;
            aCoronas[i].NormalAngle = normalAngle;
            return;
        }
    }
}

void CCoronas::DoSunAndMoon() {
    const CVector& sunVec = ext_vectorToSun[ext_storedValue];
    const float dist = ext_farClipZ * 0.95f;
    CVector sunPos;
    sunPos.x = CamPos().x + sunVec.x * dist;
    sunPos.y = CamPos().y + sunVec.y * dist;
    sunPos.z = CamPos().z + sunVec.z * dist;
    if (!ext_canSeeOutside())
        return;
    if (sunVec.z > -0.1f) {
        RegisterCorona(1, nullptr, fieldAt<uint8>(ext_colours, 0x30),
                       fieldAt<uint8>(ext_colours, 0x32),
                       fieldAt<uint8>(ext_colours, 0x34), 255, sunPos,
                       fieldAt<float>(ext_colours, 0x3C) / 10.0f *
                           27.335f,
                       999999.875f, gpCoronaTexture[0], 0, 0, 0, 0, 0.0f,
                       false, 1.5f, false, 15.0f, false, false);
        if (sunVec.z > 0.0f && ext_currArea == 0) {
            RegisterCorona(2, nullptr, fieldAt<uint8>(ext_colours, 0x36),
                           fieldAt<uint8>(ext_colours, 0x38),
                           fieldAt<uint8>(ext_colours, 0x3A), 255,
                           sunPos,
                           fieldAt<float>(ext_colours, 0x3C) / 10.0f *
                               60.0f,
                           999999.875f, gpCoronaTexture[0], 1, 0, 1, 0,
                           0.0f, false, 1.5f, false, 15.0f, false,
                           false);
        }
    }
    RwV3d screen;
    float w, h;
    const RwV3d sunRw{sunPos.x, sunPos.y, sunPos.z};
    if (CSprite::CalcScreenCoors(sunRw, &screen, &w, &h, true, true)) {
        SunScreenX = screen.x;
        SunScreenY = screen.y;
    } else {
        SunScreenX = 1000000.0f;
        SunScreenY = 1000000.0f;
    }
}
