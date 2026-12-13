#pragma once

#include "../../core/Types.h"
#include "Range.h"
#include "Vector.h"

class CObject;
struct ColData;

// CWaterLevel + helpers — Vehicles/WaterLevel.cpp in the original
// (DWARF decl Vehicles/WaterLevel.h:214, byte_size 1: every member is
// static). All 55 ledger symbols reimplemented in WaterLevel.cpp from
// the arm64 disassembly at 0x6B8688..0x6C0874, plus the free helper
// IsOnScreen from the same TU (0x6BB314, not a ledger row).
// Status: reversed, NOT yet verified on device (see ledger).
//
// Declared in DWARF but with no symbol in the binary, so not declared
// here: FixBadVertexSeams, CreateSeaLifeForms, ScriptWaterFogToggle.

// CRenPar — render parameters of one water vertex (DWARF byte_size
// 0x10). Flow is stored scaled by 64 (TERAMATI in WaterLevelInitialise:
// (int8)(flow * 64)).
class CRenPar {
public:
    float m_Z;         // 0x00
    float m_BigWaves;  // 0x04
    float m_SmallWaves;// 0x08
    int8 m_FlowX;      // 0x0C
    int8 m_FlowY;      // 0x0D
    uint8 m_pad[2];    // 0x0E

    CRenPar() = default;
    CRenPar(float z, float bigWaves, float smallWaves, int8 flowX, int8 flowY)
        : m_Z(z), m_BigWaves(bigWaves), m_SmallWaves(smallWaves),
          m_FlowX(flowX), m_FlowY(flowY), m_pad{0, 0} {}
};

VALIDATE_SIZE(CRenPar, 0x10);
VALIDATE_OFFSET(CRenPar, m_Z, 0x0);
VALIDATE_OFFSET(CRenPar, m_BigWaves, 0x4);
VALIDATE_OFFSET(CRenPar, m_SmallWaves, 0x8);
VALIDATE_OFFSET(CRenPar, m_FlowX, 0xC);
VALIDATE_OFFSET(CRenPar, m_FlowY, 0xD);

// CWaterVertex — DWARF byte_size 0x14.
class CWaterVertex {
public:
    int16 m_X;   // 0x00
    int16 m_Y;   // 0x02
    CRenPar m_P; // 0x04
};

VALIDATE_SIZE(CWaterVertex, 0x14);
VALIDATE_OFFSET(CWaterVertex, m_X, 0x0);
VALIDATE_OFFSET(CWaterVertex, m_Y, 0x2);
VALIDATE_OFFSET(CWaterVertex, m_P, 0x4);

// CWaterQuad — DWARF byte_size 0xA. The three flags are bits 0/1/2 of
// the uint16 at 0x8 (DWARF bit_offset 15/14/13 in a 16-bit LE unit).
// Vertex order after AddWaterLevelQuad's sort: Index1 = (minX, Y1),
// Index2 = (maxX, Y1), Index3 = (minX, Y2), Index4 = (maxX, Y2).
class CWaterQuad {
public:
    int16 Index1; // 0x0
    int16 Index2; // 0x2
    int16 Index3; // 0x4
    int16 Index4; // 0x6
    uint16 m_Flags; // 0x8: bit0 bToBeRendered, bit1 bInvisible,
                    // bit2 bLimitedDepth; upper bits preserved as-is
};

VALIDATE_SIZE(CWaterQuad, 0xA);
VALIDATE_OFFSET(CWaterQuad, Index1, 0x0);
VALIDATE_OFFSET(CWaterQuad, m_Flags, 0x8);

// CWaterTriangle — DWARF byte_size 0x8, same flag bits at 0x6.
// Index1/Index2 share a Y (Index1.x <= Index2.x), Index3 is the apex.
class CWaterTriangle {
public:
    int16 Index1; // 0x0
    int16 Index2; // 0x2
    int16 Index3; // 0x4
    uint16 m_Flags; // 0x6
};

VALIDATE_SIZE(CWaterTriangle, 0x8);
VALIDATE_OFFSET(CWaterTriangle, m_Flags, 0x6);

// CRGBA — local copy (duplicates exist in Vehicles/Automobile.h and
// HUD/Radar.h; dedupe when a shared header lands). DWARF byte_size 4.
struct CRGBA {
    uint8 r, g, b, a;
};

VALIDATE_SIZE(CRGBA, 0x4);

// waterFog — queued fog volumes (DWARF byte_size 0x348). Note minY
// holds the larger Y and maxY the smaller (TERAMATI in SetUpWaterFog's
// caller RenderWaterRectangle, which passes yMax as arg 2).
struct waterFog {
    int16 minX[70]; // 0x000
    int16 minY[70]; // 0x08C
    int16 maxX[70]; // 0x118
    int16 maxY[70]; // 0x1A4
    float z[70];    // 0x230
};

VALIDATE_SIZE(waterFog, 0x348);
VALIDATE_OFFSET(waterFog, minY, 0x8C);
VALIDATE_OFFSET(waterFog, maxX, 0x118);
VALIDATE_OFFSET(waterFog, maxY, 0x1A4);
VALIDATE_OFFSET(waterFog, z, 0x230);

// eBeachToy — DWARF enumerators.
enum eBeachToy {
    BEACHBALL = 1,
    LOUNGE_WOOD_UP = 2,
    LOUNGE_TOWEL_UP = 3,
    LOUNGE_WOOD_DN = 4,
    LOUNGE_ANY = 5,
    LOTION = 6,
    BEACHTOWEL01 = 7,
    BEACHTOWEL02 = 8,
    BEACHTOWEL03 = 9,
    BEACHTOWEL04 = 10,
    BEACHTOWEL_ANY = 11,
};

class CWaterLevel {
public:
    static int32 m_nNumOfWaterTriangles;
    static int32 m_nNumOfWaterQuads;
    static int32 m_nNumOfWaterVertices;
    static CWaterTriangle m_aTriangles[6];
    static CWaterQuad m_aQuads[301];
    static CWaterVertex m_aVertices[1021];
    // Per 500x500 block (12x12 over [-3000,3000)^2): low 14 bits are an
    // index, top 2 bits a tag (0 empty, 1 quad, 2 triangle, 3 list).
    static uint16 m_QuadsAndTrianglesInEachBlock[12][12];
    static uint16 m_QuadsAndTrianglesList[700];
    static int32 m_ElementsOnQuadsAndTrianglesList;
    static int32 m_NumBlocksOutsideWorldToBeRendered;
    static int16 m_BlocksToBeRenderedOutsideWorldX[70];
    static int16 m_BlocksToBeRenderedOutsideWorldY[70];
    static float m_CurrentFlowX;
    static float m_CurrentFlowY;
    static float m_CurrentDesiredFlowX;
    static float m_CurrentDesiredFlowY;
    static int32 m_nWaterConfiguration;
    static uint32 m_nWaterTimeOffset;
    static bool m_bWaterFog;       // .data init 1
    static bool m_bWaterFogScript; // .data init 1
    static int32 m_WaterFogHourOfDayStart; // .data init 4
    static int32 m_WaterFogHourOfDayEnd;   // .data init 9
    static int32 m_WaterFogDensity;        // .data init 26
    static float m_fWaterFogHeight;        // .data init 12.0f
    static CRGBA m_WaterFogCol;
    static CRGBA m_WaterFogInsideCol;
    static float m_fWaterFogInsideFadeSpeed; // .data init 0.04f
    static waterFog ms_WaterFog;

    static void WaterLevelInitialise(); // 0x6B8688
    static void AddWaterLevelQuad(int32 X1, int32 Y1, CRenPar P1,
                                  int32 X2, int32 Y2, CRenPar P2,
                                  int32 X3, int32 Y3, CRenPar P3,
                                  int32 X4, int32 Y4, CRenPar P4,
                                  uint32 Flags); // 0x6B8C98
    static void AddWaterLevelTriangle(int32 X1, int32 Y1, CRenPar P1,
                                      int32 X2, int32 Y2, CRenPar P2,
                                      int32 X3, int32 Y3, CRenPar P3,
                                      uint32 Flags); // 0x6B8F7C
    static void FillQuadsAndTrianglesList(); // 0x6B9100
    static void FixVertexOnToLine(CWaterVertex* pVertex, CWaterVertex* pA,
                                  CWaterVertex* pB, float* pf); // 0x6B93E8
    static void AddToQuadsAndTrianglesList(int32 blockX, int32 blockY,
                                           int32 id, uint32 type); // 0x6B9664
    static void MarkQuadsAndPolysToBeRendered(int32 blockX, int32 blockY,
                                               bool isInInterior); // 0x6B9714
    static void Shutdown(); // 0x6B9894
    static int32 AddWaterLevelVertex(int32 X, int32 Y, CRenPar P); // 0x6B98F4
    static void AddWaveToResult(float x, float y, float* pfResult,
                                float bigWaves, float smallWaves,
                                CVector* pNormal); // 0x6B9A34
    static void CalculateWavesOnlyForCoordinate(int32 x, int32 y,
                                                float bigWaves,
                                                float smallWaves,
                                                float* pfResult); // 0x6BA668
    static void AddWaveToResult(int32 x, int32 y, float* pfResult,
                                float bigWaves, float smallWaves); // 0x6BA830
    static bool GetWaterLevel(float x, float y, float z, float* pfLevel,
                              bool touchingWater,
                              CVector* pNormal); // 0x6BA834
    static bool GetWaterLevelNoWaves(float x, float y, float z,
                                     float* pfLevel, float* pfBigWaves,
                                     float* pfSmallWaves); // 0x6BA8DC
    static bool TestQuadToGetWaterLevel(CWaterQuad* pQuad, float x, float y,
                                        float z, float* pfLevel,
                                        float* pfBigWaves,
                                        float* pfSmallWaves); // 0x6BAAFC
    static bool TestTriangleToGetWaterLevel(CWaterTriangle* pTriangle,
                                            float x, float y, float z,
                                            float* pfLevel,
                                            float* pfBigWaves,
                                            float* pfSmallWaves); // 0x6BAD40
    static bool TestLineAgainstWater(CVector a, CVector b,
                                     CVector* pOut); // 0x6BB044
    static void PreRenderWater(); // 0x6BB3A8
    static void ScanThroughBlocks(); // 0x6BB4CC
    static void FindNearestWaterAndItsFlow(); // 0x6BB5F8
    static void HandleBeachToysStuff(); // 0x6BB94C
    static void RenderSeaBedSegment(int32 blockX, int32 blockY, float xa,
                                    float xb, float ya, float yb); // 0x6BB994
    static void RenderDetailedSeaBedSegment(int32 blockX, int32 blockY,
                                            float xa, float xb, float ya,
                                            float yb); // 0x6BBABC
    static void RenderWater(); // 0x6BBCA4
    static void SetCameraRange(); // 0x6BC5CC
    static void RenderAndEmptyRenderBuffer(); // 0x6BC678
    static void RenderWaterTriangle(int32 X1, int32 Y1, CRenPar P1,
                                    int32 X2, int32 Y2, CRenPar P2,
                                    int32 X3, int32 Y3, CRenPar P3); // 0x6BC6F0
    static void RenderWaterRectangle(int32 minX, int32 maxX, int32 Y1,
                                     int32 Y2, CRenPar P1, CRenPar P2,
                                     CRenPar P3, CRenPar P4); // 0x6BC8C0
    static void RenderBoatWakes(); // 0x6BCA80
    static void BlockHit(int32 blockX, int32 blockY); // 0x6BCE60
    // pfA/pfB names are INFERENSI: pfA receives a lighting factor,
    // pfB a sun-glare factor (TERAMATI formulas in WaterLevel.cpp).
    static void CalculateWavesForCoordinate(int32 x, int32 y,
                                            float bigWaves, float smallWaves,
                                            float* pfResult, float* pfA,
                                            float* pfB,
                                            CVector* pNormal); // 0x6BCF08
    static void RenderHighDetailWaterTriangle(int32 X1, int32 Y1, CRenPar P1,
                                              int32 X2, int32 Y2, CRenPar P2,
                                              int32 X3, int32 Y3,
                                              CRenPar P3); // 0x6BD248
    static void SplitWaterTriangleAlongXLine(int32 splitAtX, int32 X1,
                                             int32 Y1, CRenPar P1, int32 X2,
                                             int32 Y2, CRenPar P2, int32 X3,
                                             int32 Y3, CRenPar P3); // 0x6BD3D4
    // The two middle int args are never read by the original and are
    // passed uninitialised by its caller (TERAMATI); kept for mangling.
    static void RenderHighDetailWaterTriangle_OneLayer(
        int32 X1, int32 Y1, CRenPar P1, int32 X2, int32 Y2, CRenPar P2,
        int32 X3, int32 Y3, CRenPar P3, int32 layer, int32, int32,
        int32 numSteps); // 0x6BD704
    static void RenderFlatWaterTriangle(int32 X1, int32 Y1, CRenPar P1,
                                        int32 X2, int32 Y2, CRenPar P2,
                                        int32 X3, int32 Y3, CRenPar P3); // 0x6BDDC8
    static void RenderFlatWaterTriangle_OneLayer(
        int32 X1, int32 Y1, CRenPar P1, int32 X2, int32 Y2, CRenPar P2,
        int32 X3, int32 Y3, CRenPar P3, int32 layer); // 0x6BDE80
    static void RenderHighDetailWaterRectangle(int32 minX, int32 maxX,
                                               int32 Y1, int32 Y2, CRenPar P1,
                                               CRenPar P2, CRenPar P3,
                                               CRenPar P4); // 0x6BE140
    static void SplitWaterRectangleAlongXLine(int32 splitAtX, int32 minX,
                                              int32 maxX, int32 Y1, int32 Y2,
                                              CRenPar P1, CRenPar P2,
                                              CRenPar P3, CRenPar P4); // 0x6BE330
    static void SplitWaterRectangleAlongYLine(int32 splitAtY, int32 minX,
                                              int32 maxX, int32 Y1, int32 Y2,
                                              CRenPar P1, CRenPar P2,
                                              CRenPar P3, CRenPar P4); // 0x6BE498
    static void SetUpWaterFog(int32 x1, int32 y1, int32 x2, int32 y2); // 0x6BE600
    static void RenderHighDetailWaterRectangle_OneLayer(
        int32 minX, int32 maxX, int32 Y1, int32 Y2, CRenPar P1, CRenPar P2,
        CRenPar P3, CRenPar P4, int32 layer, int32, int32, int32 numStepsX,
        int32 numStepsY); // 0x6BE780
    static void RenderFlatWaterRectangle(int32 minX, int32 maxX, int32 Y1,
                                         int32 Y2, CRenPar P1, CRenPar P2,
                                         CRenPar P3, CRenPar P4); // 0x6BEE3C
    static void RenderFlatWaterRectangle_OneLayer(
        int32 minX, int32 maxX, int32 Y1, int32 Y2, CRenPar P1, CRenPar P2,
        CRenPar P3, CRenPar P4, int32 layer); // 0x6BF1AC
    static void SplitWaterTriangleAlongYLine(int32 splitAtY, int32 X1,
                                             int32 Y1, CRenPar P1, int32 X2,
                                             int32 Y2, CRenPar P2, int32 X3,
                                             int32 Y3, CRenPar P3); // 0x6BF474
    static void RenderTransparentWater(); // 0x6BFAC8
    // The 5th/6th float& args are never read by the original and are
    // passed as garbage registers by RenderBoatWakes (TERAMATI).
    static void RenderWakeSegment(CVector2D& a, CVector2D& b, CVector2D& c,
                                  CVector2D& d, float&, float&,
                                  float& alphaPrev, float& alpha,
                                  float& zBase); // 0x6BFACC
    static void ChangeWaterConfiguration(int32 configuration); // 0x6BFF48
    static void SyncWater(); // 0x6BFF68
    static bool GetGroundLevel(const CVector& pos, float* pfLevel,
                               ColData* pColData, float range); // 0x6BFF84
    static bool GetGroundLevel_WS(const CVector& pos, float* pfLevel,
                                  ColData* pColData, float range); // 0x6C0028
    static bool IsLocationOutOfWorldBounds_WS(const CVector& pos,
                                              int32 margin); // 0x6C0110
    static bool GetWaterDepth(const CVector& pos, float* pfDepth,
                              float* pfWaterLevel,
                              float* pfGroundLevel); // 0x6C0178
    static void RenderWaterFog(); // 0x6C0268
    static void RenderShipsOnHorizon(); // 0x6C063C
    static CObject* CreateBeachToy(const CVector& pos, eBeachToy toy); // 0x6C0640
};

VALIDATE_SIZE(CWaterLevel, 0x1);

// Free helper from the same TU (0x6BB314, no ledger row): true when the
// point is in front of the near plane (minus radius) and, if checkFar,
// nearer than the far plane.
bool IsOnScreen(const CVector& pos, float radius, bool checkFar);
