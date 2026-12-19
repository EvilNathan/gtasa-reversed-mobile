// CSpecialFX bodies, reversed from the arm64 disassembly of
// the locked target (see SpecialFX.h). Status: reversed, NOT
// yet verified on device. TERAMATI unless marked otherwise.
//
// External reach: canonical headers for C3dMarkers / CMirrors /
// CTxdStore / CFont / CCheckpoints / CTimer / TheCamera cannot
// be included next to Renderer/Sprite2d.h (competing
// CRGBA/RwRGBA/CRect/RwRaster definitions, see header), so
// those are reached through asm-labelled externals and
// minimal declarations with identical mangling. Layouts and
// offsets are from the canonical headers:
// - C3dMarkers (Renderer/3dMarkers.h): ms_user3dMarkers
//   user3dMarkers[5] stride 0x1C bActive+0x00,
//   ms_directionArrows directionArrows[5] stride 0x30
//   bActive+0x00, m_aMarkerArray C3dMarker[32] stride 0xB8
//   (m_mat+0x00, m_pRwObject+0x50, m_bIsUsed+0x62,
//   m_bIsActive+0x63), m_angleDiamond float.
// - CCheckpoints (Control/Checkpoints.h): m_aCheckPtArray
//   CCheckpoint[32] stride 0x38 (m_nType+0x00, m_bIsUsed+0x02,
//   m_rotFlag+0x03, m_nIdentifier+0x04, rwColour+0x08,
//   m_nPulsePeriod+0x0C, m_nRotateRate+0x0E, m_pos+0x10,
//   m_pointDir+0x1C, m_fPulseFraction+0x28, m_fSize+0x2C,
//   m_fCameraRange+0x30, m_multiSize+0x34), NumActiveCPts.
// - CMirrors (Renderer/Mirrors.h): pBuffer/pZBuffer
//   RwRaster*, TypeOfMirror int32, MirrorFlags uint32.
// - CTimer (Core/Timer.h): m_snTimeInMilliseconds uint32,
//   ms_fTimeScale/ms_fTimeStep float, m_FrameCounter uint32.
// - TheCamera (Core/Camera.h): ActiveCam uint8+0x5F,
//   Cams CCam[3]+0x178 stride 0x228, CCam AlphaSpeed+0x88,
//   BetaSpeed+0x98.
// Classes not yet reversed (CBulletTraces,
// CMotionBlurStreaks, CBrightLights, CShinyTexts, CLightFxs)
// are reached the same way; only the fields these six
// functions touch are named, by offset.

#include "SpecialFX.h"

#include "../Maths/Maths.h" // CMatrix, CVector, operator*
#include "Sprite2d.h"       // CRGBA, CRect, CSprite2d, RwTexture

#include <cstdio>
#include <cstdlib>
#include <cstring>

// ---- not yet reversed: raw storage by offset (TERAMATI) ----
// CBulletTraces::aTraces[16], stride 0x2C: in-use byte +0x18,
// start time +0x1C, life +0x20 (field names INFERENSI).
extern uint8 ext_aTraces[16][0x2C]
    asm("_ZN13CBulletTraces7aTracesE"); // 0xCFA500
// CMotionBlurStreaks::aStreaks[4], stride 0x58; Init zeroes
// only the first 8 bytes of each (the id, INFERENSI).
extern uint8 ext_aStreaks[4][0x58]
    asm("_ZN18CMotionBlurStreaks8aStreaksE"); // 0xCFA7C0
extern int32 ext_NumBrightLights
    asm("_ZN13CBrightLights15NumBrightLightsE"); // 0xCFA920
extern int32 ext_NumShinyTexts
    asm("_ZN11CShinyTexts13NumShinyTextsE"); // 0xCFB024
// CLightFxs::m_aLightFxArray, 0x400 bytes up to
// NumActiveLightFxs at 0xCFE374 (TERAMATI addresses).
extern uint8 ext_m_aLightFxArray[0x404] // +4: NumActiveLightFxs
    asm("_ZN9CLightFxs15m_aLightFxArrayE"); // 0xCFD974
// MobileSettings::settings; Render reads the int32 at +0x10
// of entry 0 (stride 0x28 per HUD/SelectScreen.h).
extern uint8 ext_MobileSettings_settings[]
    asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38

void ext_MotionBlurStreaks_Update()
    asm("_ZN18CMotionBlurStreaks6UpdateEv"); // 0x6E4B48
void ext_MotionBlurStreaks_Render()
    asm("_ZN18CMotionBlurStreaks6RenderEv"); // 0x6E5180
void ext_MotionBlurStreaks_RegisterStreak(uint64 id, uint8 r,
                                          uint8 g, uint8 b,
                                          uint8 a, CVector from,
                                          CVector to)
    asm("_ZN18CMotionBlurStreaks14RegisterStreakEyhhhh7CVectorS0_");
void ext_BulletTraces_Render()
    asm("_ZN13CBulletTraces6RenderEv"); // 0x6E5274
void ext_ShinyTexts_Render()
    asm("_ZN11CShinyTexts6RenderEv"); // 0x6E54E8

// ---- reversed elsewhere, reached by asm label (see above) --
extern uint8 ext_ms_user3dMarkers[5][0x1C]
    asm("_ZN10C3dMarkers16ms_user3dMarkersE"); // 0xCFE428
extern uint8 ext_ms_directionArrows[5][0x30]
    asm("_ZN10C3dMarkers18ms_directionArrowsE"); // 0xCFE4B8
extern uint8 ext_m_aMarkerArray[32][0xB8]
    asm("_ZN10C3dMarkers14m_aMarkerArrayE"); // 0xCFBB60
extern float ext_m_angleDiamond
    asm("_ZN10C3dMarkers14m_angleDiamondE"); // 0xCFD268
void ext_3dMarkers_Init() asm("_ZN10C3dMarkers4InitEv");
void ext_3dMarkers_Shutdown() asm("_ZN10C3dMarkers8ShutdownEv");
void ext_3dMarkers_Render() asm("_ZN10C3dMarkers6RenderEv");

extern uint8 ext_m_aCheckPtArray[32][0x38]
    asm("_ZN12CCheckpoints15m_aCheckPtArrayE"); // 0xCFD270
extern int32 ext_NumActiveCPts
    asm("_ZN12CCheckpoints13NumActiveCPtsE"); // 0xCFD970
void ext_Checkpoints_Update() asm("_ZN12CCheckpoints6UpdateEv");
void ext_Checkpoint_Render(void* checkpoint)
    asm("_ZN11CCheckpoint6RenderEv"); // 0x6E8314, not reversed

extern RwRaster* ext_Mirrors_pBuffer
    asm("_ZN8CMirrors7pBufferE"); // 0xCFE640
extern RwRaster* ext_Mirrors_pZBuffer
    asm("_ZN8CMirrors8pZBufferE"); // 0xCFE648
extern int32 ext_TypeOfMirror
    asm("_ZN8CMirrors12TypeOfMirrorE"); // 0xCFE670
extern uint32 ext_MirrorFlags
    asm("_ZN8CMirrors11MirrorFlagsE"); // 0xCFE674

extern uint32 ext_m_snTimeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float ext_ms_fTimeScale
    asm("_ZN6CTimer13ms_fTimeScaleE");
extern float ext_ms_fTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 ext_m_FrameCounter
    asm("_ZN6CTimer14m_FrameCounterE");

extern uint8 ext_TheCamera[] asm("TheCamera"); // 0xBBA8D0

void ext_TxdStore_PushCurrentTxd()
    asm("_ZN9CTxdStore14PushCurrentTxdEv");
void ext_TxdStore_PopCurrentTxd()
    asm("_ZN9CTxdStore13PopCurrentTxdEv");
int32 ext_TxdStore_FindTxdSlot(const char* name)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc");
void ext_TxdStore_SetCurrentTxd(int32 slot, const char* dbname)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");

// CFont (HUD/Font.h canonical; minimal decl, same mangling).
class CFont {
public:
    static void SetScale(float scale);
    static void SetBackground(uint8 on, uint8 outline);
    static void SetProportional(uint8 on);
    static void SetOrientation(uint8 orientation);
    static void SetColor(CRGBA colour);
    static void SetFontStyle(uint8 style);
    static void PrintString(float x, float y, uint16* str);
};

struct CPed;
CPed* FindPlayerPed(int32 player); // 0x4EFAE0
struct RwFrame;
RwMatrixTag* RwFrameGetLTM(RwFrame* frame);
int32 RwFrameUpdateObjects(RwFrame* frame);
RwTexture* RwTextureRead(const char* name, const char* mask);
int32 RwTextureDestroy(RwTexture* texture);
int32 RwRasterDestroy(RwRaster* raster);
int32 RwRenderStateSet(RwRenderState state, void* value);
void AsciiToGxtChar(const char* ascii, uint16* gxt);

extern char gString[];    // 0xBC0CE8
extern uint16 gGxtString[]; // 0xCA1338

struct RsGlobalType {
    char pad[0x8];
    int32 width;  // 0x08
    int32 height; // 0x0C
};
extern RsGlobalType RsGlobal; // 0xC9B320

namespace {

template <typename T>
T& Field(uint8* base, std::size_t offset) {
    return *reinterpret_cast<T*>(base + offset);
}

void SetBlend(int32 src, int32 dst) {
    RwRenderStateSet(static_cast<RwRenderState>(10),
                     reinterpret_cast<void*>(
                         static_cast<uintptr_t>(src)));
    RwRenderStateSet(static_cast<RwRenderState>(11),
                     reinterpret_cast<void*>(
                         static_cast<uintptr_t>(dst)));
}

// File-local streak geometry (specialfx.cpp:147-148, DWARF).
// RwIm3DVertex is 0x24: pos, normal, colour, u, v (INFERENSI
// field split; the UV offsets +0x1C/+0x20 are TERAMATI from
// Init's writes). Only Init touches these in CSpecialFX.
struct StreakVertex {
    float x, y, z;    // 0x00
    float nx, ny, nz; // 0x0C
    uint32 colour;    // 0x18
    float u, v;       // 0x1C
};
VALIDATE_SIZE(StreakVertex, 0x24);
VALIDATE_OFFSET(StreakVertex, u, 0x1C);
VALIDATE_OFFSET(StreakVertex, v, 0x20);

} // namespace

// 0xCFE38C. batch36: static di luar anon-namespace agar
// simbolnya _ZL14StreakVertices, satu storage dengan yang
// dibaca SpecialFxFree.cpp (extern asm label itu, TERAMATI
// symtab). Sebelumnya definisi anon-namespace membuat
// storage kedua: Init menulis salinannya sendiri, Render
// membaca storage _ZL14 yang tidak pernah di-Init.
// used: sama seperti StreakIndexList di bawah.
static StreakVertex StreakVertices[4] __attribute__((used));

// 0xCFE5B0. static di luar anon-namespace agar simbolnya
// _ZL15StreakIndexList: satu storage yang sama dengan yang
// direferensi SpecialFxFree.cpp (extern asm label itu).
// Di dalam anon-namespace simbolnya _ZN12_GLOBAL__N_1... dan
// referensi SpecialFxFree tidak terdefinisi (cluster B
// fail-massal batch34). used: TU ini hanya menulisnya
// (Init), pembacanya TU lain; tanpa itu gcc -O3
// mengeliminasi storage-nya sebagai dead store.
static uint16 StreakIndexList[12] __attribute__((used));

// Original TU global (0xCFE420); no other TU defines it.
RwTexture* gpFinishFlagTex = nullptr;

bool CSpecialFX::bVideoCam = false;
bool CSpecialFX::bLiftCam = false;
uint32 CSpecialFX::SnapShotFrames = 0;
bool CSpecialFX::bSnapShotActive = false;

// 0x6E3F64. The small Init bodies of CBulletTraces,
// CMotionBlurStreaks, CBrightLights, CShinyTexts and
// CCheckpoints are inlined here (TERAMATI: identical writes
// in their out-of-line copies at 0x6E4154..0x6E41CC and
// 0x6E4424); only C3dMarkers::Init is a real call.
void CSpecialFX::Init() {
    for (auto& trace : ext_aTraces)
        trace[0x18] = 0;
    for (auto& marker : ext_ms_user3dMarkers)
        marker[0] = 0;
    for (auto& arrow : ext_ms_directionArrows)
        arrow[0] = 0;

    // StreakIndexList (TERAMATI values).
    static const uint16 kIndices[12] = {0, 1, 2, 1, 3, 2,
                                        0, 2, 1, 1, 2, 3};
    std::memcpy(StreakIndexList, kIndices, sizeof(kIndices));
    // StreakVertices UVs: vertex 0 is left untouched (quirk).
    StreakVertices[1].u = 0.0f;
    StreakVertices[1].v = 1.0f;
    StreakVertices[2].u = 0.0f;
    StreakVertices[2].v = 0.0f;
    StreakVertices[3].u = 0.0f;
    StreakVertices[3].v = 1.0f;
    // One 8-byte zero spanning the last 4 bytes of
    // CLightFxs::m_aLightFxArray and NumActiveLightFxs
    // (TERAMATI bytes; source-level meaning BELUM TERBUKTI).
    Field<uint64>(ext_m_aLightFxArray, 0x3FC) = 0;

    for (auto& streak : ext_aStreaks)
        Field<uint64>(streak, 0) = 0;
    ext_NumBrightLights = 0;
    ext_NumShinyTexts = 0;

    ext_3dMarkers_Init();

    for (auto& cp : ext_m_aCheckPtArray) {
        Field<uint16>(cp, 0x00) = 0x0101; // m_nType sentinel
        cp[0x02] = 0;                     // m_bIsUsed
        cp[0x03] = 1;                     // m_rotFlag
        Field<uint32>(cp, 0x04) = 0;      // m_nIdentifier
        Field<uint32>(cp, 0x08) = 0xFFFFFFFFu; // rwColour
        Field<uint16>(cp, 0x0C) = 1024;   // m_nPulsePeriod
        Field<int16>(cp, 0x0E) = 5;       // m_nRotateRate
        Field<uint64>(cp, 0x10) = 0;      // m_pos x/y
        Field<uint32>(cp, 0x18) = 0;      // m_pos z
        Field<uint64>(cp, 0x1C) = 0;      // m_pointDir x/y
        Field<uint32>(cp, 0x24) = 0;      // m_pointDir z
        Field<float>(cp, 0x28) = 0.25f;   // m_fPulseFraction
        Field<float>(cp, 0x2C) = 1.0f;    // m_fSize
        Field<float>(cp, 0x30) = 0.0f;    // m_fCameraRange
        Field<float>(cp, 0x34) = 0.0f;    // m_multiSize
    }
    ext_NumActiveCPts = 0;
    bVideoCam = false;
    bLiftCam = false;
    SnapShotFrames = 0;
    bSnapShotActive = false;

    ext_TxdStore_PushCurrentTxd();
    ext_TxdStore_SetCurrentTxd(
        ext_TxdStore_FindTxdSlot("particle"), nullptr);
    if (!gpFinishFlagTex)
        gpFinishFlagTex = RwTextureRead("finishFlag", nullptr);
    ext_TxdStore_PopCurrentTxd();

    ext_TypeOfMirror = 0;
    ext_MirrorFlags = 0;
}

// 0x6E44A0.
void CSpecialFX::Shutdown() {
    ext_3dMarkers_Shutdown();
    if (gpFinishFlagTex) {
        RwTextureDestroy(gpFinishFlagTex);
        gpFinishFlagTex = nullptr;
    }
    if (ext_Mirrors_pBuffer) {
        RwRasterDestroy(ext_Mirrors_pBuffer);
        ext_Mirrors_pBuffer = nullptr;
    }
    if (ext_Mirrors_pZBuffer) {
        RwRasterDestroy(ext_Mirrors_pZBuffer);
        ext_Mirrors_pZBuffer = nullptr;
    }
}

// 0x6E46F8. FindPlayerPed(-1) is called three times
// (TERAMATI); the weapon clump is CPed+0x650
// (m_pWeaponClump, Peds/Ped.h) and its frame is at +0x08
// (RwObject overlay). Only types 2, 5, 8 register a streak.
void CSpecialFX::AddWeaponStreak(int32 weaponType) {
    static CMatrix MatLTM; // 0xCFE5C8, guard-initialised
    if (!FindPlayerPed(-1))
        return;
    // Second/third calls are dereferenced unchecked (quirk).
    if (!Field<void*>(reinterpret_cast<uint8*>(FindPlayerPed(-1)),
                      0x650))
        return;
    uint8* weaponClump = Field<uint8*>(
        reinterpret_cast<uint8*>(FindPlayerPed(-1)), 0x650);

    CVector offset2;
    switch (weaponType) {
    case 2:
        offset2 = CVector(-0.054f, 0.0325f, 0.796f);
        break;
    case 5:
        offset2 = CVector(0.246f, 0.0325f, 0.796f);
        break;
    case 8:
        offset2 = CVector(0.096f, -0.0175f, 1.096f);
        break;
    default:
        return;
    }

    // Each case in the original repeats this block verbatim
    // (TERAMATI); the temporary CMatrix is destroyed before
    // the transforms.
    {
        CMatrix tmp(RwFrameGetLTM(
                        Field<RwFrame*>(weaponClump, 0x08)),
                    false);
        MatLTM = tmp;
    }
    CVector from = MatLTM * CVector(0.02f, 0.05f, 0.07f);
    CVector to = MatLTM * offset2;
    ext_MotionBlurStreaks_RegisterStreak(
        reinterpret_cast<uint64>(weaponClump), 100, 100, 100,
        255, from, to);
}

// 0x6E4A7C. CBulletTraces::Update and the marker-matrix loop
// are inlined (TERAMATI).
void CSpecialFX::Update() {
    ext_MotionBlurStreaks_Update();

    const uint32 now = ext_m_snTimeInMilliseconds;
    for (auto& trace : ext_aTraces) {
        if (trace[0x18] &&
            now - Field<uint32>(trace, 0x1C) >=
                Field<uint32>(trace, 0x20))
            trace[0x18] = 0;
    }

    ext_Checkpoints_Update();
    ext_m_angleDiamond += ext_ms_fTimeStep * 5.0f;

    for (auto& marker : ext_m_aMarkerArray) {
        if (marker[0x62]) { // m_bIsUsed
            reinterpret_cast<CMatrix*>(marker)->UpdateRW();
            uint8* rwObject = Field<uint8*>(marker, 0x50);
            RwFrameUpdateObjects(
                Field<RwFrame*>(rwObject, 0x08));
            marker[0x63] = 1; // m_bIsActive
        }
    }
}

// 0x6E50CC. Render-state numbers/values TERAMATI; names per
// Renderer/PostEffects.h (8 zWrite, 10 blendSrc, 11 blendDst,
// 20 cullMode, 12 vertexAlpha, 1 texture). The final
// RwRenderStateSet(20, 2) is a tail call in the original.
void CSpecialFX::Render() {
    RwRenderStateSet(static_cast<RwRenderState>(8), nullptr);
    SetBlend(5, 6);
    RwRenderStateSet(static_cast<RwRenderState>(20),
                     reinterpret_cast<void*>(uintptr_t(1)));
    RwRenderStateSet(static_cast<RwRenderState>(12),
                     reinterpret_cast<void*>(uintptr_t(1)));
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);

    ext_MotionBlurStreaks_Render();
    if (Field<int32>(ext_MobileSettings_settings, 0x10) == 3)
        ext_BulletTraces_Render();
    ext_ShinyTexts_Render();
    ext_3dMarkers_Render();
    // CCheckpoints::Render inlined as this loop (TERAMATI).
    for (auto& cp : ext_m_aCheckPtArray) {
        if (cp[0x02]) // m_bIsUsed
            ext_Checkpoint_Render(cp);
    }

    RwRenderStateSet(static_cast<RwRenderState>(20),
                     reinterpret_cast<void*>(uintptr_t(2)));
}

namespace {

// Shared video/lift overlay body. The two original blocks
// differ in call order (SetProportional/SetOrientation
// swapped), colours, and the video block's frame-counter
// print / lift block's noise rects (TERAMATI); the stripe
// and moving-bar geometry is identical. `video` selects the
// observed variant; nothing is unified beyond that.
void DrawCamOverlay(bool video) {
    const int32 width = RsGlobal.width;
    const int32 height = RsGlobal.height;
    CFont::SetScale(static_cast<float>(height) / 448.0f *
                    1.5f);
    CFont::SetBackground(0, 0);
    if (video) {
        CFont::SetProportional(1);
        CFont::SetOrientation(1);
    } else {
        CFont::SetOrientation(1);
        CFont::SetProportional(1);
    }
    if (video)
        CFont::SetColor(CRGBA(0, 255, 0, 200));
    else
        CFont::SetColor(CRGBA(100, 100, 100, 200));
    CFont::SetFontStyle(1);

    if (video) {
        std::sprintf(gString, "%d",
                     static_cast<int>(ext_m_FrameCounter &
                                      0x3F));
        AsciiToGxtChar(gString, gGxtString);
        // (width * 8) / 10 in integer arithmetic (TERAMATI).
        CFont::PrintString(
            static_cast<float>((width << 3) / 10),
            static_cast<float>((height << 3) / 10),
            gGxtString);
    }

    const float fWidth = static_cast<float>(width);
    int32 lastHeight = height;
    if (height >= 1) {
        for (int32 i = 0;; i += 4) {
            SetBlend(2, 2);
            CRGBA stripe = video ? CRGBA(0, 100, 0, 100)
                                 : CRGBA(100, 100, 100, 100);
            CSprite2d::Draw2DPolygon(
                0.0f, static_cast<float>(i), fWidth,
                static_cast<float>(i), 0.0f,
                static_cast<float>(i + 1), fWidth,
                static_cast<float>(i + 1), stripe);
            SetBlend(5, 6);
            CSprite2d::Draw2DPolygon(
                0.0f, static_cast<float>(i + 2), fWidth,
                static_cast<float>(i + 2), 0.0f,
                static_cast<float>(i + 3), fWidth,
                static_cast<float>(i + 3),
                CRGBA(0, 0, 0, 150));
            lastHeight = RsGlobal.height;
            if (i + 4 >= lastHeight)
                break;
        }
    }

    // Moving bar: y cycles with the millisecond clock
    // (TERAMATI constants 70, 1/2048, -70).
    const float cycle =
        (static_cast<float>(lastHeight) + 70.0f) *
        0.00048828125f *
        static_cast<float>(ext_m_snTimeInMilliseconds & 0x7FF);
    const int32 barY =
        static_cast<int32>(static_cast<float>(
                               static_cast<int32>(cycle)) -
                           70.0f);
    SetBlend(5, 6);
    CRGBA bar = video ? CRGBA(0, 100, 0, 60)
                      : CRGBA(100, 100, 100, 60);
    CSprite2d::Draw2DPolygon(
        0.0f, static_cast<float>(barY), fWidth,
        static_cast<float>(barY), 0.0f,
        static_cast<float>(barY) + 70.0f, fWidth,
        static_cast<float>(barY) + 70.0f, bar);

    if (!video) {
        // 200 noise rects at rand() positions; signed
        // remainder, rect top is y+2 / bottom is y
        // (TERAMATI store order).
        for (int32 n = 0; n < 200; n++) {
            const int32 x = std::rand() % RsGlobal.width;
            const int32 y = std::rand() % RsGlobal.height;
            CRect rect(static_cast<float>(x),
                       static_cast<float>(y + 2),
                       static_cast<float>(x + 20),
                       static_cast<float>(y));
            CSprite2d::DrawRect(rect,
                                CRGBA(255, 255, 255, 64));
        }
    }
}

} // namespace

// 0x6E5A78.
void CSpecialFX::Render2DFXs() {
    if (bVideoCam)
        DrawCamOverlay(true);
    if (bLiftCam)
        DrawCamOverlay(false);

    if (bSnapShotActive) {
        uint8* cam = ext_TheCamera + 0x178 +
                     ext_TheCamera[0x5F] * 0x228;
        Field<float>(cam, 0x88) = 0.0f; // AlphaSpeed
        Field<float>(cam, 0x98) = 0.0f; // BetaSpeed

        SnapShotFrames++;
        if (SnapShotFrames >= 21) {
            bSnapShotActive = false;
            ext_ms_fTimeScale = 1.0f;
            return;
        }
        ext_ms_fTimeScale = 0.0f;
        if (SnapShotFrames > 9)
            return;

        // alpha = (255 - frames * 25.5) * 0.65, computed in
        // integer arithmetic first (TERAMATI: 255*frames
        // scaled by 0xCCCCCCCD >> 35, i.e. /10).
        const uint32 faded =
            255 - ((SnapShotFrames * 255) * 0xCCCCCCCDull >> 35);
        const uint8 alpha = static_cast<uint8>(
            static_cast<float>(faded) * 0.65f);
        SetBlend(2, 2);
        CSprite2d::Draw2DPolygon(
            0.0f, 0.0f, static_cast<float>(RsGlobal.width),
            0.0f, 0.0f, static_cast<float>(RsGlobal.height),
            static_cast<float>(RsGlobal.width),
            static_cast<float>(RsGlobal.height),
            CRGBA(alpha, alpha, alpha, alpha));
        SetBlend(5, 6);
    }
}
