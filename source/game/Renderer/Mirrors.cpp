#include "Mirrors.h"

#include "../Core/Camera.h" // CCamera, TheCamera (canonical)
#include "CullZones.h"      // CCullZones, CMirrorAttributeZone

#include <cmath>
#include <cstddef>

// CMirrors bodies from the arm64 disassembly (see Mirrors.h).
// External symbols are reached through asm-label declarations
// with their original mangled names; already-reversed callees
// (CCamera/CCullZones/CMatrix/CVector/CrossProduct) go through
// their canonical headers. Render-state numbers are TERAMATI;
// their RwRenderState names are INFERENSI (PostEffects.h enum)
// and deliberately not relied on here.

// File-local statics (specialfx.cpp:5396/5397, DWARF TERAMATI).
static RwIm2DVertex MirrorVertex[4];               // 0xCFE688
static uint16 MirrorIndex[6] = {0, 1, 2, 0, 2, 3}; // 0x88EDA8

// ---- RenderWare / unmapped externals ------------------------------
int32 RwRasterDestroy(RwRaster* raster)
    asm("_Z15RwRasterDestroyP8RwRaster"); // 0x272B24
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 type)
    asm("_Z14RwRasterCreateiiii"); // 0x272E34
int32 RwCameraClear(RwCamera* camera, RwRGBA* colour, int32 mode)
    asm("_Z13RwCameraClearP8RwCameraP6RwRGBAi"); // 0x26D1E8
int32 RsCameraBeginUpdate(RwCamera* camera)
    asm("_Z19RsCameraBeginUpdateP8RwCamera"); // 0x5D48F8
int32 RwCameraEndUpdate(RwCamera* camera)
    asm("_Z17RwCameraEndUpdateP8RwCamera"); // 0x26CF48
float RwIm2DGetNearScreenZ()
    asm("_Z20RwIm2DGetNearScreenZv"); // 0x27D640

enum RwRenderState : int32;    // values passed numerically
enum RwPrimitiveType : int32;  // 3 at every call site here
int32 RwRenderStateSet(RwRenderState state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv"); // 0x27D668
void Im2DRenderQuad(float x1, float y1, float x2, float y2, float z,
                    float rhw, float arg7)
    asm("_Z14Im2DRenderQuadfffffff"); // 0x6DBE74, arg7 name BELUM TERBUKTI
int32 RwIm2DRenderIndexedPrimitive_BUGFIX(RwPrimitiveType type,
                                          RwOpenGLVertex* vertices,
                                          int32 numVertices,
                                          uint16* indices,
                                          int32 numIndices)
    asm("_Z35RwIm2DRenderIndexedPrimitive_BUGFIX15RwPrimitiveType"
        "P14RwOpenGLVertexiPti"); // 0x6F5DD0
void* RwIm3DTransform(RxObjSpace3DVertex* vertices, uint32 numVertices,
                      RwMatrixTag* matrix, uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
int32 RwIm3DRenderIndexedPrimitive(RwPrimitiveType type, uint16* indices,
                                   int32 numIndices)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
int32 RwIm3DEnd() asm("_Z9RwIm3DEndv");

void DefinedState() asm("_Z12DefinedStatev");       // 0x6F4EC4
void RenderScene(bool arg) asm("_Z11RenderSceneb"); // 0x4D85FC
void emu_SetRenderingSphere(float* arg, uint8 enable)
    asm("_Z22emu_SetRenderingSpherePfh"); // 0x252B28
void emu_SetCameraPosition(float* pos)
    asm("_Z21emu_SetCameraPositionPf"); // 0x252B70

// ---- game externals ------------------------------------------------
CVehicle* FindPlayerVehicle(int32 player, bool arg)
    asm("_Z17FindPlayerVehicleib"); // 0x4EFDEC
CPed* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi"); // 0x4EFAE0
void CPed_GetBonePosition(CPed* ped, RwV3d& out, uint32 bone, bool arg)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb"); // 0x59AEE4, reversed
void CVisibilityPlugins_RenderWeaponPedsForPC()
    asm("_ZN18CVisibilityPlugins21RenderWeaponPedsForPCEv"); // reversed
void CBirds_Render() asm("_ZN6CBirds6RenderEv");             // 0x6C1D6C
void CRenderer_ConstructReflectionList()
    asm("_ZN9CRenderer23ConstructReflectionListEv"); // reversed

// CRGBA (Renderer/color.h): ctor external 0x6C5998, no default
// ctor symbol; local copy like TimeCycle.h/PostEffects.h.
struct CRGBA {
    uint8 r, g, b, a;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_);
};
VALIDATE_SIZE(CRGBA, 0x4);

// GlobalScene (skeleton.cpp, Scene 0xC9B370, size 0x10): only
// the RwCamera* at +0x08 is touched here; member name INFERENSI.
struct GlobalScene {
    void* pad00;      // 0x00
    RwCamera* camera; // 0x08
};
VALIDATE_SIZE(GlobalScene, 0x10);
VALIDATE_OFFSET(GlobalScene, camera, 0x8);
extern GlobalScene Scene; // plain symbol "Scene"

// Fx_c::GetFxQuality (Effects/fx.cpp, reversed) on g_fx; the
// full Fx_c layout is in Fx/Fx.h, not included for one call.
extern char ext_g_fx[] asm("g_fx"); // 0xA062A8
int32 Fx_c_GetFxQuality(void* fx)
    asm("_ZN4Fx_c12GetFxQualityEv"); // 0x436160

// MobileSettings::settings[37] (FrontEnd/MobileSettings.h:134,
// Setting size 0x28, value at +0x10, DWARF TERAMATI). This TU
// reads settings[7].value (+0x128); what setting 7 is called
// is BELUM TERBUKTI here.
struct MobileSetting {
    const char* name;        // 0x00
    const char** values;     // 0x08
    int32 value;             // 0x10
    int32 defaultValue;      // 0x14
    int32 min;               // 0x18
    int32 max;               // 0x1C
    bool visible;            // 0x20
    uint8 pad21[3];
    int32 type;              // 0x24
};
VALIDATE_SIZE(MobileSetting, 0x28);
VALIDATE_OFFSET(MobileSetting, value, 0x10);
extern MobileSetting ext_mobileSettings[]
    asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38
static int32 ReflectionSetting() { return ext_mobileSettings[7].value; }

extern uint32 ext_timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
extern bool ext_cutsceneRunning
    asm("_ZN12CCutsceneMgr10ms_runningE"); // 0xBA8925
// CTimeCycle::m_CurrentColours (0xBD75C8, CColourSet in
// Core/TimeCycle.h): sky-top RGB uint16 at +0x24/+0x26/+0x28.
extern uint16 ext_currentColours[]
    asm("_ZN10CTimeCycle16m_CurrentColoursE");
// RwEngineInstance (0x89A358): **it is the current RwCamera*
// (two dereferences TERAMATI in RenderReflBuffer).
extern void* RwEngineInstance;

// CVisibilityPlugins::ms_weaponPedsForPC (0xD28990) is a
// CLinkList<CPed*> (Renderer/VisibilityPlugins.h, not included:
// it pulls a partial CCamera that clashes with Core/Camera.h).
// Only its inlined Clear() is reproduced, on the DWARF layout.
struct WeaponPedLink {
    void* item;           // 0x00
    WeaponPedLink* prev;  // 0x08
    WeaponPedLink* next;  // 0x10
};
struct WeaponPedList {
    WeaponPedLink first;      // 0x00
    WeaponPedLink last;       // 0x18
    WeaponPedLink firstFree;  // 0x30
    WeaponPedLink lastFree;   // 0x48
    void* store;              // 0x60
};
VALIDATE_SIZE(WeaponPedLink, 0x18);
VALIDATE_SIZE(WeaponPedList, 0x68);
VALIDATE_OFFSET(WeaponPedList, last, 0x18);
VALIDATE_OFFSET(WeaponPedList, firstFree, 0x30);
extern WeaponPedList ext_weaponPedsForPC
    asm("_ZN18CVisibilityPlugins18ms_weaponPedsForPCE");

static void ClearWeaponPedsForPC() {
    WeaponPedList& list = ext_weaponPedsForPC;
    while (list.first.next != &list.last) {
        WeaponPedLink* link = list.first.next;
        link->prev->next = link->next;
        link->next->prev = link->prev;
        link->prev = &list.firstFree;
        link->next = list.firstFree.next;
        list.firstFree.next->prev = link;
        list.firstFree.next = link;
    }
}

// TheCamera position, inlined at every call site here:
// m_pMat->t when allocated, else m_transform.m_translate
// (CPlaceable layout, TERAMATI).
static CVector CameraPosition() {
    if (TheCamera.m_pMat)
        return CVector(TheCamera.m_pMat->tx, TheCamera.m_pMat->ty,
                       TheCamera.m_pMat->tz);
    return TheCamera.m_transform.m_translate;
}

static void SetRenderState(int32 state, int32 value) {
    RwRenderStateSet(static_cast<RwRenderState>(state),
                     reinterpret_cast<void*>(
                         static_cast<uintptr_t>(
                             static_cast<uint32>(value))));
}

// Shared tail of BuildCamMatrix / BuildCameraMatrixForScreens:
// the up column (xy,yy,zy) is already stored; normalise it,
// right = normalise(cross((0,0,1), up)), at = cross(up, right).
// Column order/normalise sequence TERAMATI at both sites.
static void FinishCamMatrix(CMatrix& matrix) {
    CVector& right = reinterpret_cast<CVector&>(matrix.xx);
    CVector& up = reinterpret_cast<CVector&>(matrix.xy);
    CVector& at = reinterpret_cast<CVector&>(matrix.xz);
    up.Normalise();
    at = CVector(0.0f, 0.0f, 1.0f);
    right = CrossProduct(at, up);
    right.Normalise();
    at = CrossProduct(up, right);
}

// One screens quad into TempVertexBuffer + immediate render;
// corner order and UVs (0,0)(1,0)(1,1)(0,1), colour white,
// normals untouched (TERAMATI). Also used for the hardcoded
// quad near (216,-42,1003), hence corners as CVector[4].
static void RenderTempQuad(const CVector corners[4]) {
    static const float uv[4][2] = {
        {0.0f, 0.0f}, {1.0f, 0.0f}, {1.0f, 1.0f}, {0.0f, 1.0f}};
    for (int32 i = 0; i < 4; i++) {
        TempVertexBuffer[i].pos = corners[i];
        TempVertexBuffer[i].colour = 0xFFFFFFFFu;
        TempVertexBuffer[i].u = uv[i][0];
        TempVertexBuffer[i].v = uv[i][1];
    }
    // MirrorIndex copy + counters, order TERAMATI (the index
    // copy lands before TempBufferIndicesStored is set).
    for (int32 i = 0; i < 6; i++)
        TempBufferRenderIndexList[i] = MirrorIndex[i];
    TempBufferIndicesStored = 6;
    TempBufferVerticesStored = 4;
    if (RwIm3DTransform(TempVertexBuffer, 4, nullptr, 1)) {
        RwIm3DRenderIndexedPrimitive(
            static_cast<RwPrimitiveType>(3),
            TempBufferRenderIndexList, TempBufferIndicesStored);
        RwIm3DEnd();
    }
}

// ---- CMirrors statics ----------------------------------------------
RwRaster* CMirrors::pBuffer = nullptr;
RwRaster* CMirrors::pZBuffer = nullptr;
RwRaster* CMirrors::reflBuffer[2] = {nullptr, nullptr};
float CMirrors::MirrorV = 0.0f;
CVector CMirrors::MirrorNormal;
int32 CMirrors::TypeOfMirror = 0;
uint32 CMirrors::MirrorFlags = 0;
bool CMirrors::bRenderingReflection = false;
bool CMirrors::d3dRestored = false;

bool bFudgeNow = false;

// Screens8Track .data initial values (TERAMATI from the locked
// build; two 32x12 screens at x=-1331.953 / x=-1479.345).
CScreenDefinition Screens8Track[2] = {
    {{{-1331.953f, -221.898f, 1079.141f, -1331.953f, -189.898f,
     1079.141f, -1331.953f, -189.898f, 1067.141f, -1331.953f,
     -221.898f, 1067.141f}}},
    {{{-1479.345f, -189.969f, 1079.141f, -1479.345f, -221.969f,
     1079.141f, -1479.345f, -221.969f, 1067.141f, -1479.345f,
     -189.969f, 1067.141f}}},
};

// 0x6E4484. Only TypeOfMirror/MirrorFlags are cleared.
void CMirrors::Init() {
    TypeOfMirror = 0;
    MirrorFlags = 0;
}

// 0x6E46B0. reflBuffer is not destroyed (quirk).
void CMirrors::ShutDown() {
    if (pBuffer) {
        RwRasterDestroy(pBuffer);
        pBuffer = nullptr;
    }
    if (pZBuffer) {
        RwRasterDestroy(pZBuffer);
        pZBuffer = nullptr;
    }
}

// 0x6E8B80.
void CMirrors::BeforeConstructRenderList() {
    if (d3dRestored) {
        d3dRestored = false;
        Init(); // inlined in the original
    }

    bool mirror = false;
    bool screens = false;
    CVehicle* vehicle = FindPlayerVehicle(-1, false);
    // m_vehicleType at +0x738 (Vehicles/Vehicle.h); types 3/4
    // (names BELUM TERBUKTI here) suppress mirrors entirely.
    int32 vehicleType =
        vehicle ? *reinterpret_cast<int32*>(
                      reinterpret_cast<char*>(vehicle) + 0x738)
                : 0;
    if (!vehicle ||
        static_cast<uint32>(vehicleType - 3) >= 2) {
        CMirrorAttributeZone* zone =
            CCullZones::FindMirrorAttributesForCoors(
                CameraPosition());
        if (zone) {
            bool visible = true;
            if (zone->Flags & 2) {
                // Both screens are tested even if the first is
                // visible; m_bMirrorActive is cleared before
                // each test (TERAMATI).
                visible = false;
                for (int32 i = 0; i < 2; i++) {
                    const CScreenDefinition& s = Screens8Track[i];
                    CVector centre(
                        (s.x1 + s.x2 + s.x3 + s.x4) * 0.25f,
                        (s.y1 + s.y2 + s.y3 + s.y4) * 0.25f,
                        (s.z1 + s.z2 + s.z3 + s.z4) * 0.25f);
                    TheCamera.m_bMirrorActive = false;
                    if (TheCamera.IsSphereVisible(centre, 8.0f))
                        visible = true;
                }
            }
            if (visible) {
                mirror = true;
                MirrorV = zone->MirrorV;
                MirrorNormal = CVector(zone->MirrorNormalX / 100.0f,
                                       zone->MirrorNormalY / 100.0f,
                                       zone->MirrorNormalZ / 100.0f);
                MirrorFlags =
                    static_cast<uint32>(
                        static_cast<int32>(zone->Flags));
                TypeOfMirror =
                    std::fabs(MirrorNormal.z) > 0.7f ? MIRTYPE_FLOOR
                                                     : MIRTYPE_WALL;
                CreateBuffer();
                screens = (MirrorFlags & 2) != 0;
            }
        }
    }
    if (!mirror) {
        TypeOfMirror = MIRTYPE_NONE;
        MirrorFlags = 0;
    }

    if (screens) {
        // bFudgeNow is not consulted on this path (quirk). The
        // original zero-initialises only m_pRwMat/m_owner of
        // the stack matrix; CMatrix's default ctor here also
        // zeroes the basis/pads, which BuildCameraMatrixForScreens
        // then overwrites except the pads (BELUM TERBUKTI
        // whether DealWithMirror reads them).
        CMatrix matrix;
        BuildCameraMatrixForScreens(&matrix);
        TheCamera.DealWithMirrorBeforeConstructRenderList(
            true, MirrorNormal, MirrorV, &matrix);
        // ~CMatrix runs here, as in the original.
    } else if (!bFudgeNow) {
        TheCamera.DealWithMirrorBeforeConstructRenderList(
            mirror, MirrorNormal, MirrorV, nullptr);
    }
}

// 0x6E8E6C.
void CMirrors::CreateBuffer() {
    if (!pBuffer) {
        int32 depth = Scene.camera->frameBuffer->depth;
        bool created = false;
        if (Fx_c_GetFxQuality(ext_g_fx) >= 1) {
            pBuffer = RwRasterCreate(1024, 512, depth, 5);
            if (pBuffer) {
                pZBuffer = RwRasterCreate(1024, 512, depth, 1);
                if (pZBuffer) {
                    created = true;
                } else {
                    RwRasterDestroy(pBuffer);
                    pBuffer = nullptr;
                }
            }
        }
        if (!created) {
            // No null checks on the fallback (quirk); a stale
            // pZBuffer is overwritten without being destroyed.
            pBuffer = RwRasterCreate(512, 256, depth, 5);
            pZBuffer = RwRasterCreate(512, 256, depth, 1);
        }
    }

    int32 setting = ReflectionSetting();
    int32 size = setting == 3 ? 512 : setting == 2 ? 256 : 0;
    if (size == 0) {
        if (reflBuffer[0]) {
            RwRasterDestroy(reflBuffer[0]);
            RwRasterDestroy(reflBuffer[1]); // unchecked (quirk)
            reflBuffer[0] = nullptr;
            reflBuffer[1] = nullptr;
        }
        return;
    }
    if (reflBuffer[0]) {
        // Height, not width, is compared (square buffer).
        if (reflBuffer[0]->height == size)
            return;
        int32 depth = Scene.camera->frameBuffer->depth;
        RwRasterDestroy(reflBuffer[0]);
        RwRasterDestroy(reflBuffer[1]); // unchecked (quirk)
        reflBuffer[0] = RwRasterCreate(size, size, depth, 5);
        reflBuffer[1] = RwRasterCreate(size, size, depth, 1);
    } else {
        // A stale reflBuffer[1] is overwritten, not destroyed.
        int32 depth = Scene.camera->frameBuffer->depth;
        reflBuffer[0] = RwRasterCreate(size, size, depth, 5);
        reflBuffer[1] = RwRasterCreate(size, size, depth, 1);
    }
}

// 0x6E9010. The screen camera cycles on a 32-second clock:
// second = (timeInMilliseconds / 1000) & 31 (ubfx 5 bits,
// TERAMATI), millisecond remainder from the full quotient.
void CMirrors::BuildCameraMatrixForScreens(CMatrix* matrix) {
    uint32 time = ext_timeInMilliseconds;
    uint32 second = (time / 1000) & 31;
    float ms = static_cast<float>(time % 1000) / 1000.0f;

    if (second <= 3) {
        float x = (static_cast<float>(second) + ms) * 6.0f - 1249.3f;
        matrix->SetTranslateOnly(x, -224.5f, 1064.2f);
        matrix->xy = -1265.4f - x;
        matrix->yy = 17.0f;
        matrix->zy = -11.0f;
    } else if (second >= 10 && second <= 13) {
        matrix->SetTranslateOnly(-1406.4f, -135.3f, 1045.65f);
        matrix->xy = 3.9000244f; // bits 0x40799A00
        matrix->yy = -11.5f;
        matrix->zy = -2.5500488f; // bits 0xC0233400
    } else if (second >= 22 && second <= 25) {
        float t = (static_cast<float>(second - 22) + ms) * 3.0f +
                  1057.3f;
        matrix->SetTranslateOnly(-1479.0f, -290.5f, 1099.54f);
        matrix->xy = 51.0f;
        matrix->yy = 33.7999878f; // bits 0x42073330
        matrix->zy = t - 1099.54f;
    } else {
        // Default: spin in place; no basis finish (quirk).
        matrix->SetRotateZOnly(static_cast<float>(time & 0x3FFF) *
                               0.0003834952f); // 2*pi/16384
        matrix->SetTranslateOnly(-1397.0f, -219.0f, 1054.0f);
        return;
    }
    FinishCamMatrix(*matrix);
}

// 0x6E9244.
void CMirrors::BeforeMainRender() {
    if (TypeOfMirror == MIRTYPE_NONE)
        return;
    RwCamera* camera = Scene.camera;
    RwRaster* savedFrame = camera->frameBuffer;
    RwRaster* savedZ = camera->zBuffer;
    camera->frameBuffer = pBuffer;
    camera->zBuffer = pZBuffer;
    TheCamera.SetCameraUpForMirror();
    CRGBA black(0, 0, 0, 255);
    RwCameraClear(camera, reinterpret_cast<RwRGBA*>(&black), 3);
    camera->viewWindowY = -camera->viewWindowY;
    if (RsCameraBeginUpdate(camera)) {
        bRenderingReflection = true;
        DefinedState();
        RenderScene(true);
        CVisibilityPlugins_RenderWeaponPedsForPC();
        ClearWeaponPedsForPC(); // inlined CLinkList::Clear
        bRenderingReflection = false;
        RwCameraEndUpdate(camera);
        camera->frameBuffer = savedFrame;
        camera->zBuffer = savedZ;
        TheCamera.RestoreCameraAfterMirror();
    }
    // BeginUpdate failure: buffers/viewWindowY stay swapped
    // and RestoreCameraAfterMirror is skipped (quirk).
}

// 0x6E9380.
void CMirrors::RenderReflections() {
    if (ReflectionSetting() < 2)
        return;
    CreateBuffer();
    if (ReflectionSetting() < 2) // re-read, as in the original
        return;
    if (!FindPlayerPed(-1))
        return;
    if (!reflBuffer[0])
        return;

    // Initialised once, from the setting at first reach
    // (guard variable TERAMATI): 40 for setting 2, else 60.
    static float radius = ReflectionSetting() == 2 ? 40.0f : 60.0f;

    TheCamera.SetToSphereMap(radius);
    int32 savedType = TypeOfMirror;
    TypeOfMirror = MIRTYPE_SPHEREMAP;
    RwCamera* camera = Scene.camera;
    RwRaster* savedFrame = camera->frameBuffer;
    RwRaster* savedZ = camera->zBuffer;
    camera->frameBuffer = reflBuffer[0];
    camera->zBuffer = reflBuffer[1];
    emu_SetRenderingSphere(nullptr, 1);

    // Sky-top colour, each channel floored at 64 (unsigned
    // compare, then truncated to uint8 by the ctor call).
    auto channel = [](uint16 v) -> uint8 {
        return static_cast<uint8>(v > 64 ? v : 64);
    };
    CRGBA clear(channel(ext_currentColours[18]),
                channel(ext_currentColours[19]),
                channel(ext_currentColours[20]), 255);
    RwCameraClear(camera, reinterpret_cast<RwRGBA*>(&clear), 3);

    if (!RsCameraBeginUpdate(camera)) {
        emu_SetRenderingSphere(nullptr, 0);
        TheCamera.SetToSphereMap(0.0f);
        // TypeOfMirror stays SPHEREMAP and the camera buffers
        // stay swapped (quirk).
        return;
    }

    float savedFar = camera->farPlane;
    float savedFog = camera->fogPlane;
    camera->farPlane = radius;
    camera->fogPlane = radius * 0.75f;
    bRenderingReflection = true;

    CVector pos;
    if (ext_cutsceneRunning) {
        pos = CameraPosition();
    } else {
        RwV3d bone;
        CPed_GetBonePosition(FindPlayerPed(-1),
                             bone, 4, false); // unchecked (quirk)
        pos = CVector(bone.x, bone.y, bone.z - 2.0f);
    }
    emu_SetCameraPosition(&pos.x);
    DefinedState();
    CRenderer_ConstructReflectionList();
    RenderScene(false);
    CBirds_Render();
    bRenderingReflection = false;
    RwCameraEndUpdate(camera);
    emu_SetRenderingSphere(nullptr, 0);
    camera->frameBuffer = savedFrame;
    camera->zBuffer = savedZ;
    TypeOfMirror = savedType;
    TheCamera.SetToSphereMap(0.0f);
    camera->farPlane = savedFar;
    camera->fogPlane = savedFog;
}

// 0x6E95F4.
void CMirrors::RenderReflBuffer(bool arg) {
    if (!reflBuffer[0] || ReflectionSetting() < 2)
        return;
    RwCamera* camera = *reinterpret_cast<RwCamera**>(RwEngineInstance);
    float width = static_cast<float>(camera->frameBuffer->width);
    float height = static_cast<float>(camera->frameBuffer->height);
    float recipNear = 1.0f / camera->nearPlane;

    SetRenderState(11, 1);
    SetRenderState(10, 2);
    SetRenderState(9, 2);
    RwRenderStateSet(static_cast<RwRenderState>(1), reflBuffer[0]);

    float x1 = width * 0.68f;
    float y1 = height * 0.02f;
    float x2, y2;
    if (arg) {
        x2 = x1; // degenerate quad (quirk)
        y2 = y1;
    } else {
        x2 = width * 0.98f;
        y2 = height * 0.32f;
    }
    Im2DRenderQuad(x1, y1, x2, y2, RwIm2DGetNearScreenZ(),
                   recipNear, 0.0f);
    SetRenderState(11, 6);
    SetRenderState(10, 5);
}

// 0x6E974C.
void CMirrors::RenderMirrorBuffer(bool arg) {
    if (TypeOfMirror == MIRTYPE_NONE)
        return;
    RwCamera* camera = Scene.camera;
    float width = static_cast<float>(camera->frameBuffer->width);
    float height = static_cast<float>(camera->frameBuffer->height);

    DefinedState();
    SetRenderState(9, 2);
    SetRenderState(14, 0);
    SetRenderState(6, 0);
    SetRenderState(8, 0);
    RwRenderStateSet(static_cast<RwRenderState>(1), pBuffer);
    SetRenderState(12, 0);
    SetRenderState(10, 2);
    SetRenderState(11, 1);

    if (!(MirrorFlags & 2) && !bFudgeNow) {
        if (arg)
            return; // states above stay set (quirk)
        // Fullscreen quad, U mirrored: (1,0)(1,1)(0,1)(0,0).
        const float xs[4] = {0.0f, 0.0f, width, width};
        const float ys[4] = {0.0f, height, height, 0.0f};
        const float ss[4] = {1.0f, 1.0f, 0.0f, 0.0f};
        const float ts[4] = {0.0f, 1.0f, 1.0f, 0.0f};
        for (int32 i = 0; i < 4; i++) {
            MirrorVertex[i].x = xs[i];
            MirrorVertex[i].y = ys[i];
            MirrorVertex[i].z = RwIm2DGetNearScreenZ();
            MirrorVertex[i].rhw = 1.0f / camera->nearPlane;
            MirrorVertex[i].colour = 0xFFFFDCDCu;
            MirrorVertex[i].s = ss[i];
            MirrorVertex[i].t = ts[i];
        }
        RwIm2DRenderIndexedPrimitive_BUGFIX(
            static_cast<RwPrimitiveType>(3), MirrorVertex, 4,
            MirrorIndex, 6);
    } else {
        if (!arg)
            return; // states above stay set (quirk)
        SetRenderState(8, 1);
        SetRenderState(6, 1);
        SetRenderState(12, 0);
        SetRenderState(14, 1);
        RenderTempQuad(Screens8Track[0].corner);
        RenderTempQuad(Screens8Track[1].corner);
    }

    // Extra hardcoded quad when the camera is within 50 of
    // (216,-42,1003) (centre/constants TERAMATI).
    CVector camPos = CameraPosition();
    float dx = camPos.x - 216.0f;
    float dy = camPos.y + 42.0f;
    float dz = camPos.z - 1003.0f;
    if (std::sqrt(dx * dx + dy * dy + dz * dz) < 50.0f) {
        SetRenderState(8, 1);
        SetRenderState(12, 0);
        SetRenderState(10, 1);
        SetRenderState(11, 2);
        const CVector quad[4] = {
            {216.0f, -45.0f, 1000.0f},
            {216.0f, -45.0f, 1006.0f},
            {216.0f, -39.0f, 1006.0f},
            {216.0f, -39.0f, 1000.0f},
        };
        RenderTempQuad(quad);
    }

    SetRenderState(14, 0);
    SetRenderState(6, 1);
    SetRenderState(8, 1);
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
    SetRenderState(12, 0);
    SetRenderState(10, 5);
    SetRenderState(11, 6);
}

// 0x6E9CE8.
void CMirrors::BuildCamMatrix(CMatrix* matrix, CVector pos,
                              CVector target) {
    matrix->SetTranslateOnly(pos.x, pos.y, pos.z);
    matrix->xy = target.x - pos.x;
    matrix->yy = target.y - pos.y;
    matrix->zy = target.z - pos.z;
    FinishCamMatrix(*matrix);
}
