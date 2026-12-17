// GlassFree2 — see GlassFree2.h for scope/status/quirks.
// Bodies follow the arm64 disassembly of the locked target.
// Status: reversed, NOT verified.
#include "GlassFree2.h"

#include <cmath>
#include <cstdlib>

// ---- externals (asm-label = original mangled name, as Glass.cpp)
extern uint32 ext_timeMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float ext_timeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern char ext_theCamera[] asm("TheCamera"); // m_pMat +0x18,
// m_transform.m_translate +0x8, camera matrix up row +0x980
extern char ext_audioEngine[] asm("AudioEngine");
extern char ext_tempVertexBuffer[] asm("TempVertexBuffer");
extern uint16 ext_tempIndexList[] asm("TempBufferRenderIndexList");

namespace {

// RxObjSpace3DVertex layout the temp buffers use (stride 0x24
// TERAMATI; normal at +0x0C is never written by Render).
struct TempVertex {
    CVector pos;    // 0x00
    CVector normal; // 0x0C, untouched
    uint32 colour;  // 0x18
    float u;        // 0x1C
    float v;        // 0x20
};
VALIDATE_SIZE(TempVertex, 0x24);
VALIDATE_OFFSET(TempVertex, pos, 0x0);
VALIDATE_OFFSET(TempVertex, normal, 0xC);
VALIDATE_OFFSET(TempVertex, colour, 0x18);
VALIDATE_OFFSET(TempVertex, u, 0x1C);
VALIDATE_OFFSET(TempVertex, v, 0x20);

// Triangle vertex (u, v) table, .rodata 0x7646EC, 5 types x 3
// vertices (TERAMATI float dump; centroids are the
// CentersWithTriangle pairs Glass.cpp Init writes).
const float kTriangleVerts[5][3][2] = {
    {{0.0f, 0.0f}, {0.0f, 1.0f}, {0.4f, 0.5f}},
    {{0.0f, 1.0f}, {1.0f, 1.0f}, {0.4f, 0.5f}},
    {{0.0f, 0.0f}, {0.4f, 0.5f}, {0.7f, 0.0f}},
    {{0.7f, 0.0f}, {0.4f, 0.5f}, {1.0f, 1.0f}},
    {{0.7f, 0.0f}, {1.0f, 1.0f}, {1.0f, 0.0f}},
};

TempVertex* tempVerts() {
    return reinterpret_cast<TempVertex*>(ext_tempVertexBuffer);
}

// Grey colour word: the alpha byte replicated into all four
// bytes (bfi sequence in the original).
uint32 greyColour(int32 alpha) {
    return uint32(uint8(alpha)) * 0x01010101u;
}

// One pane triangle into a temp-buffer segment: positions,
// colour, UVs, double-sided indices {0,1,2, 0,2,1} relative
// to indexBase, counters += 3 vertices / 6 indices. The flush
// check and UV computation stay with the callers, as in the
// original (highlight and shattered differ there).
void writePaneTriangle(const CVector verts[3], uint32 colour,
                       const float uv[3][2], int32& verticesStored,
                       int32& indicesStored, int32 indexBase) {
    TempVertex* out = tempVerts() + verticesStored;
    for (int32 i = 0; i < 3; i++) {
        out[i].colour = colour;
        out[i].u = uv[i][0];
        out[i].v = uv[i][1];
        out[i].pos = verts[i];
    }
    uint16* indices = ext_tempIndexList + indicesStored;
    const int32 base = verticesStored - indexBase;
    indices[0] = uint16(base);
    indices[1] = uint16(base + 1);
    indices[2] = uint16(base + 2);
    indices[3] = uint16(base);
    indices[4] = uint16(base + 2);
    indices[5] = uint16(base + 1);
    indicesStored += 6;
    verticesStored += 3;
}

} // namespace

// 0x6D036C
void CFallingGlassPane::Update() {
    if (ext_timeMs < TimeOfActivation) // unsigned compare
        return;
    const uint8 windScreen = reinterpret_cast<uint8&>(bWindScreen);
    const float scale = windScreen != 0 ? 1.0f : 0.35f;
    const float timeStep = ext_timeStep;
    Matrix.tx += scale * (MoveSpeed.x * timeStep);
    Matrix.ty += scale * (MoveSpeed.y * timeStep);
    Matrix.tz += scale * (MoveSpeed.z * timeStep);
    // .rodata 0x7646E4 table indexed by the raw bWindScreen
    // byte; the float after it (triangle table head) is 0.0f.
    static const float kGravity[3] = {0.02f, 0.01f, 0.0f};
    MoveSpeed.z -= kGravity[windScreen] * timeStep;

    // Spin each basis column; not scaled by the time step.
    CVector* columns[3] = {
        reinterpret_cast<CVector*>(&Matrix.xx),
        reinterpret_cast<CVector*>(&Matrix.xy),
        reinterpret_cast<CVector*>(&Matrix.xz),
    };
    for (CVector* column : columns) {
        CVector spin = CrossProduct(Spin, *column);
        column->x += spin.x;
        column->y += spin.y;
        column->z += spin.z;
    }

    if (Matrix.tz >= GroundZ)
        return;
    Active = false;
    CVector pos(Matrix.tx, Matrix.ty, GroundZ);
    reinterpret_cast<CAudioEngine*>(ext_audioEngine)
        ->ReportGlassCollisionEvent(127, pos);
    if (bWindScreen)
        return;
    CRGBA colour(255, 255, 255, 32);
    for (int32 i = 0; i < 4; i++) {
        // rand() * 2^-31 * 0.04f + 0.02f (fmadd in original).
        float size = float(std::rand()) * 0x1p-31f * 0.04f + 0.02f;
        g_fx.AddGlass(pos, reinterpret_cast<RwRGBA&>(colour), size,
                      1);
    }
}

// 0x6D06F0
void CFallingGlassPane::Render() {
    // Pane normal = matrix up column, normalised.
    CVector normal(Matrix.xy, Matrix.yy, Matrix.zy);
    normal.Normalise();

    // Camera position: matrix translation when allocated, else
    // the simple transform (TheCamera +0x18 / +0x8).
    const char* camMat =
        *reinterpret_cast<char* const*>(ext_theCamera + 0x18);
    const CVector& camPos = *reinterpret_cast<const CVector*>(
        camMat ? camMat + 0x30 : ext_theCamera + 0x8);
    const CVector& camUp =
        *reinterpret_cast<const CVector*>(ext_theCamera + 0x980);

    // CalcAlphaWithNormal inlined (same arithmetic as Glass.cpp).
    float dot2 = 2.0f * (camUp.x * normal.x + camUp.y * normal.y +
                         camUp.z * normal.z);
    CVector reflected(camUp.x - normal.x * dot2,
                      camUp.y - normal.y * dot2,
                      camUp.z - normal.z * dot2);
    float d = reflected.y * 0.57f;
    d += reflected.x * 0.57f;
    d -= reflected.z * 0.57f;
    float d6 = d * d;
    d6 = d * d6;
    d6 = d * d6;
    d6 = d * d6;
    d6 = d * d6;
    const int32 alphaFull = int32(d6 * 235.0f + 20.0f);

    // Fade in over the first 500 ms after activation. Signed
    // age; the pre-activation clamp is an unsigned compare, so
    // a wrapped clock (age negative, now >= activation) fades
    // by the negative age instead of clamping to 0.
    const uint32 now = ext_timeMs;
    const int32 age = int32(now - TimeOfActivation);
    float fadeMs;
    if (age > 500)
        fadeMs = 500.0f;
    else if (age >= 0)
        fadeMs = float(age);
    else
        fadeMs = now < TimeOfActivation ? 0.0f : float(age);
    const float alphaFaded =
        fadeMs / 500.0f * float(uint32(alphaFull));

    if (TempBufferIndicesStoredHiLight > 0x7F8 ||
        TempBufferVerticesStoredHiLight >= 0x3FC)
        CGlass::RenderHiLightPolys();

    int32 alpha = int32(alphaFaded);
    if (bWindScreen && uint32(alpha) > 0x40u)
        alpha = 0x40;

    // Triangle vertices: matrix * (table vertex - centre, 0, ..).
    CVector verts[3];
    for (int32 i = 0; i < 3; i++) {
        CVector local(
            kTriangleVerts[TriangleType][i][0] -
                CentersWithTriangle[2 * TriangleType],
            0.0f,
            kTriangleVerts[TriangleType][i][1] -
                CentersWithTriangle[2 * TriangleType + 1]);
        verts[i] = Matrix * local;
    }

    const float hiLightUv[3][2] = {
        {0.5f, 0.5f}, {0.5f, 0.6f}, {0.6f, 0.6f}};
    writePaneTriangle(verts, greyColour(alpha), hiLightUv,
                      TempBufferVerticesStoredHiLight,
                      TempBufferIndicesStoredHiLight, 0);

    if (!bShattered)
        return;

    const float dx = camPos.x - Matrix.tx;
    const float dy = camPos.y - Matrix.ty;
    const float dz = camPos.z - Matrix.tz;
    const float dist = std::sqrt(dy * dy + dx * dx + dz * dz);

    if (TempBufferIndicesStoredShattered > 0xBF8 ||
        TempBufferVerticesStoredShattered >= 0x5FC)
        CGlass::RenderShatteredPolys();

    const int32 shatteredAlpha =
        dist <= 30.0f
            ? 140
            : int32((dist - 30.0f) * -4.0f / 40.0f * 140.0f +
                    140.0f);

    float shatteredUv[3][2];
    for (int32 i = 0; i < 3; i++)
        for (int32 j = 0; j < 2; j++)
            shatteredUv[i][j] = kTriangleVerts[TriangleType][i][j] *
                                4.0f * ScaleShatteredTexture;
    writePaneTriangle(verts, greyColour(shatteredAlpha),
                      shatteredUv,
                      TempBufferVerticesStoredShattered,
                      TempBufferIndicesStoredShattered, 0x400);
}
