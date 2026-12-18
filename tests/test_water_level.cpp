// Host tests for CWaterLevel. Expected values derived from the arm64
// disassembly semantics (see WaterLevel.cpp). No device, no game
// process. Build:
//   g++ -std=c++17 -Wall -Wextra -O2 tests/test_water_level.cpp
//       source/game/Core/WaterLevel.cpp -o /tmp/test_water_level
#include <cmath>
#include <cstdio>
#include <cstring>

#include "../source/game/Core/WaterLevel.h"
#include "../source/game/Maths/Maths.h"
#include "../source/game/Core/Timer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// ------------------------------------------------------------------
// Stubs for not-yet-reversed externals (strong, test-only).
// ------------------------------------------------------------------
extern "C" {
bool stub_canSeeWater = true;
}
bool CGame_CanSeeWater() asm("_ZN5CGame23CanSeeWaterFromCurrAreaEv");
bool CGame_CanSeeWater() { return stub_canSeeWater; }
int32 stub_currArea asm("_ZN5CGame8currAreaE") = 0;

static const char* stub_lines[8];
static int stub_lineCount = 0;
static int stub_lineIndex = 0;
void* stub_OpenFile(const char*, const char*) asm("_ZN8CFileMgr8OpenFileEPKcS1_");
void* stub_OpenFile(const char*, const char*) {
    stub_lineIndex = 0;
    return reinterpret_cast<void*>(1);
}
int32 stub_CloseFile(unsigned long long) asm("_ZN8CFileMgr9CloseFileEy");
int32 stub_CloseFile(unsigned long long) { return 0; }
char* stub_LoadLine(unsigned long long) asm("_ZN11CFileLoader8LoadLineEy");
char* stub_LoadLine(unsigned long long) {
    if (stub_lineIndex >= stub_lineCount)
        return nullptr;
    return const_cast<char*>(stub_lines[stub_lineIndex++]);
}
void stub_PushTxd() asm("_ZN9CTxdStore14PushCurrentTxdEv");
void stub_PushTxd() {}
void stub_PopTxd() asm("_ZN9CTxdStore13PopCurrentTxdEv");
void stub_PopTxd() {}
int32 stub_FindTxdSlot(const char*) asm("_ZN9CTxdStore11FindTxdSlotEPKc");
int32 stub_FindTxdSlot(const char*) { return 0; }
void stub_SetCurrentTxd(int32, const char*) asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
void stub_SetCurrentTxd(int32, const char*) {}
void* stub_RwTextureRead(const char*, const char*) asm("_Z13RwTextureReadPKcS0_");
void* stub_RwTextureRead(const char*, const char*) {
    static int dummy;
    return &dummy;
}
void stub_RwTextureDestroy(void*) asm("_Z16RwTextureDestroyP9RwTexture");
void stub_RwTextureDestroy(void*) {}
void stub_RwRenderStateSet(int32, void*) asm("_Z16RwRenderStateSet13RwRenderStatePv");
void stub_RwRenderStateSet(int32, void*) {}
static int stub_littleCalls, stub_transformCalls, stub_indexedCalls,
    stub_endCalls;
static uint32 stub_lastTransformCount;
static int32 stub_lastIndexedCount;
void* stub_RwIm3DTransform(void*, uint32, void*, uint32) asm("_Z15RwIm3DTransformP18RxObjSpace3DVertexjP11RwMatrixTagj");
void* stub_RwIm3DTransform(void* v, uint32 count, void*, uint32) {
    stub_transformCalls++;
    stub_lastTransformCount = count;
    return v;
}
void stub_RwIm3DRenderIndexedPrimitive(int32, uint16*, int32)
    asm("_Z28RwIm3DRenderIndexedPrimitive15RwPrimitiveTypePti");
void stub_RwIm3DRenderIndexedPrimitive(int32, uint16*, int32 count) {
    stub_indexedCalls++;
    stub_lastIndexedCount = count;
}
void stub_RwIm3DRenderPrimitive(int32) asm("_Z21RwIm3DRenderPrimitive15RwPrimitiveType");
void stub_RwIm3DRenderPrimitive(int32) {}
void stub_RwIm3DEnd() asm("_Z9RwIm3DEndv");
void stub_RwIm3DEnd() { stub_endCalls++; }
void stub_RwV3dTransformPoints(CVector*, const CVector*, int32, const void*)
    asm("_Z20RwV3dTransformPointsP5RwV3dPKS_iPK11RwMatrixTag");
void stub_RwV3dTransformPoints(CVector*, const CVector*, int32, const void*) {}
void stub_LittleTest() asm("_Z10LittleTestv");
void stub_LittleTest() { stub_littleCalls++; }
void stub_DefinedState() asm("_Z12DefinedStatev");
void stub_DefinedState() {}
void stub_emuSetWater(uint8) asm("_Z12emu_SetWaterh");
void stub_emuSetWater(uint8) {}
void stub_emuSetWaterTime(float) asm("_Z16emu_SetWaterTimef");
void stub_emuSetWaterTime(float) {}
void stub_ScanWorld(CVector2D*, int32, void (*)(int32, int32))
    asm("_ZN10CWorldScan9ScanWorldEP5RwV2diPFviiE");
void stub_ScanWorld(CVector2D*, int32, void (*)(int32, int32)) {}
static bool stub_groundHit = false;
static float stub_groundZ = 0.0f;
bool stub_ProcessVerticalLine(const CVector&, float, void* colPoint, void**,
                              bool, bool, bool, bool, bool, bool, void*)
    asm("_ZN6CWorld19ProcessVerticalLineERK7CVectorfR9CColPointRP7CEntitybbbbb"
        "bP15CStoredCollPoly");
bool stub_ProcessVerticalLine(const CVector&, float, void* colPoint, void**,
                              bool, bool, bool, bool, bool, bool, void*) {
    if (!stub_groundHit)
        return false;
    *reinterpret_cast<float*>(static_cast<char*>(colPoint) + 0x8) = stub_groundZ;
    static_cast<char*>(colPoint)[0x23] = 7;
    static_cast<char*>(colPoint)[0x24] = 9;
    return true;
}
void stub_WorldAdd(void*) asm("_ZN6CWorld3AddEP7CEntity");
void stub_WorldAdd(void*) {}
float stub_Wavyness asm("_ZN8CWeather8WavynessE") = 1.0f;
float stub_SunGlare asm("_ZN8CWeather8SunGlareE") = 0.5f;
float stub_UnderWaterness asm("_ZN8CWeather14UnderWaternessE") = 0.0f;
float stub_WaterFogFXControl asm("_ZN8CWeather17WaterFogFXControlE") = 1.0f;
float stub_WindClipped asm("_ZN8CWeather11WindClippedE") = 0.0f;
char stub_CurrentColours[0x80] asm("_ZN10CTimeCycle16m_CurrentColoursE") = {};
float stub_WaterFXStart asm("_ZN12CPostEffects29m_fWaterFXStartUnderWaternessE") = 1.0f;
void stub_ImmStore() asm("_ZN12CPostEffects30ImmediateModeRenderStatesStoreEv");
void stub_ImmStore() {}
void stub_ImmSet() asm("_ZN12CPostEffects28ImmediateModeRenderStatesSetEv");
void stub_ImmSet() {}
void stub_ImmReStore() asm("_ZN12CPostEffects32ImmediateModeRenderStatesReStoreEv");
void stub_ImmReStore() {}
void stub_DrawQuad(float, float, float, float, uint8, uint8, uint8, uint8, void*)
    asm("_ZN12CPostEffects8DrawQuadEffffhhhhP8RwRaster");
void stub_DrawQuad(float, float, float, float, uint8, uint8, uint8, uint8, void*) {}
char stub_RsGlobal[0x20] asm("RsGlobal") = {};
alignas(8) char stub_TheCamera[0x1000] asm("TheCamera") = {};
bool stub_IsSphereVisible(const void*, const CVector&, float)
    asm("_ZN7CCamera15IsSphereVisibleERK7CVectorf");
bool stub_IsSphereVisible(const void*, const CVector&, float) { return true; }
alignas(8) char stub_Scene[0x40] asm("Scene") = {};
void stub_MatrixCtor(void*, const void*, bool) asm("_ZN7CMatrixC1EP11RwMatrixTagb");
void stub_MatrixCtor(void*, const void*, bool) {}
void stub_MatrixDtor(void*) asm("_ZN7CMatrixD1Ev");
void stub_MatrixDtor(void*) {}
CVector stub_MatrixMul(const void*, const CVector& v) asm("_ZmlRK7CMatrixRK7CVector");
CVector stub_MatrixMul(const void*, const CVector& v) { return v; }
void* stub_FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* stub_FindPlayerPed(int32) { return nullptr; }
CVector stub_FindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector stub_FindPlayerCoors(int32) { return CVector(0.0f, 0.0f, 0.0f); }
void stub_FillBoatList() asm("_ZN5CBoat12FillBoatListEv");
void stub_FillBoatList() {}
void* stub_Boats[4] asm("_ZN5CBoat26apFrameWakeGeneratingBoatsE") = {};
float stub_WakeLifetime asm("_ZN5CBoat13WAKE_LIFETIMEE") = 1000.0f;
void* stub_GetColModel(const void*) asm("_ZN7CEntity11GetColModelEv");
void* stub_GetColModel(const void*) {
    static float colModel[4] = {0, 0, 0, 2.0f};
    return colModel;
}
uint16 stub_nNoTempObjects asm("_ZN7CObject14nNoTempObjectsE") = 0;
void* stub_ObjectNew(uint64) asm("_ZN7CObjectnwEm");
void* stub_ObjectNew(uint64 size) {
    alignas(8) static char buffer[0x400];
    std::memset(buffer, 0, sizeof(buffer));
    (void)size;
    return buffer;
}
void stub_ObjectCtor(void*, int32, bool) asm("_ZN7CObjectC1Eib");
void stub_ObjectCtor(void* self, int32, bool) {
    static void* vtable[16] = {};
    vtable[0x28 / sizeof(void*)] =
        reinterpret_cast<void*>(+[](void*, bool) {});
    *reinterpret_cast<void**>(self) = vtable;
}
void stub_MatrixUpdateRw(const void*, void*)
    asm("_ZNK7CMatrix14UpdateRwMatrixEP11RwMatrixTag");
void stub_MatrixUpdateRw(const void*, void*) {}
void stub_SimpleTransformUpdateRw(const void*, void*)
    asm("_ZNK16CSimpleTransform14UpdateRwMatrixEP11RwMatrixTag");
void stub_SimpleTransformUpdateRw(const void*, void*) {}
int16 stub_MI_BEACHBALL asm("MI_BEACHBALL") = 100;
int16 stub_MI_LOUNGE_WOOD_UP asm("MI_LOUNGE_WOOD_UP") = 101;
int16 stub_MI_LOUNGE_TOWEL_UP asm("MI_LOUNGE_TOWEL_UP") = 102;
int16 stub_MI_LOUNGE_WOOD_DN asm("MI_LOUNGE_WOOD_DN") = 103;
int16 stub_MI_LOTION asm("MI_LOTION") = 104;
int16 stub_MI_BEACHTOWEL01 asm("MI_BEACHTOWEL01") = 105;
int16 stub_MI_BEACHTOWEL02 asm("MI_BEACHTOWEL02") = 106;
int16 stub_MI_BEACHTOWEL03 asm("MI_BEACHTOWEL03") = 107;
int16 stub_MI_BEACHTOWEL04 asm("MI_BEACHTOWEL04") = 108;
float stub_aAlphaFade[8] asm("aAlphaFade") = {1, 1, 1, 1, 1, 1, 1, 1};

// Shared TU globals: storage is defined in WaterLevel.cpp itself
// (adapter two-sided audit), so these are extern views of it.
struct StubVertex { float x, y, z, nx, ny, nz; uint32 colour; float u, v; };
extern StubVertex stub_TempVertexBuffer[] asm("TempVertexBuffer");
extern uint16 stub_TempIndexList[] asm("TempBufferRenderIndexList");
extern int32 stub_VertsStored asm("TempBufferVerticesStored");
extern int32 stub_IndicesStored asm("TempBufferIndicesStored");
extern uint8 stub_ColourR[] asm("TempColourBufferR");
extern uint8 stub_ColourG[] asm("TempColourBufferG");
extern uint8 stub_ColourB[] asm("TempColourBufferB");
extern int32 stub_ColourIndex asm("TempColourBufferIndex");
extern int32 stub_DetailedDist asm("DETAILEDWATERDIST");
extern bool stub_bSplitBigPolys asm("bSplitBigPolys");
extern CRGBA stub_WaterColor asm("WaterColor");
extern CRGBA stub_WaterColorDebug asm("WaterColorDebug");
extern int32 stub_AlphaMain asm("AlphaMain");
extern float stub_TextureShiftU asm("TextureShiftU");
extern float stub_TextureShiftV asm("TextureShiftV");
extern float stub_TextureShiftSecondU asm("TextureShiftSecondU");
extern float stub_TextureShiftSecondV asm("TextureShiftSecondV");
extern float stub_HighLightU asm("TextureShiftHighLightU");
extern float stub_HighLightV asm("TextureShiftHighLightV");
extern float stub_CurrentU asm("CurrentTextureShiftU");
extern float stub_CurrentV asm("CurrentTextureShiftV");
extern float stub_CurrentSecondU asm("CurrentTextureShiftSecondU");
extern float stub_CurrentSecondV asm("CurrentTextureShiftSecondV");
extern CVector stub_VecNormal asm("VecForWaterNormalCalculation");
extern int32 stub_CamMinX asm("CameraRangeMinX");
extern int32 stub_CamMaxX asm("CameraRangeMaxX");
extern int32 stub_CamMinY asm("CameraRangeMinY");
extern int32 stub_CamMaxY asm("CameraRangeMaxY");
void* stub_gpWaterTex asm("gpWaterTex") = nullptr;
void* stub_gpSeaBedTex asm("gpSeaBedTex") = nullptr;
void* stub_gpWaterWakeTex asm("gpWaterWakeTex") = nullptr;

// Weak stubs for already-reversed symbols used by WaterLevel.cpp.
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds = 0;
__attribute__((weak)) float CTimer::ms_fTimeStep = 1.0f;
__attribute__((weak)) uint32 CTimer::m_FrameCounter = 0;
__attribute__((weak)) float CMaths::ms_SinTable[256] = {};
__attribute__((weak)) void CVector::Normalise() {
    const float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f;
    }
}
__attribute__((weak)) CVector CrossProduct(const CVector& a, const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}

static void ResetWater() {
    CWaterLevel::m_nNumOfWaterTriangles = 0;
    CWaterLevel::m_nNumOfWaterQuads = 0;
    CWaterLevel::m_nNumOfWaterVertices = 0;
    CWaterLevel::m_ElementsOnQuadsAndTrianglesList = 0;
    std::memset(CWaterLevel::m_QuadsAndTrianglesInEachBlock, 0,
                sizeof(CWaterLevel::m_QuadsAndTrianglesInEachBlock));
    std::memset(CWaterLevel::m_aQuads, 0, sizeof(CWaterLevel::m_aQuads));
    std::memset(CWaterLevel::m_aTriangles, 0,
                sizeof(CWaterLevel::m_aTriangles));
    stub_VertsStored = 0;
    stub_IndicesStored = 0;
}

int main() {
    for (int i = 0; i < 256; i++)
        CMaths::ms_SinTable[i] = std::sin(i * 6.2831855f / 256.0f);

    // AddWaterLevelVertex: dedup, clamp quirk.
    ResetWater();
    CHECK(CWaterLevel::AddWaterLevelVertex(0, 0, CRenPar(1, 2, 3, 4, 5)) == 0);
    CHECK(CWaterLevel::AddWaterLevelVertex(0, 0, CRenPar(1, 9, 9, 0, 0)) == 0);
    CHECK(CWaterLevel::AddWaterLevelVertex(0, 0, CRenPar(2, 0, 0, 0, 0)) == 1);
    const int32 clamped =
        CWaterLevel::AddWaterLevelVertex(5000, -5000, CRenPar(9, 9, 9, 9, 9));
    CHECK(CWaterLevel::m_aVertices[clamped].m_X == 3000);
    CHECK(CWaterLevel::m_aVertices[clamped].m_Y == -3000);
    CHECK(CWaterLevel::m_aVertices[clamped].m_P.m_Z == 0.0f);
    CHECK(CWaterLevel::m_aVertices[clamped].m_P.m_BigWaves == 1.0f);

    // Quad add + sort + flags.
    ResetWater();
    CWaterLevel::AddWaterLevelQuad(100, 100, CRenPar(10, 1, 0, 0, 0), 0, 100,
                                   CRenPar(10, 1, 0, 0, 0), 100, 0,
                                   CRenPar(10, 1, 0, 0, 0), 0, 0,
                                   CRenPar(10, 1, 0, 0, 0), 3);
    CHECK(CWaterLevel::m_nNumOfWaterQuads == 1);
    const CWaterQuad& q = CWaterLevel::m_aQuads[0];
    CHECK(CWaterLevel::m_aVertices[q.Index1].m_X == 0);
    CHECK(CWaterLevel::m_aVertices[q.Index1].m_Y == 0);
    CHECK(CWaterLevel::m_aVertices[q.Index2].m_X == 100);
    CHECK(CWaterLevel::m_aVertices[q.Index3].m_Y == 100);
    CHECK((q.m_Flags & 0x2) == 0); // visible (flags&1)
    CHECK((q.m_Flags & 0x4) != 0); // limited depth (flags&2)
    // Degenerate quad rejected.
    CWaterLevel::AddWaterLevelQuad(5, 0, CRenPar(), 5, 10, CRenPar(), 5, 20,
                                   CRenPar(), 5, 30, CRenPar(), 1);
    CHECK(CWaterLevel::m_nNumOfWaterQuads == 1);

    // Fill + query.
    CWaterLevel::FillQuadsAndTrianglesList();
    float level = -1, big = -1, small = -1;
    CHECK(CWaterLevel::GetWaterLevelNoWaves(50, 50, 10, &level, &big, &small));
    CHECK(Near(level, 10.0f));
    CHECK(Near(big, 1.0f));
    // Depth check: z far above level fails, but pfBigWaves null skips it.
    CHECK(!CWaterLevel::GetWaterLevelNoWaves(50, 50, 100, &level, &big, &small));
    CHECK(CWaterLevel::GetWaterLevelNoWaves(50, 50, 100, &level, nullptr,
                                            &small));
    // Outside world: level 0, big 1, small 0.
    CHECK(CWaterLevel::GetWaterLevelNoWaves(10000, 0, 0, &level, &big, &small));
    CHECK(Near(level, 0.0f) && Near(big, 1.0f) && Near(small, 0.0f));

    // Triangle query.
    ResetWater();
    CWaterLevel::AddWaterLevelTriangle(0, 0, CRenPar(4, 1, 0, 0, 0), 100, 0,
                                       CRenPar(4, 1, 0, 0, 0), 0, 100,
                                       CRenPar(8, 1, 0, 0, 0), 1);
    CWaterLevel::FillQuadsAndTrianglesList();
    CHECK(CWaterLevel::GetWaterLevelNoWaves(10, 10, 4, &level, &big, &small));
    CHECK(Near(level, 4.4f));
    CHECK(!CWaterLevel::GetWaterLevelNoWaves(90, 90, 4, &level, &big, &small));

    // Waves: zero wavyness -> no change; normal z dominant.
    stub_Wavyness = 0.0f;
    float result = 5.0f;
    CWaterLevel::CalculateWavesOnlyForCoordinate(10, 20, 1.0f, 1.0f, &result);
    CHECK(Near(result, 5.0f));
    stub_Wavyness = 1.0f;
    CVector normal;
    float shade = 0, glare = 0;
    result = 0.0f;
    CWaterLevel::CalculateWavesForCoordinate(0, 0, 0.0f, 0.0f, &result, &shade,
                                             &glare, &normal);
    CHECK(Near(normal.z, 1.0f));
    CHECK(Near(shade, 0.577f * 0.65f + 0.27f));

    // AddWaveToResult float: touching check in GetWaterLevel.
    ResetWater();
    CWaterLevel::AddWaterLevelQuad(0, 0, CRenPar(10, 0, 0, 0, 0), 100, 0,
                                   CRenPar(10, 0, 0, 0, 0), 0, 100,
                                   CRenPar(10, 0, 0, 0, 0), 100, 100,
                                   CRenPar(10, 0, 0, 0, 0), 1);
    CWaterLevel::FillQuadsAndTrianglesList();
    level = -1;
    CHECK(!CWaterLevel::GetWaterLevel(50, 50, 0, &level, false, nullptr));
    CHECK(Near(level, 0.0f)); // reset by the >3 check
    CHECK(CWaterLevel::GetWaterLevel(50, 50, 9, &level, false, nullptr));
    CHECK(Near(level, 10.0f));

    // TestLineAgainstWater: crossing z=0 inside quad; pOut overwritten
    // even on failure.
    CVector out(9, 9, 9);
    CHECK(CWaterLevel::TestLineAgainstWater(CVector(50, 50, 10),
                                            CVector(50, 50, -10), &out));
    CHECK(Near(out.z, 0.0f));
    out = CVector(9, 9, 9);
    CHECK(!CWaterLevel::TestLineAgainstWater(CVector(50, 50, 10),
                                             CVector(50, 50, 20), &out));
    CHECK(!Near(out.x, 9.0f));

    // Block list tagging.
    ResetWater();
    CWaterLevel::AddToQuadsAndTrianglesList(0, 0, 5, 1);
    CHECK(CWaterLevel::m_QuadsAndTrianglesInEachBlock[0][0] == (0x4000 | 5));
    CWaterLevel::AddToQuadsAndTrianglesList(0, 0, 6, 2);
    CHECK((CWaterLevel::m_QuadsAndTrianglesInEachBlock[0][0] >> 14) == 3);
    CHECK(CWaterLevel::m_ElementsOnQuadsAndTrianglesList == 3);
    CWaterLevel::AddToQuadsAndTrianglesList(0, 0, 7, 1);
    CHECK(CWaterLevel::m_ElementsOnQuadsAndTrianglesList == 4);
    CHECK(CWaterLevel::m_QuadsAndTrianglesList[2] == (0x4000 | 7));
    CHECK(CWaterLevel::m_QuadsAndTrianglesList[3] == 0);

    // MarkQuadsAndPolysToBeRendered + BlockHit outside list.
    ResetWater();
    CWaterLevel::AddWaterLevelQuad(0, 0, CRenPar(0, 1, 0, 0, 0), 100, 0,
                                   CRenPar(0, 1, 0, 0, 0), 0, 100,
                                   CRenPar(0, 1, 0, 0, 0), 100, 100,
                                   CRenPar(0, 1, 0, 0, 0), 1);
    CWaterLevel::FillQuadsAndTrianglesList();
    CWaterLevel::BlockHit(6, 6);
    CHECK((CWaterLevel::m_aQuads[0].m_Flags & 0x1) != 0);
    CWaterLevel::m_NumBlocksOutsideWorldToBeRendered = 0;
    CWaterLevel::BlockHit(-1, 6);
    CHECK(CWaterLevel::m_NumBlocksOutsideWorldToBeRendered == 1);
    CWaterLevel::BlockHit(5, 5); // interior block: not queued outside
    CHECK(CWaterLevel::m_NumBlocksOutsideWorldToBeRendered == 1);

    // FixVertexOnToLine.
    CWaterVertex va{0, 0, CRenPar(0, 0, 0, 0, 0)};
    CWaterVertex vb{100, 0, CRenPar(10, 2, 4, 64, -64)};
    CWaterVertex vv{50, 0, CRenPar(99, 99, 99, 0, 0)};
    float pf = 0.0f;
    CWaterLevel::FixVertexOnToLine(&vv, &va, &vb, &pf);
    CHECK(Near(vv.m_P.m_Z, 5.0f));
    CHECK(Near(vv.m_P.m_BigWaves, 1.0f));
    CHECK(vv.m_P.m_FlowX == 32);
    CHECK(pf > 0.0f);

    // WaterLevelInitialise parsing incl. FlowY quirk.
    stub_lines[0] = "* comment";
    stub_lines[1] =
        "0 0 1 0.5 0.25 1 0  100 0 1 0 0.75 1 0  0 100 1 0 0 1 0  "
        "100 100 1 0 0 1 0  3";
    stub_lineCount = 2;
    CWaterLevel::m_nWaterConfiguration = 0;
    CWaterLevel::WaterLevelInitialise();
    CHECK(CWaterLevel::m_nNumOfWaterQuads == 1);
    // P1 flowY from vertex2 slot 0.75*64 = 48, not 0.25*64 = 16.
    bool foundFlowY = false;
    for (int i = 0; i < CWaterLevel::m_nNumOfWaterVertices; i++)
        if (CWaterLevel::m_aVertices[i].m_X == 0 &&
            CWaterLevel::m_aVertices[i].m_Y == 0 &&
            CWaterLevel::m_aVertices[i].m_P.m_FlowY == 48)
            foundFlowY = true;
    CHECK(foundFlowY);

    // Ground / bounds / depth.
    stub_groundHit = true;
    stub_groundZ = -5.0f;
    float ground = 0;
    CHECK(CWaterLevel::GetGroundLevel(CVector(0, 0, 10), &ground, nullptr,
                                      30.0f));
    CHECK(Near(ground, -5.0f));
    CHECK(!CWaterLevel::GetGroundLevel_WS(CVector(10000, 0, 0), &ground,
                                          nullptr, 30.0f));
    CHECK(CWaterLevel::IsLocationOutOfWorldBounds_WS(CVector(-2900, 0, 0), 5));
    CHECK(!CWaterLevel::IsLocationOutOfWorldBounds_WS(CVector(0, 0, 0), 5));
    float depth = 0, waterLevel = 0, groundLevel = 0;
    CHECK(CWaterLevel::GetWaterDepth(CVector(50, 50, 10), &depth, &waterLevel,
                                     &groundLevel));
    CHECK(Near(depth, waterLevel - groundLevel));

    // Flat rectangle one-layer writes 4 verts / 6 indices.
    ResetWater();
    CWaterLevel::RenderFlatWaterRectangle_OneLayer(
        0, 100, 0, 100, CRenPar(1, 0, 0, 0, 0), CRenPar(1, 0, 0, 0, 0),
        CRenPar(1, 0, 0, 0, 0), CRenPar(1, 0, 0, 0, 0), 0);
    CHECK(stub_VertsStored == 4);
    CHECK(stub_IndicesStored == 6);
    CHECK((stub_TempVertexBuffer[0].colour >> 24) == 160);

    // Sea bed segment.
    ResetWater();
    CWaterLevel::RenderSeaBedSegment(6, 6, 0.0f, 1.0f, 0.0f, 1.0f);
    CHECK(stub_VertsStored == 4 && stub_IndicesStored == 6);
    CHECK(Near(stub_TempVertexBuffer[0].x, 0.0f));
    CHECK(Near(stub_TempVertexBuffer[0].z, -70.0f));
    CHECK(stub_TempVertexBuffer[0].colour == 0xFF505050u);

    // Wake segment: 4 subdivisions.
    ResetWater();
    CVector2D a(0, 0), b(10, 0), c(10, 10), d(0, 10);
    float unused1 = 0, unused2 = 0, alphaPrev = 100, alpha = 50, zBase = 0;
    CWaterLevel::RenderWakeSegment(a, b, c, d, unused1, unused2, alphaPrev,
                                   alpha, zBase);
    CHECK(stub_VertsStored == 16);
    CHECK(stub_IndicesStored == 24);

    // CreateBeachToy cap.
    stub_nNoTempObjects = 150;
    CHECK(CWaterLevel::CreateBeachToy(CVector(0, 0, 0), BEACHBALL) == nullptr);
    stub_nNoTempObjects = 0;
    CHECK(CWaterLevel::CreateBeachToy(CVector(1, 2, 3), BEACHBALL) != nullptr);
    CHECK(stub_nNoTempObjects == 1);

    // SyncWater / ChangeWaterConfiguration no-op.
    CTimer::m_snTimeInMilliseconds = 12345;
    CWaterLevel::SyncWater();
    CHECK(CWaterLevel::m_nWaterTimeOffset == 12345);
    CWaterLevel::m_nWaterConfiguration = 0;
    CWaterLevel::ChangeWaterConfiguration(0); // no re-init
    CHECK(CWaterLevel::m_nWaterConfiguration == 0);

    // RenderAndEmptyRenderBuffer: guard is != 0 (cbz in all 9
    // inlined FlushTempBuffer copies), so a negative vertex
    // counter still flushes with the counter as uint32 count;
    // zero skips the sinks but still resets both counters.
    ResetWater();
    stub_littleCalls = stub_transformCalls = stub_indexedCalls =
        stub_endCalls = 0;
    stub_VertsStored = -1;
    stub_IndicesStored = -2;
    CWaterLevel::RenderAndEmptyRenderBuffer();
    CHECK(stub_littleCalls == 1 && stub_transformCalls == 1 &&
          stub_indexedCalls == 1 && stub_endCalls == 1);
    CHECK(stub_lastTransformCount == 0xFFFFFFFFu);
    CHECK(stub_lastIndexedCount == -2);
    CHECK(stub_VertsStored == 0 && stub_IndicesStored == 0);
    stub_VertsStored = 0;
    stub_IndicesStored = 9;
    CWaterLevel::RenderAndEmptyRenderBuffer();
    CHECK(stub_littleCalls == 1 && stub_transformCalls == 1);
    CHECK(stub_VertsStored == 0 && stub_IndicesStored == 0);

    if (failures == 0)
        std::printf("all water level tests passed\n");
    return failures ? 1 : 0;
}
