// CShadows — reimplemented from the arm64 disassembly of the
// locked target (0x6DD170..0x6E2E1C). Reversed, NOT verified.
// All offsets/constants TERAMATI unless marked otherwise.

#include "Shadows.h"

#include <cmath>
#include <cstring>
#include <initializer_list>

// ---- statics (addresses in Shadows.h) ------------------------------
uint16 CShadows::ShadowsStoredToBeRendered;
CStoredShadow CShadows::asShadowsStored[48];
CPolyBunch CShadows::aPolyBunches[360];
CStaticShadow CShadows::aStaticShadows[48];
CPolyBunch* CShadows::pEmptyBunchList;
CPermanentShadow CShadows::aPermanentShadows[48];

// File-scope statics in the original TU.
static uint16 ShadowIndexList[24]; // 0xCF76B0, filled by Init
// Bukan static: symtab asli global (dynsym), TU lain mengacu
// nama polosnya; salinan static memisahkan state rev.
float MAX_DISTANCE_PED_SHADOWS asm("MAX_DISTANCE_PED_SHADOWS");         // 0xCF76E0
float MAX_DISTANCE_PED_SHADOWS_SQR asm("MAX_DISTANCE_PED_SHADOWS_SQR"); // 0xCF76E4
// COLMISSIONMARKER (0xCEB1B0): TU initializer asli
// (_GLOBAL__sub_I_Shadows.cpp 0x23979C, disasm ab39a4ce)
// memanggil CRGBA ctor (255,0,0,255) pada alamat ini.
// Nama internal _SHADOWS: static COLMISSIONMARKER lain
// ada di Script4Free.cpp; nama duplikat tidak
// diekspor rev_ oleh device-test (globalize count==1),
// jadi seed adapter tidak bisa menunjuk salinan ini.
// volatile: objek asli dynamic-init dan dibaca dari
// memori tiap panggilan; tanpa itu compiler melipat
// {255,0,0} jadi konstanta dan membuang storage-nya.
static volatile uint8 COLMISSIONMARKER_SHADOWS[4] = {255, 0, 0,
                                                     255};

// ---- externals (asm-label = original mangled name) -----------------
// Definisi storage TU ini: 12 pointer tekstur bayangan
// berurutan 0xCEB1C0..0xCEB218 (8 B .bss tiap, symtab
// asli); sebelumnya hanya extern di semua TU sehingga
// referensi rev mengikat objek libGTASA.so asli dan
// rev_gpShadowHeadLightsTex adapter tidak ada.
RwTexture* gpShadowCarTex asm("gpShadowCarTex");
RwTexture* gpShadowPedTex asm("gpShadowPedTex");
RwTexture* gpShadowHeliTex asm("gpShadowHeliTex");
RwTexture* gpShadowBikeTex asm("gpShadowBikeTex");
RwTexture* gpShadowBaronTex asm("gpShadowBaronTex");
RwTexture* gpShadowExplosionTex asm("gpShadowExplosionTex");
RwTexture* gpShadowHeadLightsTex asm("gpShadowHeadLightsTex");
RwTexture* gpShadowHeadLightsTex2 asm("gpShadowHeadLightsTex2");
RwTexture* gpBloodPoolTex asm("gpBloodPoolTex");
RwTexture* gpHandManTex asm("gpHandManTex");
RwTexture* gpCrackedGlassTex asm("gpCrackedGlassTex");
RwTexture* gpPostShadowTex asm("gpPostShadowTex");

extern char TheCamera[] asm("TheCamera");
extern bool ext_ms_running asm("_ZN12CCutsceneMgr10ms_runningE");
extern char ext_settings[] asm("_ZN14MobileSettings8settingsE");
extern char ext_colours[] asm("_ZN10CTimeCycle16m_CurrentColoursE");
extern int32 ext_storedValue asm("_ZN10CTimeCycle20m_CurrentStoredValueE");
extern CVector ext_vectorToSun[] asm("_ZN10CTimeCycle13m_VectorToSunE");
extern float ext_shadowSideX[] asm("_ZN10CTimeCycle14m_fShadowSideXE");
extern float ext_shadowSideY[] asm("_ZN10CTimeCycle14m_fShadowSideYE");
extern uint8 ext_currArea asm("_ZN5CGame8currAreaE");
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint32 ext_frameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern float ext_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern char ext_sectors[] asm("_ZN6CWorld11ms_aSectorsE");
extern uint16 ext_scanCode asm("_ZN6CWorld19ms_nCurrentScanCodeE");
extern void* ext_modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern float ext_dnBalance
    asm("_ZN25CCustomBuildingDNPipeline17m_fDNBalanceParamE");
extern float ext_foggyness asm("_ZN8CWeather9FoggynessE");
extern int32 ext_numLights asm("_ZN12CPointLights9NumLightsE");
extern char ext_aLights[] asm("_ZN12CPointLights7aLightsE");
extern char gFireManager[] asm("gFireManager");
extern char g_realTimeShadowMan[] asm("g_realTimeShadowMan");

extern int32 TempBufferIndicesStored asm("TempBufferIndicesStored");
extern int32 TempBufferVerticesStored asm("TempBufferVerticesStored");
extern uint16 TempBufferRenderIndexList[]
    asm("TempBufferRenderIndexList");
// TempVertexBuffer: 0x24-byte vertices (pos, pad, colour, u, v).
struct TempVertex {
    float x, y, z;
    uint32 pad0C[3];
    uint32 colour; // 0x18
    float u;       // 0x1C
    float v;       // 0x20
};
VALIDATE_SIZE(TempVertex, 0x24);
extern TempVertex TempVertexBuffer[] asm("TempVertexBuffer");
extern int32 ext_indicesToBeStored
    asm("_ZN12RenderBuffer17IndicesToBeStoredE");
extern int32 ext_verticesToBeStored
    asm("_ZN12RenderBuffer18VerticesToBeStoredE");
void ext_renderStuff() asm("_ZN12RenderBuffer19RenderStuffInBufferEv");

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
void ext_clearScanCodes() asm("_ZN6CWorld14ClearScanCodesEv");
void* ext_getColModel(void*) asm("_ZN7CEntity11GetColModelEv");
void ext_getBonePosition(void*, CVector&, uint32, bool)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
bool ext_isSphereVisible(void*, const CVector&, float)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
void* ext_findPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* ext_findPlayerVehicle(int32, bool) asm("_Z17FindPlayerVehicleib");
CVector ext_findPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
int32 ext_vehicleAppearance(const void*)
    asm("_ZNK8CVehicle20GetVehicleAppearanceEv");
RwTexture* ext_rtGetTexture(void*)
    asm("_ZN15CRealTimeShadow18GetShadowRwTextureEv");
void* ext_rtSetLight(void*, float, float, bool)
    asm("_ZN15CRealTimeShadow18SetLightPropertiesEffb");
void* ext_rtGetCamera(void*) asm("_ZN15CRealTimeShadow15GetShadowCameraEv");
void ext_doShadowThisFrame(void*, void*)
    asm("_ZN22CRealTimeShadowManager17DoShadowThisFrameEP9CPhysical");
CVector ext_crossProduct(const CVector&, const CVector&)
    asm("_Z12CrossProductRK7CVectorS1_");
void ext_allocateMatrix(void*) asm("_ZN10CPlaceable14AllocateMatrixEv");
void ext_updateMatrix(const void*, void*)
    asm("_ZNK16CSimpleTransform12UpdateMatrixEP7CMatrix");
void ext_calcTriPlanes(void*)
    asm("_ZN10CCollision23CalculateTrianglePlanesEP9CColModel");
float ext_distToLine(const CVector*, const CVector*, const CVector*)
    asm("_ZN10CCollision10DistToLineEPK7CVectorS2_S2_");
bool ext_testSphereTriangle(const void*, const CVector*, const void*,
                            const void*)
    asm("_ZN10CCollision18TestSphereTriangleERK10CColSpherePK7CVector"
        "RK12CColTriangleRK17CColTrianglePlane");
void ext_getTrianglePoint(const void*, CVector&, int32)
    asm("_ZNK14CCollisionData16GetTrianglePointER7CVectori");
void ext_startFire(void*, CVector, float, uint8, void*, uint32, int8,
                   uint8)
    asm("_ZN12CFireManager9StartFireE7CVectorfhP7CEntityjah");
void ext_placeMarkerSet(uint64, uint16, CVector&, float, uint8, uint8,
                        uint8, uint8, uint16, float, int16)
    asm("_ZN10C3dMarkers14PlaceMarkerSetEytR7CVectorfhhhhtfs");
void ext_copyToRwMatrix(const void*, void*)
    asm("_ZNK7CMatrix14CopyToRwMatrixEP11RwMatrixTag");
void ext_rwMatrixInvert(void*, const void*)
    asm("_Z14RwMatrixInvertP11RwMatrixTagPKS_");
void ext_rwMatrixScale(void*, const CVector*, int32)
    asm("_Z13RwMatrixScaleP11RwMatrixTagPK5RwV3d15RwOpCombineType");
void ext_rwMatrixTranslate(void*, const CVector*, int32)
    asm("_Z17RwMatrixTranslateP11RwMatrixTagPK5RwV3d15RwOpCombineType");
void ext_transformPoints(CVector*, const CVector*, int32, const void*)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void ext_colSphereSet(void*, float, const CVector&, uint8, uint8, uint8)
    asm("_ZN10CColSphere3SetEfRK7CVectorhhh");
void ext_staticShadowFree(void*) asm("_ZN13CStaticShadow4FreeEv");

// ---- raw-offset accessors ------------------------------------------
template <typename T>
static T& at(void* base, int32 off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T>
static const T& at(const void* base, int32 off) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + off);
}

static int32 settingsQuality() { return at<int32>(ext_settings, 0xD8); }
static uint16 shadowStrength() { return at<uint16>(ext_colours, 0x48); }
static uint16 poleStrength() { return at<uint16>(ext_colours, 0x4C); }

// GetPosition inline: matrix ? matrix+0x30 : entity+8.
static const CVector& entityPos(const void* ent) {
    const char* matrix = at<char*>(ent, 0x18);
    return matrix ? at<CVector>(matrix, 0x30) : at<CVector>(ent, 8);
}
// GetMatrix inline (allocates + updates when missing).
static char* entityMatrix(void* ent) {
    char* matrix = at<char*>(ent, 0x18);
    if (!matrix) {
        ext_allocateMatrix(ent);
        matrix = at<char*>(ent, 0x18);
        ext_updateMatrix(static_cast<char*>(ent) + 8, matrix);
    }
    return matrix;
}
static const CVector& matRight(const char* m) { return at<CVector>(m, 0); }
static const CVector& matUp(const char* m) { return at<CVector>(m, 0x10); }
static const CVector& matAt(const char* m) { return at<CVector>(m, 0x20); }

static void nextScanCode() {
    if (ext_scanCode == 0xFFFF) {
        ext_clearScanCodes();
        ext_scanCode = 1;
    } else {
        ext_scanCode++;
    }
}

// Day/night lighting factor shared by the render paths.
static float lightingFactor(int32 type, uint8 lighting) {
    if (type == 2)
        return 1.0f;
    const float dn = ext_dnBalance;
    const float cap = 0.4f + (1.0f - dn) * 0.6f;
    const float lo = static_cast<float>(lighting & 0xF);
    const float hi = static_cast<float>(lighting >> 4);
    const float f =
        ((1.0f - dn) * ((lo * 0.5f) / 15.0f) +
         dn * ((hi * 0.5f) / 15.0f)) *
            0.7f +
        0.3f;
    return std::fmin(cap, f);
}

static void freeBunches(CStaticShadow& shadow) {
    // Splice the bunch chain onto the head of the empty list
    // (same as CStaticShadow::Free, inlined in the original).
    CPolyBunch* bunch = shadow.pFirstBunch;
    if (bunch) {
        CPolyBunch* tail = bunch;
        while (tail->pNext)
            tail = tail->pNext;
        tail->pNext = CShadows::pEmptyBunchList;
        CShadows::pEmptyBunchList = bunch;
    }
    shadow.ID = 0;
    shadow.pFirstBunch = nullptr;
}

// ---- Init / Shutdown ------------------------------------------------
void CShadows::Init() {
    ext_pushTxd();
    ext_setCurrentTxd(ext_findTxdSlot("particle"), nullptr);
    gpShadowCarTex = ext_textureRead("shad_car", nullptr);
    gpShadowPedTex = ext_textureRead("shad_ped", nullptr);
    gpShadowHeliTex = ext_textureRead("shad_heli", nullptr);
    gpShadowBikeTex = ext_textureRead("shad_bike", nullptr);
    gpShadowBaronTex = ext_textureRead("shad_rcbaron", nullptr);
    gpShadowExplosionTex = ext_textureRead("shad_exp", nullptr);
    gpShadowHeadLightsTex = ext_textureRead("headlight", nullptr);
    gpShadowHeadLightsTex2 = ext_textureRead("headlight1", nullptr);
    gpBloodPoolTex = ext_textureRead("bloodpool_64", nullptr);
    gpHandManTex = ext_textureRead("handman", nullptr);
    gpCrackedGlassTex = ext_textureRead("wincrack_32", nullptr);
    gpPostShadowTex = ext_textureRead("lamp_shad_64", nullptr);
    ext_popTxd();
    for (auto& shadow : aStaticShadows) {
        shadow.ID = 0;
        shadow.pFirstBunch = nullptr;
    }
    static const uint16 indices[24] = {0, 2, 1, 0, 3, 2, 0, 4, 3, 0, 5, 4,
                                       0, 6, 5, 0, 7, 6, 0, 8, 7, 0, 9, 8};
    std::memcpy(ShadowIndexList, indices, sizeof(indices));
    pEmptyBunchList = &aPolyBunches[0];
    for (int32 i = 0; i < 359; i++)
        aPolyBunches[i].pNext = &aPolyBunches[i + 1];
    aPolyBunches[359].pNext = nullptr;
    for (auto& shadow : aPermanentShadows)
        shadow.Type = 0;
}

void CShadows::Shutdown() {
    ext_textureDestroy(gpShadowCarTex);
    ext_textureDestroy(gpShadowPedTex);
    ext_textureDestroy(gpShadowHeliTex);
    ext_textureDestroy(gpShadowBikeTex);
    ext_textureDestroy(gpShadowBaronTex);
    ext_textureDestroy(gpShadowExplosionTex);
    ext_textureDestroy(gpShadowHeadLightsTex);
    ext_textureDestroy(gpShadowHeadLightsTex2);
    ext_textureDestroy(gpBloodPoolTex);
    ext_textureDestroy(gpHandManTex);
    ext_textureDestroy(gpCrackedGlassTex);
    ext_textureDestroy(gpPostShadowTex);
}

// ---- AddPermanentShadow ---------------------------------------------
void CShadows::AddPermanentShadow(uint8 type, RwTexture* tex,
                                 CVector* pos, float forwardX,
                                 float forwardY, float sideX,
                                 float sideY, int16 brightness,
                                 uint8 red, uint8 green, uint8 blue,
                                 float depth, uint32 duration,
                                 float scale) {
    int32 slot = -1;
    for (int32 i = 0; i < 48; i++) {
        if (aPermanentShadows[i].Type == 0) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        // Full: replace the oldest small shadow. The initial
        // "best" index is a leftover register holding
        // aPermanentShadows[47].Type (quirk, TERAMATI).
        int32 best = aPermanentShadows[47].Type;
        uint32 bestTime = 0xFFFFFFFFu;
        for (int32 i = 0; i < 48; i++) {
            const CPermanentShadow& s = aPermanentShadows[i];
            const float f2 = s.ForwardX * s.ForwardX +
                             s.ForwardY * s.ForwardY;
            const float s2 = s.SideX * s.SideX + s.SideY * s.SideY;
            if (f2 >= 0.25f || s2 >= 0.25f)
                continue;
            if (s.StartTime < bestTime) {
                bestTime = s.StartTime;
                best = i;
            }
        }
        if (best >= 48)
            return;
        slot = best;
    }
    CPermanentShadow& s = aPermanentShadows[slot];
    s.Type = type;
    s.pTex = tex;
    s.Coors = *pos;
    s.ForwardX = forwardX;
    s.ForwardY = forwardY;
    s.SideX = sideX;
    s.SideY = sideY;
    s.Brightness = brightness;
    s.Red = red;
    s.Green = green;
    s.Blue = blue;
    s.StartTime = ext_timeMs;
    s.Duration = duration;
    s.ShadowDepth = depth;
    s.TextureScale = scale;
}

// ---- StoreStaticShadow ----------------------------------------------
bool CShadows::StoreStaticShadow(unsigned long long id, uint8 type, RwTexture* tex,
                                 CVector* pos, float forwardX,
                                 float forwardY, float sideX,
                                 float sideY, int16 brightness,
                                 uint8 red, uint8 green, uint8 blue,
                                 float depth, float scale,
                                 float drawDist, bool bFromTree,
                                 float upDist) {
    const CVector& camPos = entityPos(TheCamera);
    const float dx = pos->x - camPos.x;
    const float dy = pos->y - camPos.y;
    const float distSqr = dx * dx + dy * dy;
    if (drawDist != 0.0f) {
        if (distSqr >= drawDist * drawDist)
            return true;
        const float dist = std::sqrt(distSqr);
        if (dist >= 0.75f * drawDist) {
            const float factor =
                1.0f + (-4.0f / drawDist) * (dist - 0.75f * drawDist);
            brightness = static_cast<int16>(
                static_cast<int32>(factor * brightness));
            red = static_cast<uint8>(static_cast<int32>(factor * red));
            green =
                static_cast<uint8>(static_cast<int32>(factor * green));
            blue = static_cast<uint8>(static_cast<int32>(factor * blue));
        }
    }
    int32 slot = -1;
    for (int32 i = 0; i < 48; i++) {
        if (aStaticShadows[i].ID == id && aStaticShadows[i].pFirstBunch) {
            slot = i;
            break;
        }
    }
    if (slot >= 0) {
        CStaticShadow& s = aStaticShadows[slot];
        const float ddx = std::fabs(pos->x - s.Coors.x);
        const float ddy = std::fabs(pos->y - s.Coors.y);
        const bool near = (ddx < upDist && ddy < upDist) ||
                          (ddx < 0.05f && ddy < 0.05f &&
                           std::fabs(pos->z - s.Coors.z) < 2.0f &&
                           s.ForwardX == forwardX &&
                           s.ForwardY == forwardY &&
                           s.SideX == sideX && s.SideY == sideY);
        if (near) {
            s.Type = type;
            s.pTex = tex;
            s.Brightness = brightness;
            s.Red = red;
            s.Green = green;
            s.Blue = blue;
            s.UpdatedThisFrame = 1;
            s.ShadowDepth = depth;
            s.TextureScale = scale;
            s.bFromTree = bFromTree;
            s.TimeAdded = ext_timeMs;
            return true;
        }
        freeBunches(s);
    } else {
        for (int32 i = 0; i < 48; i++) {
            if (!aStaticShadows[i].pFirstBunch) {
                slot = i;
                break;
            }
        }
        if (slot < 0)
            return true;
    }
    CStaticShadow& s = aStaticShadows[slot];
    s.ID = id;
    s.Type = type;
    s.pTex = tex;
    s.Coors = *pos;
    s.ForwardX = forwardX;
    s.ForwardY = forwardY;
    s.SideX = sideX;
    s.SideY = sideY;
    s.Brightness = brightness;
    s.Red = red;
    s.Green = green;
    s.Blue = blue;
    s.ShadowDepth = depth;
    s.TextureScale = scale;
    s.UpdatedThisFrame = 1;
    s.bFromTree = bFromTree;
    s.TimeAdded = ext_timeMs;
    GeneratePolysForStaticShadow(static_cast<int16>(slot));
    return s.pFirstBunch != nullptr;
}

// ---- GeneratePolysForStaticShadow -----------------------------------
void CShadows::GeneratePolysForStaticShadow(int16 index) {
    CStaticShadow& s = aStaticShadows[index];
    const float extX = std::fabs(s.ForwardX) + std::fabs(s.SideX);
    const float extY = std::fabs(s.ForwardY) + std::fabs(s.SideY);
    nextScanCode();
    auto sectorCoord = [](float v) {
        return static_cast<int32>(std::floor(v / 50.0f + 60.0f));
    };
    int32 startX = sectorCoord(s.Coors.x - extX);
    int32 startY = sectorCoord(s.Coors.y - extY);
    int32 endX = sectorCoord(s.Coors.x + extX);
    int32 endY = sectorCoord(s.Coors.y + extY);
    if (startX < 0)
        startX = 0;
    if (startY < 0)
        startY = 0;
    if (endX > 119)
        endX = 119;
    if (endY > 119)
        endY = 119;
    CVector coors = s.Coors;
    for (int32 y = startY; y <= endY; y++) {
        for (int32 x = startX; x <= endX; x++) {
            CPtrList& list = *reinterpret_cast<CPtrList*>(
                ext_sectors + (y * 120 + x) * 16);
            CastShadowSectorList(
                list, s.Coors.x - extX, s.Coors.y - extY,
                s.Coors.x + extX, s.Coors.y + extY, &coors, s.ForwardX,
                s.ForwardY, s.SideX, s.SideY, 0, 0, 0, 0, s.ShadowDepth,
                s.TextureScale, &s.pFirstBunch, &s.lightingMult, 0);
        }
    }
}

// ---- StoreShadowToBeRendered ----------------------------------------
void CShadows::StoreShadowToBeRendered(uint8 type, CVector* pos,
                                       float forwardX, float forwardY,
                                       float sideX, float sideY,
                                       int16 brightness, uint8 red,
                                       uint8 green, uint8 blue) {
    RwTexture* tex;
    uint8 storedType;
    switch (type) {
    case 1: tex = gpShadowCarTex; storedType = 1; break;
    case 2: tex = gpShadowPedTex; storedType = 1; break;
    case 3: tex = gpShadowExplosionTex; storedType = 2; break;
    case 4: tex = gpShadowHeliTex; storedType = 1; break;
    case 5: tex = gpShadowHeadLightsTex; storedType = 2; break;
    case 6: tex = gpBloodPoolTex; storedType = 1; break;
    default: return;
    }
    if (ShadowsStoredToBeRendered > 47)
        return;
    CStoredShadow& s = asShadowsStored[ShadowsStoredToBeRendered++];
    s.Coors = *pos;
    s.ForwardX = forwardX;
    s.ForwardY = forwardY;
    s.SideX = sideX;
    s.SideY = sideY;
    s.ShadowDepth = 1.0f;
    s.TextureScale = 15.0f;
    s.pTex = tex;
    s.pRealTimeShadow = nullptr;
    s.Brightness = brightness;
    s.Type = storedType;
    s.Red = red;
    s.Green = green;
    s.Blue = blue;
    s.m_flags &= 0xFA;
}

void CShadows::StoreShadowToBeRendered(
    uint8 type, RwTexture* tex, CVector* pos, float forwardX,
    float forwardY, float sideX, float sideY, int16 brightness,
    uint8 red, uint8 green, uint8 blue, float depth, bool onWater,
    float scale, CRealTimeShadow* pRealTimeShadow, bool bIsPlayer) {
    if (ShadowsStoredToBeRendered > 47)
        return;
    CStoredShadow& s = asShadowsStored[ShadowsStoredToBeRendered++];
    s.Coors = *pos;
    s.ForwardX = forwardX;
    s.ForwardY = forwardY;
    s.SideX = sideX;
    s.SideY = sideY;
    s.ShadowDepth = depth;
    s.TextureScale = scale;
    s.pTex = tex;
    s.pRealTimeShadow = pRealTimeShadow;
    s.Brightness = brightness;
    s.Type = type;
    s.Red = red;
    s.Green = green;
    s.Blue = blue;
    s.m_flags = static_cast<uint8>((s.m_flags & 0xFA) |
                                   (onWater ? 1 : 0) |
                                   (bIsPlayer ? 4 : 0));
}

// ---- StoreShadowForVehicle ------------------------------------------
void CShadows::StoreShadowForVehicle(CVehicle* vehicle,
                                     VEH_SHD_TYPE type) {
    int32 brightness = shadowStrength();
    if (!brightness)
        return;
    char* veh = reinterpret_cast<char*>(vehicle);
    CVector pos = entityPos(veh);
    const CVector& camPos = entityPos(TheCamera);
    float distSqr = (pos.x - camPos.x) * (pos.x - camPos.x) +
                    (pos.y - camPos.y) * (pos.y - camPos.y);
    if (ext_ms_running) {
        const float f = at<float>(TheCamera, 0xF4);
        distSqr /= f * f * 4.0f;
    }
    const bool high = settingsQuality() == 2;
    float maxDist;
    if (type == VEH_SHD_HELI || type == VEH_SHD_PLANE ||
        type == VEH_SHD_RCBARON)
        maxDist = high ? 256.0f : 144.0f;
    else if (type == VEH_SHD_HUGEPLANE)
        maxDist = high ? 512.0f : 288.0f;
    else
        maxDist = high ? 32.0f : 18.0f;
    if (distSqr >= maxDist * maxDist)
        return;
    if ((type == VEH_SHD_CAR || type == VEH_SHD_BIKE || type > 5) &&
        high) {
        const int32 vehClass = at<int32>(veh, 0x738);
        if (vehClass <= 11 && ((0xE03 >> vehClass) & 1)) {
            ext_doShadowThisFrame(g_realTimeShadowMan, veh);
            return;
        }
    }
    const float dist = std::sqrt(distSqr);
    if (dist >= 0.75f * maxDist) {
        brightness = static_cast<int32>(
            brightness +
            (dist - 0.75f * maxDist) / (-0.25f * maxDist) * brightness);
    }
    const int16 modelIndex = at<int16>(veh, 0x32);
    void* colModel = ext_getColModel(veh);
    const CVector& boundMin = at<CVector>(colModel, 0);
    const CVector& boundMax = at<CVector>(colModel, 0xC);
    float width = boundMax.x - boundMin.x;
    float length = boundMax.y - boundMin.y;
    float shift;
    switch (modelIndex) {
    case 417: case 425: case 447: case 469: case 487: case 497:
        width *= 3.0f; length *= 1.4f; shift = 0.5f; break;
    case 448: case 461: case 462: case 481: case 509: case 510:
    case 521: case 522:
        length *= 1.2f; shift = 0.05f; break;
    case 463: case 468: case 523:
        length *= 1.5f; shift = 0.03f; break;
    case 465: case 501:
        length *= 1.5f; width *= 2.0f; shift = 0.2f; break;
    case 539:
        return;
    default:
        shift = 1.0f; break;
    }
    char* matrix = entityMatrix(veh);
    const CVector right = matRight(matrix);
    const CVector up = matUp(matrix);
    const CVector atVec = matAt(matrix);
    const float shiftAmt = shift * (boundMax.y - 0.5f * length);
    pos.x -= up.x * shiftAmt;
    pos.y -= up.y * shiftAmt;

    RwTexture* tex = gpShadowCarTex;
    float depth = 4.5f;
    switch (type) {
    case VEH_SHD_BIKE: {
        tex = gpShadowBikeTex;
        float s = 1.0f + std::fabs(at<float>(veh, 0x838)) * 5.092958f;
        if ((at<uint8>(veh, 0x5A) & 0xF8) == 0x20 &&
            std::fabs(right.z) > 0.6f)
            s += 4.0f * std::fabs(right.z);
        width *= s;
        break;
    }
    case VEH_SHD_HELI:
        tex = gpShadowHeliTex;
        depth = ext_findPlayerVehicle(-1, false) == veh ? 50.0f : 4.5f;
        break;
    case VEH_SHD_PLANE:
        tex = gpShadowBaronTex;
        brightness = shadowStrength();
        depth = ext_findPlayerVehicle(-1, false) == veh ? 50.0f : 4.5f;
        break;
    case VEH_SHD_RCBARON:
        tex = gpShadowBaronTex;
        length *= 1.5f;
        width *= 2.2f;
        break;
    case VEH_SHD_HUGEPLANE:
        tex = gpShadowBaronTex;
        brightness = shadowStrength();
        depth = ext_findPlayerVehicle(-1, false) == veh ? 50.0f : 4.5f;
        break;
    default:
        break;
    }

    CVector cross = ext_crossProduct(up, CVector(0.0f, 0.0f, 1.0f));
    float dirX = cross.x;
    float dirY = cross.y;
    const float mag = std::sqrt(dirX * dirX + dirY * dirY);
    if (mag < 0.5f) {
        dirX = dirX / mag * 0.5f;
        dirY = dirY / mag * 0.5f;
    }
    if (atVec.z < 0.0f) {
        dirX = -dirX;
        dirY = -dirY;
    }
    float dir2X = atVec.x;
    float dir2Y = up.y;
    if (type == VEH_SHD_HELI) {
        if (std::fabs(right.z) > 0.57f) {
            dirX = atVec.x;
            dirY = atVec.y;
        }
        if (std::fabs(up.z) > 0.57f)
            dir2Y = atVec.y;
    } else if (type == VEH_SHD_BIKE) {
        if (std::fabs(right.z) > 0.6f) {
            dirX = atVec.x;
            dirY = atVec.y;
        }
    }

    const bool isPlayer =
        (at<uint8>(veh, 0x56C) & 0x80) != 0 ||
        ext_findPlayerVehicle(-1, false) == veh;
    if (!isPlayer) {
        const CVector& vel = at<CVector>(veh, 0x68);
        const float speed =
            std::sqrt(vel.x * vel.x + vel.y * vel.y + vel.z * vel.z) *
            ext_timeStep;
        if (speed <= 0.1f) {
            const float sideSign = atVec.z > 0.0f ? 1.0f : -1.0f;
            StoreStaticShadow(
                reinterpret_cast<uint64>(veh + 1), 1, tex, &pos,
                0.5f * length * dir2X, 0.5f * length * dir2Y,
                sideSign * 0.5f * width * dirX,
                sideSign * 0.5f * width * dirY,
                static_cast<int16>(brightness),
                static_cast<uint8>(brightness),
                static_cast<uint8>(brightness),
                static_cast<uint8>(brightness), 4.5f, 1.0f, 0.0f,
                false, 0.05f);
            return;
        }
    }
    if (ShadowsStoredToBeRendered > 47)
        return;
    CStoredShadow& s = asShadowsStored[ShadowsStoredToBeRendered++];
    const float sideSign = atVec.z > 0.0f ? 1.0f : -1.0f;
    s.Coors = pos;
    s.ForwardX = 0.5f * length * dir2X;
    s.ForwardY = 0.5f * length * dir2Y;
    s.SideX = sideSign * 0.5f * width * dirX;
    s.SideY = sideSign * 0.5f * width * dirY;
    s.ShadowDepth = depth;
    s.TextureScale = 1.0f;
    s.pTex = tex;
    s.pRealTimeShadow = nullptr;
    s.Brightness = static_cast<int16>(brightness);
    s.Type = 1;
    s.Red = static_cast<uint8>(brightness);
    s.Green = static_cast<uint8>(brightness);
    s.Blue = static_cast<uint8>(brightness);
    // Quirk: OnWater and bIsPlayer both take isPlayer.
    s.m_flags = static_cast<uint8>((s.m_flags & 0xFA) |
                                   (isPlayer ? 0x05 : 0));
}

// ---- StoreCarLightShadow --------------------------------------------
void CShadows::StoreCarLightShadow(CVehicle* vehicle, int32 idOffset,
                                   RwTexture* tex, CVector* pos,
                                   float forwardX, float forwardY,
                                   float sideX, float sideY,
                                   uint8 red, uint8 green, uint8 blue,
                                   float dist) {
    char* veh = reinterpret_cast<char*>(vehicle);
    const uint8 camIndex = at<uint8>(TheCamera, 0x5F);
    const uint16 mode =
        at<uint16>(TheCamera, camIndex * 0x228 + 0x186);
    if (mode != 1 && mode != 0x25 && !ext_ms_running) {
        if (at<int32>(veh, 0x734) == 9 &&
            ext_findPlayerVehicle(-1, false) == veh &&
            ext_findPlayerPed(-1) != nullptr &&
            at<float>(veh, 0x920) == 0.0f &&
            at<float>(veh, 0x924) == 0.0f)
            return;
    }
    const CVector& camPos = entityPos(TheCamera);
    const float dot = (pos->x - camPos.x) * at<float>(TheCamera, 0xE0) +
                      (pos->y - camPos.y) * at<float>(TheCamera, 0xE4);
    if (dot <= -dist)
        return;
    StoreStaticShadow(
        reinterpret_cast<uint64>(veh + idOffset), 2, tex, pos, forwardX,
        forwardY, sideX, sideY, 0x80, static_cast<uint8>(red),
        static_cast<uint8>(green), static_cast<uint8>(blue), 6.0f, 1.0f,
        0.0f, false, 0.05f);
}

// ---- StoreShadowForPedObject ----------------------------------------
void CShadows::StoreShadowForPedObject(CEntity* entity, float x,
                                       float y, float forwardX,
                                       float forwardY, float sideX,
                                       float sideY) {
    char* ent = reinterpret_cast<char*>(entity);
    CVector pos;
    ext_getBonePosition(ent, pos, 0, false);
    const CVector& camPos = entityPos(TheCamera);
    const float distSqr = (pos.x - camPos.x) * (pos.x - camPos.x) +
                          (pos.y - camPos.y) * (pos.y - camPos.y);
    if (distSqr >= MAX_DISTANCE_PED_SHADOWS_SQR)
        return;
    const bool isPlayer = ext_findPlayerPed(-1) == ent;
    if (!isPlayer &&
        !ext_isSphereVisible(TheCamera, entityPos(ent), 2.0f))
        return;
    int32 brightness = shadowStrength();
    const float dist = std::sqrt(distSqr);
    if (dist >= 0.5f * MAX_DISTANCE_PED_SHADOWS) {
        brightness = static_cast<int32>(
            brightness -
            (dist - 0.5f * MAX_DISTANCE_PED_SHADOWS) /
                (0.5f * MAX_DISTANCE_PED_SHADOWS) * brightness);
    }
    if (ext_currArea != 0) {
        brightness =
            static_cast<int32>(static_cast<int16>(brightness) * 0.65f);
        x *= 0.5f;
        y *= 0.5f;
        forwardX *= 0.75f;
        forwardY *= 0.75f;
        sideX *= 0.75f;
        sideY *= 0.75f;
    }
    pos.x += x;
    pos.y += y;
    if (ShadowsStoredToBeRendered > 47)
        return;
    CStoredShadow& s = asShadowsStored[ShadowsStoredToBeRendered++];
    s.Coors = pos;
    s.ForwardX = forwardX;
    s.ForwardY = forwardY;
    s.SideX = sideX;
    s.SideY = sideY;
    s.ShadowDepth = 1.0f;
    s.TextureScale = 4.0f;
    s.pTex = gpShadowPedTex;
    s.pRealTimeShadow = nullptr;
    s.Brightness = static_cast<int16>(brightness);
    s.Type = 1;
    s.Red = static_cast<uint8>(brightness);
    s.Green = static_cast<uint8>(brightness);
    s.Blue = static_cast<uint8>(brightness);
    s.m_flags = static_cast<uint8>((s.m_flags & 0xFA) |
                                   (isPlayer ? 4 : 0));
}

// ---- StoreRealTimeShadow --------------------------------------------
bool CShadows::StoreRealTimeShadow(CPhysical* physical, float, float,
                                   float, float, float, float) {
    char* phys = reinterpret_cast<char*>(physical);
    char* rt = at<char*>(phys, 0x190);
    if (!rt)
        return false;
    CVector pos = entityPos(phys);
    const bool isPed = (at<uint8>(phys, 0x5A) & 7) == 3;
    if (isPed) {
        CVector bone;
        ext_getBonePosition(phys, bone, 0, false);
        if (bone.z > pos.z)
            pos.z = bone.z;
        pos.z -= 0.85f;
    }
    const bool isPlayer = ext_findPlayerPed(-1) == phys;
    if (!isPlayer &&
        !ext_isSphereVisible(TheCamera, pos,
                             settingsQuality() == 2 ? 6.0f : 2.0f))
        return false;
    const CVector& camPos = entityPos(TheCamera);
    const float dist = std::sqrt((pos.x - camPos.x) * (pos.x - camPos.x) +
                                 (pos.y - camPos.y) * (pos.y - camPos.y));
    int32 brightness = shadowStrength();
    if (dist >= 0.5f * MAX_DISTANCE_PED_SHADOWS) {
        brightness = static_cast<int32>(
            brightness -
            (dist - 0.5f * MAX_DISTANCE_PED_SHADOWS) /
                (0.5f * MAX_DISTANCE_PED_SHADOWS) * brightness);
    }
    const int8 intensity = at<int8>(rt, 9);
    RwTexture* tex = ext_rtGetTexture(rt);
    const CVector& sun = ext_vectorToSun[ext_storedValue];
    float ax = -sun.x;
    float ay = -sun.y;
    float c;
    if (sun.z >= 0.75f) {
        c = -sun.z;
    } else {
        const float len =
            std::sqrt(sun.x * sun.x + sun.y * sun.y + 0.5625f);
        ax /= len;
        ay /= len;
        c = -0.75f;
    }
    const float radToDeg = 180.0f / 3.14159265358979323846f;
    const float angle1 = std::atan2(ax, ay) * radToDeg;
    const float angle2 = std::atan2(ay, c) * radToDeg;
    ext_rtSetLight(rt, angle1, -angle2, true);
    CVector n = at<CVector>(rt, 0x40);
    n.Normalise();
    pos.x += n.x * 1.25f;
    pos.y += n.y * 1.25f;
    const float size = isPed ? 1.5f : 2.25f;
    if (ShadowsStoredToBeRendered > 47)
        return true; // quirk: full table still returns true
    CStoredShadow& s = asShadowsStored[ShadowsStoredToBeRendered++];
    const float len = std::sqrt(n.x * n.x + n.y * n.y);
    const float k = (1.0f + len) / len;
    s.Coors = pos;
    s.ForwardX = n.x * k * -0.5f * size;
    s.ForwardY = -n.y * k * 0.5f * size;
    s.SideX = -n.y / len * 0.5f * size;
    s.SideY = n.x / len * 0.5f * size;
    s.ShadowDepth = 1.0f;
    s.TextureScale = 4.0f;
    s.pTex = tex;
    s.pRealTimeShadow = reinterpret_cast<CRealTimeShadow*>(rt);
    const int32 scaled = static_cast<int32>(
        static_cast<float>(intensity) / 100.0f * brightness);
    s.Brightness = static_cast<int16>(scaled);
    s.Type = 3;
    s.Red = static_cast<uint8>(scaled);
    s.Green = static_cast<uint8>(scaled);
    s.Blue = static_cast<uint8>(scaled);
    s.m_flags &= 0xFA;
    return true;
}

// ---- CalcPedShadowValues --------------------------------------------
void CShadows::CalcPedShadowValues(CVector vec, float* forwardX,
                                   float* forwardY, float* sideX,
                                   float* sideY, float* x, float* y) {
    *forwardX = -vec.x;
    *forwardY = -vec.y;
    const float len =
        std::sqrt(*forwardX * *forwardX + *forwardY * *forwardY);
    const float k = (1.0f + len) / len;
    *forwardX *= k;
    *forwardY *= k;
    *sideX = -vec.y / len;
    *sideY = vec.x / len;
    *x = -vec.x;
    *y = -vec.y;
    // Sequential read-modify-write through the pointers, as in
    // the original (aliasing behaviour preserved).
    *forwardX *= 0.5f;
    *forwardY *= 0.5f;
    *sideX *= 0.5f;
    *sideY *= 0.5f;
    *x *= 0.5f;
    *y *= 0.5f;
}

void CShadows::StoreShadowForTree(CEntity*) {}

// ---- StoreShadowForPole ---------------------------------------------
void CShadows::StoreShadowForPole(CEntity* entity, float x, float y,
                                  float z, float length, float width,
                                  uint32 idOffset) {
    int32 brightness = poleStrength();
    if (!brightness)
        return;
    char* ent = reinterpret_cast<char*>(entity);
    char* matrix = at<char*>(ent, 0x18);
    if (matrix) {
        if (matAt(matrix).z < 0.5f)
            return;
    } else {
        matrix = entityMatrix(ent);
    }
    const CVector right = matRight(matrix);
    const CVector up = matUp(matrix);
    const CVector atVec = matAt(matrix);
    brightness = static_cast<int32>(2.0f * (atVec.z - 0.5f) * brightness);
    CVector pos = entityPos(ent);
    pos.x += right.x * x + up.x * y;
    pos.y += right.y * x + up.y * y;
    pos.z += z;
    const CVector& sun = ext_vectorToSun[ext_storedValue];
    const float forwardX = -0.5f * length * sun.x;
    const float forwardY = -0.5f * length * sun.y;
    const float sideX = ext_shadowSideX[ext_storedValue] * width;
    const float sideY = ext_shadowSideY[ext_storedValue] * width;
    pos.x -= 0.5f * length * sun.x;
    pos.y -= 0.5f * length * sun.y;
    StoreStaticShadow(
        reinterpret_cast<uint64>(ent + idOffset + 0x33), 1,
        gpPostShadowTex, &pos, forwardX, forwardY, sideX, sideY,
        static_cast<int16>(brightness / 3), 0, 0, 0, 9.0f, 1.0f, 40.0f,
        false, 0.0f);
}

// ---- SetRenderModeForShadowType -------------------------------------
void CShadows::SetRenderModeForShadowType(uint8 type) {
    if (type > 8)
        return;
    if ((0x172 >> type) & 1) {
        ext_renderStateSet(10, reinterpret_cast<void*>(5));
        ext_renderStateSet(11, reinterpret_cast<void*>(6));
    } else if (type == 2) {
        ext_renderStateSet(10, reinterpret_cast<void*>(2));
        ext_renderStateSet(11, reinterpret_cast<void*>(2));
    } else if (type == 3) {
        ext_renderStateSet(10, reinterpret_cast<void*>(1));
        ext_renderStateSet(11, reinterpret_cast<void*>(4));
    }
}

// ---- RenderStoredShadows --------------------------------------------
static bool isSpecialShadow(uint8 type, RwTexture* tex) {
    return type == 2 || tex == gpBloodPoolTex ||
           tex == gpShadowHeadLightsTex ||
           tex == gpShadowHeadLightsTex2 || tex == gpShadowExplosionTex;
}

void CShadows::RenderStoredShadows(bool special) {
    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;
    ext_renderStateSet(8, nullptr);
    ext_renderStateSet(6, reinterpret_cast<void*>(1));
    ext_renderStateSet(12, reinterpret_cast<void*>(1));
    ext_renderStateSet(14, nullptr);
    ext_renderStateSet(2, reinterpret_cast<void*>(3));
    ext_renderStateSet(20, reinterpret_cast<void*>(1));
    ext_renderStateSet(30, nullptr);
    ext_renderStateSet(9, reinterpret_cast<void*>(2));
    for (auto& s : asShadowsStored)
        s.m_flags &= 0xFD;
    const bool advanced =
        settingsQuality() == 2 && ext_currArea == 0 && !special;
    const int32 count = ShadowsStoredToBeRendered;
    for (int32 i = 0; i < count; i++) {
        if (asShadowsStored[i].m_flags & 2)
            continue;
        const bool spec =
            isSpecialShadow(asShadowsStored[i].Type,
                            asShadowsStored[i].pTex);
        SetRenderModeForShadowType(asShadowsStored[i].Type);
        ext_renderStateSet(
            1, *reinterpret_cast<void**>(asShadowsStored[i].pTex));
        ext_renderStateSet(2, reinterpret_cast<void*>(3));
        for (int32 j = i; j < count; j++) {
            CStoredShadow& s = asShadowsStored[j];
            if (s.Type != asShadowsStored[i].Type ||
                s.pTex != asShadowsStored[i].pTex)
                continue;
            if (spec != special) {
                s.m_flags |= 2;
                continue;
            }
            float extX = std::fabs(s.ForwardX) + std::fabs(s.SideX);
            float extY = std::fabs(s.ForwardY) + std::fabs(s.SideY);
            char* rt = reinterpret_cast<char*>(s.pRealTimeShadow);
            if (rt) {
                extX += at<float>(rt, 0x4C);
                extY += at<float>(rt, 0x4C);
            }
            nextScanCode();
            int32 brightness, red, green, blue;
            if (advanced) {
                brightness = red = green = blue = 255;
            } else {
                brightness = static_cast<uint16>(s.Brightness);
                red = s.Red;
                green = s.Green;
                blue = s.Blue;
            }
            if (rt && settingsQuality() == 2)
                brightness = brightness * at<int8>(rt, 9) / 100;
            auto sectorCoord = [](float v) {
                return static_cast<int32>(std::floor(v / 50.0f + 60.0f));
            };
            int32 startX = sectorCoord(s.Coors.x - extX);
            int32 startY = sectorCoord(s.Coors.y - extY);
            int32 endX = sectorCoord(s.Coors.x + extX);
            int32 endY = sectorCoord(s.Coors.y + extY);
            if (startX < 0)
                startX = 0;
            if (startY < 0)
                startY = 0;
            if (endX > 119)
                endX = 119;
            if (endY > 119)
                endY = 119;
            CVector coors = s.Coors;
            uint8 lighting; // uninitialised in the original
            for (int32 y = startY; y <= endY; y++) {
                for (int32 x = startX; x <= endX; x++) {
                    CPtrList& list = *reinterpret_cast<CPtrList*>(
                        ext_sectors + (y * 120 + x) * 16);
                    if (rt) {
                        CastRealTimeShadowSectorList(
                            list, s.Coors.x - extX, s.Coors.y - extY,
                            s.Coors.x + extX, s.Coors.y + extY, &coors,
                            s.ForwardX, s.ForwardY, s.SideX, s.SideY,
                            static_cast<int16>(brightness),
                            static_cast<uint8>(red),
                            static_cast<uint8>(green),
                            static_cast<uint8>(blue), s.ShadowDepth,
                            s.TextureScale, nullptr,
                            s.pRealTimeShadow, &lighting);
                    } else if (s.m_flags & 4) {
                        CastPlayerShadowSectorList(
                            list, s.Coors.x - extX, s.Coors.y - extY,
                            s.Coors.x + extX, s.Coors.y + extY, &coors,
                            s.ForwardX, s.ForwardY, s.SideX, s.SideY,
                            static_cast<int16>(brightness),
                            static_cast<uint8>(red),
                            static_cast<uint8>(green),
                            static_cast<uint8>(blue), s.ShadowDepth,
                            s.TextureScale, nullptr, &lighting, s.Type);
                    } else {
                        CastShadowSectorList(
                            list, s.Coors.x - extX, s.Coors.y - extY,
                            s.Coors.x + extX, s.Coors.y + extY, &coors,
                            s.ForwardX, s.ForwardY, s.SideX, s.SideY,
                            static_cast<int16>(brightness),
                            static_cast<uint8>(red),
                            static_cast<uint8>(green),
                            static_cast<uint8>(blue), s.ShadowDepth,
                            s.TextureScale, nullptr, &lighting, s.Type);
                    }
                }
            }
            s.m_flags |= 2;
        }
        ext_renderStuff();
    }
    ext_renderStateSet(12, nullptr);
    ext_renderStateSet(8, reinterpret_cast<void*>(1));
    ext_renderStateSet(6, reinterpret_cast<void*>(1));
    ext_renderStateSet(2, reinterpret_cast<void*>(1));
    ext_renderStateSet(20, reinterpret_cast<void*>(2));
    if (special)
        ShadowsStoredToBeRendered = 0;
}

// ---- Cast*ShadowSectorList ------------------------------------------
// CPtrList node: {entity, next}; list head at offset 0.
struct PtrNode {
    char* entity;
    PtrNode* next;
};

enum SectorKind { SECTOR_REALTIME, SECTOR_PLAYER, SECTOR_NORMAL };

static void castSectorList(SectorKind kind, CPtrList& list, float minX,
                           float minY, float maxX, float maxY,
                           CVector* pos, float forwardX, float forwardY,
                           float sideX, float sideY, int16 brightness,
                           uint8 red, uint8 green, uint8 blue,
                           float depth, float scale,
                           CPolyBunch** ppBunch,
                           CRealTimeShadow* pRealTimeShadow,
                           uint8* pLighting, int32 type) {
    PtrNode* node = *reinterpret_cast<PtrNode**>(&list);
    for (; node; node = node->next) {
        char* ent = node->entity;
        if (at<uint16>(ent, 0x48) == ext_scanCode)
            continue;
        at<uint16>(ent, 0x48) = ext_scanCode;
        if (kind == SECTOR_PLAYER) {
            if (!(at<uint8>(ent, 0x28) & 1))
                continue;
        } else {
            if ((at<uint64>(ent, 0x28) & 0x10001) != 1)
                continue;
        }
        const uint8 area = at<uint8>(ent, 0x4B);
        if (area != 13 && area != ext_currArea)
            continue;
        if (kind != SECTOR_REALTIME) {
            char* matrix = entityMatrix(ent);
            if (matAt(matrix).z <= 0.97f)
                continue;
        }
        // Virtual call vtable+0x50 returning CRect by value
        // (name BELUM TERBUKTI).
        struct Rect {
            float left, top, right, bottom;
        };
        using RectFn = Rect (*)(void*);
        void** vtable = at<void**>(ent, 0);
        Rect rect = reinterpret_cast<RectFn>(vtable[0x50 / 8])(ent);
        if (rect.bottom >= maxY || rect.top <= minY ||
            rect.right <= minX || rect.left >= maxX)
            continue;
        void* colModel = at<void*>(
            ext_modelInfoPtrs[at<int16>(ent, 0x32)], 0x30);
        const float entZ = entityPos(ent).z;
        if (pos->z - depth >= entZ + at<CVector>(colModel, 0xC).z ||
            pos->z <= entZ + at<CVector>(colModel, 0).z)
            continue;
        if (kind == SECTOR_REALTIME) {
            CShadows::CastShadowEntityXYZ(
                reinterpret_cast<CEntity*>(ent), pos, forwardX,
                forwardY, sideX, sideY, brightness, red, green, blue,
                depth, scale, ppBunch, pRealTimeShadow, pLighting);
        } else {
            CShadows::CastShadowEntityXY(
                reinterpret_cast<CEntity*>(ent), minX, minY, maxX,
                maxY, pos, forwardX, forwardY, sideX, sideY, brightness,
                red, green, blue, depth, scale, ppBunch, pLighting,
                type);
        }
    }
}

void CShadows::CastRealTimeShadowSectorList(
    CPtrList& list, float minX, float minY, float maxX, float maxY,
    CVector* pos, float forwardX, float forwardY, float sideX,
    float sideY, int16 brightness, uint8 red, uint8 green, uint8 blue,
    float depth, float scale, CPolyBunch** ppBunch,
    CRealTimeShadow* pRealTimeShadow, uint8* pLighting) {
    castSectorList(SECTOR_REALTIME, list, minX, minY, maxX, maxY, pos,
                   forwardX, forwardY, sideX, sideY, brightness, red,
                   green, blue, depth, scale, ppBunch, pRealTimeShadow,
                   pLighting, 0);
}

void CShadows::CastPlayerShadowSectorList(
    CPtrList& list, float minX, float minY, float maxX, float maxY,
    CVector* pos, float forwardX, float forwardY, float sideX,
    float sideY, int16 brightness, uint8 red, uint8 green, uint8 blue,
    float depth, float scale, CPolyBunch** ppBunch, uint8* pLighting,
    int32 type) {
    castSectorList(SECTOR_PLAYER, list, minX, minY, maxX, maxY, pos,
                   forwardX, forwardY, sideX, sideY, brightness, red,
                   green, blue, depth, scale, ppBunch, nullptr,
                   pLighting, type);
}

void CShadows::CastShadowSectorList(
    CPtrList& list, float minX, float minY, float maxX, float maxY,
    CVector* pos, float forwardX, float forwardY, float sideX,
    float sideY, int16 brightness, uint8 red, uint8 green, uint8 blue,
    float depth, float scale, CPolyBunch** ppBunch, uint8* pLighting,
    int32 type) {
    castSectorList(SECTOR_NORMAL, list, minX, minY, maxX, maxY, pos,
                   forwardX, forwardY, sideX, sideY, brightness, red,
                   green, blue, depth, scale, ppBunch, nullptr,
                   pLighting, type);
}

// ---- RenderStaticShadows --------------------------------------------
void CShadows::RenderStaticShadows(bool special) {
    TempBufferIndicesStored = 0;
    TempBufferVerticesStored = 0;
    ext_renderStateSet(8, nullptr);
    ext_renderStateSet(6, reinterpret_cast<void*>(1));
    ext_renderStateSet(12, reinterpret_cast<void*>(1));
    ext_renderStateSet(14, nullptr);
    ext_renderStateSet(30, nullptr);
    ext_renderStateSet(9, reinterpret_cast<void*>(2));
    for (auto& s : aStaticShadows)
        s.bRendered = false;
    for (int32 i = 0; i < 48; i++) {
        if (!aStaticShadows[i].pFirstBunch || aStaticShadows[i].bRendered)
            continue;
        const bool spec = isSpecialShadow(aStaticShadows[i].Type,
                                          aStaticShadows[i].pTex);
        SetRenderModeForShadowType(aStaticShadows[i].Type);
        ext_renderStateSet(
            1, *reinterpret_cast<void**>(aStaticShadows[i].pTex));
        for (int32 j = i; j < 48; j++) {
            CStaticShadow& s = aStaticShadows[j];
            if (!s.pFirstBunch)
                continue;
            if (s.Type != aStaticShadows[i].Type ||
                s.pTex != aStaticShadows[i].pTex)
                continue;
            if (spec != special) {
                s.bRendered = true;
                continue;
            }
            const float factor =
                lightingFactor(s.Type, s.lightingMult);
            const uint32 colour =
                static_cast<uint32>(
                    static_cast<uint8>(static_cast<int32>(factor * s.Red))) |
                (static_cast<uint32>(static_cast<uint8>(
                     static_cast<int32>(factor * s.Green)))
                 << 8) |
                (static_cast<uint32>(static_cast<uint8>(
                     static_cast<int32>(factor * s.Blue)))
                 << 16) |
                (static_cast<uint32>(static_cast<uint8>(
                     static_cast<int32>(s.Brightness *
                                        (1.0f - 0.5f * ext_foggyness))))
                 << 24);
            for (CPolyBunch* bunch = s.pFirstBunch; bunch;
                 bunch = bunch->pNext) {
                const int32 n = bunch->NumPoints;
                if (TempBufferIndicesStored + (3 * n - 6) >= 0x1000)
                    ext_renderStuff();
                if (TempBufferVerticesStored + n >= 0x800)
                    ext_renderStuff();
                ext_indicesToBeStored = 3 * n - 6;
                ext_verticesToBeStored = n;
                const int32 vertexBase = TempBufferVerticesStored;
                for (int32 k = 0; k < n; k++) {
                    TempVertex& v = TempVertexBuffer[vertexBase + k];
                    v.x = bunch->Coors[k].x;
                    v.y = bunch->Coors[k].y;
                    v.z = bunch->Coors[k].z + 0.06f;
                    v.colour = colour;
                    v.u = bunch->nTextureX[k] * 0.005f;
                    v.v = bunch->nTextureY[k] * 0.005f;
                }
                uint16* indices =
                    TempBufferRenderIndexList + TempBufferIndicesStored;
                std::memcpy(indices, ShadowIndexList,
                            (3 * n - 6) * sizeof(uint16));
                for (int32 k = 0; k < 3 * n - 6; k++)
                    indices[k] = static_cast<uint16>(indices[k] +
                                                     vertexBase);
                TempBufferIndicesStored += 3 * n - 6;
                TempBufferVerticesStored += n;
            }
            s.bRendered = true;
        }
        ext_renderStuff();
    }
    ext_renderStateSet(12, nullptr);
    ext_renderStateSet(8, reinterpret_cast<void*>(1));
}

// ---- AffectColourWithLighting ---------------------------------------
void CShadows::AffectColourWithLighting(uint8 type, uint8 lighting,
                                        uint8 red, uint8 green,
                                        uint8 blue, uint8* outRed,
                                        uint8* outGreen,
                                        uint8* outBlue) {
    const float factor = lightingFactor(type, lighting);
    *outRed = static_cast<uint8>(static_cast<int32>(factor * red));
    *outGreen = static_cast<uint8>(static_cast<int32>(factor * green));
    *outBlue = static_cast<uint8>(static_cast<int32>(factor * blue));
}

// ---- CastShadowEntityXY ---------------------------------------------
void CShadows::CastShadowEntityXY(CEntity* entity, float, float, float,
                                  float, CVector* pos, float forwardX,
                                  float forwardY, float sideX,
                                  float sideY, int16 brightness,
                                  uint8 red, uint8 green, uint8 blue,
                                  float depth, float scale,
                                  CPolyBunch** ppBunch, uint8* pLighting,
                                  int32 type) {
    char* ent = reinterpret_cast<char*>(entity);
    void* colModel =
        at<void*>(ext_modelInfoPtrs[at<int16>(ent, 0x32)], 0x30);
    char* colData = at<char*>(colModel, 0x30);
    if (!colData)
        return;
    if (at<uint16>(colData, 4) == 0)
        return;
    ext_calcTriPlanes(colModel);

    char* matrix = entityMatrix(ent);
    const CVector right = matRight(matrix);
    const CVector up = matUp(matrix);
    const CVector entPos = entityPos(ent);
    const float fwdLx = right.x * forwardX + right.y * forwardY;
    const float fwdLy = up.x * forwardX + up.y * forwardY;
    const float sideLx = right.x * sideX + right.y * sideY;
    const float sideLy = up.x * sideX + up.y * sideY;
    const float dx = pos->x - entPos.x;
    const float dy = pos->y - entPos.y;
    const float cx = right.x * dx + right.y * dy;
    const float cy = up.x * dx + up.y * dy;
    // Static clip buffers in the original (List/Texture/Points);
    // exact sizes BELUM TERBUKTI, 20 points is ample (max 7 out).
    static CVector List[20];
    static CVector Texture[20];
    static CVector Points[4];
    Points[0] = CVector(cx + fwdLx - sideLx, cy + fwdLy - sideLy, 0.0f);
    Points[1] = CVector(cx + fwdLx + sideLx, cy + fwdLy + sideLy, 0.0f);
    Points[2] = CVector(cx - fwdLx + sideLx, cy - fwdLy + sideLy, 0.0f);
    Points[3] = CVector(cx - fwdLx - sideLx, cy - fwdLy - sideLy, 0.0f);
    float minX = Points[0].x, maxX = Points[0].x;
    float minY = Points[0].y, maxY = Points[0].y;
    for (int32 i = 1; i < 4; i++) {
        if (Points[i].x < minX) minX = Points[i].x;
        if (Points[i].x > maxX) maxX = Points[i].x;
        if (Points[i].y < minY) minY = Points[i].y;
        if (Points[i].y > maxY) maxY = Points[i].y;
    }
    const float dz = pos->z - entPos.z;
    const float depthLimit = dz - depth;

    const bool hasGroups = (at<uint8>(colData, 7) & 2) != 0;
    int32 groups = 1;
    if (hasGroups) {
        groups = at<int32>(at<char*>(colData, 0x50), 0);
        if (groups < 1)
            return;
    }
    for (int32 g = 0; g < groups; g++) {
        int32 triStart = 0;
        int32 triEnd = at<uint16>(colData, 4) - 1;
        if (hasGroups) {
            // Group array pointer is an end pointer: group g
            // lives at base - (g+1)*0x1C (quirk, TERAMATI).
            const char* grp =
                at<char*>(colData, 0x50) - (g + 1) * 0x1C;
            if (maxX <= at<float>(grp, 0) ||
                minX >= at<float>(grp, 0xC) ||
                maxY <= at<float>(grp, 4) ||
                minY >= at<float>(grp, 0x10))
                continue;
            triStart = at<int16>(grp, 0x18);
            triEnd = at<int16>(grp, 0x1A);
        }
        for (int32 i = triStart; i <= triEnd; i++) {
            const char* plane = at<char*>(colData, 0x30) + i * 0x14;
            const CVector normal = at<CVector>(plane, 0);
            if (std::fabs(normal.z) <= 0.1f)
                continue;
            const char* tri = at<char*>(colData, 0x28) + i * 16;
            CVector t[3];
            for (int32 k = 0; k < 3; k++)
                ext_getTrianglePoint(colData, t[k],
                                     at<int32>(tri, k * 4));
            if ((t[0].x <= minX && t[1].x <= minX && t[2].x <= minX) ||
                (t[0].x >= maxX && t[1].x >= maxX && t[2].x >= maxX) ||
                (t[0].y <= minY && t[1].y <= minY && t[2].y <= minY) ||
                (t[0].y >= maxY && t[1].y >= maxY && t[2].y >= maxY) ||
                (t[0].z >= dz && t[1].z >= dz && t[2].z >= dz) ||
                (t[0].z <= depthLimit && t[1].z <= depthLimit &&
                 t[2].z <= depthLimit))
                continue;

            // Clip the quad (+UV) against the triangle edges.
            CVector inPts[10], inUv[10], outPts[10], outUv[10];
            for (int32 k = 0; k < 4; k++)
                inPts[k] = Points[k];
            inUv[0] = CVector(0.0f, 0.0f, 0.0f);
            inUv[1] = CVector(1.0f, 0.0f, 0.0f);
            inUv[2] = CVector(1.0f, 1.0f, 0.0f);
            inUv[3] = CVector(0.0f, 1.0f, 0.0f);
            int32 n = 4;
            for (int32 e = 0; e < 3 && n > 0; e++) {
                const CVector& a = t[e];
                const CVector& b = t[(e + 1) % 3];
                const float edx = b.x - a.x;
                const float edy = b.y - a.y;
                auto value = [&](const CVector& p) {
                    return edx * (p.y - a.y) - edy * (p.x - a.x);
                };
                int32 out = 0;
                int32 state = 0; // 0 start, 1 inside, 2 outside
                const bool firstInside = value(inPts[0]) > 0.0f;
                auto emitIntersect = [&](int32 prev, int32 cur) {
                    const float vp = value(inPts[prev]);
                    const float vc = value(inPts[cur]);
                    const float tt =
                        std::fabs(vp) / (std::fabs(vc) + std::fabs(vp));
                    outPts[out] = CVector(
                        (1.0f - tt) * inPts[prev].x + tt * inPts[cur].x,
                        (1.0f - tt) * inPts[prev].y + tt * inPts[cur].y,
                        0.0f);
                    outUv[out] = CVector(
                        (1.0f - tt) * inUv[prev].x + tt * inUv[cur].x,
                        (1.0f - tt) * inUv[prev].y + tt * inUv[cur].y,
                        0.0f);
                    out++;
                };
                for (int32 k = 0; k < n; k++) {
                    if (value(inPts[k]) > 0.0f) {
                        if (state == 2)
                            emitIntersect(k - 1, k);
                        outPts[out] = inPts[k];
                        outUv[out] = inUv[k];
                        out++;
                        state = 1;
                    } else {
                        if (state == 1)
                            emitIntersect(k - 1, k);
                        state = 2;
                    }
                }
                if ((state == 2 && firstInside) ||
                    (state == 1 && !firstInside))
                    emitIntersect(n - 1, 0);
                n = out;
                for (int32 k = 0; k < n; k++) {
                    inPts[k] = outPts[k];
                    inUv[k] = outUv[k];
                }
            }
            if (n < 3)
                continue;
            for (int32 k = 0; k < n; k++) {
                List[k] = inPts[k];
                Texture[k] = inUv[k];
            }
            const float planeD =
                normal.x * t[0].x + normal.y * t[0].y + normal.z * t[0].z;
            for (int32 k = 0; k < n; k++) {
                const float lz =
                    -((normal.x * List[k].x + normal.y * List[k].y) -
                      planeD) /
                    normal.z;
                const float lx = List[k].x;
                const float ly = List[k].y;
                List[k].x = right.x * lx + up.x * ly + entPos.x;
                List[k].y = right.y * lx + up.y * ly + entPos.y;
                List[k].z = lz + entPos.z;
            }
            *pLighting = at<uint8>(tri, 0xD);
            if (ppBunch) {
                CPolyBunch* bunch = pEmptyBunchList;
                if (!bunch)
                    continue;
                pEmptyBunchList = bunch->pNext;
                bunch->pNext = *ppBunch;
                *ppBunch = bunch;
                bunch->NumPoints = static_cast<int16>(n);
                for (int32 k = 0; k < n; k++) {
                    bunch->Coors[k] = List[k];
                    bunch->nTextureX[k] = static_cast<uint8>(
                        static_cast<int32>(Texture[k].x * 200.0f));
                    bunch->nTextureY[k] = static_cast<uint8>(
                        static_cast<int32>(Texture[k].y * 200.0f));
                }
            } else {
                if (TempBufferIndicesStored + (3 * n - 6) >= 0x1000)
                    ext_renderStuff();
                if (TempBufferVerticesStored + n >= 0x800)
                    ext_renderStuff();
                ext_indicesToBeStored = 3 * n - 6;
                ext_verticesToBeStored = n;
                const float factor = lightingFactor(type, *pLighting);
                const uint32 colour =
                    static_cast<uint32>(static_cast<uint8>(
                        static_cast<int32>(factor * red))) |
                    (static_cast<uint32>(static_cast<uint8>(
                         static_cast<int32>(factor * green)))
                     << 8) |
                    (static_cast<uint32>(static_cast<uint8>(
                         static_cast<int32>(factor * blue)))
                     << 16) |
                    (static_cast<uint32>(
                         static_cast<uint16>(brightness))
                     << 24);
                const int32 vertexBase = TempBufferVerticesStored;
                for (int32 k = 0; k < n; k++) {
                    TempVertex& v = TempVertexBuffer[vertexBase + k];
                    v.x = List[k].x;
                    v.y = List[k].y;
                    v.z = List[k].z + 0.06f;
                    v.colour = colour;
                    v.u = Texture[k].x * scale;
                    v.v = Texture[k].y * scale;
                }
                uint16* indices =
                    TempBufferRenderIndexList + TempBufferIndicesStored;
                std::memcpy(indices, ShadowIndexList,
                            (3 * n - 6) * sizeof(uint16));
                for (int32 k = 0; k < 3 * n - 6; k++)
                    indices[k] = static_cast<uint16>(indices[k] +
                                                     vertexBase);
                TempBufferIndicesStored += 3 * n - 6;
                TempBufferVerticesStored += n;
            }
        }
    }
}

// ---- UpdateStaticShadows --------------------------------------------
void CShadows::UpdateStaticShadows() {
    MAX_DISTANCE_PED_SHADOWS = settingsQuality() == 2 ? 32.0f : 15.0f;
    MAX_DISTANCE_PED_SHADOWS_SQR =
        MAX_DISTANCE_PED_SHADOWS * MAX_DISTANCE_PED_SHADOWS;
    for (auto& s : aStaticShadows) {
        if (s.pFirstBunch && !s.UpdatedThisFrame) {
            if (!s.bFromTree || s.TimeAdded + 5000 < ext_timeMs)
                freeBunches(s);
        }
        s.UpdatedThisFrame = 0;
    }
}

// ---- UpdatePermanentShadows -----------------------------------------
void CShadows::UpdatePermanentShadows() {
    static int32 lastSetting = -1; // 0x88ECFC, init -1 (TERAMATI)
    const int32 setting = settingsQuality();
    if (setting != 0 && setting != lastSetting) {
        const bool dark = setting == 2;
        ext_pushTxd();
        ext_setCurrentTxd(ext_findTxdSlot("particle"), nullptr);
        gpShadowCarTex =
            ext_textureRead(dark ? "shad_car_dark" : "shad_car", nullptr);
        gpShadowPedTex =
            ext_textureRead(dark ? "shad_ped_dark" : "shad_ped", nullptr);
        gpShadowHeliTex = ext_textureRead(
            dark ? "shad_heli_dark" : "shad_heli", nullptr);
        gpShadowBikeTex = ext_textureRead(
            dark ? "shad_bike_dark" : "shad_bike", nullptr);
        gpShadowBaronTex = ext_textureRead(
            dark ? "shad_rcbaron_dark" : "shad_rcbaron", nullptr);
        gpPostShadowTex = ext_textureRead(
            dark ? "lamp_shad_64_dark" : "lamp_shad_64", nullptr);
        ext_popTxd();
        lastSetting = setting;
    }
    for (auto& s : aPermanentShadows) {
        if (s.Type == 0)
            continue;
        const uint32 elapsed = ext_timeMs - s.StartTime;
        if (elapsed >= s.Duration) {
            s.Type = 0;
            continue;
        }
        int32 brightness = s.Brightness;
        int32 red = s.Red, green = s.Green, blue = s.Blue;
        const uint32 fadeStart = (3 * s.Duration) >> 2;
        if (elapsed >= fadeStart) {
            const float factor =
                1.0f - static_cast<float>(elapsed - fadeStart) /
                           static_cast<float>(s.Duration >> 2);
            brightness =
                static_cast<int32>(factor * static_cast<int16>(brightness));
            red = static_cast<int32>(factor * red);
            green = static_cast<int32>(factor * green);
            blue = static_cast<int32>(factor * blue);
        }
        const bool stored = StoreStaticShadow(
            reinterpret_cast<uint64>(&s), s.Type, s.pTex, &s.Coors,
            s.ForwardX, s.ForwardY, s.SideX, s.SideY,
            static_cast<int16>(brightness), static_cast<uint8>(red),
            static_cast<uint8>(green), static_cast<uint8>(blue),
            s.ShadowDepth, 1.0f, 40.0f, false, 0.0f);
        if (!stored && s.Type != 8)
            s.Type = 0;
    }
    if ((ext_frameCounter & 3) != 0)
        return;
    // Oil fire spread, every fourth frame.
    for (int32 i = 0; i < 48; i++) {
        CPermanentShadow& oil = aPermanentShadows[i];
        if (oil.Type != 5)
            continue;
        oil.Type = 6;
        oil.StartTime = ext_timeMs;
        oil.Duration = 2000;
        auto findNearest = [&](bool directional, float dirX, float dirY) {
            int32 best = -1;
            float bestDist = 3.0f;
            for (int32 j = 0; j < 48; j++) {
                const CPermanentShadow& cand = aPermanentShadows[j];
                if (cand.Type != 4 && cand.Type != 8)
                    continue;
                const float dx = cand.Coors.x - oil.Coors.x;
                const float dy = cand.Coors.y - oil.Coors.y;
                const float dz = cand.Coors.z - oil.Coors.z;
                const float dist =
                    std::sqrt(dx * dx + dy * dy + dz * dz);
                if (dist >= bestDist)
                    continue;
                if (directional && dx * dirX + dy * dirY >= 0.0f)
                    continue;
                bestDist = dist;
                best = j;
            }
            return best;
        };
        const int32 first = findNearest(false, 0.0f, 0.0f);
        if (first < 0)
            continue;
        CPermanentShadow& lit = aPermanentShadows[first];
        const float dirX = lit.Coors.x - oil.Coors.x;
        const float dirY = lit.Coors.y - oil.Coors.y;
        lit.Type = 7;
        ext_startFire(gFireManager, lit.Coors, 1.8f, 0, nullptr, 2000, 0,
                      1);
        const int32 second = findNearest(true, dirX, dirY);
        if (second >= 0) {
            CPermanentShadow& lit2 = aPermanentShadows[second];
            lit2.Type = 7;
            ext_startFire(gFireManager, lit2.Coors, 1.8f, 0, nullptr,
                          2000, 0, 1);
        }
    }
    for (auto& s : aPermanentShadows) {
        if (s.Type == 7)
            s.Type = 5;
    }
}

// ---- RemoveOilInArea / GunShotSetsOilOnFire -------------------------
void CShadows::RemoveOilInArea(float minX, float maxX, float minY,
                               float maxY) {
    for (auto& s : aPermanentShadows) {
        if (s.Type != 4 && s.Type != 8)
            continue;
        if (s.Coors.x > minX && s.Coors.x < maxX && s.Coors.y > minY &&
            s.Coors.y < maxY)
            s.Type = 0;
    }
}

void CShadows::GunShotSetsOilOnFire(const CVector* from,
                                    const CVector* to) {
    CVector a = *from;
    CVector b = *to;
    a.z *= 0.27f;
    b.z *= 0.27f;
    int32 best = -1;
    float bestDist = 1.0f;
    for (int32 i = 0; i < 48; i++) {
        const CPermanentShadow& s = aPermanentShadows[i];
        if (s.Type != 4 && s.Type != 8)
            continue;
        CVector oil = s.Coors;
        oil.z *= 0.27f;
        const float dist = ext_distToLine(&a, &b, &oil);
        if (dist < bestDist) {
            bestDist = dist;
            best = i;
        }
    }
    if (best < 0)
        return;
    CPermanentShadow& s = aPermanentShadows[best];
    s.Type = 5;
    ext_startFire(gFireManager, s.Coors, 1.8f, 0, nullptr, 2000, 0, 1);
}

void CShadows::PrintDebugPoly(CVector*, CVector*, CVector*) {}

// ---- RenderExtraPlayerShadows ---------------------------------------
void CShadows::RenderExtraPlayerShadows() {
    const uint16 strength = at<uint16>(ext_colours, 0x4A);
    if (!strength)
        return;
    char* veh = static_cast<char*>(ext_findPlayerVehicle(-1, false));
    if (!veh)
        return;
    if (at<uint16>(veh, 0x32) == 441)
        return;
    if (ext_vehicleAppearance(veh) == 2)
        return;
    const int32 vehType = at<int32>(veh, 0x734);
    if (vehType >= 0 && vehType <= 9 && ((0x320 >> vehType) & 1))
        return;
    if (ext_numLights < 1)
        return;
    for (int32 i = 0; i < ext_numLights; i++) {
        // CPointLights entry, stride 0x38 (TERAMATI offsets).
        char* light = ext_aLights + i * 0x38;
        if (at<uint8>(light, 0x30) != 0)
            continue;
        if (at<uint8>(light, 0x32) == 0)
            continue;
        const CVector& dir = at<CVector>(light, 0x1C);
        if (dir.x == 0.0f && dir.y == 0.0f && dir.z == 0.0f)
            continue;
        const CVector player = ext_findPlayerCoors(-1);
        const CVector& lightPos = at<CVector>(light, 0);
        const float dx = lightPos.x - player.x;
        const float dy = lightPos.y - player.y;
        const float dz = lightPos.z - player.z;
        const float dist = std::sqrt(dx * dx + dy * dy + dz * dz);
        const float radius = at<float>(light, 0x18);
        if (dist >= radius)
            continue;
        const int32 base = (at<int16>(ext_colours, 0x4A) * 5) / 8;
        int32 brightness;
        if (dist < 0.5f * radius) {
            brightness = base;
        } else {
            const float f = (radius - 2.0f * dist) / radius;
            brightness = static_cast<int32>(base - f * base);
        }
        char* playerVeh =
            static_cast<char*>(ext_findPlayerVehicle(-1, false));
        CVector pos = entityPos(playerVeh);
        pos.x -= dx / dist * 1.2f;
        pos.y -= dy / dist * 1.2f;
        void* colModel = ext_getColModel(veh);
        const float halfLength =
            (at<CVector>(colModel, 0xC).y - at<CVector>(colModel, 0).y) *
            0.5f;
        const float width =
            at<CVector>(colModel, 0xC).x - at<CVector>(colModel, 0).x;
        char* matrix = at<char*>(veh, 0x18);
        const CVector right = matRight(matrix);
        const CVector up = matUp(matrix);
        const float shift = halfLength - at<CVector>(colModel, 0xC).y;
        pos.x -= shift * up.x;
        pos.y -= shift * up.y;
        if (ShadowsStoredToBeRendered > 47)
            continue;
        CStoredShadow& s = asShadowsStored[ShadowsStoredToBeRendered++];
        const float sideSign = matAt(matrix).z > 0.0f ? 1.0f : -1.0f;
        s.Coors = pos;
        s.ForwardX = halfLength * up.x;
        s.ForwardY = halfLength * up.y;
        s.SideX = sideSign * width * 0.5f * right.x;
        s.SideY = sideSign * width * 0.5f * right.y;
        s.ShadowDepth = 1.0f;
        s.TextureScale = 4.5f;
        s.pTex = gpShadowCarTex;
        s.pRealTimeShadow = nullptr;
        s.Brightness = static_cast<int16>(brightness);
        s.Type = 1;
        // Red/Green/Blue left untouched (TERAMATI).
        s.m_flags &= 0xFA;
    }
}

void CShadows::TidyUpShadows() {
    for (auto& s : aPermanentShadows)
        s.Type = 0;
}

// ---- RenderIndicatorShadow ------------------------------------------
void CShadows::RenderIndicatorShadow(unsigned long long id, uint8, RwTexture*,
                                     CVector* pos, float forwardX,
                                     float, float, float sideY,
                                     int16) {
    CVector coors = *pos;
    const float size = std::fmax(forwardX, -sideY);
    for (float scale : {0.8f, 0.9f, 1.0f}) {
        ext_placeMarkerSet(id, 1, coors, size * scale,
                           COLMISSIONMARKER_SHADOWS[0],
                           COLMISSIONMARKER_SHADOWS[1],
                           COLMISSIONMARKER_SHADOWS[2], 255, 0x800,
                           0.2f, 0);
    }
}

// ---- CastShadowEntityXYZ --------------------------------------------
void CShadows::CastShadowEntityXYZ(CEntity* entity, CVector* pos,
                                   float forwardX, float forwardY,
                                   float, float, int16 brightness,
                                   uint8, uint8, uint8, float, float,
                                   CPolyBunch**,
                                   CRealTimeShadow* pRealTimeShadow,
                                   uint8*) {
    if (!pRealTimeShadow)
        return;
    char* rt = reinterpret_cast<char*>(pRealTimeShadow);
    char* ent = reinterpret_cast<char*>(entity);
    char* cam = static_cast<char*>(ext_rtGetCamera(rt));
    void* colModel =
        at<void*>(ext_modelInfoPtrs[at<int16>(ent, 0x32)], 0x30);
    char* colData = at<char*>(colModel, 0x30);
    if (!colData)
        return;
    ext_calcTriPlanes(colModel);

    // UV matrix: inverse shadow-camera matrix, scaled/translated
    // into [0,1] texture space.
    alignas(16) char camMatrix[64];
    std::memcpy(camMatrix, at<char*>(at<char*>(cam, 0), 0x20), 64);
    alignas(16) char uvMatrix[64];
    ext_rwMatrixInvert(uvMatrix, camMatrix);
    const float camField = at<float>(cam, 0x90);
    const CVector scaleVec(-0.5f / camField, -0.5f / camField,
                           1.0f / camField);
    ext_rwMatrixScale(uvMatrix, &scaleVec, 2);
    const CVector translateVec(0.5f, 0.5f, 0.0f);
    ext_rwMatrixTranslate(uvMatrix, &translateVec, 2);
    const CVector camAt = at<CVector>(camMatrix, 0x20);

    alignas(16) char entMatrix[64];
    ext_copyToRwMatrix(entityMatrix(ent), entMatrix);
    alignas(16) char entInvMatrix[64];
    ext_rwMatrixInvert(entInvMatrix, entMatrix);

    CVector dir(-forwardX, -forwardY, 0.0f);
    const float mag = dir.NormaliseAndMag();
    CVector center = *pos;
    const float centreShift = mag - 0.5f * at<float>(rt, 0x4C);
    center.x += dir.x * centreShift;
    center.y += dir.y * centreShift;
    center.z += dir.z * centreShift;
    CVector localCenter;
    ext_transformPoints(&localCenter, &center, 1, entInvMatrix);
    alignas(16) char sphere[0x18];
    ext_colSphereSet(sphere, (mag + at<float>(rt, 0x4C)) * 1.15f,
                     localCenter, 0, 0, 255);

    const int32 numTriangles = at<int16>(colData, 4);
    for (int32 i = 0; i < numTriangles; i++) {
        const char* tri = at<char*>(colData, 0x28) + i * 16;
        CVector points[3];
        for (int32 k = 0; k < 3; k++)
            ext_getTrianglePoint(colData, points[k],
                                 at<int32>(tri, k * 4));
        const char* plane = at<char*>(colData, 0x30) + i * 0x14;
        if (!ext_testSphereTriangle(sphere, points, tri, plane))
            continue;
        const CVector normal = at<CVector>(plane, 0);
        for (auto& p : points) {
            p.x += normal.x * 0.028f;
            p.y += normal.y * 0.028f;
            p.z += normal.z * 0.028f;
        }
        CVector world[3];
        ext_transformPoints(world, points, 3, entMatrix);
        if (normal.x * camAt.x + normal.y * camAt.y +
                normal.z * camAt.z >
            0.0f)
            continue;
        CVector lowered[3];
        for (int32 k = 0; k < 3; k++) {
            lowered[k] = CVector(world[k].x + normal.x * -0.028f,
                                 world[k].y + normal.y * -0.028f,
                                 world[k].z + normal.z * -0.028f);
        }
        CVector uv[3];
        ext_transformPoints(uv, lowered, 3, uvMatrix);
        if ((uv[0].z < 0.0f && uv[1].z < 0.0f && uv[2].z < 0.0f) ||
            (uv[0].x < 0.0f && uv[1].x < 0.0f && uv[2].x < 0.0f) ||
            (uv[0].x > 1.0f && uv[1].x > 1.0f && uv[2].x > 1.0f) ||
            (uv[0].y < 0.0f && uv[1].y < 0.0f && uv[2].y < 0.0f) ||
            (uv[0].y > 1.0f && uv[1].y > 1.0f && uv[2].y > 1.0f))
            continue;
        if (TempBufferIndicesStored >= 0xFFD)
            ext_renderStuff();
        if (TempBufferVerticesStored >= 0x7FD)
            ext_renderStuff();
        ext_indicesToBeStored = 3;
        ext_verticesToBeStored = 3;
        // Local flag is always 0 in the original: flat grey.
        const uint32 grey = static_cast<uint8>(brightness);
        const uint32 colour =
            grey | (grey << 8) | (grey << 16) | (grey << 24);
        const int32 vertexBase = TempBufferVerticesStored;
        for (int32 k = 0; k < 3; k++) {
            TempVertex& v = TempVertexBuffer[vertexBase + k];
            v.x = world[k].x;
            v.y = world[k].y;
            v.z = world[k].z;
            v.colour = colour;
            v.u = uv[k].x;
            v.v = uv[k].y;
        }
        uint16* indices =
            TempBufferRenderIndexList + TempBufferIndicesStored;
        indices[0] = static_cast<uint16>(vertexBase);
        indices[1] = static_cast<uint16>(vertexBase + 1);
        indices[2] = static_cast<uint16>(vertexBase + 2);
        TempBufferIndicesStored += 3;
        TempBufferVerticesStored += 3;
    }
}
