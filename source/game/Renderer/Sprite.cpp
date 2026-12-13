#include "Sprite.h"

#include <cmath>

// Bodies from the arm64 disassembly at 0x6E9DF0..0x6ECC84 of
// the locked target. External dependencies are declared
// minimally with their original mangled names (addresses
// TERAMATI via PLT/GOT); placeholder types collide with the
// real headers when integrated — dedupe then (see header).

// CVector/CMatrix minimal (Core/Vector.h, Maths/Matrix.h).
class CVector {
public:
    float x, y, z;
};
class CMatrix {
public:
    uint8 pad[0x40];
};
CVector operator*(CMatrix const& matrix, CVector const& vec); // 0x53906C

// CDraw statics (0xCC7EF4 / 0xCC7EF8 / 0x88E6BC).
class CDraw {
public:
    static float ms_fNearClipZ;
    static float ms_fFarClipZ;
    static float ms_fFOV;
};

// TheCamera (0xBBA8D0): only the fields this TU reads, at
// their TERAMATI offsets (names from Core/Camera.h).
struct SpriteCamera {
    uint8 pad0[0x8];
    RwV3d m_transformTranslate; // 0x08 (CPlaceable simple transform)
    uint8 pad14[0x18 - 0x14];
    CMatrix* m_pMat;            // 0x18
    uint8 pad20[0xE0 - 0x20];
    float CamFrontXNorm;        // 0xE0
    float CamFrontYNorm;        // 0xE4
    uint8 padE8[0xA10 - 0xE8];
    CMatrix m_viewMatrix;       // 0xA10
};
extern SpriteCamera TheCamera asm("TheCamera");

// RsGlobal (0xC9B320): int32 width/height at +0x8/+0xC,
// read as int bits and converted (TERAMATI).
struct SpriteRsGlobal {
    uint8 pad[0x8];
    int32 maximumWidth;
    int32 maximumHeight;
};
extern SpriteRsGlobal RsGlobal asm("RsGlobal");

// Scene (0xC9B370): camera pointer at +0x08, near plane
// float at camera+0xA8 (TERAMATI offsets).
struct SpriteScene {
    void* pad0;
    struct Camera {
        uint8 pad[0xA8];
        float nearPlane;
    }* camera;
};
extern SpriteScene Scene asm("Scene");

extern RwOpenGLVertex TempVertexBuffer[] asm("TempVertexBuffer"); // 0xCFE6F8
extern uint16 TempBufferRenderIndexList[]
    asm("TempBufferRenderIndexList"); // 0xD1E6F8

int32 RwRenderStateSet(RwRenderState state, void* value); // 0x27D668
void RwIm2DRenderPrimitive_BUGFIX(RwPrimitiveType type,
                                  RwOpenGLVertex* vertices,
                                  int32 count); // 0x6F5DCC
void RwIm2DRenderIndexedPrimitive_BUGFIX(
    RwPrimitiveType type, RwOpenGLVertex* vertices, int32 count,
    uint16* indices, int32 indexCount); // 0x6F5DD0
float RwIm2DGetNearScreenZ();           // 0x27D640
float RwIm2DGetFarScreenZ();            // 0x27D654
uint32 OS_ScreenGetWidth();             // 0x31E0B8
uint32 OS_ScreenGetHeight();            // 0x31E0C8

float CSprite::m_f2DNearScreenZ;
float CSprite::m_f2DFarScreenZ;
float CSprite::m_fRecipNearClipPlane;
uint8 CSprite::m_bFlushSpriteBufferSwitchZTest;

// File-local state of Sprite.cpp (TERAMATI via nm): buffered
// sprite count and the immediate-mode vertex quad.
static int32 nSpriteBufferIndex asm("_ZL18nSpriteBufferIndex"); // 0xD20710
static RwOpenGLVertex verts[4] asm("_ZL5verts");                // 0xD20714

namespace {

struct Colour {
    uint8 r, g, b, a;
};

uint8 Scale(int32 intensity, uint8 component) {
    return static_cast<uint8>(
        static_cast<uint32>(intensity * component) >> 8);
}

Colour ScaledColour(uint8 r, uint8 g, uint8 b, int16 intensity,
                    uint8 alpha) {
    return {Scale(intensity, r), Scale(intensity, g),
            Scale(intensity, b), alpha};
}

// Perspective z mapping shared by every 3D variant:
// ((2*far*near/(far-near)) - (0.95z-1)*(far+near)/(far-near))
// / (1 - 0.95z) (TERAMATI, constant bits 0x3F733333).
float ScreenZ(float z) {
    float farClip = CDraw::ms_fFarClipZ;
    float nearClip = CDraw::ms_fNearClipZ;
    float diff = farClip - nearClip;
    float t = z * 0.95f;
    return (((farClip + farClip) * nearClip / diff) -
            (t - 1.0f) * ((farClip + nearClip) / diff)) /
           (1.0f - t);
}

// Near fade of the immediate Aspect/Triangle variants: below
// z 1.3 the sprite is dropped; between 1.3 and 2.3 colours
// and intensity are scaled by trunc((z - 1.3) * 255) >> 8
// (TERAMATI). Values stay int32 like the original registers.
bool FadeNear(float z, int32& r, int32& g, int32& b,
              int32& intensity) {
    if (z >= 2.3f)
        return true;
    if (z < 1.3f)
        return false;
    int32 factor = static_cast<int32>((z - 1.3f) * 255.0f);
    r = static_cast<int32>(static_cast<uint32>(factor * r) >> 8);
    g = static_cast<int32>(static_cast<uint32>(factor * g) >> 8);
    b = static_cast<int32>(static_cast<uint32>(factor * b) >> 8);
    intensity =
        static_cast<int32>(static_cast<uint32>(factor * intensity) >> 8);
    return true;
}

float ScreenWidth() {
    return static_cast<float>(RsGlobal.maximumWidth);
}
float ScreenHeight() {
    return static_cast<float>(RsGlobal.maximumHeight);
}

// Whole-quad off-screen test of the rotated variants.
bool OffScreen(float const xs[4], float const ys[4]) {
    if (xs[0] < 0.0f && xs[1] < 0.0f && xs[2] < 0.0f && xs[3] < 0.0f)
        return true;
    if (ys[0] < 0.0f && ys[1] < 0.0f && ys[2] < 0.0f && ys[3] < 0.0f)
        return true;
    float w = ScreenWidth();
    if (xs[0] > w && xs[1] > w && xs[2] > w && xs[3] > w)
        return true;
    float h = ScreenHeight();
    return ys[0] > h && ys[1] > h && ys[2] > h && ys[3] > h;
}

// Per-corner clip of the non-rotated variants; xs/ys/u/v are
// in (-,-),(-,+),(+,+),(+,-) order. A clipped component's UV
// is rewritten from the 0..1 formula, ignoring its base value.
void ClipQuad(float xs[4], float ys[4], float u[4], float v[4],
              float sizeX, float sizeY) {
    float w = ScreenWidth();
    float h = ScreenHeight();
    for (int i = 0; i < 4; i++) {
        if (xs[i] < 0.0f) {
            u[i] = xs[i] / sizeX * -0.5f;
            xs[i] = 0.0f;
        }
        if (xs[i] > w) {
            u[i] = (xs[i] - w) * -0.5f / sizeX + 1.0f;
            xs[i] = w;
        }
        if (ys[i] < 0.0f) {
            v[i] = ys[i] / sizeY * -0.5f;
            ys[i] = 0.0f;
        }
        if (ys[i] > h) {
            v[i] = (ys[i] - h) * -0.5f / sizeY + 1.0f;
            ys[i] = h;
        }
    }
}

// staleT = vertex index whose t is not written (-1: write all).
void WriteQuad(RwOpenGLVertex* dst, float const xs[4],
               float const ys[4], float z, float rhw,
               Colour const colours[4], float const u[4],
               float const v[4], int staleT) {
    for (int i = 0; i < 4; i++) {
        dst[i].x = xs[i];
        dst[i].y = ys[i];
        dst[i].z = z;
        dst[i].rhw = rhw;
        dst[i].r = colours[i].r;
        dst[i].g = colours[i].g;
        dst[i].b = colours[i].b;
        dst[i].a = colours[i].a;
        dst[i].s = u[i];
        if (i != staleT)
            dst[i].t = v[i];
    }
}

RwOpenGLVertex* SpriteBuffer() {
    return reinterpret_cast<RwOpenGLVertex*>(
        reinterpret_cast<uint8*>(TempVertexBuffer) + 0x12000);
}

// Append one quad to the sprite buffer; flush when the
// previous count was >= 511 (TERAMATI).
void AppendBuffered(float const xs[4], float const ys[4], float z,
                    float rhw, Colour const colours[4],
                    float const u[4], float const v[4], int staleT) {
    int32 n = nSpriteBufferIndex;
    uint16* indices = TempBufferRenderIndexList + n * 6;
    uint16 base = static_cast<uint16>(n * 4);
    indices[0] = base;
    indices[1] = static_cast<uint16>(base + 1);
    indices[2] = static_cast<uint16>(base + 2);
    indices[3] = static_cast<uint16>(base + 3);
    indices[4] = base;
    indices[5] = static_cast<uint16>(base + 2);
    WriteQuad(SpriteBuffer() + n * 4, xs, ys, z, rhw, colours, u, v,
              staleT);
    nSpriteBufferIndex = n + 1;
    if (n >= 511)
        CSprite::FlushSpriteBuffer();
}

void RenderImmediate(float const xs[4], float const ys[4], float z,
                     float rhw, Colour const colours[4],
                     float const u[4], float const v[4], int staleT) {
    WriteQuad(verts, xs, ys, z, rhw, colours, u, v, staleT);
    RwIm2DRenderPrimitive_BUGFIX(static_cast<RwPrimitiveType>(4),
                                 verts, 4);
}

// Local corner signs: buffered order, resp. immediate 3D
// order (last two swapped).
constexpr float kSignsBuffered[4][2] = {
    {-1, -1}, {-1, 1}, {1, 1}, {1, -1}};
constexpr float kSignsImmediate[4][2] = {
    {-1, -1}, {-1, 1}, {1, -1}, {1, 1}};
constexpr float kUVRotate[4][2] = {{0, 0}, {0, 1}, {1, 1}, {1, 0}};
constexpr float kUV2D[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};

void SplitUV(float const uv[4][2], float u[4], float v[4]) {
    for (int i = 0; i < 4; i++) {
        u[i] = uv[i][0];
        v[i] = uv[i][1];
    }
}

// Aspect rotation: x uses sizeX, y uses sizeY, through the
// unit coefficients (cos*lx + sin*ly, -sin*lx + cos*ly).
void RotateAspect(float x, float y, float sizeX, float sizeY,
                  float angle, float const signs[4][2], float xs[4],
                  float ys[4], float dxCoeff[4], float dyCoeff[4]) {
    float sinA = std::sin(angle);
    float cosA = std::cos(angle);
    for (int i = 0; i < 4; i++) {
        dxCoeff[i] = cosA * signs[i][0] + sinA * signs[i][1];
        dyCoeff[i] = -sinA * signs[i][0] + cosA * signs[i][1];
        xs[i] = x + dxCoeff[i] * sizeX;
        ys[i] = y + dyCoeff[i] * sizeY;
    }
}

// Dimension rotation: cross terms cos*sizeX +/- sin*sizeY,
// grouped as in the original.
void RotateDimension(float x, float y, float sizeX, float sizeY,
                     float angle, float const signs[4][2],
                     float xs[4], float ys[4]) {
    float sinA = std::sin(angle);
    float cosA = std::cos(angle);
    float cosX = cosA * sizeX;
    float sinY = sinA * sizeY;
    float cosY = cosA * sizeY;
    float sinX = sinA * sizeX;
    for (int i = 0; i < 4; i++) {
        xs[i] = (x + signs[i][0] * cosX) + signs[i][1] * sinY;
        ys[i] = (y + signs[i][1] * cosY) - signs[i][0] * sinX;
    }
}

Colour BlendColour(float t, uint8 r1, uint8 g1, uint8 b1, uint8 r2,
                   uint8 g2, uint8 b2, uint8 alpha) {
    float s = 1.0f - t;
    return {static_cast<uint8>(static_cast<int32>(s * r2 + t * r1)),
            static_cast<uint8>(static_cast<int32>(s * g2 + t * g1)),
            static_cast<uint8>(static_cast<int32>(s * b2 + t * b1)),
            alpha};
}

void GradientColours(float const dxCoeff[4], float const dyCoeff[4],
                     float dirX, float dirY, uint8 r1, uint8 g1,
                     uint8 b1, uint8 r2, uint8 g2, uint8 b2,
                     uint8 alpha, Colour colours[4]) {
    for (int i = 0; i < 4; i++) {
        float t = (dyCoeff[i] * dirY + dxCoeff[i] * dirX) * 0.5f +
                  0.5f;
        t = std::fmax(t, 0.0f);
        t = std::fmin(t, 1.0f);
        colours[i] = BlendColour(t, r1, g1, b1, r2, g2, b2, alpha);
    }
}

void PlainQuad(float x, float y, float sizeX, float sizeY,
               float xs[4], float ys[4]) {
    xs[0] = x - sizeX;
    xs[1] = x - sizeX;
    xs[2] = x + sizeX;
    xs[3] = x + sizeX;
    ys[0] = y - sizeY;
    ys[1] = y + sizeY;
    ys[2] = y + sizeY;
    ys[3] = y - sizeY;
}

void Render2DImmediate(float const xs[4], float const ys[4],
                       Colour colour) {
    float u[4], v[4];
    SplitUV(kUV2D, u, v);
    Colour colours[4] = {colour, colour, colour, colour};
    WriteQuad(verts, xs, ys, CSprite::m_f2DNearScreenZ,
              CSprite::m_fRecipNearClipPlane, colours, u, v, -1);
    RwRenderStateSet(static_cast<RwRenderState>(6), nullptr);
    uint16 indices[6] = {0, 1, 2, 0, 2, 3};
    RwIm2DRenderIndexedPrimitive_BUGFIX(
        static_cast<RwPrimitiveType>(3), verts, 4, indices, 6);
    RwRenderStateSet(static_cast<RwRenderState>(6),
                     reinterpret_cast<void*>(1));
}

} // namespace

void CSprite::Initialise() {}

void CSprite::Draw3DSprite(float, float, float, float, float, float,
                           float, float, float) {}

bool CSprite::CalcScreenCoors(RwV3d const& pos, RwV3d* screen,
                              float* w, float* h, bool checkFar,
                              bool checkNear) {
    CVector view = TheCamera.m_viewMatrix *
                   reinterpret_cast<CVector const&>(pos);
    screen->x = view.x;
    screen->y = view.y;
    screen->z = view.z;
    if (view.z <= CDraw::ms_fNearClipZ + 1.0f && checkNear)
        return false;
    if (view.z >= CDraw::ms_fFarClipZ && checkFar)
        return false;
    float recip = 1.0f / view.z;
    screen->x = view.x * (recip * ScreenWidth());
    screen->y = view.y * (recip * ScreenHeight());
    if (w) {
        *w = recip * ScreenWidth();
        *w *= 50.0f / CDraw::ms_fFOV;
        *w *= 1.4285715f /
              (static_cast<float>(OS_ScreenGetWidth()) /
               static_cast<float>(OS_ScreenGetHeight()));
    }
    if (h) {
        *h = recip * ScreenHeight();
        *h *= 70.0f / CDraw::ms_fFOV;
    }
    return true;
}

float CSprite::CalcHorizonCoors() {
    // CPlaceable::GetPosition inlined: matrix translation at
    // +0x30 when allocated, else the simple transform.
    RwV3d const& camPos =
        TheCamera.m_pMat
            ? *reinterpret_cast<RwV3d const*>(
                  reinterpret_cast<uint8 const*>(TheCamera.m_pMat) +
                  0x30)
            : TheCamera.m_transformTranslate;
    CVector point{TheCamera.CamFrontXNorm * 3000.0f + camPos.x,
                  TheCamera.CamFrontYNorm * 3000.0f + camPos.y, 0.0f};
    CVector view = TheCamera.m_viewMatrix * point;
    return view.y * ((1.0f / view.z) * ScreenHeight());
}

void CSprite::FlushSpriteBuffer() {
    int32 n = nSpriteBufferIndex;
    if (n < 1)
        return;
    if (m_bFlushSpriteBufferSwitchZTest)
        RwRenderStateSet(static_cast<RwRenderState>(6), nullptr);
    RwIm2DRenderIndexedPrimitive_BUGFIX(
        static_cast<RwPrimitiveType>(3), SpriteBuffer(), n * 4,
        TempBufferRenderIndexList, n * 6);
    if (m_bFlushSpriteBufferSwitchZTest)
        RwRenderStateSet(static_cast<RwRenderState>(6),
                         reinterpret_cast<void*>(1));
    nSpriteBufferIndex = 0;
}

void CSprite::InitSpriteBuffer() {
    m_f2DNearScreenZ = RwIm2DGetNearScreenZ();
    m_f2DFarScreenZ = RwIm2DGetFarScreenZ();
}

void CSprite::InitSpriteBuffer2D() {
    m_fRecipNearClipPlane = 1.0f / Scene.camera->nearPlane;
    m_f2DNearScreenZ = RwIm2DGetNearScreenZ();
    m_f2DFarScreenZ = RwIm2DGetFarScreenZ();
}

void CSprite::RenderBufferedOneXLUSprite(float x, float y, float z,
                                         float sizeX, float sizeY,
                                         uint8 r, uint8 g, uint8 b,
                                         int16 intensity, float rhw,
                                         uint8 alpha) {
    m_bFlushSpriteBufferSwitchZTest = 0;
    float xs[4], ys[4], u[4], v[4];
    PlainQuad(x, y, sizeX, sizeY, xs, ys);
    u[0] = u[1] = 0.0f;
    u[2] = u[3] = 1.0f;
    v[0] = 0.0f;
    v[1] = v[2] = 1.0f;
    v[3] = 0.0f;
    ClipQuad(xs, ys, u, v, sizeX, sizeY);
    Colour colour = ScaledColour(r, g, b, intensity, alpha);
    Colour colours[4] = {colour, colour, colour, colour};
    AppendBuffered(xs, ys, ScreenZ(z), rhw, colours, u, v, -1);
}

void CSprite::RenderOneXLUSprite(float x, float y, float z,
                                 float sizeX, float sizeY, uint8 r,
                                 uint8 g, uint8 b, int16 intensity,
                                 float rhw, uint8 alpha, uint8 flipU,
                                 uint8 flipV, float u1, float u2) {
    float xs[4], ys[4], u[4], v[4];
    PlainQuad(x, y, sizeX, sizeY, xs, ys);
    float lo = u1;
    float hi = 1.0f - u2;
    u[0] = u[1] = flipU ? hi : lo;
    u[2] = u[3] = flipU ? lo : hi;
    v[0] = v[3] = flipV ? hi : lo;
    v[1] = v[2] = flipV ? lo : hi;
    ClipQuad(xs, ys, u, v, sizeX, sizeY);
    Colour colour = ScaledColour(r, g, b, intensity, alpha);
    Colour colours[4] = {colour, colour, colour, colour};
    RenderImmediate(xs, ys, ScreenZ(z), rhw, colours, u, v, -1);
}

void CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(
    float x, float y, float z, float sizeX, float sizeY, uint8 r,
    uint8 g, uint8 b, int16 intensity, float rhw, float angle,
    uint8 alpha) {
    m_bFlushSpriteBufferSwitchZTest = 0;
    float xs[4], ys[4], dx[4], dy[4], u[4], v[4];
    RotateAspect(x, y, sizeX, sizeY, angle, kSignsBuffered, xs, ys,
                 dx, dy);
    if (OffScreen(xs, ys))
        return;
    SplitUV(kUVRotate, u, v);
    Colour colour = ScaledColour(r, g, b, intensity, alpha);
    Colour colours[4] = {colour, colour, colour, colour};
    AppendBuffered(xs, ys, ScreenZ(z), rhw, colours, u, v, 3);
}

void CSprite::RenderOneXLUSprite_Triangle(float x1, float y1,
                                          float x2, float y2,
                                          float x3, float y3, float z,
                                          uint8 r, uint8 g, uint8 b,
                                          int16 intensity, float rhw,
                                          uint8 alpha) {
    int32 ri = r, gi = g, bi = b, ii = intensity;
    if (!FadeNear(z, ri, gi, bi, ii))
        return;
    Colour colour = ScaledColour(static_cast<uint8>(ri),
                                 static_cast<uint8>(gi),
                                 static_cast<uint8>(bi),
                                 static_cast<int16>(ii), alpha);
    float xs[3] = {x1, x2, x3};
    float ys[3] = {y1, y2, y3};
    float screenZ = ScreenZ(z);
    for (int i = 0; i < 3; i++) {
        verts[i].x = xs[i];
        verts[i].y = ys[i];
        verts[i].z = screenZ;
        verts[i].rhw = rhw;
        verts[i].r = colour.r;
        verts[i].g = colour.g;
        verts[i].b = colour.b;
        verts[i].a = colour.a;
        // UVs deliberately untouched (TERAMATI).
    }
    RwIm2DRenderPrimitive_BUGFIX(static_cast<RwPrimitiveType>(3),
                                 verts, 3);
}

void CSprite::RenderOneXLUSprite_Rotate_Aspect(
    float x, float y, float z, float sizeX, float sizeY, uint8 r,
    uint8 g, uint8 b, int16 intensity, float, float angle,
    uint8 alpha) {
    int32 ri = r, gi = g, bi = b, ii = intensity;
    if (!FadeNear(z, ri, gi, bi, ii))
        return;
    float xs[4], ys[4], dx[4], dy[4], u[4], v[4];
    RotateAspect(x, y, sizeX, sizeY, angle, kSignsImmediate, xs, ys,
                 dx, dy);
    if (OffScreen(xs, ys))
        return;
    SplitUV(kUVRotate, u, v);
    // Immediate order swaps v[2]/v[3]; UVs follow the vertex
    // slot, so the swapped corners get (1,1) resp. (1,stale).
    float uu[4] = {u[0], u[1], u[3], u[2]};
    float vv[4] = {v[0], v[1], v[3], v[2]};
    Colour colour = ScaledColour(static_cast<uint8>(ri),
                                 static_cast<uint8>(gi),
                                 static_cast<uint8>(bi),
                                 static_cast<int16>(ii), alpha);
    Colour colours[4] = {colour, colour, colour, colour};
    RenderImmediate(xs, ys, ScreenZ(z), 1.0f, colours, uu, vv, 2);
}

void CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension(
    float x, float y, float z, float sizeX, float sizeY, uint8 r,
    uint8 g, uint8 b, int16 intensity, float rhw, float angle,
    uint8 alpha) {
    m_bFlushSpriteBufferSwitchZTest = 0;
    float xs[4], ys[4], u[4], v[4];
    RotateDimension(x, y, sizeX, sizeY, angle, kSignsBuffered, xs,
                    ys);
    if (OffScreen(xs, ys))
        return;
    SplitUV(kUVRotate, u, v);
    Colour colour = ScaledColour(r, g, b, intensity, alpha);
    Colour colours[4] = {colour, colour, colour, colour};
    AppendBuffered(xs, ys, ScreenZ(z), rhw, colours, u, v, 3);
}

void CSprite::RenderOneXLUSprite_Rotate_Dimension(
    float x, float y, float z, float sizeX, float sizeY, uint8 r,
    uint8 g, uint8 b, int16 intensity, float rhw, float angle,
    uint8 alpha) {
    float xs[4], ys[4], u[4], v[4];
    RotateDimension(x, y, sizeX, sizeY, angle, kSignsImmediate, xs,
                    ys);
    if (OffScreen(xs, ys))
        return;
    SplitUV(kUVRotate, u, v);
    float uu[4] = {u[0], u[1], u[3], u[2]};
    float vv[4] = {v[0], v[1], v[3], v[2]};
    Colour colour = ScaledColour(r, g, b, intensity, alpha);
    Colour colours[4] = {colour, colour, colour, colour};
    RenderImmediate(xs, ys, ScreenZ(z), rhw, colours, uu, vv, 2);
}

void CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours(
    float x, float y, float z, float sizeX, float sizeY, uint8 r1,
    uint8 g1, uint8 b1, uint8 r2, uint8 g2, uint8 b2, float dirX,
    float dirY, float rhw, float angle, uint8 alpha) {
    m_bFlushSpriteBufferSwitchZTest = 0;
    float xs[4], ys[4], dx[4], dy[4], u[4], v[4];
    RotateAspect(x, y, sizeX, sizeY, angle, kSignsBuffered, xs, ys,
                 dx, dy);
    if (OffScreen(xs, ys))
        return;
    SplitUV(kUVRotate, u, v);
    Colour colours[4];
    GradientColours(dx, dy, dirX, dirY, r1, g1, b1, r2, g2, b2, alpha,
                    colours);
    AppendBuffered(xs, ys, ScreenZ(z), rhw, colours, u, v, 3);
}

void CSprite::RenderOneXLUSprite_Rotate_2Colours(
    float x, float y, float z, float sizeX, float sizeY, uint8 r1,
    uint8 g1, uint8 b1, uint8 r2, uint8 g2, uint8 b2, float dirX,
    float dirY, float rhw, float angle, uint8 alpha) {
    float xs[4], ys[4], dx[4], dy[4], u[4], v[4];
    RotateAspect(x, y, sizeX, sizeY, angle, kSignsImmediate, xs, ys,
                 dx, dy);
    if (OffScreen(xs, ys))
        return;
    SplitUV(kUVRotate, u, v);
    float uu[4] = {u[0], u[1], u[3], u[2]};
    float vv[4] = {v[0], v[1], v[3], v[2]};
    Colour colours[4];
    GradientColours(dx, dy, dirX, dirY, r1, g1, b1, r2, g2, b2, alpha,
                    colours);
    RenderImmediate(xs, ys, ScreenZ(z), rhw, colours, uu, vv, 2);
}

void CSprite::RenderBufferedOneXLUSprite2D(float x, float y,
                                           float sizeX, float sizeY,
                                           RwRGBA const& colour,
                                           int16 intensity,
                                           uint8 alpha) {
    m_bFlushSpriteBufferSwitchZTest = 1;
    float xs[4] = {x - sizeX, x + sizeX, x + sizeX, x - sizeX};
    float ys[4] = {y - sizeY, y - sizeY, y + sizeY, y + sizeY};
    float u[4], v[4];
    SplitUV(kUV2D, u, v);
    Colour c = ScaledColour(colour.r, colour.g, colour.b, intensity,
                            alpha);
    Colour colours[4] = {c, c, c, c};
    AppendBuffered(xs, ys, m_f2DNearScreenZ, m_fRecipNearClipPlane,
                   colours, u, v, 1);
}

void CSprite::Set4Vertices2D(RwOpenGLVertex* vertices,
                             CRect const& rect, CRGBA const& c1,
                             CRGBA const& c2, CRGBA const& c3,
                             CRGBA const& c4) {
    float xs[4] = {rect.left, rect.right, rect.right, rect.left};
    float ys[4] = {rect.bottom, rect.bottom, rect.top, rect.top};
    float u[4], v[4];
    SplitUV(kUV2D, u, v);
    Colour colours[4] = {{c3.r, c3.g, c3.b, c3.a},
                         {c4.r, c4.g, c4.b, c4.a},
                         {c2.r, c2.g, c2.b, c2.a},
                         {c1.r, c1.g, c1.b, c1.a}};
    WriteQuad(vertices, xs, ys, m_f2DNearScreenZ,
              m_fRecipNearClipPlane, colours, u, v, -1);
}

void CSprite::RenderOneXLUSprite2D(float x, float y, float sizeX,
                                   float sizeY,
                                   RwRGBA const& colour,
                                   int16 intensity, uint8 alpha) {
    float xs[4] = {x - sizeX, x + sizeX, x + sizeX, x - sizeX};
    float ys[4] = {y - sizeY, y - sizeY, y + sizeY, y + sizeY};
    Render2DImmediate(xs, ys,
                      ScaledColour(colour.r, colour.g, colour.b,
                                   intensity, alpha));
}

void CSprite::RenderBufferedOneXLUSprite2D_Rotate_Dimension(
    float x, float y, float sizeX, float sizeY,
    RwRGBA const& colour, int16 intensity, float angle,
    uint8 alpha) {
    m_bFlushSpriteBufferSwitchZTest = 1;
    float xs[4], ys[4], u[4], v[4];
    RotateDimension(x, y, sizeX, sizeY, angle, kSignsBuffered, xs,
                    ys);
    SplitUV(kUV2D, u, v);
    Colour c = ScaledColour(colour.r, colour.g, colour.b, intensity,
                            alpha);
    Colour colours[4] = {c, c, c, c};
    AppendBuffered(xs, ys, m_f2DNearScreenZ, m_fRecipNearClipPlane,
                   colours, u, v, 1);
}

void CSprite::Set4Vertices2D(RwOpenGLVertex* vertices, float x1,
                             float y1, float x2, float y2, float x3,
                             float y3, float x4, float y4,
                             CRGBA const& c1, CRGBA const& c2,
                             CRGBA const& c3, CRGBA const& c4) {
    float xs[4] = {x3, x4, x2, x1};
    float ys[4] = {y3, y4, y2, y1};
    float u[4], v[4];
    SplitUV(kUV2D, u, v);
    Colour colours[4] = {{c3.r, c3.g, c3.b, c3.a},
                         {c4.r, c4.g, c4.b, c4.a},
                         {c2.r, c2.g, c2.b, c2.a},
                         {c1.r, c1.g, c1.b, c1.a}};
    WriteQuad(vertices, xs, ys, m_f2DNearScreenZ,
              m_fRecipNearClipPlane, colours, u, v, -1);
}

void CSprite::RenderOneXLUSprite2D_Rotate_Dimension(
    float x, float y, float sizeX, float sizeY,
    RwRGBA const& colour, int16 intensity, float angle,
    uint8 alpha) {
    float xs[4], ys[4];
    RotateDimension(x, y, sizeX, sizeY, angle, kSignsBuffered, xs,
                    ys);
    Render2DImmediate(xs, ys,
                      ScaledColour(colour.r, colour.g, colour.b,
                                   intensity, alpha));
}
