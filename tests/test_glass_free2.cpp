// Host tests for CFallingGlassPane::Update/Render (GlassFree2,
// reversed, not device-verified). Weak stubs for externals
// already reversed in other TUs (CrossProduct / operator* /
// CVector::Normalise / CRGBA ctor / CAudioEngine / Fx_c::AddGlass
// / CGlass::Render*Polys / CMatrix dtor); glass.cpp TU globals
// and asm-label externals get raw storage here. rand() is the
// real libc one, seeded for determinism. No libc/libm/std::/
// new/delete/vtable stubs.
#include "../source/game/Renderer/GlassFree2.h"

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- storage for glass.cpp globals / asm-label externals ----
// (defined in Glass.cpp / other TUs in the real link)
float CentersWithTriangle[10];
int32 TempBufferIndicesStoredHiLight;
int32 TempBufferVerticesStoredHiLight;
int32 TempBufferIndicesStoredShattered;
int32 TempBufferVerticesStoredShattered;
int32 TempBufferIndicesStoredReflection;
int32 TempBufferVerticesStoredReflection;

alignas(16) char g_theCamera[0xA00] asm("TheCamera");
uint32 g_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
float g_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
alignas(16) char g_audioEngine[0x100] asm("AudioEngine");
alignas(16) char g_fxStorage[0x100] asm("g_fx");
alignas(16) char g_tempVerts[0x800 * 0x24]
    asm("TempVertexBuffer");
uint16 g_tempIndices[0x1000] asm("TempBufferRenderIndexList");

// ---- weak stubs: reversed externals ----
__attribute__((weak)) CVector CrossProduct(const CVector& a,
                                           const CVector& b) {
    return CVector(a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z,
                   a.x * b.y - a.y * b.x);
}
__attribute__((weak)) CVector operator*(const CMatrix& m,
                                        const CVector& v) {
    return CVector(m.xx * v.x + m.xy * v.y + m.xz * v.z + m.tx,
                   m.yx * v.x + m.yy * v.y + m.yz * v.z + m.ty,
                   m.zx * v.x + m.zy * v.y + m.zz * v.z + m.tz);
}
__attribute__((weak)) void CVector::Normalise() {
    float mag = std::sqrt(x * x + y * y + z * z);
    if (mag > 0.0f) {
        x /= mag;
        y /= mag;
        z /= mag;
    } else {
        x = 1.0f; // original zero-length quirk
    }
}
__attribute__((weak)) CMatrix::~CMatrix() {}
__attribute__((weak)) CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_,
                                   uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}

static int g_audioCalls, g_lastAudioEvent;
static CVector g_lastAudioPos;
__attribute__((weak)) void CAudioEngine::ReportGlassCollisionEvent(
    int32 event, CVector& pos) {
    CHECK(reinterpret_cast<char*>(this) == g_audioEngine);
    g_audioCalls++;
    g_lastAudioEvent = event;
    g_lastAudioPos = pos;
}

static int g_addGlassCalls;
static CVector g_addGlassPos[8];
static uint8 g_addGlassColour[8][4];
static float g_addGlassSize[8];
static int32 g_addGlassCount[8];
__attribute__((weak)) void Fx_c::AddGlass(CVector& position,
                                          RwRGBA& colour, float scale,
                                          int32 count) {
    CHECK(reinterpret_cast<char*>(this) == g_fxStorage);
    if (g_addGlassCalls < 8) {
        g_addGlassPos[g_addGlassCalls] = position;
        std::memcpy(g_addGlassColour[g_addGlassCalls], &colour, 4);
        g_addGlassSize[g_addGlassCalls] = scale;
        g_addGlassCount[g_addGlassCalls] = count;
    }
    g_addGlassCalls++;
}

static int g_hiLightFlushes, g_shatteredFlushes;
__attribute__((weak)) void CGlass::RenderHiLightPolys() {
    g_hiLightFlushes++;
    TempBufferVerticesStoredHiLight = 0; // real one resets to base
    TempBufferIndicesStoredHiLight = 0;
}
__attribute__((weak)) void CGlass::RenderShatteredPolys() {
    g_shatteredFlushes++;
    TempBufferVerticesStoredShattered = 0x400;
    TempBufferIndicesStoredShattered = 0x800;
}

// ---- helpers ----
template <typename T>
static T& fieldAt(void* base, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
static float& vertFloat(int32 vertex, int32 offset) {
    return fieldAt<float>(g_tempVerts, vertex * 0x24 + offset);
}
static uint32& vertColour(int32 vertex) {
    return fieldAt<uint32>(g_tempVerts, vertex * 0x24 + 0x18);
}

static CFallingGlassPane makePane() {
    CFallingGlassPane pane{};
    pane.Matrix.xx = pane.Matrix.yy = pane.Matrix.zz = 1.0f;
    pane.Matrix.tx = 10.0f;
    pane.Matrix.ty = 20.0f;
    pane.Matrix.tz = 30.0f;
    pane.TimeOfActivation = 1000;
    pane.GroundZ = 0.0f;
    pane.ScaleShatteredTexture = 2.0f;
    pane.TriangleType = 0;
    pane.Active = true;
    pane.bShattered = false;
    pane.bWindScreen = false;
    return pane;
}

static void resetBuffers() {
    std::memset(g_tempVerts, 0xAB, sizeof(g_tempVerts));
    std::memset(g_tempIndices, 0xAB, sizeof(g_tempIndices));
    TempBufferVerticesStoredHiLight = 0;
    TempBufferIndicesStoredHiLight = 0;
    TempBufferVerticesStoredShattered = 0x400;
    TempBufferIndicesStoredShattered = 0x800;
    g_hiLightFlushes = g_shatteredFlushes = 0;
}

int main() {
    // Layout pins (also in Glass.h / GlassFree2.h).
    CHECK(sizeof(CFallingGlassPane) == 0x78);
    CHECK(sizeof(CRGBA) == 0x4);

    const float centers[10] = {0.13333334f, 0.5f,        0.46666667f,
                               0.83333331f, 0.36666667f, 0.16666667f,
                               0.7f,        0.5f,        0.9f,
                               0.33333334f};
    std::memcpy(CentersWithTriangle, centers, sizeof(centers));

    // Camera: no matrix, simple transform at the pane position,
    // up row +0x980 = (0,0,1).
    std::memset(g_theCamera, 0, sizeof(g_theCamera));
    fieldAt<CVector>(g_theCamera, 0x8) = CVector(10.0f, 20.0f, 30.0f);
    fieldAt<CVector>(g_theCamera, 0x980) = CVector(0.0f, 0.0f, 1.0f);

    // ---- Update: not yet activated (unsigned compare) ----
    g_timeMs = 999;
    g_timeStep = 2.0f;
    {
        CFallingGlassPane pane = makePane();
        pane.MoveSpeed = CVector(1.0f, 2.0f, 3.0f);
        pane.Update();
        CHECK_F(pane.Matrix.tx, 10.0f);
        CHECK_F(pane.MoveSpeed.z, 3.0f);
        CHECK(pane.Active);
    }

    // ---- Update: translation scale / gravity / spin ----
    g_timeMs = 1000; // exactly at activation: runs
    {
        CFallingGlassPane pane = makePane();
        pane.MoveSpeed = CVector(1.0f, 2.0f, 3.0f);
        pane.Spin = CVector(0.0f, 0.0f, 0.1f);
        pane.Update();
        // scale 0.35 (not windscreen), timeStep 2
        CHECK_F(pane.Matrix.tx, 10.0f + 0.35f * 2.0f);
        CHECK_F(pane.Matrix.ty, 20.0f + 0.35f * 4.0f);
        CHECK_F(pane.Matrix.tz, 30.0f + 0.35f * 6.0f);
        CHECK_F(pane.MoveSpeed.z, 3.0f - 0.02f * 2.0f);
        // spin not scaled by timeStep: col0 += Spin x col0 etc.
        CHECK_F(pane.Matrix.xx, 1.0f);
        CHECK_F(pane.Matrix.yx, 0.1f);
        CHECK_F(pane.Matrix.xy, -0.1f);
        CHECK_F(pane.Matrix.yy, 1.0f);
        CHECK_F(pane.Matrix.zz, 1.0f);
        CHECK(pane.Active);
    }
    {
        CFallingGlassPane pane = makePane();
        pane.bWindScreen = true;
        pane.MoveSpeed = CVector(1.0f, 0.0f, 0.0f);
        pane.Update();
        CHECK_F(pane.Matrix.tx, 12.0f); // full speed
        CHECK_F(pane.MoveSpeed.z, -0.01f * 2.0f); // slower fall
    }

    // ---- Update: ground hit, audio + debris ----
    g_timeStep = 1.0f;
    g_audioCalls = 0;
    g_addGlassCalls = 0;
    {
        CFallingGlassPane pane = makePane();
        pane.Matrix.tz = 5.0f;
        pane.GroundZ = 6.0f;
        pane.MoveSpeed = CVector(0.0f, 0.0f, 0.0f);
        std::srand(1234);
        pane.Update();
        CHECK(!pane.Active);
        CHECK(g_audioCalls == 1);
        CHECK(g_lastAudioEvent == 127);
        CHECK_F(g_lastAudioPos.x, 10.0f);
        CHECK_F(g_lastAudioPos.y, 20.0f);
        CHECK_F(g_lastAudioPos.z, 6.0f); // GroundZ, not tz
        CHECK(g_addGlassCalls == 4);
        std::srand(1234); // replay the same rand() sequence
        for (int32 i = 0; i < 4; i++) {
            float expected =
                float(std::rand()) * 0x1p-31f * 0.04f + 0.02f;
            CHECK_F(g_addGlassSize[i], expected);
            CHECK(g_addGlassCount[i] == 1);
            CHECK(g_addGlassColour[i][0] == 255);
            CHECK(g_addGlassColour[i][1] == 255);
            CHECK(g_addGlassColour[i][2] == 255);
            CHECK(g_addGlassColour[i][3] == 32);
            CHECK_F(g_addGlassPos[i].z, 6.0f);
        }
    }
    // Windscreen ground hit: audio, but no debris.
    g_audioCalls = 0;
    g_addGlassCalls = 0;
    {
        CFallingGlassPane pane = makePane();
        pane.bWindScreen = true;
        pane.Matrix.tz = 5.0f;
        pane.GroundZ = 6.0f;
        pane.Update();
        CHECK(!pane.Active);
        CHECK(g_audioCalls == 1);
        CHECK(g_addGlassCalls == 0);
    }
    // tz == GroundZ exactly: still active (strict <).
    {
        CFallingGlassPane pane = makePane();
        pane.Matrix.tz = 6.0f;
        pane.GroundZ = 6.0f;
        pane.Update();
        CHECK(pane.Active);
    }

    // ---- Render: highlight triangle, full fade ----
    // normal (0,1,0), camUp (0,0,1): d = -0.57, alphaFull = 28.
    g_timeMs = 2000; // age 1000 > 500
    resetBuffers();
    {
        CFallingGlassPane pane = makePane();
        pane.Render();
        CHECK(g_hiLightFlushes == 0);
        CHECK(TempBufferVerticesStoredHiLight == 3);
        CHECK(TempBufferIndicesStoredHiLight == 6);
        CHECK(vertColour(0) == 0x1C1C1C1Cu);
        CHECK(vertColour(1) == 0x1C1C1C1Cu);
        CHECK(vertColour(2) == 0x1C1C1C1Cu);
        // type 0 verts around centre (0.1333, 0.5), identity basis
        CHECK_F(vertFloat(0, 0x0), 10.0f - 0.13333334f);
        CHECK_F(vertFloat(0, 0x4), 20.0f);
        CHECK_F(vertFloat(0, 0x8), 29.5f);
        CHECK_F(vertFloat(1, 0x8), 30.5f);
        CHECK_F(vertFloat(2, 0x0), 10.0f + 0.4f - 0.13333334f);
        CHECK_F(vertFloat(2, 0x8), 30.0f);
        // fixed highlight UVs
        CHECK_F(vertFloat(0, 0x1C), 0.5f);
        CHECK_F(vertFloat(0, 0x20), 0.5f);
        CHECK_F(vertFloat(1, 0x1C), 0.5f);
        CHECK_F(vertFloat(1, 0x20), 0.6f);
        CHECK_F(vertFloat(2, 0x1C), 0.6f);
        CHECK_F(vertFloat(2, 0x20), 0.6f);
        // double-sided indices, normals untouched (0xAB fill)
        const uint16 expected[6] = {0, 1, 2, 0, 2, 1};
        for (int32 i = 0; i < 6; i++)
            CHECK(g_tempIndices[i] == expected[i]);
        CHECK(fieldAt<uint8>(g_tempVerts, 0xC) == 0xAB);
        // not shattered: shattered segment untouched
        CHECK(TempBufferVerticesStoredShattered == 0x400);
        CHECK(TempBufferIndicesStoredShattered == 0x800);
    }

    // ---- Render: fade ramp / pre-activation / wrapped clock ----
    resetBuffers();
    g_timeMs = 1250; // age 250: alpha = int(0.5 * 28) = 14
    {
        CFallingGlassPane pane = makePane();
        pane.Render();
        CHECK(vertColour(0) == 0x0E0E0E0Eu);
    }
    resetBuffers();
    g_timeMs = 500; // before activation: alpha 0, still draws
    {
        CFallingGlassPane pane = makePane();
        pane.Render();
        CHECK(vertColour(0) == 0u);
        CHECK(TempBufferVerticesStoredHiLight == 3);
    }
    resetBuffers();
    g_timeMs = 0xFFFFFFF0u; // age wraps negative, now >= activation
    {
        CFallingGlassPane pane = makePane();
        pane.TimeOfActivation = 0x10;
        pane.Render();
        // fadeMs = float(age) = -32, alpha = int(-32/500*28) = -1
        CHECK(vertColour(0) == 0xFFFFFFFFu);
    }

    // ---- Render: windscreen alpha clamp (unsigned) ----
    fieldAt<CVector>(g_theCamera, 0x980) = CVector(1.0f, 0.0f, -1.0f);
    g_timeMs = 2000;
    resetBuffers();
    {
        CFallingGlassPane pane = makePane();
        pane.bWindScreen = true;
        pane.Render();
        CHECK(vertColour(0) == 0x40404040u); // clamped to 0x40
    }
    resetBuffers();
    {
        CFallingGlassPane pane = makePane(); // not windscreen
        pane.Render();
        // d = 1.14, alphaFull = int(1.14^6 * 235 + 20) = 535,
        // colour byte = 535 & 0xFF = 0x17
        CHECK(vertColour(0) == 0x17171717u);
    }
    fieldAt<CVector>(g_theCamera, 0x980) = CVector(0.0f, 0.0f, 1.0f);

    // ---- Render: highlight flush thresholds ----
    resetBuffers();
    TempBufferIndicesStoredHiLight = 0x7F9; // > 0x7F8: flush
    TempBufferVerticesStoredHiLight = 0x3FB;
    {
        CFallingGlassPane pane = makePane();
        pane.Render();
        CHECK(g_hiLightFlushes == 1);
        CHECK(TempBufferVerticesStoredHiLight == 3); // wrote at base
    }
    resetBuffers();
    TempBufferIndicesStoredHiLight = 0x7F8; // boundary: no flush
    TempBufferVerticesStoredHiLight = 0x3FB; // < 0x3FC: no flush
    {
        CFallingGlassPane pane = makePane();
        pane.Render();
        CHECK(g_hiLightFlushes == 0);
        CHECK(TempBufferVerticesStoredHiLight == 0x3FB + 3);
        CHECK(g_tempIndices[0x7F8] == 0x3FB);
    }

    // ---- Render: shattered segment ----
    resetBuffers();
    {
        CFallingGlassPane pane = makePane();
        pane.bShattered = true;
        pane.Render(); // camera at pane pos: dist 0, alpha 140
        CHECK(g_shatteredFlushes == 0);
        CHECK(TempBufferVerticesStoredShattered == 0x403);
        CHECK(TempBufferIndicesStoredShattered == 0x806);
        CHECK(vertColour(0x400) == 0x8C8C8C8Cu);
        // indices relative to vertex base 0x400
        const uint16 expected[6] = {0, 1, 2, 0, 2, 1};
        for (int32 i = 0; i < 6; i++)
            CHECK(g_tempIndices[0x800 + i] == expected[i]);
        // UV = table * 4 * ScaleShatteredTexture (2.0)
        CHECK_F(vertFloat(0x400, 0x1C), 0.0f);
        CHECK_F(vertFloat(0x401, 0x20), 8.0f);  // 1.0 * 4 * 2
        CHECK_F(vertFloat(0x402, 0x1C), 3.2f);  // 0.4 * 4 * 2
        CHECK_F(vertFloat(0x402, 0x20), 4.0f);  // 0.5 * 4 * 2
        // same positions as the highlight triangle
        CHECK_F(vertFloat(0x400, 0x0), vertFloat(0, 0x0));
        CHECK_F(vertFloat(0x402, 0x8), vertFloat(2, 0x8));
    }
    // Shattered alpha falloff: camera 40 units away ->
    // int((40-30)*-4/40*140 + 140) = 0; 35 units -> 70.
    fieldAt<CVector>(g_theCamera, 0x8) = CVector(50.0f, 20.0f, 30.0f);
    resetBuffers();
    {
        CFallingGlassPane pane = makePane();
        pane.bShattered = true;
        pane.Render();
        CHECK(vertColour(0x400) == 0u);
    }
    fieldAt<CVector>(g_theCamera, 0x8) = CVector(45.0f, 20.0f, 30.0f);
    resetBuffers();
    {
        CFallingGlassPane pane = makePane();
        pane.bShattered = true;
        pane.Render();
        CHECK(vertColour(0x400) == 0x46464646u); // 70
    }
    // Camera matrix allocated: position from m_pMat + 0x30.
    alignas(16) static char camMat[0x50];
    std::memset(camMat, 0, sizeof(camMat));
    fieldAt<CVector>(camMat, 0x30) = CVector(10.0f, 20.0f, 30.0f);
    fieldAt<char*>(g_theCamera, 0x18) = camMat;
    resetBuffers();
    {
        CFallingGlassPane pane = makePane();
        pane.bShattered = true;
        pane.Render();
        CHECK(vertColour(0x400) == 0x8C8C8C8Cu); // dist 0 again
    }
    fieldAt<char*>(g_theCamera, 0x18) = nullptr;
    fieldAt<CVector>(g_theCamera, 0x8) = CVector(10.0f, 20.0f, 30.0f);

    // Shattered flush threshold.
    resetBuffers();
    TempBufferVerticesStoredShattered = 0x5FC; // >= 0x5FC: flush
    TempBufferIndicesStoredShattered = 0xBF8;
    {
        CFallingGlassPane pane = makePane();
        pane.bShattered = true;
        pane.Render();
        CHECK(g_shatteredFlushes == 1);
        CHECK(TempBufferVerticesStoredShattered == 0x403);
    }

    if (failures == 0)
        std::printf("test_glass_free2: all checks passed\n");
    return failures != 0;
}
