// CWaterLevel — reversed from libGTASA.so arm64 disassembly
// 0x6B8688..0x6C0874 (+ IsOnScreen 0x6BB314). Status: reversed, NOT
// yet verified on device. Original TU: Vehicles/WaterLevel.cpp.
//
// External dependencies not yet reversed are declared with asm labels
// (pattern from SurfaceInfos.cpp / Camera.cpp). Already-reversed
// classes are used through their headers: CVector, CVector2D, CTimer,
// CMaths::ms_SinTable, CrossProduct, ColData.
//
// Known conflicts in other files (not touched here): Entity.cpp,
// Automobile.h and Population.cpp carry local placeholder
// `class CWaterLevel` declarations; Camera.cpp/Cam.cpp declare
// `extern float CWaterLevel_ms_WaterFog` (wrong type: ms_WaterFog is
// the 0x348-byte waterFog struct).

#include "WaterLevel.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../Collision/ColPrimitives.h"
#include "../Maths/Maths.h"
#include "Timer.h"

// ------------------------------------------------------------------
// External (not yet reversed) symbols, asm-labelled.
// ------------------------------------------------------------------
// CGame
bool CGame_CanSeeWaterFromCurrArea() asm("_ZN5CGame23CanSeeWaterFromCurrAreaEv");
extern int32 CGame_currArea asm("_ZN5CGame8currAreaE");
// CFileMgr / CFileLoader / CTxdStore
void* CFileMgr_OpenFile(const char* name, const char* mode)
    asm("_ZN8CFileMgr8OpenFileEPKcS1_");
int32 CFileMgr_CloseFile(unsigned long long file)
    asm("_ZN8CFileMgr9CloseFileEy");
char* CFileLoader_LoadLine(unsigned long long file)
    asm("_ZN11CFileLoader8LoadLineEy");
void CTxdStore_PushCurrentTxd() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void CTxdStore_PopCurrentTxd() asm("_ZN9CTxdStore13PopCurrentTxdEv");
int32 CTxdStore_FindTxdSlot(const char* name) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
void CTxdStore_SetCurrentTxd(int32 slot, const char* dbname)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
// RenderWare / emu layer (C++ mangled in the target, not C symbols)
void* RwTextureRead(const char* name, const char* mask)
    asm("_Z13RwTextureReadPKcS0_");
void RwTextureDestroy(void* texture) asm("_Z16RwTextureDestroyP9RwTexture");
void RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
void* RwIm3DTransform(void* vertices, uint32 numVertices, void* matrix,
                      uint32 flags)
    asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void RwIm3DRenderIndexedPrimitive(int32 primType, uint16* indices,
                                  int32 numIndices)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void RwIm3DRenderPrimitive(int32 primType)
    asm("_Z21RwIm3DRenderPrimitive15RwPrimitiveType");
void RwIm3DEnd() asm("_Z9RwIm3DEndv");
void RwV3dTransformPoints(CVector* out, const CVector* in, int32 count,
                          const void* matrix)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void LittleTest() asm("_Z10LittleTestv");
void DefinedState() asm("_Z12DefinedStatev");
void emu_SetWater(uint8 on) asm("_Z12emu_SetWaterh");
void emu_SetWaterTime(float time) asm("_Z16emu_SetWaterTimef");
// CWorldScan / CWorld
// Ledger type is RwV2d* (non-const); CVector2D has the same layout.
void CWorldScan_ScanWorld(CVector2D* points, int32 count,
                          void (*callback)(int32, int32))
    asm("_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE");
// CColPoint layout is only touched at +0x8 (z) and +0x23/+0x24
// (surface/piece bytes) here; the buffer is opaque.
bool CWorld_ProcessVerticalLine(const CVector& pos, float range,
                                void* colPoint, void** entity, bool a,
                                bool b, bool c, bool d, bool e, bool f,
                                void* storedPoly)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbb"
        "bP15CStoredCollPoly");
void CWorld_Add(void* entity) asm("_ZN6CWorld3AddEP7CEntity");
// CWeather / CTimeCycle / CPostEffects globals
extern float CWeather_Wavyness asm("_ZN8CWeather8WavynessE");
extern float CWeather_SunGlare asm("_ZN8CWeather8SunGlareE");
extern float CWeather_UnderWaterness asm("_ZN8CWeather14UnderWaternessE");
extern float CWeather_WaterFogFXControl asm("_ZN8CWeather17WaterFogFXControlE");
extern float CWeather_WindClipped asm("_ZN8CWeather11WindClippedE");
extern char CTimeCycle_m_CurrentColours[]
    asm("_ZN10CTimeCycle16m_CurrentColoursE");
extern float CPostEffects_m_fWaterFXStartUnderWaterness
    asm("_ZN12CPostEffects29m_fWaterFXStartUnderWaternessE");
void CPostEffects_ImmediateModeRenderStatesStore()
    asm("_ZN12CPostEffects30ImmediateModeRenderStatesStoreEv");
void CPostEffects_ImmediateModeRenderStatesSet()
    asm("_ZN12CPostEffects28ImmediateModeRenderStatesSetEv");
void CPostEffects_ImmediateModeRenderStatesReStore()
    asm("_ZN12CPostEffects32ImmediateModeRenderStatesReStoreEv");
void CPostEffects_DrawQuad(float x1, float y1, float x2, float y2, uint8 r,
                           uint8 g, uint8 b, uint8 a, void* raster)
    asm("_ZN12CPostEffects8DrawQuadEffffhhhhP8RwRaster");
// RsGlobal: width/height ints at +0x8/+0xC (TERAMATI in RenderWaterFog)
extern char RsGlobal[] asm("RsGlobal");
// TheCamera: matrix ptr +0x18 (null -> pos at +0x8, else matrix pos
// +0x30), m_pRwCamera +0x930, DistanceToWater +0xE8 and the nearest
// water height +0xEC (name INFERENSI).
extern char TheCamera[] asm("TheCamera");
bool CCamera_IsSphereVisible(const void* camera, const CVector& centre,
                             float radius)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
// Scene: RwCamera* at +0x8; RwCamera viewWindow +0x90, farPlane +0xAC
// (names INFERENSI), near/far at +0xA8/+0xAC in IsOnScreen, frame
// matrix at +0x40.
extern char Scene[] asm("Scene");
// CMatrix ctor/dtor + operator* for IsOnScreen. CMatrix is 0x50 bytes
// in the original (stack frame in IsOnScreen); opaque buffer here.
void CMatrix_ctor(void* self, const void* rwMatrix, bool attach)
    asm("_ZN7CMatrixC1EP11RwMatrixTagb");
void CMatrix_dtor(void* self) asm("_ZN7CMatrixD1Ev");
CVector CMatrix_mulVec(const void* matrix, const CVector& vec)
    asm("_ZmlRK7CMatrixRK7CVector");
// Player / boat / object
void* FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
CVector FindPlayerCoors(int32 player) asm("_Z15FindPlayerCoorsi");
void CBoat_FillBoatList() asm("_ZN5CBoat12FillBoatListEv");
extern void* CBoat_apFrameWakeGeneratingBoats[]
    asm("_ZN5CBoat26apFrameWakeGeneratingBoatsE");
extern float CBoat_WAKE_LIFETIME asm("_ZN5CBoat13WAKE_LIFETIMEE");
void* CEntity_GetColModel(const void* entity) asm("_ZN7CEntity11GetColModelEv");
extern uint16 CObject_nNoTempObjects asm("_ZN7CObject14nNoTempObjectsE");
void* CObject_operatorNew(uint64 size) asm("_ZN7CObjectnwEm");
void CObject_ctor(void* self, int32 modelIndex, bool temp)
    asm("_ZN7CObjectC1Eib");
void CMatrix_UpdateRwMatrix(const void* self, void* rwMatrix)
    asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
void CSimpleTransform_UpdateRwMatrix(const void* self, void* rwMatrix)
    asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
extern uint16 MI_BEACHBALL asm("MI_BEACHBALL");
extern uint16 MI_LOUNGE_WOOD_UP asm("MI_LOUNGE_WOOD_UP");
extern uint16 MI_LOUNGE_TOWEL_UP asm("MI_LOUNGE_TOWEL_UP");
extern uint16 MI_LOUNGE_WOOD_DN asm("MI_LOUNGE_WOOD_DN");
extern uint16 MI_LOTION asm("MI_LOTION");
extern uint16 MI_BEACHTOWEL01 asm("MI_BEACHTOWEL01");
extern uint16 MI_BEACHTOWEL02 asm("MI_BEACHTOWEL02");
extern uint16 MI_BEACHTOWEL03 asm("MI_BEACHTOWEL03");
extern uint16 MI_BEACHTOWEL04 asm("MI_BEACHTOWEL04");
// Wake alpha fade table (floats, at least 5 entries: k and k+1, k<4)
extern float aAlphaFade[] asm("aAlphaFade");

// File-local / shared globals of the original TU (DWARF + symbols).
// TempVertexBuffer vertex stride 0x24: pos +0x0, normal +0xC (never
// written by this TU, stale), colour +0x18, uv +0x1C.
struct TempVertex {
    float x, y, z;
    float nx, ny, nz;
    uint32 colour;
    float u, v;
};
static_assert(sizeof(TempVertex) == 0x24, "TempVertex stride");
extern TempVertex TempVertexBuffer[] asm("TempVertexBuffer");
extern uint16 TempBufferRenderIndexList[] asm("TempBufferRenderIndexList");
extern int32 TempBufferVerticesStored asm("TempBufferVerticesStored");
extern int32 TempBufferIndicesStored asm("TempBufferIndicesStored");
extern uint8 TempColourBufferR[] asm("TempColourBufferR");
extern uint8 TempColourBufferG[] asm("TempColourBufferG");
extern uint8 TempColourBufferB[] asm("TempColourBufferB");
extern int32 TempColourBufferIndex asm("TempColourBufferIndex");
extern int32 DETAILEDWATERDIST asm("DETAILEDWATERDIST"); // .data init 48
extern bool bSplitBigPolys asm("bSplitBigPolys");        // .data init 1
extern CRGBA WaterColor asm("WaterColor");
extern CRGBA WaterColorDebug asm("WaterColorDebug");
extern int32 AlphaMain asm("AlphaMain"); // .data init 160
extern float TextureShiftU asm("TextureShiftU");
extern float TextureShiftV asm("TextureShiftV");
extern float TextureShiftSecondU asm("TextureShiftSecondU");
extern float TextureShiftSecondV asm("TextureShiftSecondV");
extern float TextureShiftHighLightU asm("TextureShiftHighLightU");
extern float TextureShiftHighLightV asm("TextureShiftHighLightV");
extern float CurrentTextureShiftU asm("CurrentTextureShiftU"); // init 0.5
extern float CurrentTextureShiftV asm("CurrentTextureShiftV");
extern float CurrentTextureShiftSecondU asm("CurrentTextureShiftSecondU");
extern float CurrentTextureShiftSecondV asm("CurrentTextureShiftSecondV");
extern CVector VecForWaterNormalCalculation asm("VecForWaterNormalCalculation");
extern int32 CameraRangeMinX asm("CameraRangeMinX");
extern int32 CameraRangeMaxX asm("CameraRangeMaxX");
extern int32 CameraRangeMinY asm("CameraRangeMinY");
extern int32 CameraRangeMaxY asm("CameraRangeMaxY");
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
alignas(16) unsigned char TempVertexBufferStorage[131072]
    asm("TempVertexBuffer"); // 0xCFE6F8 .bss
uint16 TempBufferRenderIndexList[4096]
    asm("TempBufferRenderIndexList"); // 0xD1E6F8 .bss
int32 TempBufferVerticesStored
    asm("TempBufferVerticesStored"); // 0xD206FC .bss
int32 TempBufferIndicesStored
    asm("TempBufferIndicesStored"); // 0xD206F8 .bss
uint8 TempColourBufferR[2048] asm("TempColourBufferR"); // 0xCBD0A0
uint8 TempColourBufferG[2048] asm("TempColourBufferG"); // 0xCBD8A0
uint8 TempColourBufferB[2048] asm("TempColourBufferB"); // 0xCBE0A0
int32 TempColourBufferIndex asm("TempColourBufferIndex"); // 0xCBE8A0
int32 DETAILEDWATERDIST asm("DETAILEDWATERDIST") = 48; // 0x88DF70 .data
bool bSplitBigPolys asm("bSplitBigPolys") = true;      // 0x88DF8C .data
alignas(4) unsigned char WaterColorStorage[4]
    asm("WaterColor"); // 0xCBD098 .bss (CRGBA)
alignas(4) unsigned char WaterColorDebugStorage[4]
    asm("WaterColorDebug"); // 0xCBD09C .bss (CRGBA)
// AlphaMain asli lokal _ZL9AlphaMain 0x88DFBC .data init 160;
// adapter dua-sisi mengacu nama polos.
int32 AlphaMain asm("AlphaMain") = 160;
float TextureShiftU asm("TextureShiftU");             // 0xCBD080 .bss
float TextureShiftV asm("TextureShiftV");             // 0xCBD084 .bss
float TextureShiftSecondU asm("TextureShiftSecondU"); // 0xCBD088 .bss
float TextureShiftSecondV asm("TextureShiftSecondV"); // 0xCBD08C .bss
float TextureShiftHighLightU
    asm("TextureShiftHighLightU"); // 0xCBD090 .bss
float TextureShiftHighLightV
    asm("TextureShiftHighLightV"); // 0xCBD094 .bss
// Pasangan Current* (.data init 0.5f persis, TERAMATI):
// direferensi rev TU ini, kelas yang sama.
float CurrentTextureShiftU asm("CurrentTextureShiftU") = 0.5f;
float CurrentTextureShiftV asm("CurrentTextureShiftV") = 0.5f;
float CurrentTextureShiftSecondU
    asm("CurrentTextureShiftSecondU") = 0.5f;
float CurrentTextureShiftSecondV
    asm("CurrentTextureShiftSecondV") = 0.5f;
alignas(8) unsigned char VecForWaterNormalCalculationStorage[12]
    asm("VecForWaterNormalCalculation"); // 0xCBD05C .bss (CVector)
int32 CameraRangeMinX asm("CameraRangeMinX"); // 0xCBE8A4 .bss
int32 CameraRangeMaxX asm("CameraRangeMaxX"); // 0xCBE8A8 .bss
int32 CameraRangeMinY asm("CameraRangeMinY"); // 0xCBE8AC .bss
int32 CameraRangeMaxY asm("CameraRangeMaxY"); // 0xCBE8B0 .bss

extern void* gpWaterTex asm("gpWaterTex");
extern void* gpSeaBedTex asm("gpSeaBedTex");
extern void* gpWaterWakeTex asm("gpWaterWakeTex");

namespace {
// Statics local to the TU (DWARF file-local).
int32 gWaterFogIndex = 0;
bool gbPlayerIsInsideWaterFog = false;
float fWaterFogInsideFader = 0.0f;
float fWaterFogVolumeLeaveFadeWaitTimer = 0.0f;
// .rodata wave multipliers (TERAMATI).
const float MultX[8] = {1.0f, 0.85f, 0.73f, 0.77f,
                        0.75f, 0.8f,  0.73f, 0.8f};
const float MultY[8] = {0.75f, 0.9f, 0.95f, 0.82f,
                        0.7f,  0.75f, 0.9f, 1.0f};

// Camera position: matrix pos when a matrix exists, else the simple
// transform translation (TERAMATI in several functions).
const CVector& CameraPos() {
    const char* matrix = *reinterpret_cast<char* const*>(TheCamera + 0x18);
    if (!matrix)
        return *reinterpret_cast<const CVector*>(TheCamera + 0x8);
    return *reinterpret_cast<const CVector*>(matrix + 0x30);
}

// Flush the shared temp buffer exactly like the inlined copies in the
// original (RenderAndEmptyRenderBuffer body). Guard is != 0, not > 0:
// all 9 inlined copies in this TU (RenderWater x2, RenderAndEmpty-
// RenderBuffer, RenderBoatWakes, the four OneLayer renderers,
// RenderWakeSegment) test the counter with cbz (TERAMATI ab39a4ce),
// so a negative counter still flushes.
void FlushTempBuffer() {
    if (TempBufferVerticesStored != 0) {
        LittleTest();
        if (RwIm3DTransform(TempVertexBuffer,
                            static_cast<uint32>(TempBufferVerticesStored),
                            nullptr, 1)) {
            RwIm3DRenderIndexedPrimitive(3, TempBufferRenderIndexList,
                                         TempBufferIndicesStored);
            RwIm3DEnd();
        }
    }
    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;
}

// CRenPar interpolation used by every split: Z/Big/Small only, flow
// bytes become 0 (TERAMATI: interpolated values are built from three
// floats with the flow/pad word zeroed). Form: (1-t)*a + t*b with the
// t*b product fused (fmadd in the original).
CRenPar LerpRenPar(const CRenPar& a, const CRenPar& b, float t) {
    const float s = 1.0f - t;
    CRenPar r;
    r.m_Z = s * a.m_Z + t * b.m_Z;
    r.m_BigWaves = s * a.m_BigWaves + t * b.m_BigWaves;
    r.m_SmallWaves = s * a.m_SmallWaves + t * b.m_SmallWaves;
    r.m_FlowX = 0;
    r.m_FlowY = 0;
    r.m_pad[0] = 0;
    r.m_pad[1] = 0;
    return r;
}

// Midpoint average used by RenderFlatWaterRectangle's recursive split
// (0.5*a + 0.5*b, flow zeroed, TERAMATI).
CRenPar AvgRenPar(const CRenPar& a, const CRenPar& b) {
    CRenPar r;
    r.m_Z = 0.5f * a.m_Z + 0.5f * b.m_Z;
    r.m_BigWaves = 0.5f * a.m_BigWaves + 0.5f * b.m_BigWaves;
    r.m_SmallWaves = 0.5f * a.m_SmallWaves + 0.5f * b.m_SmallWaves;
    r.m_FlowX = 0;
    r.m_FlowY = 0;
    r.m_pad[0] = 0;
    r.m_pad[1] = 0;
    return r;
}

float Frac(float v) { return v - std::floor(v); }

// Layer UV setup shared by the flat/high-detail one-layer renderers:
// scale/shift per layer, u/v = frac(pos*scale + shift). Layer values
// other than 0/1 leave scale/shift uninitialised in the original
// (UB quirk, only 0/1 are ever passed); zeros are used here instead.
void LayerUV(int32 layer, int32 x, int32 y, float& scale, float& u,
             float& v) {
    float shiftU = 0.0f, shiftV = 0.0f;
    scale = 0.0f;
    if (layer == 0) {
        scale = 0.08f;
        shiftU = TextureShiftU;
        shiftV = TextureShiftV;
    } else if (layer == 1) {
        scale = 0.04f;
        shiftU = TextureShiftSecondU;
        shiftV = TextureShiftSecondV;
    }
    u = Frac(static_cast<float>(x) * scale + shiftU);
    v = Frac(static_cast<float>(y) * scale + shiftV);
}

uint32 LayerAlpha(int32 layer) {
    if (layer == 0)
        return static_cast<uint32>(AlphaMain) << 24;
    if (layer == 1)
        return 0x5A000000u; // alpha 90
    return 0;
}

uint32 ScaledColour(const CRGBA& col, float factor, uint32 alphaBits) {
    const uint32 r = static_cast<uint32>(static_cast<int32>(
        static_cast<float>(col.r) * factor));
    const uint32 g = static_cast<uint32>(static_cast<int32>(
        static_cast<float>(col.g) * factor));
    const uint32 b = static_cast<uint32>(static_cast<int32>(
        static_cast<float>(col.b) * factor));
    return alphaBits | (b << 16) | (g << 8) | r;
}
} // namespace

// ------------------------------------------------------------------
// Static data (initial values TERAMATI from .data/.bss)
// ------------------------------------------------------------------
int32 CWaterLevel::m_nNumOfWaterTriangles = 0;
int32 CWaterLevel::m_nNumOfWaterQuads = 0;
int32 CWaterLevel::m_nNumOfWaterVertices = 0;
CWaterTriangle CWaterLevel::m_aTriangles[6];
CWaterQuad CWaterLevel::m_aQuads[301];
CWaterVertex CWaterLevel::m_aVertices[1021];
uint16 CWaterLevel::m_QuadsAndTrianglesInEachBlock[12][12];
uint16 CWaterLevel::m_QuadsAndTrianglesList[700];
int32 CWaterLevel::m_ElementsOnQuadsAndTrianglesList = 0;
int32 CWaterLevel::m_NumBlocksOutsideWorldToBeRendered = 0;
int16 CWaterLevel::m_BlocksToBeRenderedOutsideWorldX[70];
int16 CWaterLevel::m_BlocksToBeRenderedOutsideWorldY[70];
float CWaterLevel::m_CurrentFlowX = 0.0f;
float CWaterLevel::m_CurrentFlowY = 0.0f;
float CWaterLevel::m_CurrentDesiredFlowX = 0.0f;
float CWaterLevel::m_CurrentDesiredFlowY = 0.0f;
int32 CWaterLevel::m_nWaterConfiguration = 0;
uint32 CWaterLevel::m_nWaterTimeOffset = 0;
bool CWaterLevel::m_bWaterFog = true;
bool CWaterLevel::m_bWaterFogScript = true;
int32 CWaterLevel::m_WaterFogHourOfDayStart = 4;
int32 CWaterLevel::m_WaterFogHourOfDayEnd = 9;
int32 CWaterLevel::m_WaterFogDensity = 26;
float CWaterLevel::m_fWaterFogHeight = 12.0f;
CRGBA CWaterLevel::m_WaterFogCol = {};
CRGBA CWaterLevel::m_WaterFogInsideCol = {};
float CWaterLevel::m_fWaterFogInsideFadeSpeed = 0.04f;
waterFog CWaterLevel::ms_WaterFog = {};

// ------------------------------------------------------------------
// Data loading / building
// ------------------------------------------------------------------

// 0x6B8688
void CWaterLevel::WaterLevelInitialise() {
    m_nNumOfWaterTriangles = 0;
    m_nNumOfWaterQuads = 0;
    m_nNumOfWaterVertices = 0;
    m_ElementsOnQuadsAndTrianglesList = 0;
    std::memset(m_QuadsAndTrianglesInEachBlock, 0,
                sizeof(m_QuadsAndTrianglesInEachBlock));

    // Quirk (TERAMATI): for a configuration other than 0/1 the
    // filename buffer is left uninitialised in the original.
    char filename[64];
    if (m_nWaterConfiguration == 1)
        std::strcpy(filename, "DATA\\water1.dat");
    else if (m_nWaterConfiguration == 0)
        std::strcpy(filename, "DATA\\water.dat");

    void* file = CFileMgr_OpenFile(filename, "rb");
    m_nNumOfWaterTriangles = 0;
    m_nNumOfWaterQuads = 0;
    m_nNumOfWaterVertices = 0;

    char* line;
    while ((line = CFileLoader_LoadLine(
                reinterpret_cast<unsigned long long>(file))) != nullptr) {
        if (line[0] == '\0' || line[0] == '*' || line[0] == ';' ||
            line[0] == 'p')
            continue;
        // 28 floats = 4 vertices x (x y z flowX flowY big small).
        float f[28];
        int32 flags = 1;
        int32 matched = std::sscanf(
            line,
            "%f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f "
            "%f %f %f %f %f %f %f %f %d",
            &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &f[6], &f[7], &f[8],
            &f[9], &f[10], &f[11], &f[12], &f[13], &f[14], &f[15], &f[16],
            &f[17], &f[18], &f[19], &f[20], &f[21], &f[22], &f[23], &f[24],
            &f[25], &f[26], &f[27], &flags);
        if (matched != 29) {
            flags = 1;
            matched = std::sscanf(
                line,
                "%f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f "
                "%f %f %f %f %f %f %f %f %f %f",
                &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &f[6], &f[7],
                &f[8], &f[9], &f[10], &f[11], &f[12], &f[13], &f[14], &f[15],
                &f[16], &f[17], &f[18], &f[19], &f[20], &f[21], &f[22],
                &f[23], &f[24], &f[25], &f[26], &f[27]);
        }
        if (matched == 29 || matched == 28) {
            // Quirk (TERAMATI): P1's FlowY is taken from vertex 2's
            // flowY slot (f[11]), not vertex 1's (f[4]).
            AddWaterLevelQuad(
                static_cast<int32>(f[0]), static_cast<int32>(f[1]),
                CRenPar(f[2], f[5], f[6],
                        static_cast<int8>(f[3] * 64.0f),
                        static_cast<int8>(f[11] * 64.0f)),
                static_cast<int32>(f[7]), static_cast<int32>(f[8]),
                CRenPar(f[9], f[12], f[13],
                        static_cast<int8>(f[10] * 64.0f),
                        static_cast<int8>(f[11] * 64.0f)),
                static_cast<int32>(f[14]), static_cast<int32>(f[15]),
                CRenPar(f[16], f[19], f[20],
                        static_cast<int8>(f[17] * 64.0f),
                        static_cast<int8>(f[18] * 64.0f)),
                static_cast<int32>(f[21]), static_cast<int32>(f[22]),
                CRenPar(f[23], f[26], f[27],
                        static_cast<int8>(f[24] * 64.0f),
                        static_cast<int8>(f[25] * 64.0f)),
                static_cast<uint32>(flags));
        } else {
            // Quirk (TERAMATI): the triangle sscanf result is not
            // checked; stale/uninitialised values are used on failure.
            flags = 1;
            std::sscanf(line,
                        "%f %f %f %f %f %f %f %f %f %f %f %f %f %f %f %f "
                        "%f %f %f %f %f %d",
                        &f[0], &f[1], &f[2], &f[3], &f[4], &f[5], &f[6],
                        &f[7], &f[8], &f[9], &f[10], &f[11], &f[12], &f[13],
                        &f[14], &f[15], &f[16], &f[17], &f[18], &f[19],
                        &f[20], &flags);
            AddWaterLevelTriangle(
                static_cast<int32>(f[0]), static_cast<int32>(f[1]),
                CRenPar(f[2], f[5], f[6],
                        static_cast<int8>(f[3] * 64.0f),
                        static_cast<int8>(f[4] * 64.0f)),
                static_cast<int32>(f[7]), static_cast<int32>(f[8]),
                CRenPar(f[9], f[12], f[13],
                        static_cast<int8>(f[10] * 64.0f),
                        static_cast<int8>(f[11] * 64.0f)),
                static_cast<int32>(f[14]), static_cast<int32>(f[15]),
                CRenPar(f[16], f[19], f[20],
                        static_cast<int8>(f[17] * 64.0f),
                        static_cast<int8>(f[18] * 64.0f)),
                static_cast<uint32>(flags));
        }
    }
    CFileMgr_CloseFile(reinterpret_cast<unsigned long long>(file));
    FillQuadsAndTrianglesList();

    CTxdStore_PushCurrentTxd();
    CTxdStore_SetCurrentTxd(CTxdStore_FindTxdSlot("particle"), nullptr);
    if (!gpWaterTex)
        gpWaterTex = RwTextureRead("waterclear256", nullptr);
    if (!gpSeaBedTex)
        gpSeaBedTex = RwTextureRead("seabd32", nullptr);
    if (!gpWaterWakeTex)
        gpWaterWakeTex = RwTextureRead("waterwake", nullptr);
    CTxdStore_PopCurrentTxd();
}

// 0x6B98F4
int32 CWaterLevel::AddWaterLevelVertex(int32 X, int32 Y, CRenPar P) {
    if (X > 2999 || X < -2999 || Y > 2999 || Y < -2999) {
        // Out-of-world vertices are clamped and flattened (TERAMATI:
        // +-2999 passes, 3000 is clamped to +-3000).
        if (X > 3000)
            X = 3000;
        if (X < -3000)
            X = -3000;
        if (Y > 3000)
            Y = 3000;
        if (Y < -3000)
            Y = -3000;
        P = CRenPar(0.0f, 1.0f, 0.0f, 0, 0);
    }
    for (int32 i = 0; i < m_nNumOfWaterVertices; i++) {
        if (m_aVertices[i].m_X == X && m_aVertices[i].m_Y == Y &&
            m_aVertices[i].m_P.m_Z == P.m_Z)
            return i;
    }
    // No bounds check against the 1021-entry array in the original.
    const int32 index = m_nNumOfWaterVertices++;
    m_aVertices[index].m_X = static_cast<int16>(X);
    m_aVertices[index].m_Y = static_cast<int16>(Y);
    m_aVertices[index].m_P = P;
    return index;
}

namespace {
void SetPolyFlags(uint16& flagsWord, uint32 flags) {
    // bToBeRendered cleared, bInvisible = !(flags&1),
    // bLimitedDepth = flags&2; upper bits of the low byte preserved,
    // high byte untouched (TERAMATI).
    uint16 low = static_cast<uint16>(flagsWord & 0xF8);
    if (!(flags & 1))
        low = static_cast<uint16>(low | 0x2);
    if (flags & 2)
        low = static_cast<uint16>(low | 0x4);
    flagsWord = static_cast<uint16>((flagsWord & 0xFF00) | low);
}
} // namespace

// 0x6B8C98
void CWaterLevel::AddWaterLevelQuad(int32 X1, int32 Y1, CRenPar P1, int32 X2,
                                    int32 Y2, CRenPar P2, int32 X3, int32 Y3,
                                    CRenPar P3, int32 X4, int32 Y4, CRenPar P4,
                                    uint32 Flags) {
    if ((X1 == X2 && X1 == X3 && X1 == X4) ||
        (Y1 == Y2 && Y1 == Y3 && Y1 == Y4))
        return;
    int32 xs[4] = {X1, X2, X3, X4};
    int32 ys[4] = {Y1, Y2, Y3, Y4};
    int32 idx[4];
    idx[0] = AddWaterLevelVertex(X1, Y1, P1);
    idx[1] = AddWaterLevelVertex(X2, Y2, P2);
    idx[2] = AddWaterLevelVertex(X3, Y3, P3);
    idx[3] = AddWaterLevelVertex(X4, Y4, P4);

    // Stable partition: vertices with Y == Ymin first (Ymin from the
    // smaller of the (1,2)/(3,4) pair minima), then sort each pair by
    // X ascending (TERAMATI).
    const int32 yMinA = ys[0] < ys[1] ? ys[0] : ys[1];
    const int32 yMinB = ys[2] < ys[3] ? ys[2] : ys[3];
    const int32 yMin = yMinA < yMinB ? yMinA : yMinB;
    int32 order[4];
    int32 n = 0;
    for (int32 i = 0; i < 4; i++)
        if (ys[i] == yMin)
            order[n++] = i;
    for (int32 i = 0; i < 4; i++)
        if (ys[i] != yMin)
            order[n++] = i;
    int32 sortedIdx[4], sortedX[4];
    for (int32 i = 0; i < 4; i++) {
        sortedIdx[i] = idx[order[i]];
        sortedX[i] = xs[order[i]];
    }
    for (int32 pair = 0; pair < 4; pair += 2) {
        if (sortedX[pair] > sortedX[pair + 1]) {
            const int32 tx = sortedX[pair];
            sortedX[pair] = sortedX[pair + 1];
            sortedX[pair + 1] = tx;
            // Index is truncated to int16 on swap in the original.
            const int16 ti = static_cast<int16>(sortedIdx[pair]);
            sortedIdx[pair] = sortedIdx[pair + 1];
            sortedIdx[pair + 1] = ti;
        }
    }

    CWaterQuad& quad = m_aQuads[m_nNumOfWaterQuads++];
    quad.Index1 = static_cast<int16>(sortedIdx[0]);
    quad.Index2 = static_cast<int16>(sortedIdx[1]);
    quad.Index3 = static_cast<int16>(sortedIdx[2]);
    quad.Index4 = static_cast<int16>(sortedIdx[3]);
    SetPolyFlags(quad.m_Flags, Flags);
}

// 0x6B8F7C
void CWaterLevel::AddWaterLevelTriangle(int32 X1, int32 Y1, CRenPar P1,
                                        int32 X2, int32 Y2, CRenPar P2,
                                        int32 X3, int32 Y3, CRenPar P3,
                                        uint32 Flags) {
    if ((X1 == X2 && X1 == X3) || (Y1 == Y2 && Y1 == Y3))
        return;
    int32 xs[3] = {X1, X2, X3};
    int32 ys[3] = {Y1, Y2, Y3};
    int32 idx[3];
    idx[0] = AddWaterLevelVertex(X1, Y1, P1);
    idx[1] = AddWaterLevelVertex(X2, Y2, P2);
    idx[2] = AddWaterLevelVertex(X3, Y3, P3);

    // The pair sharing a Y becomes Index1/Index2 (X ascending), the
    // remaining vertex Index3 (TERAMATI, three cases).
    int32 a, b, c;
    if (ys[0] == ys[1]) {
        a = 0; b = 1; c = 2;
    } else if (ys[0] == ys[2]) {
        a = 0; b = 2; c = 1;
    } else {
        a = 1; b = 2; c = 0;
    }
    if (xs[a] > xs[b]) {
        const int32 t = a;
        a = b;
        b = t;
    }
    CWaterTriangle& tri = m_aTriangles[m_nNumOfWaterTriangles++];
    tri.Index1 = static_cast<int16>(idx[a]);
    tri.Index2 = static_cast<int16>(idx[b]);
    tri.Index3 = static_cast<int16>(idx[c]);
    SetPolyFlags(tri.m_Flags, Flags);
}

// 0x6B9664
void CWaterLevel::AddToQuadsAndTrianglesList(int32 blockX, int32 blockY,
                                             int32 id, uint32 type) {
    uint16& entry = m_QuadsAndTrianglesInEachBlock[blockX][blockY];
    const uint32 tag = entry >> 14;
    const uint16 tagged = static_cast<uint16>(id | (type << 14));
    if (tag == 1 || tag == 2) {
        const int32 elem = m_ElementsOnQuadsAndTrianglesList;
        m_QuadsAndTrianglesList[elem] = entry;
        m_QuadsAndTrianglesList[elem + 1] = tagged;
        m_QuadsAndTrianglesList[elem + 2] = 0;
        entry = static_cast<uint16>(elem | 0xC000);
        m_ElementsOnQuadsAndTrianglesList = elem + 3;
    } else if (tag == 0) {
        entry = tagged;
    } else { // tag == 3: append to the list
        const int32 elem = m_ElementsOnQuadsAndTrianglesList;
        m_QuadsAndTrianglesList[elem - 1] = tagged;
        m_QuadsAndTrianglesList[elem] = 0;
        m_ElementsOnQuadsAndTrianglesList = elem + 1;
    }
}

// 0x6B9100
void CWaterLevel::FillQuadsAndTrianglesList() {
    for (int32 blockX = 0; blockX < 12; blockX++) {
        for (int32 blockY = 0; blockY < 12; blockY++) {
            const float minX = static_cast<float>(blockX * 500 - 3000);
            const float maxX = minX + 500.0f;
            const float minY = static_cast<float>(blockY * 500 - 3000);
            const float maxY = minY + 500.0f;
            for (int32 i = 0; i < m_nNumOfWaterQuads; i++) {
                const CWaterQuad& q = m_aQuads[i];
                if (minX < m_aVertices[q.Index2].m_X &&
                    maxX > m_aVertices[q.Index1].m_X &&
                    minY < m_aVertices[q.Index3].m_Y &&
                    maxY > m_aVertices[q.Index1].m_Y)
                    AddToQuadsAndTrianglesList(blockX, blockY,
                                               i, 1);
            }
            for (int32 i = 0; i < m_nNumOfWaterTriangles; i++) {
                const CWaterTriangle& t = m_aTriangles[i];
                const int32 y1 = m_aVertices[t.Index1].m_Y;
                const int32 y3 = m_aVertices[t.Index3].m_Y;
                const int32 yLo = y1 < y3 ? y1 : y3;
                const int32 yHi = y1 < y3 ? y3 : y1;
                if (minX < m_aVertices[t.Index2].m_X && maxY > yLo &&
                    minY < yHi && maxX > m_aVertices[t.Index1].m_X)
                    AddToQuadsAndTrianglesList(blockX, blockY,
                                               i, 2);
            }
        }
    }
}

// 0x6B93E8
void CWaterLevel::FixVertexOnToLine(CWaterVertex* pVertex, CWaterVertex* pA,
                                    CWaterVertex* pB, float* pf) {
    const float oldBig = pVertex->m_P.m_BigWaves;
    const float oldSmall = pVertex->m_P.m_SmallWaves;
    bool onLine = false;
    float t = 0.0f;
    if (pA->m_X == pB->m_X) {
        if (pVertex->m_X == pA->m_X &&
            ((pVertex->m_Y > pA->m_Y && pVertex->m_Y < pB->m_Y) ||
             (pVertex->m_Y < pA->m_Y && pVertex->m_Y > pB->m_Y))) {
            const int32 lo = pA->m_Y < pB->m_Y ? pA->m_Y : pB->m_Y;
            const int32 hi = pA->m_Y < pB->m_Y ? pB->m_Y : pA->m_Y;
            t = static_cast<float>(std::abs(pVertex->m_Y - pA->m_Y)) /
                static_cast<float>(hi - lo);
            onLine = true;
        }
    } else if (pA->m_Y == pB->m_Y) {
        if (pVertex->m_Y == pA->m_Y &&
            ((pVertex->m_X > pA->m_X && pVertex->m_X < pB->m_X) ||
             (pVertex->m_X < pA->m_X && pVertex->m_X > pB->m_X))) {
            const int32 lo = pA->m_X < pB->m_X ? pA->m_X : pB->m_X;
            const int32 hi = pA->m_X < pB->m_X ? pB->m_X : pA->m_X;
            t = static_cast<float>(std::abs(pVertex->m_X - pA->m_X)) /
                static_cast<float>(hi - lo);
            onLine = true;
        }
    } else {
        // Diagonal: integer collinearity + strictly between on both axes.
        const int32 dx = pB->m_X - pA->m_X;
        const int32 dy = pB->m_Y - pA->m_Y;
        if ((pVertex->m_Y - pA->m_Y) * dx == (pVertex->m_X - pA->m_X) * dy &&
            ((pVertex->m_X > pA->m_X && pVertex->m_X < pB->m_X) ||
             (pVertex->m_X < pA->m_X && pVertex->m_X > pB->m_X)) &&
            ((pVertex->m_Y > pA->m_Y && pVertex->m_Y < pB->m_Y) ||
             (pVertex->m_Y < pA->m_Y && pVertex->m_Y > pB->m_Y))) {
            const int32 lo = pA->m_X < pB->m_X ? pA->m_X : pB->m_X;
            const int32 hi = pA->m_X < pB->m_X ? pB->m_X : pA->m_X;
            t = static_cast<float>(std::abs(pVertex->m_X - pA->m_X)) /
                static_cast<float>(hi - lo);
            onLine = true;
        }
    }
    if (onLine) {
        const float s = 1.0f - t;
        CRenPar& p = pVertex->m_P;
        p.m_Z = t * pB->m_P.m_Z + s * pA->m_P.m_Z;
        p.m_BigWaves = t * pB->m_P.m_BigWaves + s * pA->m_P.m_BigWaves;
        p.m_SmallWaves =
            t * pB->m_P.m_SmallWaves + s * pA->m_P.m_SmallWaves;
        p.m_FlowX = static_cast<int8>(t * static_cast<float>(pB->m_P.m_FlowX) +
                                      s * static_cast<float>(pA->m_P.m_FlowX));
        p.m_FlowY = static_cast<int8>(t * static_cast<float>(pB->m_P.m_FlowY) +
                                      s * static_cast<float>(pA->m_P.m_FlowY));
    }
    *pf += std::fabs(oldBig - pVertex->m_P.m_BigWaves) +
           std::fabs(oldSmall - pVertex->m_P.m_SmallWaves);
}

// 0x6B9714
void CWaterLevel::MarkQuadsAndPolysToBeRendered(int32 blockX, int32 blockY,
                                                bool isInInterior) {
    const uint16 entry = m_QuadsAndTrianglesInEachBlock[blockX][blockY];
    const uint32 tag = entry >> 14;
    auto markQuad = [&](int32 i) {
        CWaterQuad& q = m_aQuads[i];
        if (!(q.m_Flags & 0x2) &&
            (m_aVertices[q.Index1].m_P.m_Z > 950.0f) == isInInterior)
            q.m_Flags = static_cast<uint16>(q.m_Flags | 0x1);
    };
    auto markTriangle = [&](int32 i) {
        CWaterTriangle& t = m_aTriangles[i];
        if (!(t.m_Flags & 0x2) &&
            (m_aVertices[t.Index1].m_P.m_Z > 950.0f) == isInInterior)
            t.m_Flags = static_cast<uint16>(t.m_Flags | 0x1);
    };
    if (tag == 3) {
        for (int32 i = entry & 0x3FFF;; i++) {
            const uint16 item = m_QuadsAndTrianglesList[i];
            const uint32 itemTag = item >> 14;
            if (itemTag == 0)
                break;
            if (itemTag == 1)
                markQuad(item & 0x3FFF);
            else if (itemTag == 2)
                markTriangle(item & 0x3FFF);
        }
    } else if (tag == 1) {
        markQuad(entry & 0x3FFF);
    } else if (tag == 2) {
        markTriangle(entry & 0x3FFF);
    }
}

// 0x6B9894
void CWaterLevel::Shutdown() {
    if (gpWaterTex) {
        RwTextureDestroy(gpWaterTex);
        gpWaterTex = nullptr;
    }
    if (gpSeaBedTex) {
        RwTextureDestroy(gpSeaBedTex);
        gpSeaBedTex = nullptr;
    }
    if (gpWaterWakeTex) {
        RwTextureDestroy(gpWaterWakeTex);
        gpWaterWakeTex = nullptr;
    }
}

// ------------------------------------------------------------------
// Waves
// ------------------------------------------------------------------
namespace {
// Shared wave setup (TERAMATI): multiplier from the MultX/MultY tables
// indexed by (|coord| >> 1) & 7, scaled by CWeather::Wavyness.
float WaveMult(int32 x, int32 y) {
    const int32 absX = std::abs(x);
    const int32 absY = std::abs(y);
    const int32 ix = ((absX + (absX < 0 ? 1 : 0)) >> 1) & 7;
    const int32 iy = ((absY + (absY < 0 ? 1 : 0)) >> 1) & 7;
    return MultX[ix] * MultY[iy] * CWeather_Wavyness;
}

// Sin via CMaths table: idx = trunc(angle * 256 / 2pi) & 0xFF;
// cos is idx + 64 (TERAMATI).
float WaveSin(float angle) {
    const uint32 idx =
        static_cast<uint32>(angle * 256.0f / 6.2831855f) & 0xFF;
    return CMaths::ms_SinTable[idx];
}
float WaveCos(float angle) {
    const uint32 idx =
        (static_cast<uint32>(angle * 256.0f / 6.2831855f) + 64) & 0xFF;
    return CMaths::ms_SinTable[idx];
}

// The three wave angles; time is re-read for every wave in the
// original CalculateWaves* functions (TERAMATI).
float WaveAngle1(int32 absX, int32 absY, uint32 dt) {
    return static_cast<float>(dt % 5000) * 0.001256637f +
           static_cast<float>(absX) * 0.09817477f +
           static_cast<float>(absY) * 0.09817477f;
}
float WaveAngle2(int32 absX, int32 absY, uint32 dt) {
    return static_cast<float>(dt % 3500) * 0.001795196f +
           static_cast<float>(absX) * 0.241661f +
           static_cast<float>(absY) * 0.1208305f;
}
float WaveAngle3(int32 absY, uint32 dt) {
    return static_cast<float>(dt % 3000) * 0.002094395f +
           static_cast<float>(absY) * 0.3141593f;
}

// Total wave height at one grid point (AddWaveToResult's inlined
// copies; time/Wavyness read once by the caller there, TERAMATI).
float WaveHeight(int32 x, int32 y, float bigWaves, float smallWaves,
                 uint32 dt) {
    const int32 absX = std::abs(x);
    const int32 absY = std::abs(y);
    const float mult = WaveMult(x, y);
    float h = 2.0f * mult * bigWaves * WaveSin(WaveAngle1(absX, absY, dt));
    h += mult * smallWaves * WaveSin(WaveAngle2(absX, absY, dt));
    h += 0.5f * mult * smallWaves * WaveSin(WaveAngle3(absY, dt));
    return h;
}
} // namespace

// 0x6BA668
void CWaterLevel::CalculateWavesOnlyForCoordinate(int32 x, int32 y,
                                                  float bigWaves,
                                                  float smallWaves,
                                                  float* pfResult) {
    const int32 absX = std::abs(x);
    const int32 absY = std::abs(y);
    const float mult = WaveMult(x, y);
    uint32 dt = CTimer::m_snTimeInMilliseconds - m_nWaterTimeOffset;
    *pfResult += 2.0f * mult * bigWaves * WaveSin(WaveAngle1(absX, absY, dt));
    dt = CTimer::m_snTimeInMilliseconds - m_nWaterTimeOffset;
    *pfResult += mult * smallWaves * WaveSin(WaveAngle2(absX, absY, dt));
    dt = CTimer::m_snTimeInMilliseconds - m_nWaterTimeOffset;
    *pfResult += 0.5f * mult * smallWaves * WaveSin(WaveAngle3(absY, dt));
}

// 0x6BA830 — tail-jump to CalculateWavesOnlyForCoordinate in the original.
void CWaterLevel::AddWaveToResult(int32 x, int32 y, float* pfResult,
                                  float bigWaves, float smallWaves) {
    CalculateWavesOnlyForCoordinate(x, y, bigWaves, smallWaves, pfResult);
}

// 0x6BCF08
void CWaterLevel::CalculateWavesForCoordinate(int32 x, int32 y,
                                              float bigWaves, float smallWaves,
                                              float* pfResult, float* pfA,
                                              float* pfB, CVector* pNormal) {
    const int32 absX = std::abs(x);
    const int32 absY = std::abs(y);
    const float mult = WaveMult(x, y);

    uint32 dt = CTimer::m_snTimeInMilliseconds - m_nWaterTimeOffset;
    const float angle1 = WaveAngle1(absX, absY, dt);
    *pfResult += 2.0f * mult * bigWaves * WaveSin(angle1);
    const float d1 = -(2.0f * mult * bigWaves) * 0.09817477f * WaveCos(angle1);
    pNormal->x = d1;
    pNormal->y = d1;
    pNormal->z = 1.0f;

    dt = CTimer::m_snTimeInMilliseconds - m_nWaterTimeOffset;
    const float angle2 = WaveAngle2(absX, absY, dt);
    *pfResult += mult * smallWaves * WaveSin(angle2);
    // Quirk (TERAMATI): the same x-derivative is added to both n.x and
    // n.y (0.241661f for both, not 0.1208305f for y).
    const float d2 = mult * smallWaves * 0.241661f * WaveCos(angle2);
    pNormal->x += d2;
    pNormal->y += d2;

    dt = CTimer::m_snTimeInMilliseconds - m_nWaterTimeOffset;
    const float angle3 = WaveAngle3(absY, dt);
    *pfResult += 0.5f * mult * smallWaves * WaveSin(angle3);
    pNormal->x += 0.5f * mult * smallWaves * 0.3141593f * WaveCos(angle3);

    pNormal->Normalise();
    const float sum = pNormal->y + pNormal->x + pNormal->z;
    const float shade = sum * 0.577f;
    *pfA = (shade > 0.0f ? shade : 0.0f) * 0.65f + 0.27f;
    float glare = shade * 8.0f - 5.0f;
    if (glare < 0.0f)
        glare = 0.0f;
    if (glare > 0.99f)
        glare = 0.99f;
    *pfB = CWeather_SunGlare * glare;
}

// 0x6B9A34
void CWaterLevel::AddWaveToResult(float x, float y, float* pfResult,
                                  float bigWaves, float smallWaves,
                                  CVector* pNormal) {
    const uint32 dt = CTimer::m_snTimeInMilliseconds - m_nWaterTimeOffset;
    const float halfX = x * 0.5f;
    const float halfY = y * 0.5f;
    const int32 gx = static_cast<int32>(std::floor(halfX)) * 2;
    const int32 gy = static_cast<int32>(std::floor(halfY)) * 2;
    const float fracX = halfX - std::floor(halfX);
    const float fracY = halfY - std::floor(halfY);
    if (fracX + fracY < 1.0f) {
        const float h00 = WaveHeight(gx, gy, bigWaves, smallWaves, dt);
        const float h10 = WaveHeight(gx + 2, gy, bigWaves, smallWaves, dt);
        const float h01 = WaveHeight(gx, gy + 2, bigWaves, smallWaves, dt);
        *pfResult += h00 + fracX * (h10 - h00) + fracY * (h01 - h00);
        if (pNormal) {
            *pNormal = CrossProduct(CVector(2.0f, 0.0f, h10 - h00),
                                    CVector(0.0f, 2.0f, h01 - h00));
            pNormal->Normalise();
        }
    } else {
        const float h11 = WaveHeight(gx + 2, gy + 2, bigWaves, smallWaves, dt);
        const float h01 = WaveHeight(gx, gy + 2, bigWaves, smallWaves, dt);
        const float h10 = WaveHeight(gx + 2, gy, bigWaves, smallWaves, dt);
        *pfResult += h11 + (1.0f - fracX) * (h01 - h11) +
                     (1.0f - fracY) * (h10 - h11);
        if (pNormal) {
            *pNormal = CrossProduct(CVector(-2.0f, 0.0f, h01 - h11),
                                    CVector(0.0f, -2.0f, h10 - h11));
            pNormal->Normalise();
        }
    }
}

// ------------------------------------------------------------------
// Water level queries
// ------------------------------------------------------------------

// 0x6BAAFC
bool CWaterLevel::TestQuadToGetWaterLevel(CWaterQuad* pQuad, float x, float y,
                                          float z, float* pfLevel,
                                          float* pfBigWaves,
                                          float* pfSmallWaves) {
    const CWaterVertex& v1 = m_aVertices[pQuad->Index1];
    const CWaterVertex& v2 = m_aVertices[pQuad->Index2];
    const CWaterVertex& v3 = m_aVertices[pQuad->Index3];
    const CWaterVertex& v4 = m_aVertices[pQuad->Index4];
    if (x < v1.m_X || x > v2.m_X || y < v1.m_Y || y > v3.m_Y)
        return false;
    const float fx = (x - v1.m_X) / static_cast<float>(v2.m_X - v1.m_X);
    const float fy = (y - v1.m_Y) / static_cast<float>(v3.m_Y - v1.m_Y);
    auto interp = [&](float a, float b, float c, float d) {
        if (fx + fy > 1.0f)
            return d + (1.0f - fx) * (c - d) + (1.0f - fy) * (b - d);
        return a + fx * (b - a) + fy * (c - a);
    };
    const float level = interp(v1.m_P.m_Z, v2.m_P.m_Z, v3.m_P.m_Z, v4.m_P.m_Z);
    *pfLevel = level;
    // Quirk (TERAMATI): with pfBigWaves null this returns true at once,
    // skipping pfSmallWaves and the depth checks. pfSmallWaves is
    // never null-checked.
    if (!pfBigWaves)
        return true;
    *pfBigWaves = interp(v1.m_P.m_BigWaves, v2.m_P.m_BigWaves,
                         v3.m_P.m_BigWaves, v4.m_P.m_BigWaves);
    *pfSmallWaves = interp(v1.m_P.m_SmallWaves, v2.m_P.m_SmallWaves,
                           v3.m_P.m_SmallWaves, v4.m_P.m_SmallWaves);
    if (z > level + 20.0f)
        return false;
    if (z < level - 6.0f && (pQuad->m_Flags & 0x4))
        return false;
    return true;
}

// 0x6BAD40
bool CWaterLevel::TestTriangleToGetWaterLevel(CWaterTriangle* pTriangle,
                                              float x, float y, float z,
                                              float* pfLevel,
                                              float* pfBigWaves,
                                              float* pfSmallWaves) {
    const CWaterVertex& v1 = m_aVertices[pTriangle->Index1];
    const CWaterVertex& v2 = m_aVertices[pTriangle->Index2];
    const CWaterVertex& v3 = m_aVertices[pTriangle->Index3];
    const int32 yLo = v1.m_Y < v3.m_Y ? v1.m_Y : v3.m_Y;
    const int32 yHi = v1.m_Y < v3.m_Y ? v3.m_Y : v1.m_Y;
    if (x < v1.m_X || x > v2.m_X || y < yLo || y > yHi)
        return false;
    const float fx = (x - v1.m_X) / static_cast<float>(v2.m_X - v1.m_X);
    const float fy = (y - v1.m_Y) / static_cast<float>(v3.m_Y - v1.m_Y);
    float level, big, small;
    if (v1.m_X == v3.m_X) {
        if (fx + fy > 1.0f)
            return false;
        level = v1.m_P.m_Z + fx * (v2.m_P.m_Z - v1.m_P.m_Z) +
                fy * (v3.m_P.m_Z - v1.m_P.m_Z);
        big = v1.m_P.m_BigWaves + fx * (v2.m_P.m_BigWaves - v1.m_P.m_BigWaves) +
              fy * (v3.m_P.m_BigWaves - v1.m_P.m_BigWaves);
        small = v1.m_P.m_SmallWaves +
                fx * (v2.m_P.m_SmallWaves - v1.m_P.m_SmallWaves) +
                fy * (v3.m_P.m_SmallWaves - v1.m_P.m_SmallWaves);
    } else {
        if (fx < fy)
            return false;
        level = v2.m_P.m_Z + (1.0f - fx) * (v1.m_P.m_Z - v2.m_P.m_Z) +
                fy * (v3.m_P.m_Z - v2.m_P.m_Z);
        big = v2.m_P.m_BigWaves +
              (1.0f - fx) * (v1.m_P.m_BigWaves - v2.m_P.m_BigWaves) +
              fy * (v3.m_P.m_BigWaves - v2.m_P.m_BigWaves);
        small = v2.m_P.m_SmallWaves +
                (1.0f - fx) * (v1.m_P.m_SmallWaves - v2.m_P.m_SmallWaves) +
                fy * (v3.m_P.m_SmallWaves - v2.m_P.m_SmallWaves);
    }
    *pfLevel = level;
    if (pfBigWaves)
        *pfBigWaves = big;
    if (pfSmallWaves)
        *pfSmallWaves = small;
    if (z > level + 20.0f)
        return false;
    if (z < level - 6.0f && (pTriangle->m_Flags & 0x4))
        return false;
    return true;
}

// 0x6BA8DC
bool CWaterLevel::GetWaterLevelNoWaves(float x, float y, float z,
                                       float* pfLevel, float* pfBigWaves,
                                       float* pfSmallWaves) {
    const int32 blockX = static_cast<int32>(std::floor(x / 500.0f + 6.0f));
    const int32 blockY = static_cast<int32>(std::floor(y / 500.0f + 6.0f));
    if (blockX < 0 || blockX > 11 || blockY < 0 || blockY > 11) {
        *pfLevel = 0.0f;
        if (pfBigWaves)
            *pfBigWaves = 1.0f;
        if (pfSmallWaves)
            *pfSmallWaves = 0.0f;
        return true;
    }
    const uint16 entry = m_QuadsAndTrianglesInEachBlock[blockX][blockY];
    const uint32 tag = entry >> 14;
    if (tag == 3) {
        for (int32 i = entry & 0x3FFF;; i++) {
            const uint16 item = m_QuadsAndTrianglesList[i];
            const uint32 itemTag = item >> 14;
            if (itemTag == 0)
                break;
            if (itemTag == 1) {
                if (TestQuadToGetWaterLevel(&m_aQuads[item & 0x3FFF], x, y, z,
                                            pfLevel, pfBigWaves, pfSmallWaves))
                    return true;
            } else if (itemTag == 2) {
                if (TestTriangleToGetWaterLevel(&m_aTriangles[item & 0x3FFF],
                                                x, y, z, pfLevel, pfBigWaves,
                                                pfSmallWaves))
                    return true;
            }
        }
        return false;
    }
    if (tag == 1)
        return TestQuadToGetWaterLevel(&m_aQuads[entry & 0x3FFF], x, y, z,
                                       pfLevel, pfBigWaves, pfSmallWaves);
    if (tag == 2)
        return TestTriangleToGetWaterLevel(&m_aTriangles[entry & 0x3FFF], x, y,
                                           z, pfLevel, pfBigWaves,
                                           pfSmallWaves);
    return false;
}

// 0x6BA834
bool CWaterLevel::GetWaterLevel(float x, float y, float z, float* pfLevel,
                                bool touchingWater, CVector* pNormal) {
    float bigWaves = 0.0f, smallWaves = 0.0f;
    if (!GetWaterLevelNoWaves(x, y, z, pfLevel, &bigWaves, &smallWaves))
        return false;
    if (!touchingWater && *pfLevel - z > 3.0f) {
        *pfLevel = 0.0f;
        return false;
    }
    AddWaveToResult(x, y, pfLevel, bigWaves, smallWaves, pNormal);
    return true;
}

// 0x6BB044
bool CWaterLevel::TestLineAgainstWater(CVector a, CVector b, CVector* pOut) {
    const float minX = a.x < b.x ? a.x : b.x;
    const float maxX = a.x < b.x ? b.x : a.x;
    const float minY = a.y < b.y ? a.y : b.y;
    const float maxY = a.y < b.y ? b.y : a.y;
    const float minZ = a.z < b.z ? a.z : b.z;
    const float maxZ = a.z < b.z ? b.z : a.z;
    // Block range uses truncating conversion, not floor (TERAMATI).
    const int32 blockMinX = static_cast<int32>(minX / 500.0f + 6.0f);
    const int32 blockMaxX = static_cast<int32>(maxX / 500.0f + 6.0f);
    const int32 blockMinY = static_cast<int32>(minY / 500.0f + 6.0f);
    const int32 blockMaxY = static_cast<int32>(maxY / 500.0f + 6.0f);
    const float t = std::fabs(a.z) / (maxZ - minZ);
    const CVector p(a.x + t * (b.x - a.x), a.y + t * (b.y - a.y),
                    a.z + t * (b.z - a.z));
    for (int32 blockX = blockMinX; blockX <= blockMaxX; blockX++) {
        for (int32 blockY = blockMinY; blockY <= blockMaxY; blockY++) {
            // Quirk (TERAMATI): *pOut is written before the checks, so
            // it is overwritten even when the test fails.
            *pOut = p;
            if (blockX >= 0 && blockX <= 11 && blockY >= 0 && blockY <= 11) {
                const uint16 entry =
                    m_QuadsAndTrianglesInEachBlock[blockX][blockY];
                const uint32 tag = entry >> 14;
                auto testQuad = [&](int32 i) {
                    const CWaterQuad& q = m_aQuads[i];
                    return a.z * b.z < 0.0f &&
                           p.x >= m_aVertices[q.Index1].m_X &&
                           p.x <= m_aVertices[q.Index2].m_X &&
                           p.y >= m_aVertices[q.Index1].m_Y &&
                           p.y <= m_aVertices[q.Index3].m_Y;
                };
                if (tag == 3) {
                    for (int32 i = entry & 0x3FFF;; i++) {
                        const uint16 item = m_QuadsAndTrianglesList[i];
                        const uint32 itemTag = item >> 14;
                        if (itemTag == 0)
                            break;
                        // Triangles are ignored here (TERAMATI).
                        if (itemTag == 1 && testQuad(item & 0x3FFF))
                            return true;
                    }
                } else if (tag == 1 && testQuad(entry & 0x3FFF)) {
                    return true;
                }
            } else {
                if (minZ < 0.0f && maxZ > 0.0f &&
                    blockX == static_cast<int32>(p.x / 500.0f + 6.0f) &&
                    blockY == static_cast<int32>(p.y / 500.0f + 6.0f))
                    return true;
            }
        }
    }
    return false;
}

// ------------------------------------------------------------------
// Per-frame setup
// ------------------------------------------------------------------

// 0x6BB94C — mobile body is only FindPlayerPed(-1) (result
// discarded) followed by the dynamic-init guard of the
// optimised-away static prevBeachBallCreatedPos: no storage
// symbol, no init stores between guard acquire/release
// (TERAMATI disasm). The 3-arg ctor keeps the guard emitted;
// NSDMI/defaulted ctor would elide it entirely.
void CWaterLevel::HandleBeachToysStuff() {
    FindPlayerPed(-1);
    static CVector prevBeachBallCreatedPos(0.0f, 0.0f, 0.0f);
    (void)prevBeachBallCreatedPos;
}

// 0x6BB5F8
void CWaterLevel::FindNearestWaterAndItsFlow() {
    const CVector& camPos = CameraPos();
    float* distanceToWater =
        reinterpret_cast<float*>(TheCamera + 0xE8);
    if (camPos.x >= 3000.0f || camPos.x <= -3000.0f ||
        camPos.y >= 3000.0f || camPos.y <= -3000.0f) {
        distanceToWater[0] = 0.0f;
        distanceToWater[1] = 0.0f;
        m_CurrentDesiredFlowX = 0.0f;
        m_CurrentDesiredFlowY = 0.0f;
        return;
    }
    float bestDistWithWaves = 1e7f;
    float nearestZ = 0.0f;
    float bestDistFlow = 1e7f;
    for (int32 i = 0; i < m_nNumOfWaterQuads; i++) {
        const CWaterQuad& q = m_aQuads[i];
        const CWaterVertex& v1 = m_aVertices[q.Index1];
        const CWaterVertex& v2 = m_aVertices[q.Index2];
        const CWaterVertex& v3 = m_aVertices[q.Index3];
        const CWaterVertex& v4 = m_aVertices[q.Index4];
        float dx = 0.0f, dy = 0.0f;
        if (camPos.x < v1.m_X)
            dx = v1.m_X - camPos.x;
        else if (camPos.x > v2.m_X)
            dx = camPos.x - v2.m_X;
        if (camPos.y < v1.m_Y)
            dy = v1.m_Y - camPos.y;
        else if (camPos.y > v3.m_Y)
            dy = camPos.y - v3.m_Y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        if (dist < bestDistWithWaves) {
            const CWaterVertex* vs[4] = {&v1, &v2, &v3, &v4};
            bool anyWaves = false;
            for (int32 k = 0; k < 4 && !anyWaves; k++)
                anyWaves = vs[k]->m_P.m_BigWaves != 0.0f;
            for (int32 k = 0; k < 4 && !anyWaves; k++)
                anyWaves = vs[k]->m_P.m_SmallWaves != 0.0f;
            if (anyWaves) {
                bestDistWithWaves = dist;
                nearestZ = v1.m_P.m_Z;
            }
        }
        if (dist < bestDistFlow) {
            // Nearest vertex by squared distance; ties tend towards
            // the later index (TERAMATI comparison order).
            auto distSq = [&](const CWaterVertex& v) {
                const float ddx = camPos.x - v.m_X;
                const float ddy = camPos.y - v.m_Y;
                return ddx * ddx + ddy * ddy;
            };
            const float d1 = distSq(v1), d2 = distSq(v2);
            const float d3 = distSq(v3), d4 = distSq(v4);
            const CWaterVertex* nearest;
            if (d1 < d2 && d1 < d3 && d1 < d4)
                nearest = &v1;
            else if (d2 < (d3 < d4 ? d3 : d4))
                nearest = &v2;
            else
                nearest = d3 < d4 ? &v3 : &v4;
            m_CurrentDesiredFlowX = nearest->m_P.m_FlowX * 0.015625f;
            m_CurrentDesiredFlowY = nearest->m_P.m_FlowY * 0.015625f;
            bestDistFlow = dist;
        }
    }
    distanceToWater[0] = bestDistWithWaves;
    distanceToWater[1] = nearestZ;
}

// 0x6BCE60
void CWaterLevel::BlockHit(int32 blockX, int32 blockY) {
    if (blockX >= 0 && blockX <= 11 && blockY >= 0 && blockY <= 11) {
        MarkQuadsAndPolysToBeRendered(blockX, blockY, CGame_currArea != 0);
    } else if (!(blockX >= 1 && blockX <= 10 && blockY >= 1 &&
                 blockY <= 10) &&
               m_NumBlocksOutsideWorldToBeRendered <= 69) {
        m_BlocksToBeRenderedOutsideWorldX[m_NumBlocksOutsideWorldToBeRendered] =
            static_cast<int16>(blockX);
        m_BlocksToBeRenderedOutsideWorldY[m_NumBlocksOutsideWorldToBeRendered] =
            static_cast<int16>(blockY);
        m_NumBlocksOutsideWorldToBeRendered++;
    }
}

// 0x6BB4CC
void CWaterLevel::ScanThroughBlocks() {
    m_NumBlocksOutsideWorldToBeRendered = 0;
    char* rwCamera = *reinterpret_cast<char**>(TheCamera + 0x930);
    const float viewWindowX =
        *reinterpret_cast<float*>(rwCamera + 0x90);
    const float viewWindowY =
        *reinterpret_cast<float*>(rwCamera + 0x94);
    const float farPlane = *reinterpret_cast<float*>(rwCamera + 0xAC);
    // Point order TERAMATI disasm ab39a4ce 0x6BB4CC: four far
    // corners first, origin last (batch_wepentveh audit).
    CVector points[5] = {
        CVector(-farPlane * viewWindowX, farPlane * viewWindowY, farPlane),
        CVector(farPlane * viewWindowX, farPlane * viewWindowY, farPlane),
        CVector(farPlane * viewWindowX, -farPlane * viewWindowY, farPlane),
        CVector(-farPlane * viewWindowX, -farPlane * viewWindowY, farPlane),
        CVector(0.0f, 0.0f, 0.0f),
    };
    // Orig add x3, frame, #0x20 (disasm 0x6BB554): matriks
    // modelling inline di frame+0x20, BUKAN deref pointer
    // di sana (batch36).
    const void* matrix =
        *reinterpret_cast<char**>(rwCamera + 8) + 0x20;
    RwV3dTransformPoints(points, points, 5, matrix);
    CVector2D scanPoints[5];
    for (int32 i = 0; i < 5; i++) {
        scanPoints[i].x = points[i].x / 500.0f + 6.0f;
        scanPoints[i].y = points[i].y / 500.0f + 6.0f;
    }
    CWorldScan_ScanWorld(scanPoints, 5, &CWaterLevel::BlockHit);
}

// 0x6BB3A8
void CWaterLevel::PreRenderWater() {
    if (!CGame_CanSeeWaterFromCurrArea())
        return;
    emu_SetWaterTime(static_cast<float>(CTimer::m_snTimeInMilliseconds &
                                        0xFFFFF) *
                     0.000244140625f);
    ScanThroughBlocks();
    if ((CTimer::m_FrameCounter & 31) == 29)
        FindNearestWaterAndItsFlow();
    const float step = CTimer::ms_fTimeStep * 0.001f;
    if (m_CurrentFlowX < m_CurrentDesiredFlowX) {
        m_CurrentFlowX += step;
        if (m_CurrentFlowX > m_CurrentDesiredFlowX)
            m_CurrentFlowX = m_CurrentDesiredFlowX;
    } else if (m_CurrentFlowX > m_CurrentDesiredFlowX) {
        m_CurrentFlowX -= step;
        if (m_CurrentFlowX < m_CurrentDesiredFlowX)
            m_CurrentFlowX = m_CurrentDesiredFlowX;
    }
    if (m_CurrentFlowY < m_CurrentDesiredFlowY) {
        m_CurrentFlowY += step;
        if (m_CurrentFlowY > m_CurrentDesiredFlowY)
            m_CurrentFlowY = m_CurrentDesiredFlowY;
    } else if (m_CurrentFlowY > m_CurrentDesiredFlowY) {
        m_CurrentFlowY -= step;
        if (m_CurrentFlowY < m_CurrentDesiredFlowY)
            m_CurrentFlowY = m_CurrentDesiredFlowY;
    }
    HandleBeachToysStuff();
}

// 0x6BC5CC
void CWaterLevel::SetCameraRange() {
    const CVector& camPos = CameraPos();
    const float dist = static_cast<float>(DETAILEDWATERDIST);
    CameraRangeMinX =
        2 * static_cast<int32>(std::floor((camPos.x - dist) * 0.5f));
    CameraRangeMaxX =
        2 * static_cast<int32>(std::ceil((camPos.x + dist) * 0.5f));
    CameraRangeMinY =
        2 * static_cast<int32>(std::floor((camPos.y - dist) * 0.5f));
    CameraRangeMaxY =
        2 * static_cast<int32>(std::ceil((camPos.y + dist) * 0.5f));
}

// 0x6BC678
void CWaterLevel::RenderAndEmptyRenderBuffer() { FlushTempBuffer(); }

// 0x6BB994
void CWaterLevel::RenderSeaBedSegment(int32 blockX, int32 blockY, float xa,
                                      float xb, float ya, float yb) {
    const int32 base = TempBufferVerticesStored;
    const float xs[4] = {xa, xa, xb, xb};
    const float ys[4] = {ya, yb, ya, yb};
    for (int32 i = 0; i < 4; i++) {
        TempVertex& v = TempVertexBuffer[base + i];
        v.x = (static_cast<float>(blockX) + xs[i]) * 500.0f - 3000.0f;
        v.y = (static_cast<float>(blockY) + ys[i]) * 500.0f - 3000.0f;
        v.z = -70.0f;
        v.colour = 0xFF505050u;
        v.u = xs[i] * 8.0f;
        v.v = ys[i] * 8.0f;
    }
    const int32 indices[6] = {0, 1, 2, 3, 1, 2};
    for (int32 i = 0; i < 6; i++)
        TempBufferRenderIndexList[TempBufferIndicesStored + i] =
            static_cast<uint16>(base + indices[i]);
    TempBufferVerticesStored += 4;
    TempBufferIndicesStored += 6;
}

// 0x6BBABC
void CWaterLevel::RenderDetailedSeaBedSegment(int32 blockX, int32 blockY,
                                              float xa, float xb, float ya,
                                              float yb) {
    const int32 nxRaw = static_cast<int32>((xb - xa) / 4.0f);
    const int32 nyRaw = static_cast<int32>((yb - ya) / 4.0f);
    const int32 nx = nxRaw > 1 ? nxRaw : 1;
    const int32 ny = nyRaw > 1 ? nyRaw : 1;
    for (int32 i = 0; i < nx; i++) {
        for (int32 j = 0; j < ny; j++) {
            RenderSeaBedSegment(
                blockX, blockY,
                xa + (xb - xa) * static_cast<float>(i) / static_cast<float>(nx),
                xa + (xb - xa) * static_cast<float>(i + 1) /
                    static_cast<float>(nx),
                ya + (yb - ya) * static_cast<float>(j) / static_cast<float>(ny),
                ya + (yb - ya) * static_cast<float>(j + 1) /
                    static_cast<float>(ny));
        }
    }
}

// 0x6BBCA4
void CWaterLevel::RenderWater() {
    if (!CGame_CanSeeWaterFromCurrArea())
        return;
    SetCameraRange();
    DefinedState();

    // Sea bed pass.
    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;
    RwRenderStateSet(1, *reinterpret_cast<void**>(gpSeaBedTex));
    RwRenderStateSet(14, reinterpret_cast<void*>(1));
    RwRenderStateSet(10, reinterpret_cast<void*>(5));
    RwRenderStateSet(11, reinterpret_cast<void*>(6));
    RwRenderStateSet(30, nullptr);
    RwRenderStateSet(12, reinterpret_cast<void*>(1));
    emu_SetWater(1);
    const CVector& camPos = CameraPos();
    for (int32 i = 0; i < m_NumBlocksOutsideWorldToBeRendered; i++) {
        const int32 blockX = m_BlocksToBeRenderedOutsideWorldX[i];
        const int32 blockY = m_BlocksToBeRenderedOutsideWorldY[i];
        const float centreX = -3000.0f + 500.0f * (blockX + 0.5f);
        const float centreY = -3000.0f + 500.0f * (blockY + 0.5f);
        const float dx = camPos.x - centreX;
        const float dy = camPos.y - centreY;
        const float dist = std::sqrt(dx * dx + dy * dy);
        const bool detailed = dist < 600.0f;
        auto segment = [&](float xa, float xb, float ya, float yb) {
            if (detailed)
                RenderDetailedSeaBedSegment(blockX, blockY, xa, xb, ya, yb);
            else
                RenderSeaBedSegment(blockX, blockY, xa, xb, ya, yb);
        };
        const bool edgeX = blockX == 0 || blockX == 11;
        const bool edgeY = blockY == 0 || blockY == 11;
        const bool outside = blockX < 0 || blockX > 11 || blockY < 0 ||
                             blockY > 11;
        if (outside) {
            segment(0.0f, 1.0f, 0.0f, 1.0f);
        } else {
            if (edgeX) {
                if (blockX == 0)
                    segment(0.0f, 0.04f, 0.0f, 1.0f);
                else
                    segment(0.96f, 1.0f, 0.0f, 1.0f);
            }
            if (edgeY) {
                if (blockY == 0)
                    segment(0.0f, 1.0f, 0.0f, 0.04f);
                else
                    segment(0.0f, 1.0f, 0.96f, 1.0f);
            }
        }
    }
    FlushTempBuffer();
    RwRenderStateSet(8, nullptr);
    RwRenderStateSet(2, reinterpret_cast<void*>(1));

    // Texture shift animation (fmadd order TERAMATI).
    const float step = CTimer::ms_fTimeStep * 0.04f;
    CurrentTextureShiftU += step * m_CurrentFlowX * 0.08f;
    if (CurrentTextureShiftU > 1.0f)
        CurrentTextureShiftU -= 1.0f;
    CurrentTextureShiftV += step * m_CurrentFlowY * 0.08f;
    if (CurrentTextureShiftV > 1.0f)
        CurrentTextureShiftV -= 1.0f;
    CurrentTextureShiftSecondU += step * m_CurrentFlowX * 0.04f;
    if (CurrentTextureShiftSecondU > 1.0f)
        CurrentTextureShiftSecondU -= 1.0f;
    CurrentTextureShiftSecondV += step * m_CurrentFlowY * 0.04f;
    if (CurrentTextureShiftSecondV > 1.0f)
        CurrentTextureShiftSecondV -= 1.0f;

    const uint32 time = CTimer::m_snTimeInMilliseconds;
    const float angle1 =
        static_cast<float>(time & 0xFFF) * 0.001533981f;
    const float angle2 =
        static_cast<float>(time & 0x1FFF) * 0.0007669904f;
    TextureShiftU = CurrentTextureShiftU +
                    std::sin(angle1) * 0.08f * CWeather_Wavyness;
    TextureShiftV = CurrentTextureShiftV +
                    std::cos(angle1) * 0.08f * CWeather_Wavyness;
    TextureShiftSecondU = CurrentTextureShiftSecondU;
    TextureShiftSecondV = CurrentTextureShiftSecondV +
                          std::cos(angle2) * 0.04f * 0.6f;
    TextureShiftHighLightU =
        static_cast<float>(std::rand()) * 4.656612873e-10f * 0.01f +
        std::sin(angle1) * 0.1f;
    TextureShiftHighLightV =
        static_cast<float>(std::rand()) * 4.656612873e-10f * 0.01f +
        std::cos(angle2) * 0.1f;

    const float* colours =
        reinterpret_cast<const float*>(CTimeCycle_m_CurrentColours);
    AlphaMain = static_cast<int32>(colours[0x74 / 4]);
    WaterColor.r = static_cast<uint8>(static_cast<int32>(colours[0x68 / 4]));
    WaterColor.g = static_cast<uint8>(static_cast<int32>(colours[0x6C / 4]));
    WaterColor.b = static_cast<uint8>(static_cast<int32>(colours[0x70 / 4]));
    WaterColorDebug = WaterColor;

    // Water pass.
    TempBufferVerticesStored = 0;
    TempBufferIndicesStored = 0;
    RwRenderStateSet(1, *reinterpret_cast<void**>(gpWaterTex));
    RwRenderStateSet(14, reinterpret_cast<void*>(1));
    RwRenderStateSet(10, reinterpret_cast<void*>(5));
    RwRenderStateSet(11, reinterpret_cast<void*>(6));
    for (int32 i = 0; i < m_nNumOfWaterTriangles; i++) {
        CWaterTriangle& t = m_aTriangles[i];
        if (t.m_Flags & 0x1) {
            const CWaterVertex& v1 = m_aVertices[t.Index1];
            const CWaterVertex& v2 = m_aVertices[t.Index2];
            const CWaterVertex& v3 = m_aVertices[t.Index3];
            RenderWaterTriangle(v1.m_X, v1.m_Y, v1.m_P, v2.m_X, v2.m_Y, v2.m_P,
                                v3.m_X, v3.m_Y, v3.m_P);
            t.m_Flags = static_cast<uint16>(t.m_Flags & ~0x1);
        }
    }
    for (int32 i = 0; i < m_nNumOfWaterQuads; i++) {
        CWaterQuad& q = m_aQuads[i];
        if (q.m_Flags & 0x1) {
            const CWaterVertex& v1 = m_aVertices[q.Index1];
            const CWaterVertex& v2 = m_aVertices[q.Index2];
            const CWaterVertex& v3 = m_aVertices[q.Index3];
            const CWaterVertex& v4 = m_aVertices[q.Index4];
            RenderWaterRectangle(v1.m_X, v2.m_X, v1.m_Y, v3.m_Y, v1.m_P,
                                 v2.m_P, v3.m_P, v4.m_P);
            q.m_Flags = static_cast<uint16>(q.m_Flags & ~0x1);
        }
    }
    for (int32 i = 0; i < m_NumBlocksOutsideWorldToBeRendered; i++) {
        const int32 blockX = m_BlocksToBeRenderedOutsideWorldX[i];
        const int32 blockY = m_BlocksToBeRenderedOutsideWorldY[i];
        if (blockX < 0 || blockX > 11 || blockY < 0 || blockY > 11) {
            const CRenPar flat(0.0f, 1.0f, 0.0f, 0, 0);
            RenderWaterRectangle(blockX * 500 - 3000, blockX * 500 - 2500,
                                 blockY * 500 - 3000, blockY * 500 - 2500,
                                 flat, flat, flat, flat);
        }
    }
    FlushTempBuffer();
    emu_SetWater(0);
    RenderBoatWakes();
    DefinedState();
}

// ------------------------------------------------------------------
// Render dispatch / splitting
// ------------------------------------------------------------------

// 0x6BC6F0
void CWaterLevel::RenderWaterTriangle(int32 X1, int32 Y1, CRenPar P1, int32 X2,
                                      int32 Y2, CRenPar P2, int32 X3, int32 Y3,
                                      CRenPar P3) {
    const int32 yLo = Y1 < Y3 ? Y1 : Y3;
    const int32 yHi = Y1 < Y3 ? Y3 : Y1;
    if (CameraRangeMaxX > X1 && CameraRangeMinX < X2 && yLo < CameraRangeMaxY &&
        yHi > CameraRangeMinY) {
        if (CameraRangeMaxX < X2)
            SplitWaterTriangleAlongXLine(CameraRangeMaxX, X1, Y1, P1, X2, Y2,
                                         P2, X3, Y3, P3);
        else if (CameraRangeMinX > X1)
            SplitWaterTriangleAlongXLine(CameraRangeMinX, X1, Y1, P1, X2, Y2,
                                         P2, X3, Y3, P3);
        else if (yHi > CameraRangeMaxY)
            SplitWaterTriangleAlongYLine(CameraRangeMaxY, X1, Y1, P1, X2, Y2,
                                         P2, X3, Y3, P3);
        else if (yLo < CameraRangeMinY)
            SplitWaterTriangleAlongYLine(CameraRangeMinY, X1, Y1, P1, X2, Y2,
                                         P2, X3, Y3, P3);
        else
            RenderHighDetailWaterTriangle(X1, Y1, P1, X2, Y2, P2, X3, Y3, P3);
    } else if (X2 - X1 >= 169 && bSplitBigPolys) {
        SplitWaterTriangleAlongXLine((X1 + X2) / 2, X1, Y1, P1, X2, Y2, P2, X3,
                                     Y3, P3);
    } else {
        RenderFlatWaterTriangle_OneLayer(X1, Y1, P1, X2, Y2, P2, X3, Y3, P3, 0);
    }
}

// 0x6BC8C0
void CWaterLevel::RenderWaterRectangle(int32 minX, int32 maxX, int32 Y1,
                                       int32 Y2, CRenPar P1, CRenPar P2,
                                       CRenPar P3, CRenPar P4) {
    const int32 yMin = Y1 < Y2 ? Y1 : Y2;
    const int32 yMax = Y1 < Y2 ? Y2 : Y1;
    if (CameraRangeMaxX > minX && CameraRangeMinX < maxX &&
        yMin < CameraRangeMaxY && yMax > CameraRangeMinY) {
        if (CameraRangeMaxX < maxX)
            SplitWaterRectangleAlongXLine(CameraRangeMaxX, minX, maxX, Y1, Y2,
                                          P1, P2, P3, P4);
        else if (CameraRangeMinX > minX)
            SplitWaterRectangleAlongXLine(CameraRangeMinX, minX, maxX, Y1, Y2,
                                          P1, P2, P3, P4);
        else if (yMin < CameraRangeMinY)
            SplitWaterRectangleAlongYLine(CameraRangeMinY, minX, maxX, Y1, Y2,
                                          P1, P2, P3, P4);
        else if (yMax > CameraRangeMaxY)
            SplitWaterRectangleAlongYLine(CameraRangeMaxY, minX, maxX, Y1, Y2,
                                          P1, P2, P3, P4);
        else
            RenderHighDetailWaterRectangle(minX, maxX, Y1, Y2, P1, P2, P3, P4);
    } else {
        RenderFlatWaterRectangle(minX, maxX, Y1, Y2, P1, P2, P3, P4);
        SetUpWaterFog(minX, yMax, maxX, yMin);
    }
}

// 0x6BE330
void CWaterLevel::SplitWaterRectangleAlongXLine(int32 splitAtX, int32 minX,
                                                int32 maxX, int32 Y1, int32 Y2,
                                                CRenPar P1, CRenPar P2,
                                                CRenPar P3, CRenPar P4) {
    const float t = static_cast<float>(splitAtX - minX) /
                    static_cast<float>(maxX - minX);
    const CRenPar pa = LerpRenPar(P1, P2, t);
    const CRenPar pb = LerpRenPar(P3, P4, t);
    RenderWaterRectangle(minX, splitAtX, Y1, Y2, P1, pa, P3, pb);
    RenderWaterRectangle(splitAtX, maxX, Y1, Y2, pa, P2, pb, P4);
}

// 0x6BE498
void CWaterLevel::SplitWaterRectangleAlongYLine(int32 splitAtY, int32 minX,
                                                int32 maxX, int32 Y1, int32 Y2,
                                                CRenPar P1, CRenPar P2,
                                                CRenPar P3, CRenPar P4) {
    const float t = static_cast<float>(splitAtY - Y1) /
                    static_cast<float>(Y2 - Y1);
    const CRenPar pa = LerpRenPar(P1, P3, t);
    const CRenPar pb = LerpRenPar(P2, P4, t);
    RenderWaterRectangle(minX, maxX, Y1, splitAtY, P1, P2, pa, pb);
    RenderWaterRectangle(minX, maxX, splitAtY, Y2, pa, pb, P3, P4);
}

// 0x6BD3D4 — literal transcription of the two cases (X3 at the left
// or right edge). Note the interpolated corners differ from the PC
// gta-reversed-modern version; the mobile disassembly is followed.
void CWaterLevel::SplitWaterTriangleAlongXLine(int32 splitAtX, int32 X1,
                                               int32 Y1, CRenPar P1, int32 X2,
                                               int32 Y2, CRenPar P2, int32 X3,
                                               int32 Y3, CRenPar P3) {
    const float t = static_cast<float>(splitAtX - X1) /
                    static_cast<float>(X2 - X1);
    if (X1 == X3) {
        const int32 ySplit = Y3 + (Y1 - Y3) * (splitAtX - X1) / (X2 - X1);
        const CRenPar pa = LerpRenPar(P3, P1, t);
        const CRenPar pb = LerpRenPar(P1, P2, t);
        const CRenPar pc = LerpRenPar(P3, P2, t);
        RenderWaterTriangle(X1, ySplit, pa, splitAtX, ySplit, pb, X3, Y3, P3);
        RenderWaterRectangle(X1, splitAtX, Y1, ySplit, P1, pb, pa, pc);
        RenderWaterTriangle(splitAtX, Y1, pb, X2, Y1, P2, splitAtX, ySplit,
                            pc);
    } else {
        const int32 ySplit = Y1 + (Y3 - Y1) * (splitAtX - X1) / (X2 - X1);
        const CRenPar pa = LerpRenPar(P1, P3, t);
        const CRenPar pb = LerpRenPar(P2, P3, t);
        const CRenPar pc = LerpRenPar(P1, P2, t);
        RenderWaterTriangle(splitAtX, ySplit, pa, X2, ySplit, pb, X3, Y3, P3);
        RenderWaterRectangle(splitAtX, X2, Y1, ySplit, pc, P2, pa, pb);
        RenderWaterTriangle(X1, Y1, P1, splitAtX, Y1, pc, splitAtX, ySplit,
                            pa);
    }
    (void)Y2;
}

// 0x6BF474 — four cases (Y3 above/below Y1) x (X3 at left/right
// edge). BELUM TERBUKTI: the exact interpolated corner assignment of
// the middle rectangle in each case (register-level decode was
// ambiguous); structure and split position are TERAMATI.
void CWaterLevel::SplitWaterTriangleAlongYLine(int32 splitAtY, int32 X1,
                                               int32 Y1, CRenPar P1, int32 X2,
                                               int32 Y2, CRenPar P2, int32 X3,
                                               int32 Y3, CRenPar P3) {
    const float t = static_cast<float>(splitAtY - Y1) /
                    static_cast<float>(Y3 - Y1);
    if (Y3 > Y1 && X1 == X3) {
        const int32 xSplit = X2 + (X1 - X2) * (splitAtY - Y1) / (Y3 - Y1);
        const CRenPar pa = LerpRenPar(P2, P1, t);
        const CRenPar pb = LerpRenPar(P2, P3, t);
        const CRenPar pc = LerpRenPar(P1, P3, t);
        RenderWaterTriangle(xSplit, Y1, pa, X2, Y2, P2, X1, splitAtY, pb);
        RenderWaterRectangle(X1, xSplit, Y1, splitAtY, pb, pa, pc, pc);
        RenderWaterTriangle(X1, splitAtY, pc, X2, splitAtY, pb, X3, Y3, P3);
    } else if (Y3 <= Y1 && X1 == X3) {
        const int32 xSplit = X2 + (X1 - X2) * (splitAtY - Y1) / (Y3 - Y1);
        const CRenPar pa = LerpRenPar(P2, P1, t);
        const CRenPar pb = LerpRenPar(P2, P3, t);
        const CRenPar pc = LerpRenPar(P1, P3, t);
        RenderWaterTriangle(xSplit, Y1, pa, X2, Y2, P2, X1, splitAtY, pb);
        RenderWaterRectangle(X1, xSplit, splitAtY, Y1, pc, pb, pb, pa);
        RenderWaterTriangle(X1, splitAtY, pc, X2, splitAtY, pb, X3, Y3, P3);
    } else if (Y3 > Y1) {
        const int32 xSplit = X1 + (X2 - X1) * (splitAtY - Y1) / (Y3 - Y1);
        const CRenPar pa = LerpRenPar(P1, P2, t);
        const CRenPar pb = LerpRenPar(P1, P3, t);
        const CRenPar pc = LerpRenPar(P2, P3, t);
        RenderWaterTriangle(X1, Y1, P1, xSplit, Y1, pa, X3, splitAtY, pb);
        RenderWaterRectangle(xSplit, X2, Y1, splitAtY, pa, pc, pb, pc);
        RenderWaterTriangle(xSplit, splitAtY, pb, X2, splitAtY, pc, X3, Y3,
                            P3);
    } else {
        const int32 xSplit = X1 + (X2 - X1) * (splitAtY - Y1) / (Y3 - Y1);
        const CRenPar pa = LerpRenPar(P1, P2, t);
        const CRenPar pb = LerpRenPar(P1, P3, t);
        const CRenPar pc = LerpRenPar(P2, P3, t);
        RenderWaterTriangle(X1, Y1, P1, xSplit, Y1, pa, X3, splitAtY, pb);
        RenderWaterRectangle(xSplit, X2, splitAtY, Y1, pb, pc, pa, pc);
        RenderWaterTriangle(xSplit, splitAtY, pb, X2, splitAtY, pc, X3, Y3,
                            P3);
    }
}

// 0x6BDDC8
void CWaterLevel::RenderFlatWaterTriangle(int32 X1, int32 Y1, CRenPar P1,
                                          int32 X2, int32 Y2, CRenPar P2,
                                          int32 X3, int32 Y3, CRenPar P3) {
    if (X2 - X1 >= 169 && bSplitBigPolys)
        SplitWaterTriangleAlongXLine((X1 + X2) / 2, X1, Y1, P1, X2, Y2, P2, X3,
                                     Y3, P3);
    else
        RenderFlatWaterTriangle_OneLayer(X1, Y1, P1, X2, Y2, P2, X3, Y3, P3, 0);
}

// 0x6BEE3C — recursive halving while a side is >= 169 (X first, then
// signed Y2-Y1), then both layers. The original converts the second
// half into a loop and re-reads bSplitBigPolys each iteration.
void CWaterLevel::RenderFlatWaterRectangle(int32 minX, int32 maxX, int32 Y1,
                                           int32 Y2, CRenPar P1, CRenPar P2,
                                           CRenPar P3, CRenPar P4) {
    while (bSplitBigPolys) {
        if (maxX - minX >= 169) {
            const int32 midX = (minX + maxX) / 2;
            const CRenPar p12 = AvgRenPar(P1, P2);
            const CRenPar p34 = AvgRenPar(P3, P4);
            RenderFlatWaterRectangle(minX, midX, Y1, Y2, P1, p12, P3, p34);
            minX = midX;
            P1 = p12;
            P3 = p34;
        } else if (Y2 - Y1 >= 169) {
            const int32 midY = (Y1 + Y2) / 2;
            const CRenPar p13 = AvgRenPar(P1, P3);
            const CRenPar p24 = AvgRenPar(P2, P4);
            RenderFlatWaterRectangle(minX, maxX, Y1, midY, P1, P2, p13, p24);
            Y1 = midY;
            P1 = p13;
            P2 = p24;
        } else {
            break;
        }
    }
    RenderFlatWaterRectangle_OneLayer(minX, maxX, Y1, Y2, P1, P2, P3, P4, 0);
    RenderFlatWaterRectangle_OneLayer(minX, maxX, Y1, Y2, P1, P2, P3, P4, 1);
}

// 0x6BD248
void CWaterLevel::RenderHighDetailWaterTriangle(int32 X1, int32 Y1, CRenPar P1,
                                                int32 X2, int32 Y2, CRenPar P2,
                                                int32 X3, int32 Y3, CRenPar P3) {
    const CVector centre((X1 + X2 + X3) / 3.0f, (Y1 + Y2 + Y3) / 3.0f, P1.m_Z);
    const float radius = static_cast<float>(X2 - X1) * 0.71f;
    if (!CCamera_IsSphereVisible(TheCamera, centre, radius))
        return;
    const int32 width = X2 - X1;
    const int32 n = width / 2;
    bool tooBig = 3 * n * n > 0xFFF;
    if (n >= 1 && (n * (n - 1) / 2 + 2 * n + 1) > 0x7FF)
        tooBig = true;
    if (tooBig) {
        const int32 quarter = (width >= 0 ? width + 3 : width) / 4;
        SplitWaterTriangleAlongXLine(X1 + 2 * quarter, X1, Y1, P1, X2, Y2, P2,
                                     X3, Y3, P3);
    } else {
        RenderHighDetailWaterTriangle_OneLayer(X1, Y1, P1, X2, Y2, P2, X3, Y3,
                                               P3, 0, 0, 0, n);
    }
}

// 0x6BE140
void CWaterLevel::RenderHighDetailWaterRectangle(int32 minX, int32 maxX,
                                                 int32 Y1, int32 Y2, CRenPar P1,
                                                 CRenPar P2, CRenPar P3,
                                                 CRenPar P4) {
    const float halfW = static_cast<float>(maxX - minX) * 0.5f;
    const float halfH = static_cast<float>(Y1 - Y2) * 0.5f;
    const CVector centre(static_cast<float>(minX + maxX) * 0.5f,
                         static_cast<float>(Y1 + Y2) * 0.5f, P1.m_Z);
    const float radius = std::sqrt(halfW * halfW + halfH * halfH);
    if (!CCamera_IsSphereVisible(TheCamera, centre, radius))
        return;
    const int32 yMin = Y1 < Y2 ? Y1 : Y2;
    const int32 yMax = Y1 < Y2 ? Y2 : Y1;
    const int32 nx = (maxX - minX) / 2;
    const int32 ny = (yMax - yMin) / 2;
    if (6 * nx * ny <= 0xFFF && (nx + 1) * (ny + 1) < 0x800) {
        SetUpWaterFog(minX, yMax, maxX, yMin);
        RenderHighDetailWaterRectangle_OneLayer(minX, maxX, Y1, Y2, P1, P2, P3,
                                                P4, 0, 0, 0, nx, ny);
    } else if (nx > ny) {
        const int32 width = maxX - minX;
        const int32 quarter = (width >= 0 ? width + 3 : width) / 4;
        SplitWaterRectangleAlongXLine(minX + 2 * quarter, minX, maxX, Y1, Y2,
                                      P1, P2, P3, P4);
    } else {
        const int32 height = yMax - yMin;
        const int32 quarter = (height >= 0 ? height + 3 : height) / 4;
        SplitWaterRectangleAlongYLine(yMin + 2 * quarter, minX, maxX, Y1, Y2,
                                      P1, P2, P3, P4);
    }
}

// ------------------------------------------------------------------
// One-layer renderers
// ------------------------------------------------------------------

// 0x6BDE80
void CWaterLevel::RenderFlatWaterTriangle_OneLayer(int32 X1, int32 Y1,
                                                   CRenPar P1, int32 X2,
                                                   int32 Y2, CRenPar P2,
                                                   int32 X3, int32 Y3,
                                                   CRenPar P3, int32 layer) {
    if (TempBufferIndicesStored > 0xFFC || TempBufferVerticesStored >= 0x7FD)
        FlushTempBuffer();
    float scale, u, v;
    LayerUV(layer, X1, Y1, scale, u, v);
    u -= 7.0f;
    v += (Y3 > Y1) ? -7.0f : 7.0f;
    const uint32 colour = ScaledColour(WaterColorDebug, 0.577f, LayerAlpha(layer));
    const int32 base = TempBufferVerticesStored;
    const int32 xs[3] = {X1, X2, X3};
    const int32 ys[3] = {Y1, Y2, Y3};
    const float zs[3] = {P1.m_Z, P2.m_Z, P3.m_Z};
    for (int32 i = 0; i < 3; i++) {
        TempVertex& vert = TempVertexBuffer[base + i];
        vert.x = static_cast<float>(xs[i]);
        vert.y = static_cast<float>(ys[i]);
        vert.z = zs[i] + 0.0f;
        vert.colour = colour;
        vert.u = u + scale * static_cast<float>(xs[i] - X1);
        vert.v = v + scale * static_cast<float>(ys[i] - Y1);
        TempBufferRenderIndexList[TempBufferIndicesStored + i] =
            static_cast<uint16>(base + i);
    }
    TempBufferVerticesStored += 3;
    TempBufferIndicesStored += 3;
}

// 0x6BF1AC
void CWaterLevel::RenderFlatWaterRectangle_OneLayer(int32 minX, int32 maxX,
                                                    int32 Y1, int32 Y2,
                                                    CRenPar P1, CRenPar P2,
                                                    CRenPar P3, CRenPar P4,
                                                    int32 layer) {
    if (TempBufferIndicesStored > 0xFF9 || TempBufferVerticesStored >= 0x7FC)
        FlushTempBuffer();
    float scale, u, v;
    LayerUV(layer, minX, Y1, scale, u, v);
    u -= 7.0f;
    v += (Y2 > Y1) ? -7.0f : 7.0f;
    const uint32 colour = ScaledColour(WaterColor, 0.577f, LayerAlpha(layer));
    const int32 base = TempBufferVerticesStored;
    const int32 xs[4] = {minX, maxX, minX, maxX};
    const int32 ys[4] = {Y1, Y1, Y2, Y2};
    const float zs[4] = {P1.m_Z, P2.m_Z, P3.m_Z, P4.m_Z};
    for (int32 i = 0; i < 4; i++) {
        TempVertex& vert = TempVertexBuffer[base + i];
        vert.x = static_cast<float>(xs[i]);
        vert.y = static_cast<float>(ys[i]);
        vert.z = zs[i] + 0.0f;
        vert.colour = colour;
        vert.u = u + scale * static_cast<float>(xs[i] - minX);
        vert.v = v + scale * static_cast<float>(ys[i] - Y1);
    }
    const int32 indices[6] = {0, 1, 2, 3, 1, 2};
    for (int32 i = 0; i < 6; i++)
        TempBufferRenderIndexList[TempBufferIndicesStored + i] =
            static_cast<uint16>(base + indices[i]);
    TempBufferVerticesStored += 4;
    TempBufferIndicesStored += 6;
}

namespace {
// Distance fade for detailed water waves (TERAMATI): full inside
// 0.75 * DETAILEDWATERDIST, linear to 0 at DETAILEDWATERDIST.
float DetailedFade(float x, float y) {
    const CVector& camPos = CameraPos();
    const float dx = camPos.x - x;
    const float dy = camPos.y - y;
    const float ratio = std::sqrt(dx * dx + dy * dy) /
                        static_cast<float>(DETAILEDWATERDIST);
    if (ratio > 1.0f)
        return 0.0f;
    if (ratio <= 0.75f)
        return 1.0f;
    return 4.0f - 4.0f * ratio;
}
} // namespace

// 0x6BD704 — grid over the triangle: rows i=0..n, cols j=0..n-i.
// Layer 0 computes waves + colours into TempColourBuffer*, layer 1
// reuses those colours with the second texture, layer 2 is the
// highlight pass. Other layers write nothing but still advance the
// counters (TERAMATI).
void CWaterLevel::RenderHighDetailWaterTriangle_OneLayer(
    int32 X1, int32 Y1, CRenPar P1, int32 X2, int32 Y2, CRenPar P2, int32 X3,
    int32 Y3, CRenPar P3, int32 layer, int32, int32, int32 n) {
    TempColourBufferIndex = 0;
    FlushTempBuffer();
    if (n < 0)
        return;
    // Origin corner Pb and far corner Pa on the Y1==Y2 edge.
    const bool apexLeft = (X1 == X3);
    const int32 baseX = apexLeft ? X1 : X2;
    const int32 baseY = apexLeft ? Y1 : Y2;
    const CRenPar& pBase = apexLeft ? P1 : P2;
    const CRenPar& pFar = apexLeft ? P2 : P1;
    const int32 width = apexLeft ? (X2 - X1) : (X1 - X2);
    const int32 stepX = n != 0 ? width / n : 0;
    const int32 stepY = n != 0 ? (Y3 - baseY) / n : 0;
    const float invN = n != 0 ? 1.0f / static_cast<float>(n) : 0.0f;
    float scale, fracU, fracV;
    LayerUV(layer, baseX, baseY, scale, fracU, fracV);
    (void)scale;

    for (int32 i = 0; i <= n; i++) {
        const int32 rowCount = n - i + 1;
        for (int32 j = 0; j < rowCount; j++) {
            const int32 x = baseX + j * stepX;
            const int32 y = baseY + i * stepY;
            const float zBase = pBase.m_Z +
                                i * invN * (P3.m_Z - pBase.m_Z) +
                                j * invN * (pFar.m_Z - pBase.m_Z);
            const int32 vertIndex = TempBufferVerticesStored;
            TempVertex& vert = TempVertexBuffer[vertIndex];
            if (layer == 0) {
                const float fade = DetailedFade(static_cast<float>(x),
                                                static_cast<float>(y));
                const float big = (pBase.m_BigWaves +
                                   i * invN * (P3.m_BigWaves - pBase.m_BigWaves) +
                                   j * invN * (pFar.m_BigWaves - pBase.m_BigWaves)) *
                                  fade;
                const float small =
                    (pBase.m_SmallWaves +
                     i * invN * (P3.m_SmallWaves - pBase.m_SmallWaves) +
                     j * invN * (pFar.m_SmallWaves - pBase.m_SmallWaves)) *
                    fade;
                float z = zBase, shade = 0.0f, glare = 0.0f;
                CalculateWavesForCoordinate(x, y, big, small, &z, &shade,
                                            &glare,
                                            &VecForWaterNormalCalculation);
                vert.x = static_cast<float>(x);
                vert.y = static_cast<float>(y);
                vert.z = z;
                // Quirk (TERAMATI): colour factor is the constant
                // 0.577 here, not the computed shade.
                const uint32 colour = ScaledColour(
                    WaterColor, 0.577f, static_cast<uint32>(AlphaMain) << 24);
                vert.colour = colour;
                TempColourBufferR[TempColourBufferIndex] =
                    static_cast<uint8>(colour & 0xFF);
                TempColourBufferG[TempColourBufferIndex] =
                    static_cast<uint8>((colour >> 8) & 0xFF);
                TempColourBufferB[TempColourBufferIndex] =
                    static_cast<uint8>((colour >> 16) & 0xFF);
                TempColourBufferIndex++;
                vert.u = fracU + j * 0.08f;
                vert.v = fracV + i * 0.08f;
            } else if (layer == 1) {
                vert.u = fracU + j * 0.04f;
                vert.v = fracV + i * 0.04f;
                const int32 ci = TempColourBufferIndex++;
                vert.colour = 0x5A000000u |
                              (static_cast<uint32>(TempColourBufferB[ci]) << 16) |
                              (static_cast<uint32>(TempColourBufferG[ci]) << 8) |
                              TempColourBufferR[ci];
            } else if (layer == 2) {
                vert.x = static_cast<float>(x);
                vert.y = static_cast<float>(y);
                vert.z = zBase + 0.1f;
                const int32 grey = static_cast<int32>(
                    255.0f * (P3.m_SmallWaves - pBase.m_SmallWaves) * invN);
                const uint32 g = static_cast<uint32>(grey) & 0xFF;
                vert.colour = 0xFF000000u | (g << 16) | (g << 8) | g;
                vert.u = TextureShiftHighLightU + j * 0.1f;
                vert.v = TextureShiftHighLightV + i * 0.1f;
            }
            if (i > 0 && j > 0) {
                const int32 prevRowLen = n - i + 2;
                const int32 tris[6] = {vertIndex, vertIndex - 1,
                                       vertIndex - prevRowLen - 1,
                                       vertIndex, vertIndex - prevRowLen,
                                       vertIndex - prevRowLen - 1};
                for (int32 k = 0; k < 6; k++)
                    TempBufferRenderIndexList[TempBufferIndicesStored + k] =
                        static_cast<uint16>(tris[k]);
                TempBufferIndicesStored += 6;
            }
            TempBufferVerticesStored++;
        }
        if (i > 0) {
            const int32 v = TempBufferVerticesStored;
            const int32 tris[3] = {v - 1, v - 2 - (n - i), v - 3 - (n - i)};
            for (int32 k = 0; k < 3; k++)
                TempBufferRenderIndexList[TempBufferIndicesStored + k] =
                    static_cast<uint16>(tris[k]);
            TempBufferIndicesStored += 3;
        }
    }
}

// 0x6BE780 — bilinear grid nx x ny. Layer 0 waves + colours (shade
// factor here, unlike the triangle), layer 1 reuses colours; other
// layers write nothing but advance counters (TERAMATI). Edge columns
// /rows use the exact far-edge coordinates (TERAMATI).
void CWaterLevel::RenderHighDetailWaterRectangle_OneLayer(
    int32 minX, int32 maxX, int32 Y1, int32 Y2, CRenPar P1, CRenPar P2,
    CRenPar P3, CRenPar P4, int32 layer, int32, int32, int32 nx, int32 ny) {
    TempColourBufferIndex = 0;
    FlushTempBuffer();
    if (nx < 0 || ny < 0)
        return;
    float scale, fracU, fracV;
    LayerUV(layer, minX, Y1, scale, fracU, fracV);
    (void)scale;
    const int32 stepX = nx != 0 ? (maxX - minX) / nx : 0;
    const int32 stepXBack = nx != 0 ? (minX - maxX) / nx : 0;
    const int32 stepY = ny != 0 ? (Y2 - Y1) / ny : 0;
    const int32 stepYBack = ny != 0 ? (Y1 - Y2) / ny : 0;
    const float invNx = nx != 0 ? 1.0f / static_cast<float>(nx) : 0.0f;
    const float invNy = ny != 0 ? 1.0f / static_cast<float>(ny) : 0.0f;

    for (int32 i = 0; i <= ny; i++) {
        const int32 y = (i < ny) ? Y1 + i * stepY
                                 : Y2 + (ny - i) * stepYBack;
        const float fy = i * invNy;
        for (int32 j = 0; j <= nx; j++) {
            const int32 x = (j < nx) ? minX + j * stepX
                                     : maxX + (nx - j) * stepXBack;
            const float fx = j * invNx;
            auto bilinear = [&](float a, float b, float c, float d) {
                const float top = a + fx * (b - a);
                const float bottom = c + fx * (d - c);
                return top + fy * (bottom - top);
            };
            const int32 vertIndex = TempBufferVerticesStored;
            TempVertex& vert = TempVertexBuffer[vertIndex];
            if (layer == 0) {
                const float fade = DetailedFade(static_cast<float>(x),
                                                static_cast<float>(y));
                const float big =
                    bilinear(P1.m_BigWaves, P2.m_BigWaves, P3.m_BigWaves,
                             P4.m_BigWaves) *
                    fade;
                const float small =
                    bilinear(P1.m_SmallWaves, P2.m_SmallWaves, P3.m_SmallWaves,
                             P4.m_SmallWaves) *
                    fade;
                float z = bilinear(P1.m_Z, P2.m_Z, P3.m_Z, P4.m_Z);
                float shade = 0.0f, glare = 0.0f;
                CalculateWavesForCoordinate(x, y, big, small, &z, &shade,
                                            &glare,
                                            &VecForWaterNormalCalculation);
                vert.x = static_cast<float>(x);
                vert.y = static_cast<float>(y);
                vert.z = z;
                const uint32 colour = ScaledColour(
                    WaterColor, shade, static_cast<uint32>(AlphaMain) << 24);
                vert.colour = colour;
                TempColourBufferR[TempColourBufferIndex] =
                    static_cast<uint8>(colour & 0xFF);
                TempColourBufferG[TempColourBufferIndex] =
                    static_cast<uint8>((colour >> 8) & 0xFF);
                TempColourBufferB[TempColourBufferIndex] =
                    static_cast<uint8>((colour >> 16) & 0xFF);
                TempColourBufferIndex++;
                vert.u = fracU + j * 0.08f;
                vert.v = fracV + i * 0.08f;
            } else if (layer == 1) {
                vert.u = fracU + j * 0.04f;
                vert.v = fracV + i * 0.04f;
                const int32 ci = TempColourBufferIndex++;
                vert.colour = 0x5A000000u |
                              (static_cast<uint32>(TempColourBufferB[ci]) << 16) |
                              (static_cast<uint32>(TempColourBufferG[ci]) << 8) |
                              TempColourBufferR[ci];
            }
            if (i > 0 && j > 0) {
                const int32 tris[6] = {vertIndex - nx - 1, vertIndex - nx - 2,
                                       vertIndex - 1, vertIndex,
                                       vertIndex - nx - 2, vertIndex - 1};
                for (int32 k = 0; k < 6; k++)
                    TempBufferRenderIndexList[TempBufferIndicesStored + k] =
                        static_cast<uint16>(tris[k]);
                TempBufferIndicesStored += 6;
            }
            TempBufferVerticesStored++;
        }
    }
}

// ------------------------------------------------------------------
// Water fog
// ------------------------------------------------------------------

// 0x6BE600
void CWaterLevel::SetUpWaterFog(int32 x1, int32 y1, int32 x2, int32 y2) {
    if (!m_bWaterFog || gWaterFogIndex > 69)
        return;
    const CVector player = FindPlayerCoors(-1);
    float level = 0.0f, bigWaves = 0.0f, smallWaves = 0.0f;
    if (GetWaterLevelNoWaves(static_cast<float>(x1), static_cast<float>(y1),
                             0.0f, &level, &bigWaves, &smallWaves)) {
        if (bigWaves == 0.0f && smallWaves == 0.0f)
            return;
    } else {
        level = 0.0f;
    }
    if (player.z < level + m_fWaterFogHeight && player.x >= x1 &&
        player.x <= x2 && player.y >= y2 && player.y <= y1)
        gbPlayerIsInsideWaterFog = true;
    ms_WaterFog.minX[gWaterFogIndex] = static_cast<int16>(x1);
    ms_WaterFog.minY[gWaterFogIndex] = static_cast<int16>(y1);
    ms_WaterFog.maxX[gWaterFogIndex] = static_cast<int16>(x2);
    ms_WaterFog.maxY[gWaterFogIndex] = static_cast<int16>(y2);
    ms_WaterFog.z[gWaterFogIndex] = level;
    gWaterFogIndex++;
}

// 0x6C0268
void CWaterLevel::RenderWaterFog() {
    if (!m_bWaterFog || !m_bWaterFogScript)
        return;
    if (CWeather_UnderWaterness >= CPostEffects_m_fWaterFXStartUnderWaterness) {
        gWaterFogIndex = 0;
        return;
    }
    const int32 density = static_cast<int32>(
        CWeather_WaterFogFXControl * static_cast<float>(m_WaterFogDensity));
    if (density == 0) {
        gWaterFogIndex = 0;
        return;
    }
    const int32 fogCount = gWaterFogIndex;
    gWaterFogIndex = 0;

    float fader;
    if (gbPlayerIsInsideWaterFog) {
        fader = fWaterFogInsideFader +
                m_fWaterFogInsideFadeSpeed * CTimer::ms_fTimeStep;
        if (fader > 1.0f)
            fader = 1.0f;
        fWaterFogInsideFader = fader;
        fWaterFogVolumeLeaveFadeWaitTimer = 40.0f; // 0x42200000
    } else {
        fWaterFogVolumeLeaveFadeWaitTimer -= CTimer::ms_fTimeStep;
        if (fWaterFogVolumeLeaveFadeWaitTimer > 0.0f) {
            fader = fWaterFogInsideFader;
        } else {
            fWaterFogVolumeLeaveFadeWaitTimer = 0.0f;
            fader = fWaterFogInsideFader -
                    m_fWaterFogInsideFadeSpeed * CTimer::ms_fTimeStep;
            fWaterFogInsideFader = fader;
            if (fader < 0.0f) {
                fWaterFogInsideFader = 0.0f;
                gbPlayerIsInsideWaterFog = false;
                goto fogVolumes;
            }
        }
    }
    gbPlayerIsInsideWaterFog = false;
    if (fader > 0.0f) {
        const int32 alpha = static_cast<int32>(
            CWeather_WaterFogFXControl *
            static_cast<float>(static_cast<int32>(
                fader * static_cast<float>(m_WaterFogInsideCol.a))));
        CPostEffects_ImmediateModeRenderStatesStore();
        CPostEffects_ImmediateModeRenderStatesSet();
        const int32 width = *reinterpret_cast<int32*>(RsGlobal + 0x8);
        const int32 height = *reinterpret_cast<int32*>(RsGlobal + 0xC);
        CPostEffects_DrawQuad(0.0f, 0.0f, static_cast<float>(width),
                              static_cast<float>(height),
                              m_WaterFogInsideCol.r, m_WaterFogInsideCol.g,
                              m_WaterFogInsideCol.b,
                              static_cast<uint8>(alpha), nullptr);
        CPostEffects_ImmediateModeRenderStatesReStore();
        if (fWaterFogInsideFader == 1.0f)
            return;
    }
fogVolumes:
    CPostEffects_ImmediateModeRenderStatesStore();
    CPostEffects_ImmediateModeRenderStatesSet();
    RwRenderStateSet(6, reinterpret_cast<void*>(1));
    RwRenderStateSet(1, nullptr);
    if (fogCount >= 1) {
        const float step = m_fWaterFogHeight / static_cast<float>(density);
        const int32 layers = static_cast<int32>(
            static_cast<float>(density) * (1.0f - fWaterFogInsideFader));
        const uint32 colour = (static_cast<uint32>(m_WaterFogCol.a) << 24) |
                              (static_cast<uint32>(m_WaterFogCol.b) << 16) |
                              (static_cast<uint32>(m_WaterFogCol.g) << 8) |
                              m_WaterFogCol.r;
        int32 vertCount = 0;
        for (int32 i = 0; i < fogCount; i++) {
            const float xs[6] = {static_cast<float>(ms_WaterFog.minX[i]),
                                 static_cast<float>(ms_WaterFog.maxX[i]),
                                 static_cast<float>(ms_WaterFog.maxX[i]),
                                 static_cast<float>(ms_WaterFog.minX[i]),
                                 static_cast<float>(ms_WaterFog.maxX[i]),
                                 static_cast<float>(ms_WaterFog.minX[i])};
            const float ys[6] = {static_cast<float>(ms_WaterFog.minY[i]),
                                 static_cast<float>(ms_WaterFog.minY[i]),
                                 static_cast<float>(ms_WaterFog.maxY[i]),
                                 static_cast<float>(ms_WaterFog.minY[i]),
                                 static_cast<float>(ms_WaterFog.maxY[i]),
                                 static_cast<float>(ms_WaterFog.maxY[i])};
            float z = ms_WaterFog.z[i];
            for (int32 layer = 0; layer < layers; layer++) {
                for (int32 k = 0; k < 6; k++) {
                    TempVertex& vert = TempVertexBuffer[vertCount];
                    vert.x = xs[k];
                    vert.y = ys[k];
                    vert.z = z;
                    vert.colour = colour;
                    vertCount++;
                    if (vertCount == 0x7FE) {
                        if (RwIm3DTransform(TempVertexBuffer, 0x7FE, nullptr,
                                            8)) {
                            RwIm3DRenderPrimitive(3);
                            RwIm3DEnd();
                        }
                        vertCount = 0;
                    }
                }
                z += step;
            }
        }
        if (vertCount > 0) {
            if (RwIm3DTransform(TempVertexBuffer,
                                static_cast<uint32>(vertCount), nullptr, 8)) {
                RwIm3DRenderPrimitive(3);
                RwIm3DEnd();
            }
        }
    }
    CPostEffects_ImmediateModeRenderStatesReStore();
}

// ------------------------------------------------------------------
// Boat wakes
// ------------------------------------------------------------------

// 0x6BFACC — 4 subdivisions of the quad a/b (near edge) to d/c (far
// edge). The 5th/6th float& params are never read (TERAMATI).
void CWaterLevel::RenderWakeSegment(CVector2D& a, CVector2D& b, CVector2D& c,
                                    CVector2D& d, float&, float&,
                                    float& alphaPrev, float& alpha,
                                    float& zBase) {
    const float amp = 0.2f + 0.4f * CWeather_WindClipped;
    const float timeAngle =
        static_cast<float>(CTimer::m_snTimeInMilliseconds) * 0.0015339355f;
    for (int32 k = 0; k < 4; k++) {
        if (TempBufferIndicesStored > 0xFF9 ||
            TempBufferVerticesStored >= 0x7FC)
            FlushTempBuffer();
        const float t = k * 0.25f;
        const float t2 = (k + 1) * 0.25f;
        auto lerp2 = [](const CVector2D& p, const CVector2D& q, float s) {
            return CVector2D((1.0f - s) * p.x + s * q.x,
                             (1.0f - s) * p.y + s * q.y);
        };
        const CVector2D points[4] = {lerp2(a, b, t), lerp2(a, b, t2),
                                     lerp2(d, c, t2), lerp2(d, c, t)};
        const float alphas[4] = {alphaPrev * aAlphaFade[k],
                                 alphaPrev * aAlphaFade[k + 1],
                                 alpha * aAlphaFade[k + 1],
                                 alpha * aAlphaFade[k]};
        float us[4], vs[4];
        float minU = 0.0f, minV = 0.0f;
        for (int32 i = 0; i < 4; i++) {
            us[i] = points[i].x * 0.25f;
            vs[i] = points[i].y * 0.25f;
            if (i == 0 || us[i] < minU)
                minU = us[i];
            if (i == 0 || vs[i] < minV)
                minV = vs[i];
        }
        const float floorU = std::floor(minU);
        const float floorV = std::floor(minV);
        const int32 base = TempBufferVerticesStored;
        for (int32 i = 0; i < 4; i++) {
            TempVertex& vert = TempVertexBuffer[base + i];
            vert.x = points[i].x;
            vert.y = points[i].y;
            const float fracX = Frac((points[i].x + 3072.0f) * 0.03125f);
            const float fracY = Frac((points[i].y + 3072.0f) * 0.03125f);
            vert.z = zBase +
                     std::sin((fracX + fracY) * 6.2831855f + timeAngle) * amp;
            vert.colour = 0x00FFFFFFu |
                          (static_cast<uint32>(static_cast<int32>(alphas[i]))
                           << 24);
            vert.u = us[i] - floorU;
            vert.v = vs[i] - floorV;
        }
        const int32 indices[6] = {0, 2, 1, 0, 3, 2};
        for (int32 i = 0; i < 6; i++)
            TempBufferRenderIndexList[TempBufferIndicesStored + i] =
                static_cast<uint16>(base + indices[i]);
        TempBufferVerticesStored += 4;
        TempBufferIndicesStored += 6;
    }
}

// 0x6BCA80 — boat field offsets are TERAMATI from the disassembly;
// names are INFERENSI.
void CWaterLevel::RenderBoatWakes() {
    RwRenderStateSet(1, *reinterpret_cast<void**>(gpWaterWakeTex));
    CBoat_FillBoatList();
    const CVector& camPos = CameraPos();
    for (int32 boatIndex = 0; boatIndex < 4; boatIndex++) {
        char* boat = static_cast<char*>(
            CBoat_apFrameWakeGeneratingBoats[static_cast<int16>(boatIndex)]);
        if (!boat)
            break;
        char* matrix = *reinterpret_cast<char**>(boat + 0x18);
        float rightX = 0.0f, rightY = 0.0f;
        if (matrix) {
            rightX = *reinterpret_cast<float*>(matrix + 0x10);
            rightY = *reinterpret_cast<float*>(matrix + 0x14);
        }
        const void* colModel = CEntity_GetColModel(boat);
        float width = *reinterpret_cast<const float*>(
                          static_cast<const char*>(colModel) + 0xC) *
                      0.65f;
        if (*reinterpret_cast<int16*>(boat + 0x32) == 460)
            width *= 0.4f;
        const float boatPosX = matrix
                                   ? *reinterpret_cast<float*>(matrix + 0x30)
                                   : *reinterpret_cast<float*>(boat + 0x8);
        const float boatPosY = matrix
                                   ? *reinterpret_cast<float*>(matrix + 0x34)
                                   : *reinterpret_cast<float*>(boat + 0xC);
        const float dx = boatPosX - camPos.x;
        const float dy = boatPosY - camPos.y;
        const float dist = std::sqrt(dx * dx + dy * dy);
        // Quirk (TERAMATI): the initial alpha is multiplied by 0.0f in
        // the original, so the first segment always starts at alpha 0.
        float alphaPrev = (0.15f + boat[0x9C0] * 0.01f) * 0.0f;
        if (dist > 50.0f)
            alphaPrev *= (80.0f - dist) / 30.0f;
        const int32 numPoints =
            *reinterpret_cast<uint16*>(boat + 0x83C);
        if (numPoints < 2)
            continue;
        const float speed0 = static_cast<uint8>(boat[0x9C0]) * 0.01f;
        const float time0 = *reinterpret_cast<float*>(boat + 0x940);
        float widthPrev = width + (0.5f + 4.0f * speed0) * width *
                                      ((CBoat_WAKE_LIFETIME - time0) /
                                       CBoat_WAKE_LIFETIME);
        const float distFade = (80.0f - dist) / 30.0f;
        float dirX = rightX, dirY = rightY;
        for (int32 j = 1; j < numPoints; j++) {
            const CVector2D& pPrev = *reinterpret_cast<CVector2D*>(
                boat + 0x840 + (j - 1) * 8);
            const CVector2D& p =
                *reinterpret_cast<CVector2D*>(boat + 0x840 + j * 8);
            float segX = pPrev.x - p.x;
            float segY = pPrev.y - p.y;
            const float lenSq = segX * segX + segY * segY;
            bool render = true;
            if (lenSq > 9.0f) {
                const float len = std::sqrt(lenSq);
                segX /= len;
                segY /= len;
                render = len <= 13.0f;
            }
            const float speed =
                static_cast<uint8>(boat[0x9C0 + j]) * 0.01f;
            const float time =
                *reinterpret_cast<float*>(boat + 0x940 + j * 4);
            const float segWidth =
                width + (0.5f + 4.0f * speed) * width *
                            ((CBoat_WAKE_LIFETIME - time) / CBoat_WAKE_LIFETIME);
            CVector2D cornerA(pPrev.x - widthPrev * dirY,
                              pPrev.y + widthPrev * dirX);
            CVector2D cornerB(pPrev.x + widthPrev * dirY,
                              pPrev.y - widthPrev * dirX);
            CVector2D cornerC(p.x + segWidth * segY, p.y - segWidth * segX);
            CVector2D cornerD(p.x - segWidth * segY, p.y + segWidth * segX);
            float alpha = 160.0f -
                          (static_cast<float>(j) /
                           static_cast<float>(numPoints)) *
                              160.0f;
            if (j <= 2)
                alpha *= static_cast<float>(j) / 3.0f;
            alpha *= 0.15f + speed;
            if (dist > 50.0f)
                alpha *= distFade;
            if (render) {
                float zBase = -0.015f; // 0xBCF5C28F in the original
                float unused1 = 0.0f, unused2 = 0.0f;
                RenderWakeSegment(cornerA, cornerB, cornerC, cornerD, unused1,
                                  unused2, alphaPrev, alpha, zBase);
            }
            alphaPrev = alpha;
            widthPrev = segWidth;
            dirX = segX;
            dirY = segY;
        }
    }
    FlushTempBuffer();
}

// ------------------------------------------------------------------
// Ground / depth queries
// ------------------------------------------------------------------
namespace {
// Shared tail of GetGroundLevel(_WS)/GetWaterDepth: vertical line
// from pos.z + range down by range; colPoint z at +0x8, surface/piece
// bytes at +0x23/+0x24 (TERAMATI).
bool ProcessGroundLine(const CVector& pos, float range, float* pfLevel,
                       ColData* pColData) {
    alignas(8) char colPoint[0x40] = {};
    void* entity = nullptr;
    const CVector start(pos.x + 0.0f, pos.y + 0.0f, pos.z + range);
    if (!CWorld_ProcessVerticalLine(start, -range, colPoint, &entity, true,
                                    false, false, false, true, false, nullptr))
        return false;
    *pfLevel = *reinterpret_cast<float*>(colPoint + 0x8);
    if (pColData) {
        pColData->m_nSurfaceType = static_cast<uint8>(colPoint[0x23]);
        pColData->m_nPieceType = static_cast<uint8>(colPoint[0x24]);
    }
    return true;
}
} // namespace

// 0x6BFF84
bool CWaterLevel::GetGroundLevel(const CVector& pos, float* pfLevel,
                                 ColData* pColData, float range) {
    return ProcessGroundLine(pos, range, pfLevel, pColData);
}

// 0x6C0028
bool CWaterLevel::GetGroundLevel_WS(const CVector& pos, float* pfLevel,
                                    ColData* pColData, float range) {
    const uint32 sectorX =
        static_cast<uint32>(static_cast<int32>(std::floor(pos.x / 50.0f + 60.0f)));
    if (sectorX > 119)
        return false;
    const uint32 sectorY =
        static_cast<uint32>(static_cast<int32>(std::floor(pos.y / 50.0f + 60.0f)));
    if (sectorY > 119)
        return false;
    return ProcessGroundLine(pos, range, pfLevel, pColData);
}

// 0x6C0110
bool CWaterLevel::IsLocationOutOfWorldBounds_WS(const CVector& pos,
                                                int32 margin) {
    const int32 sectorX =
        static_cast<int32>(std::floor(pos.x / 50.0f + 60.0f));
    if (sectorX < margin || 120 - margin <= sectorX)
        return true;
    const int32 sectorY =
        static_cast<int32>(std::floor(pos.y / 50.0f + 60.0f));
    return sectorY < margin || 120 - margin <= sectorY;
}

// 0x6C0178
bool CWaterLevel::GetWaterDepth(const CVector& pos, float* pfDepth,
                                float* pfWaterLevel, float* pfGroundLevel) {
    float level = 0.0f;
    if (!GetWaterLevelNoWaves(pos.x, pos.y, pos.z, &level, nullptr, nullptr))
        return false;
    float ground = 0.0f;
    if (!ProcessGroundLine(pos, 30.0f, &ground, nullptr))
        ground = -100.0f;
    if (pfDepth)
        *pfDepth = level - ground;
    if (pfWaterLevel)
        *pfWaterLevel = level;
    if (pfGroundLevel)
        *pfGroundLevel = ground;
    return true;
}

// ------------------------------------------------------------------
// Misc
// ------------------------------------------------------------------

// 0x6BFAC8 — tail-jump in the original; result discarded.
void CWaterLevel::RenderTransparentWater() {
    CGame_CanSeeWaterFromCurrArea();
}

// 0x6C063C — empty in the original.
void CWaterLevel::RenderShipsOnHorizon() {}

// 0x6BFF48
void CWaterLevel::ChangeWaterConfiguration(int32 configuration) {
    if (configuration == m_nWaterConfiguration)
        return;
    m_nWaterConfiguration = configuration;
    WaterLevelInitialise();
}

// 0x6BFF68
void CWaterLevel::SyncWater() {
    m_nWaterTimeOffset = CTimer::m_snTimeInMilliseconds;
}

// 0x6C0640
CObject* CWaterLevel::CreateBeachToy(const CVector& pos, eBeachToy toy) {
    if (CObject_nNoTempObjects > 149)
        return nullptr;
    int32 type = toy;
    if (type == LOUNGE_ANY) {
        // rand() & 7 mapping (TERAMATI jump table).
        static const int32 kLoungeAny[8] = {
            LOUNGE_TOWEL_UP, LOUNGE_WOOD_UP, LOUNGE_TOWEL_UP, LOUNGE_WOOD_DN,
            LOUNGE_TOWEL_UP, LOUNGE_WOOD_DN, LOUNGE_TOWEL_UP, LOUNGE_WOOD_UP};
        type = kLoungeAny[std::rand() & 7];
    } else if (type == BEACHTOWEL_ANY) {
        static const int32 kTowelAny[8] = {10, 9, 8, 7, 8, 9, 10, 7};
        type = kTowelAny[(std::rand() + 3) & 7];
        // Quirk (TERAMATI): this stricter cap is only checked on the
        // BEACHTOWEL_ANY path.
        if (CObject_nNoTempObjects >= 145)
            return nullptr;
    }
    // uint16: orig ldrh zero-extend (0x6C0784), MI_*=0xFFFF
    // diteruskan ke CObject ctor sebagai 65535, bukan -1.
    uint16 model = MI_BEACHBALL;
    bool flat = false;
    switch (type) {
    case BEACHBALL: model = MI_BEACHBALL; break;
    case LOUNGE_WOOD_UP: model = MI_LOUNGE_WOOD_UP; break;
    case LOUNGE_TOWEL_UP: model = MI_LOUNGE_TOWEL_UP; break;
    case LOUNGE_WOOD_DN: model = MI_LOUNGE_WOOD_DN; break;
    case LOTION: model = MI_LOTION; flat = true; break;
    case BEACHTOWEL01: model = MI_BEACHTOWEL01; flat = true; break;
    case BEACHTOWEL02: model = MI_BEACHTOWEL02; flat = true; break;
    case BEACHTOWEL03: model = MI_BEACHTOWEL03; flat = true; break;
    case BEACHTOWEL04: model = MI_BEACHTOWEL04; flat = true; break;
    default: break;
    }
    char* obj = static_cast<char*>(CObject_operatorNew(0x1F8));
    CObject_ctor(obj, model, true);
    if (!obj)
        return nullptr;
    char* matrix = *reinterpret_cast<char**>(obj + 0x18);
    if (matrix) {
        *reinterpret_cast<CVector*>(matrix + 0x30) = pos;
    } else {
        *reinterpret_cast<CVector*>(obj + 0x8) = pos;
    }
    char* rwObject = *reinterpret_cast<char**>(obj + 0x20);
    if (rwObject) {
        char* rwMatrix = *reinterpret_cast<char**>(rwObject + 0x8) + 0x20;
        if (matrix)
            CMatrix_UpdateRwMatrix(matrix, rwMatrix);
        else
            CSimpleTransform_UpdateRwMatrix(obj + 0x8, rwMatrix);
    }
    std::memset(obj + 0x68, 0, 0x18); // velocity/angular velocity
    obj[0x1A0] = 3;
    // Virtual call through vtable+0x28 with the flat flag (name
    // INFERENSI, likely SetIsStatic).
    using VFn = void (*)(void*, bool);
    const VFn vfn = reinterpret_cast<VFn>(
        (*reinterpret_cast<void***>(obj))[0x28 / sizeof(void*)]);
    vfn(obj, flat);
    CObject_nNoTempObjects++;
    *reinterpret_cast<uint32*>(obj + 0x1B4) =
        CTimer::m_snTimeInMilliseconds + 0x2932E00u;
    CWorld_Add(obj);
    return reinterpret_cast<CObject*>(obj);
}

// 0x6BB314
bool IsOnScreen(const CVector& pos, float radius, bool checkFar) {
    char* rwCamera = *reinterpret_cast<char**>(Scene + 0x8);
    const float nearPlane = *reinterpret_cast<float*>(rwCamera + 0xA8);
    const float farPlane = *reinterpret_cast<float*>(rwCamera + 0xAC);
    alignas(8) char matrix[0x50];
    CMatrix_ctor(matrix, rwCamera + 0x40, false);
    const CVector transformed = CMatrix_mulVec(matrix, pos);
    CMatrix_dtor(matrix);
    if (transformed.z <= nearPlane - radius)
        return false;
    if (transformed.z < farPlane)
        return true;
    return !checkFar;
}
