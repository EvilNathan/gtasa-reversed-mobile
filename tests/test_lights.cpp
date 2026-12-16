// Host tests for Lights (RwStuff/lights.cpp). No device, no
// game process. Build:
//   g++ -std=c++17 -O2 tests/test_lights.cpp
//       source/game/Renderer/Lights.cpp
// Already-reversed externals (CrossProduct, CVector::Normalise,
// CTimeCycle getters/statics, CCoronas::LightsMult and the
// Weather/Timer/Game/PostEffects statics) get weak definitions
// so the real objects win at integration; the not-yet-reversed
// RenderWare calls get strong recording fakes with the original
// mangled names. No libc/libm/std::/new/delete/vtable/typeinfo
// stubs.
#undef NDEBUG
#include "../source/game/Renderer/Lights.h"

#include "../source/game/Core/Game.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/Maths/Maths.h"
#include "../source/game/Renderer/Weather.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-6f)

struct RwFrame; // incomplete, as in Lights.cpp

// ---- fake RpLight / RwFrame (layouts in RwWorldObj.h) -------
struct FakeFrame {
    uint8 pad00[0x20];
    RwMatrixTag modelling; // 0x20
    uint8 pad60[0xC8 - 0x60];
};
VALIDATE_SIZE(FakeFrame, 0xC8);
VALIDATE_OFFSET(FakeFrame, modelling, 0x20);
struct FakeLight {
    uint8 type;      // 0x00
    uint8 subType;   // 0x01
    uint8 flags;     // 0x02
    uint8 pad03[5];
    FakeFrame* frame; // 0x08
    uint8 pad10[0x62 - 0x10];
    uint8 isMainLight; // 0x62
    uint8 pad63[5];
};
VALIDATE_SIZE(FakeLight, 0x68);
VALIDATE_OFFSET(FakeLight, flags, 0x2);
VALIDATE_OFFSET(FakeLight, frame, 0x8);
VALIDATE_OFFSET(FakeLight, isMainLight, 0x62);
static RpLight* AsLight(FakeLight* light) {
    return reinterpret_cast<RpLight*>(light);
}
static RwFrame* AsFrame(FakeFrame* frame) {
    return reinterpret_cast<RwFrame*>(frame);
}

// ---- recording state -----------------------------------------
struct ColourCall {
    RpLight* light;
    const RwRGBAReal* colour;
    float red, green, blue;
};
static std::vector<ColourCall> g_colourCalls;
static std::vector<RpLight*> g_removedLights;
static std::vector<RpWorld*> g_removedWorlds;
static std::vector<RpLight*> g_destroyedLights;
static std::vector<RwFrame*> g_destroyedFrames;
static std::vector<RwFrame*> g_updatedFrames;
static std::vector<RwMatrixTag*> g_updatedMatrices;
static RwFrame* g_transformFrame;
static RwMatrixTag g_transformMatrix;
static int32 g_transformCombine;
static int g_transformCalls;

// ---- strong fakes: RenderWare, not reversed yet --------------
RpLight* RpLightSetColor(RpLight* light,
                         const RwRGBAReal* colour) {
    g_colourCalls.push_back({light, colour, colour->red,
                             colour->green, colour->blue});
    return light;
}
RpWorld* RpWorldRemoveLight(RpWorld* world, RpLight* light) {
    g_removedWorlds.push_back(world);
    g_removedLights.push_back(light);
    return world;
}
int32 RpLightDestroy(RpLight* light) {
    g_destroyedLights.push_back(light);
    return 1;
}
void RwFrameDestroy(RwFrame* frame) {
    g_destroyedFrames.push_back(frame);
}
RwFrame* RwFrameUpdateObjects(RwFrame* frame) {
    g_updatedFrames.push_back(frame);
    return frame;
}
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) {
    g_updatedMatrices.push_back(matrix);
    return matrix;
}
enum RwOpCombineType : int32;
RwFrame* RwFrameTransform(RwFrame* frame,
                          const RwMatrixTag* matrix,
                          RwOpCombineType combine) {
    g_transformFrame = frame;
    g_transformMatrix = *matrix;
    g_transformCombine = static_cast<int32>(combine);
    g_transformCalls++;
    return frame;
}

// ---- weak stubs: already reversed elsewhere -------------------
__attribute__((weak)) CVector CrossProduct(const CVector& a,
                                           const CVector& b) {
    return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x};
}
__attribute__((weak)) void CVector::Normalise() {
    const float mag = std::sqrt(x * x + y * y + z * z);
    if (mag <= 0.0f) {
        x = 1.0f; // original zero-length quirk
        return;
    }
    x /= mag;
    y /= mag;
    z /= mag;
}

static float g_ambient[3];
static float g_ambientObj[3];
__attribute__((weak)) float ext_GetAmbientRed()
    asm("_ZN10CTimeCycle13GetAmbientRedEv");
__attribute__((weak)) float ext_GetAmbientRed() {
    return g_ambient[0];
}
__attribute__((weak)) float ext_GetAmbientGreen()
    asm("_ZN10CTimeCycle15GetAmbientGreenEv");
__attribute__((weak)) float ext_GetAmbientGreen() {
    return g_ambient[1];
}
__attribute__((weak)) float ext_GetAmbientBlue()
    asm("_ZN10CTimeCycle14GetAmbientBlueEv");
__attribute__((weak)) float ext_GetAmbientBlue() {
    return g_ambient[2];
}
__attribute__((weak)) float ext_GetAmbientRed_Obj()
    asm("_ZN10CTimeCycle17GetAmbientRed_ObjEv");
__attribute__((weak)) float ext_GetAmbientRed_Obj() {
    return g_ambientObj[0];
}
__attribute__((weak)) float ext_GetAmbientGreen_Obj()
    asm("_ZN10CTimeCycle19GetAmbientGreen_ObjEv");
__attribute__((weak)) float ext_GetAmbientGreen_Obj() {
    return g_ambientObj[1];
}
__attribute__((weak)) float ext_GetAmbientBlue_Obj()
    asm("_ZN10CTimeCycle18GetAmbientBlue_ObjEv");
__attribute__((weak)) float ext_GetAmbientBlue_Obj() {
    return g_ambientObj[2];
}

__attribute__((weak)) uint8 ext_CurrentColours[0xDC]
    asm("_ZN10CTimeCycle16m_CurrentColoursE");
__attribute__((weak)) CVector ext_vecDirnLightToSun
    asm("_ZN10CTimeCycle19m_vecDirnLightToSunE");
__attribute__((weak)) float ext_BrightnessAddedToAmbientRed
    asm("_ZN10CTimeCycle29m_BrightnessAddedToAmbientRedE");
__attribute__((weak)) float ext_BrightnessAddedToAmbientGreen
    asm("_ZN10CTimeCycle31m_BrightnessAddedToAmbientGreenE");
__attribute__((weak)) float ext_BrightnessAddedToAmbientBlue
    asm("_ZN10CTimeCycle30m_BrightnessAddedToAmbientBlueE");
__attribute__((weak)) float ext_LightsMult
    asm("_ZN8CCoronas10LightsMultE");

__attribute__((weak)) bool CWeather::LightningFlash;
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds;
__attribute__((weak)) eVisibleArea CGame::currArea;
__attribute__((weak)) RwRGBAReal
    CPostEffects::m_fInfraredVisionHeatObjectCol = {1.0f, 0.0f,
                                                    0.0f, 1.0f};

// ---- fixtures --------------------------------------------------
static FakeFrame g_frames[6];
static FakeLight g_lights[6]; // ambient, direct, extra x3, spare
static RpWorld* const kWorld =
    reinterpret_cast<RpWorld*>(static_cast<uintptr_t>(0x1000));

static void Reset() {
    for (int i = 0; i < 6; i++) {
        g_frames[i] = FakeFrame{};
        g_lights[i] = FakeLight{};
        g_lights[i].frame = &g_frames[i];
    }
    pAmbient = AsLight(&g_lights[0]);
    pDirect = AsLight(&g_lights[1]);
    for (int i = 0; i < 3; i++)
        pExtraDirectionals[i] = AsLight(&g_lights[2 + i]);
    NumExtraDirLightsInWorld = 0;
    LightStrengths[0] = LightStrengths[1] = LightStrengths[2] =
        0.0f;
    AmbientLightColourForFrame = {0.2f, 0.4f, 0.6f, 0.0f};
    AmbientLightColourForFrame_PedsCarsAndObjects = {0.1f, 0.3f,
                                                     0.5f, 0.0f};
    DirectionalLightColourForFrame = {0.7f, 0.8f, 0.9f, 0.0f};
    DirectionalLightColourFromDay = {0.0f, 0.0f, 0.0f, 0.0f};
    g_colourCalls.clear();
    g_removedLights.clear();
    g_removedWorlds.clear();
    g_destroyedLights.clear();
    g_destroyedFrames.clear();
    g_updatedFrames.clear();
    g_updatedMatrices.clear();
    g_transformCalls = 0;
    CWeather::LightningFlash = false;
    CTimer::m_snTimeInMilliseconds = 0;
    CGame::currArea = static_cast<eVisibleArea>(0);
    ext_LightsMult = 2.0f;
    ext_BrightnessAddedToAmbientRed = 0.01f;
    ext_BrightnessAddedToAmbientGreen = 0.02f;
    ext_BrightnessAddedToAmbientBlue = 0.03f;
}

static void CheckLastColour(RpLight* light, float red,
                            float green, float blue) {
    CHECK(!g_colourCalls.empty());
    if (g_colourCalls.empty())
        return;
    const ColourCall& call = g_colourCalls.back();
    CHECK(call.light == light);
    CHECK_F(call.red, red);
    CHECK_F(call.green, green);
    CHECK_F(call.blue, blue);
}

int main() {
    // Globals with .data initialisers (TERAMATI).
    CHECK_F(FullLight.red, 1.0f);
    CHECK_F(FullLight.alpha, 1.0f);
    CHECK(IndicateR[1] == 255 && IndicateG[2] == 255 &&
          IndicateB[3] == 255 && IndicateR[6] == 0);

    // LightsEnable: empty.
    Reset();
    LightsEnable(1);
    CHECK(g_colourCalls.empty());

    // SetLightsWithTimeOfDayColour: ambient/directional from
    // time cycle, sky-top blend, frame basis from sun vector.
    Reset();
    g_ambient[0] = 0.1f;
    g_ambient[1] = 0.2f;
    g_ambient[2] = 0.3f;
    g_ambientObj[0] = 0.4f;
    g_ambientObj[1] = 0.5f;
    g_ambientObj[2] = 0.6f;
    uint16* skyTop =
        reinterpret_cast<uint16*>(ext_CurrentColours + 0x24);
    skyTop[0] = 255;
    skyTop[1] = 0;
    skyTop[2] = 51;
    *reinterpret_cast<float*>(ext_CurrentColours + 0xA4) = 0.5f;
    ext_vecDirnLightToSun = {0.0f, 0.0f, -1.0f};
    SetLightsWithTimeOfDayColour(kWorld);
    CHECK(g_lights[1].isMainLight == 1);
    CHECK_F(AmbientLightColourForFrame.red, 0.2f);
    CHECK_F(AmbientLightColourForFrame.green, 0.4f);
    CHECK_F(AmbientLightColourForFrame.blue, 0.6f);
    CHECK_F(AmbientLightColourForFrame_PedsCarsAndObjects.red,
            0.4f * 2.0f * 1.5f);
    CHECK(g_colourCalls.size() == 2);
    CHECK(g_colourCalls[0].light == pAmbient);
    CHECK(g_colourCalls[0].colour ==
          &AmbientLightColourForFrame);
    const float grey = 0.5f * 255.0f / 256.0f * 2.0f * 1.5f;
    CHECK_F(DirectionalLightColourForFrame.red, grey);
    CHECK_F(DirectionalLightColourFromDay.red,
            1.0f + (0.33f - 1.0f) * 0.65f);
    CHECK_F(DirectionalLightColourFromDay.green, 0.23f * 0.75f);
    CHECK_F(DirectionalLightColourFromDay.blue,
            0.2f + (0.23f - 0.2f) * 0.75f);
    CHECK(g_colourCalls[1].light == pDirect);
    // up = normalise(cross((0,0,1), sun)) = (0,0,0)->x=1 quirk
    // path is avoided here: cross = (0* -1-1*0, 1*0-0*-1, 0) =
    // (0,0,0), so Normalise sets x=1. right = cross(up, sun).
    CHECK(g_transformCalls == 1);
    CHECK(g_transformFrame == AsFrame(&g_frames[1]));
    CHECK(g_transformCombine == 0);
    CHECK_F(g_transformMatrix.up.x, 1.0f);
    CHECK_F(g_transformMatrix.right.y, 1.0f);
    CHECK_F(g_transformMatrix.at.z, 1.0f);

    // Lightning flash overrides both ambient colours with 1.
    CWeather::LightningFlash = true;
    SetLightsWithTimeOfDayColour(kWorld);
    CHECK_F(AmbientLightColourForFrame.red, 1.0f);
    CHECK_F(AmbientLightColourForFrame_PedsCarsAndObjects.blue,
            1.0f);

    // Null pAmbient: directional still runs; null pDirect
    // would dereference (not tested, quirk).
    Reset();
    pAmbient = nullptr;
    ext_vecDirnLightToSun = {1.0f, 0.0f, 0.0f};
    SetLightsWithTimeOfDayColour(kWorld);
    CHECK(g_colourCalls.size() == 1);
    CHECK(g_colourCalls[0].light == pDirect);
    CHECK_F(g_transformMatrix.up.y, 1.0f);
    CHECK_F(g_transformMatrix.at.x, -1.0f);

    // Scorched replace / restore.
    Reset();
    g_lights[1].flags = 1;
    WorldReplaceNormalLightsWithScorched(kWorld, 0.25f);
    CheckLastColour(pAmbient, 0.25f, 0.25f, 0.25f);
    CHECK(g_lights[1].flags == 0);
    WorldReplaceScorchedLightsWithNormal(kWorld);
    CheckLastColour(pAmbient, 0.2f, 0.4f, 0.6f);
    CHECK(g_colourCalls.back().colour ==
          &AmbientLightColourForFrame);
    CHECK(g_lights[1].flags == 1);

    // AddAnExtraDirectionalLight outdoors: limit 2, weakest
    // slot reused only by a strictly stronger light.
    Reset();
    AddAnExtraDirectionalLight(kWorld, 1.0f, 2.0f, 3.0f, 0.1f,
                               0.5f, 0.3f);
    CHECK(NumExtraDirLightsInWorld == 1);
    CHECK_F(LightStrengths[0], 0.5f);
    CHECK(g_lights[2].flags == 1);
    CheckLastColour(pExtraDirectionals[0], 0.1f, 0.5f, 0.3f);
    CHECK_F(g_frames[2].modelling.at.x, -1.0f);
    CHECK_F(g_frames[2].modelling.at.y, -2.0f);
    CHECK_F(g_frames[2].modelling.at.z, -3.0f);
    CHECK(g_updatedMatrices.size() == 1);
    CHECK(g_updatedFrames.size() == 1);
    AddAnExtraDirectionalLight(kWorld, 0.0f, 1.0f, 0.0f, 0.2f,
                               0.2f, 0.2f);
    CHECK(NumExtraDirLightsInWorld == 2);
    CHECK_F(LightStrengths[1], 0.2f);
    // Weaker than both: rejected, nothing changes.
    const size_t callsBefore = g_colourCalls.size();
    AddAnExtraDirectionalLight(kWorld, 0.0f, 1.0f, 0.0f, 0.1f,
                               0.1f, 0.1f);
    CHECK(g_colourCalls.size() == callsBefore);
    CHECK(NumExtraDirLightsInWorld == 2);
    // Stronger than weakest (slot 1): replaces it, count stays.
    AddAnExtraDirectionalLight(kWorld, 0.0f, 0.0f, 1.0f, 0.3f,
                               0.0f, 0.0f);
    CHECK(NumExtraDirLightsInWorld == 2);
    CHECK_F(LightStrengths[1], 0.3f);
    CheckLastColour(pExtraDirectionals[1], 0.3f, 0.0f, 0.0f);
    // Indoors the limit is 3.
    CGame::currArea = static_cast<eVisibleArea>(1);
    AddAnExtraDirectionalLight(kWorld, 0.0f, 1.0f, 0.0f, 0.9f,
                               0.0f, 0.0f);
    CHECK(NumExtraDirLightsInWorld == 3);
    CHECK_F(LightStrengths[2], 0.9f);

    // RemoveExtraDirectionalLights.
    RemoveExtraDirectionalLights(kWorld);
    CHECK(g_lights[2].flags == 0 && g_lights[3].flags == 0 &&
          g_lights[4].flags == 0);
    CHECK(NumExtraDirLightsInWorld == 0);

    // SetAmbientAndDirectionalColours / ReSet.
    Reset();
    SetAmbientAndDirectionalColours(0.5f);
    CHECK(g_colourCalls.size() == 2);
    CHECK_F(g_colourCalls[0].red, 0.1f);
    CHECK_F(g_colourCalls[1].blue, 0.45f);
    ReSetAmbientAndDirectionalColours();
    CHECK(g_colourCalls[2].colour ==
          &AmbientLightColourForFrame);
    CHECK(g_colourCalls[3].colour ==
          &DirectionalLightColourForFrame);

    // Flashy: bit 8 of the timer selects flash colours.
    Reset();
    CTimer::m_snTimeInMilliseconds = 0x100;
    SetFlashyColours(2.0f);
    CHECK_F(g_colourCalls[0].red, 1.0f);
    CHECK_F(g_colourCalls[1].red, 0.7f);
    CTimer::m_snTimeInMilliseconds = 0x0FF;
    SetFlashyColours(2.0f);
    CHECK_F(g_colourCalls[2].red, 2.0f * 0.75f * 0.2f);
    CHECK_F(g_colourCalls[3].blue, 2.0f * 0.75f * 0.9f);
    CTimer::m_snTimeInMilliseconds = 0x100;
    SetFlashyColours_Mild(2.0f);
    CHECK_F(g_colourCalls[4].red, 0.65f);
    CTimer::m_snTimeInMilliseconds = 0;
    SetFlashyColours_Mild(2.0f);
    CHECK_F(g_colourCalls[6].green, 2.0f * 0.9f * 0.4f);

    // Bright marker colours ignore the argument.
    Reset();
    SetBrightMarkerColours(123.0f);
    CHECK_F(g_colourCalls[0].red, 0.6f);
    CHECK_F(g_colourCalls[1].red, 1.0f);

    // Activate / deactivate directional.
    DeActivateDirectional();
    CHECK(g_lights[1].flags == 0);
    ActivateDirectional();
    CHECK(g_lights[1].flags == 1);

    // Road-group indicator colours, group wraps mod 7.
    Reset();
    SetAmbientColoursToIndicateRoadGroup(1);
    CheckLastColour(pAmbient, 1.0f, 0.0f, 0.0f);
    SetAmbientColoursToIndicateRoadGroup(8);
    CheckLastColour(pAmbient, 1.0f, 0.0f, 0.0f);
    SetAmbientColoursToIndicateRoadGroup(6);
    CheckLastColour(pAmbient, 0.0f, 1.0f, 1.0f);

    // Full ambient / ambient / directional setters.
    Reset();
    SetFullAmbient();
    CHECK(g_colourCalls.back().colour == &FullLight);
    SetAmbientColours();
    CHECK(g_colourCalls.back().colour ==
          &AmbientLightColourForFrame);
    RwRGBAReal custom = {0.11f, 0.22f, 0.33f, 0.44f};
    SetAmbientColours(&custom);
    CHECK(g_colourCalls.back().light == pAmbient);
    CHECK(g_colourCalls.back().colour == &custom);
    SetDirectionalColours(&custom);
    CHECK(g_colourCalls.back().light == pDirect);
    CHECK(g_colourCalls.back().colour == &custom);

    // Peds/cars/objects: brightness added, indoor floor 0.2.
    Reset();
    SetLightColoursForPedsCarsAndObjects(0.5f);
    CHECK_F(g_colourCalls[0].red, 0.01f + 0.1f * 0.5f);
    CHECK_F(g_colourCalls[0].green, 0.02f + 0.3f * 0.5f);
    CHECK_F(g_colourCalls[1].red, 0.7f * 0.5f);
    CGame::currArea = static_cast<eVisibleArea>(1);
    SetLightColoursForPedsCarsAndObjects(0.5f);
    CHECK_F(g_colourCalls[2].red, 0.2f); // floored
    CHECK_F(g_colourCalls[2].green, 0.2f);
    CHECK_F(g_colourCalls[2].blue, 0.03f + 0.5f * 0.5f);

    // Infrared / night vision.
    Reset();
    SetAmbientAndDirectionalColours(0.5f); // static colours set
    StoreAndSetLightsForInfraredVisionHeatObjects();
    CHECK(g_colourCalls[2].colour ==
          &CPostEffects::m_fInfraredVisionHeatObjectCol);
    CHECK(g_colourCalls[3].light == pDirect);
    SetBrightMarkerColours(0.0f); // clobber static colours
    RestoreLightsForInfraredVisionHeatObjects();
    CHECK_F(g_colourCalls[6].red, 0.1f);  // stored ambient
    CHECK_F(g_colourCalls[7].blue, 0.45f); // stored directional
    SetLightsForInfraredVisionHeatObjects();
    CHECK(g_colourCalls[8].colour ==
          &CPostEffects::m_fInfraredVisionHeatObjectCol);
    SetLightsForInfraredVisionDefaultObjects();
    CHECK_F(g_colourCalls[10].blue, 1.0f);
    CHECK_F(g_colourCalls[10].red, 0.0f);
    SetLightsForNightVision();
    CHECK_F(g_colourCalls[12].green, 1.0f);
    CHECK_F(g_colourCalls[12].blue, 0.0f);

    // LightsDestroy: ambient frame survives, others destroyed;
    // null world is a no-op returning null.
    Reset();
    CHECK(LightsDestroy(nullptr) == nullptr);
    CHECK(g_destroyedLights.empty());
    CHECK(LightsDestroy(kWorld) == kWorld);
    CHECK(g_removedLights.size() == 5);
    CHECK(g_destroyedLights.size() == 5);
    CHECK(g_destroyedFrames.size() == 4);
    CHECK(g_destroyedFrames[0] == AsFrame(&g_frames[1]));
    CHECK(pAmbient == nullptr && pDirect == nullptr);
    CHECK(pExtraDirectionals[0] == nullptr &&
          pExtraDirectionals[1] == nullptr &&
          pExtraDirectionals[2] == nullptr);
    // Second destroy with nulls: nothing happens.
    CHECK(LightsDestroy(kWorld) == kWorld);
    CHECK(g_destroyedLights.size() == 5);

    if (failures == 0)
        std::printf("test_lights: all checks passed\n");
    return failures ? 1 : 0;
}
