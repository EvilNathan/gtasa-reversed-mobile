#include "Sprite2d.h"

#include <cmath>
#include <cstdio>
#include <cstring>

// Bodies from the arm64 disassembly at 0x6ECC84..0x6EF4D0 of
// the locked target. External dependencies are declared
// minimally with their original mangled names (addresses
// TERAMATI via PLT/GOT); placeholder types below collide with
// the real headers when those land — dedupe then.

struct RwImage; // RenderWare, incomplete here

RwTexture* RwTextureRead(const char* name, const char* mask); // 0x2742C8
void RwTextureDestroy(RwTexture* texture);                    // 0x273E2C
char* RsPathnameCreate(const char* name);                     // 0x5D4BE0
void RsPathnameDestroy(char* pathname);                       // 0x5D4BDC
RwImage* RtPNGImageRead(const char* name);                    // 0x2AD8C8
int32 RwImageFindRasterFormat(RwImage* image, int32 type,
                              int32* width, int32* height,
                              int32* depth, int32* flags); // 0x2725E0
RwRaster* RwRasterCreate(int32 width, int32 height, int32 depth,
                         int32 flags);                     // 0x272E34
RwRaster* RwRasterSetFromImage(RwRaster* raster,
                               RwImage* image);            // 0x2725A4
RwTexture* RwTextureCreate(RwRaster* raster);              // 0x273F74
RwTexture* RwTextureSetName(RwTexture* texture,
                            const char* name);             // 0x274000
void RwImageDestroy(RwImage* image);                       // 0x270A50
int32 RwRenderStateSet(RwRenderState state, void* value);  // 0x27D668
void RwIm2DRenderPrimitive_BUGFIX(RwPrimitiveType type,
                                  RwOpenGLVertex* vertices,
                                  int32 count);            // 0x6F5DCC
void RwIm2DRenderIndexedPrimitive_BUGFIX(
    RwPrimitiveType type, RwOpenGLVertex* vertices, int32 count,
    uint16* indices, int32 indexCount);                    // 0x6F5DD0
void RwIm2DRenderTriangle(RwOpenGLVertex* vertices, int32 a,
                          int32 b, int32 c, int32 d);      // 0x27D6E0
float RwIm2DGetNearScreenZ();                              // 0x27D640
void AsciiToGxtChar(const char* text, uint16* gxt);        // 0x6CBEF0

// CFont minimal (HUD/Font.h is the fuller copy; including it
// here would pull its own CRGBA/CSprite2d — dedupe later).
class CFont {
public:
    static void SetWrapx(float wrap);              // 0x6CF0B0
    static void SetRightJustifyWrap(float wrap);   // 0x6CF0D0
    static void SetColor(CRGBA colour);            // 0x6CEE0C
    static void SetEdge(int8 amount);              // 0x6CF148
    static void SetFontStyle(uint8 style);         // 0x6CEFF8
    static void SetScale(float scale);             // 0x6CEFBC
    static void SetOrientation(uint8 orientation); // 0x6CF1DC
    static void PrintString(float x, float y, uint16* str); // 0x6CDEB0
};

// Sprite vertex buffer lives at byte offset 0x12000 inside
// TempVertexBuffer (0xCFE6F8, 0x20000 bytes; TERAMATI).
// WaterLevel.cpp declares the same global as 0x24-byte
// TempVertex[] — integration conflict, see header.
extern RwOpenGLVertex TempVertexBuffer[] asm("TempVertexBuffer");
extern uint16 TempBufferRenderIndexList[]
    asm("TempBufferRenderIndexList"); // 0xD1E6F8
extern float CMathsSinTable[256] asm("_ZN6CMaths11ms_SinTableE");

// Scene (0xC9B370): camera pointer at +0x08, near plane float
// at camera+0xA8 (TERAMATI offsets; field names INFERENSI).
struct SpriteScene {
    void* pad0;
    struct Camera {
        uint8 pad[0xA8];
        float nearPlane;
    }* camera;
};
extern SpriteScene Scene asm("Scene");
// RsGlobal (0xC9B320): int32 at +0x0C read as screen width
// (TERAMATI offset; name INFERENSI).
struct SpriteRsGlobal {
    uint8 pad[0x0C];
    int32 maximumWidth;
};
extern SpriteRsGlobal RsGlobal asm("RsGlobal");

RwIm2DVertex CSprite2d::maVertices[8];
float CSprite2d::RecipNearClip;
float CSprite2d::NearScreenZ;
int32 CSprite2d::nextBufferVertex;
int32 CSprite2d::nextBufferIndex;

namespace {

// UV inset used by the rect overloads: bits 0x3A800000.
constexpr float kEps = 0.0009765625f; // 1/1024

void SetVertex(RwOpenGLVertex& v, float x, float y, float z,
               CRGBA const& colour, float s, float t) {
    v.x = x;
    v.y = y;
    v.z = z;
    v.rhw = CSprite2d::RecipNearClip;
    v.r = colour.r;
    v.g = colour.g;
    v.b = colour.b;
    v.a = colour.a;
    v.s = s;
    v.t = t;
}

// Quad (left,bottom),(right,bottom),(left,top),(right,top)
// with inset UVs; colours map c3,c4,c1,c2 (TERAMATI).
void SetQuadRect(RwOpenGLVertex* v, CRect const& rect,
                 CRGBA const& c1, CRGBA const& c2, CRGBA const& c3,
                 CRGBA const& c4) {
    SetVertex(v[0], rect.left, rect.bottom, CSprite2d::NearScreenZ,
              c3, kEps, kEps);
    SetVertex(v[1], rect.right, rect.bottom, CSprite2d::NearScreenZ,
              c4, 1.0f + kEps, kEps);
    SetVertex(v[2], rect.left, rect.top, CSprite2d::NearScreenZ, c1,
              kEps, 1.0f + kEps);
    SetVertex(v[3], rect.right, rect.top, CSprite2d::NearScreenZ, c2,
              1.0f + kEps, 1.0f + kEps);
}

// Quad from 8 corner floats: vertices take corners 3,4,1,2
// with exact 0/1 UVs; colours map c3,c4,c1,c2 (TERAMATI).
void SetQuadCorners(float x1, float y1, float x2, float y2, float x3,
                    float y3, float x4, float y4, CRGBA const& c1,
                    CRGBA const& c2, CRGBA const& c3,
                    CRGBA const& c4) {
    RwOpenGLVertex* v = CSprite2d::maVertices;
    SetVertex(v[0], x3, y3, CSprite2d::NearScreenZ, c3, 0.0f, 0.0f);
    SetVertex(v[1], x4, y4, CSprite2d::NearScreenZ, c4, 1.0f, 0.0f);
    SetVertex(v[2], x1, y1, CSprite2d::NearScreenZ, c1, 0.0f, 1.0f);
    SetVertex(v[3], x2, y2, CSprite2d::NearScreenZ, c2, 1.0f, 1.0f);
}

void RenderQuad() {
    RwIm2DRenderPrimitive_BUGFIX(static_cast<RwPrimitiveType>(4),
                                 CSprite2d::maVertices, 4);
}

void SetTextureState(RwTexture* texture) {
    RwRenderStateSet(static_cast<RwRenderState>(1),
                     texture ? static_cast<void*>(texture->raster)
                             : nullptr);
}

void SetAlphaState(bool opaque) {
    RwRenderStateSet(static_cast<RwRenderState>(12),
                     opaque ? nullptr
                            : reinterpret_cast<void*>(1));
}

bool AllOpaque(CRGBA const& c1, CRGBA const& c2, CRGBA const& c3,
               CRGBA const& c4) {
    // Original tests (c1.a & c2.a) and (c3.a & c4.a) against
    // 0xFF in two steps; equivalent to all four being 0xFF.
    return (c1.a & c2.a) == 0xFF && (c3.a & c4.a) == 0xFF;
}

} // namespace

CSprite2d::CSprite2d() : mpTexture(nullptr) {}

CSprite2d::~CSprite2d() { Delete(); }

void CSprite2d::Delete() {
    if (mpTexture) {
        RwTextureDestroy(mpTexture);
        mpTexture = nullptr;
    }
}

void CSprite2d::SetRecipNearClip() {}

void CSprite2d::SetTexture(char* name) {
    Delete();
    if (!name)
        return;
    int32 len = static_cast<int32>(std::strlen(name));
    // Suffix check is on the last 3 chars only: "xpng" passes,
    // the dot is never checked (quirk, TERAMATI).
    if (len < 4 || std::strcmp(name + len - 3, "png") != 0) {
        mpTexture = RwTextureRead(name, nullptr);
        return;
    }
    char* pathname = RsPathnameCreate(name);
    RwImage* image = RtPNGImageRead(pathname);
    RsPathnameDestroy(pathname);
    int32 format[4];
    RwImageFindRasterFormat(image, 4, &format[0], &format[1],
                            &format[2], &format[3]);
    // Argument order TERAMATI: (format[0], format[1],
    // format[2], format[3]) as loaded from the stack slots.
    RwRaster* raster =
        RwRasterCreate(format[0], format[1], format[2], format[3]);
    RwRasterSetFromImage(raster, image);
    RwTexture* texture = RwTextureCreate(raster);
    if (char* slash = std::strrchr(name, '/')) {
        char* base = slash + 1;
        // 0x20-byte stack buffer in the original; a longer
        // basename overflows it (quirk kept, TERAMATI).
        char buffer[32];
        std::memcpy(buffer, base, std::strlen(base) - 4); // strncpy in the original
        buffer[std::strlen(base) - 4] = '\0';
        RwTextureSetName(texture, buffer);
    }
    RwImageDestroy(image);
    mpTexture = texture;
    if (mpTexture)
        mpTexture->refCount++;
}

void CSprite2d::SetTexture(char* name, char* mask) {
    Delete();
    if (name && mask)
        mpTexture = RwTextureRead(name, mask);
}

RwTexture* CSprite2d::SetAddressingUV(RwTextureAddressMode modeU,
                                      RwTextureAddressMode modeV) {
    if (!mpTexture)
        return nullptr;
    mpTexture->filterAddressing =
        (mpTexture->filterAddressing & ~0xF00u) |
        (static_cast<uint32>(modeU) << 8 & 0xF00u);
    mpTexture->filterAddressing =
        (mpTexture->filterAddressing & ~0xF000u) |
        (static_cast<uint32>(modeV) << 12 & 0xF000u);
    return mpTexture;
}

RwTexture* CSprite2d::SetAddressing(RwTextureAddressMode mode) {
    if (!mpTexture)
        return nullptr;
    // Only byte 1 of filterAddressing is written (quirk).
    reinterpret_cast<uint8*>(&mpTexture->filterAddressing)[1] =
        static_cast<uint8>(mode | (mode << 4));
    return mpTexture;
}

void CSprite2d::InitPerFrame() {
    nextBufferVertex = 0;
    nextBufferIndex = 0;
    RecipNearClip = 1.0f / Scene.camera->nearPlane;
    NearScreenZ = RwIm2DGetNearScreenZ();
}

void CSprite2d::AddToBuffer(CRect const& rect, CRGBA const& colour,
                            float u1, float v1, float u2, float v2,
                            float u3, float v3, float u4, float v4) {
    RwOpenGLVertex* buffer = reinterpret_cast<RwOpenGLVertex*>(
        reinterpret_cast<char*>(TempVertexBuffer) + 0x12000);
    RwOpenGLVertex* v = buffer + nextBufferVertex;
    // Vertex order here: bottom-left, bottom-right, top-right,
    // top-left, with UVs (u1,v1),(u2,v2),(u4,v4),(u3,v3).
    SetVertex(v[0], rect.left, rect.bottom, NearScreenZ, colour, u1,
              v1);
    SetVertex(v[1], rect.right, rect.bottom, NearScreenZ, colour, u2,
              v2);
    SetVertex(v[2], rect.right, rect.top, NearScreenZ, colour, u4,
              v4);
    SetVertex(v[3], rect.left, rect.top, NearScreenZ, colour, u3, v3);
    uint16* indices = TempBufferRenderIndexList + nextBufferIndex;
    int32 base = nextBufferVertex;
    indices[0] = static_cast<uint16>(base);
    indices[1] = static_cast<uint16>(base + 1);
    indices[2] = static_cast<uint16>(base + 2);
    indices[3] = static_cast<uint16>(base + 3);
    indices[4] = static_cast<uint16>(base);
    indices[5] = static_cast<uint16>(base + 2);
    // Flush test uses the OLD counters (quirk, TERAMATI).
    bool flush = (nextBufferIndex > 0xFF4 || base > 0x7F8) &&
                 base >= -3;
    nextBufferIndex += 6;
    nextBufferVertex += 4;
    if (flush) {
        RwRenderStateSet(static_cast<RwRenderState>(9),
                         reinterpret_cast<void*>(2));
        RwIm2DRenderIndexedPrimitive_BUGFIX(
            static_cast<RwPrimitiveType>(3), buffer, nextBufferVertex,
            TempBufferRenderIndexList, nextBufferIndex);
        nextBufferVertex = 0;
        nextBufferIndex = 0;
    }
}

void CSprite2d::SetVertices(RwOpenGLVertex* vertices,
                            CRect const& rect, CRGBA const& c1,
                            CRGBA const& c2, CRGBA const& c3,
                            CRGBA const& c4, float u1, float v1,
                            float u2, float v2, float u3, float v3,
                            float u4, float v4) {
    // Vertex order (left,bottom),(right,bottom),(right,top),
    // (left,top) with colours c3,c4,c2,c1 and UVs
    // (u1,v1),(u2,v2),(u4,v4),(u3,v3) (TERAMATI disasm
    // 0x6ED28C + device A/B: vertices[2].s is u4, not u3).
    SetVertex(vertices[0], rect.left, rect.bottom, NearScreenZ, c3,
              u1, v1);
    SetVertex(vertices[1], rect.right, rect.bottom, NearScreenZ, c4,
              u2, v2);
    SetVertex(vertices[2], rect.right, rect.top, NearScreenZ, c2, u4,
              v4);
    SetVertex(vertices[3], rect.left, rect.top, NearScreenZ, c1, u3,
              v3);
}

bool CSprite2d::IsVertexBufferFull() {
    return nextBufferVertex > 0x7FC || nextBufferIndex > 0xFFA;
}

void CSprite2d::RenderVertexBuffer() {
    if (nextBufferVertex < 1)
        return;
    RwRenderStateSet(static_cast<RwRenderState>(9),
                     reinterpret_cast<void*>(2));
    RwOpenGLVertex* buffer = reinterpret_cast<RwOpenGLVertex*>(
        reinterpret_cast<char*>(TempVertexBuffer) + 0x12000);
    RwIm2DRenderIndexedPrimitive_BUGFIX(
        static_cast<RwPrimitiveType>(3), buffer, nextBufferVertex,
        TempBufferRenderIndexList, nextBufferIndex);
    nextBufferVertex = 0;
    nextBufferIndex = 0;
}

bool CSprite2d::IsVertexBufferEmpty() {
    return nextBufferVertex == 0;
}

void CSprite2d::Draw(float x, float y, float w, float h,
                     CRGBA const& colour) {
    SetVertex(maVertices[0], x, y, NearScreenZ, colour, kEps, kEps);
    SetVertex(maVertices[1], x + w, y, NearScreenZ, colour,
              1.0f + kEps, kEps);
    SetVertex(maVertices[2], x, y + h, NearScreenZ, colour, kEps,
              1.0f + kEps);
    SetVertex(maVertices[3], x + w, y + h, NearScreenZ, colour,
              1.0f + kEps, 1.0f + kEps);
    SetTextureState(mpTexture);
    RenderQuad();
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
}

void CSprite2d::SetVertices(CRect const& rect, CRGBA const& c1,
                            CRGBA const& c2, CRGBA const& c3,
                            CRGBA const& c4) {
    SetQuadRect(maVertices, rect, c1, c2, c3, c4);
}

void CSprite2d::SetRenderState() { SetTextureState(mpTexture); }

void CSprite2d::Draw(CRect const& rect, CRGBA const& colour) {
    SetQuadRect(maVertices, rect, colour, colour, colour, colour);
    SetTextureState(mpTexture);
    RenderQuad();
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
}

void CSprite2d::DrawTriangle(float* screen, float* uv,
                             CRGBA const& colour) {
    for (int32 i = 0; i < 3; i++)
        SetVertex(maVertices[i], screen[i * 2], screen[i * 2 + 1],
                  NearScreenZ + 1.0f, colour, uv[i * 2],
                  uv[i * 2 + 1]);
    SetTextureState(mpTexture);
    RwIm2DRenderPrimitive_BUGFIX(static_cast<RwPrimitiveType>(4),
                                 maVertices, 3);
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
}

void CSprite2d::SetVertices(int32 num, float* screen, float* uv,
                            CRGBA const& colour) {
    for (int32 i = 0; i < num; i++)
        SetVertex(maVertices[i], screen[i * 2], screen[i * 2 + 1],
                  NearScreenZ + 1.0f, colour, uv[i * 2],
                  uv[i * 2 + 1]);
}

void CSprite2d::DrawWithBilinearOffset(CRect const& rect,
                                       CRGBA const& colour) {
    SetQuadRect(maVertices, rect, colour, colour, colour, colour);
    // No null check on mpTexture/raster (quirk, TERAMATI).
    float du = 1.0f / (2.0f * static_cast<float>(mpTexture->raster->width));
    float dv =
        1.0f / (2.0f * static_cast<float>(mpTexture->raster->height));
    maVertices[0].s = du + kEps;
    maVertices[0].t = dv + kEps;
    maVertices[1].s = du + 1.0f + kEps;
    maVertices[1].t = dv + kEps;
    maVertices[2].s = du + kEps;
    maVertices[2].t = dv + 1.0f + kEps;
    maVertices[3].s = du + 1.0f + kEps;
    maVertices[3].t = dv + 1.0f + kEps;
    SetTextureState(mpTexture);
    RenderQuad();
    // Texture state deliberately not reset (TERAMATI).
}

void CSprite2d::OffsetTexCoordForBilinearFiltering(float width,
                                                   float height) {
    float du = 1.0f / (2.0f * width);
    float dv = 1.0f / (2.0f * height);
    for (int32 i = 0; i < 4; i++) {
        maVertices[i].s += du;
        maVertices[i].t += dv;
    }
}

void CSprite2d::Draw(CRect const& rect, CRGBA const& colour, float u1,
                     float v1, float u2, float v2, float u3, float v3,
                     float u4, float v4) {
    SetVertices(rect, colour, colour, colour, colour, u1, v1, u2, v2,
                u3, v3, u4, v4);
    SetTextureState(mpTexture);
    RenderQuad();
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
}

void CSprite2d::SetVertices(CRect const& rect, CRGBA const& c1,
                            CRGBA const& c2, CRGBA const& c3,
                            CRGBA const& c4, float u1, float v1,
                            float u2, float v2, float u3, float v3,
                            float u4, float v4) {
    SetVertex(maVertices[0], rect.left, rect.bottom, NearScreenZ, c3,
              u1, v1);
    SetVertex(maVertices[1], rect.right, rect.bottom, NearScreenZ, c4,
              u2, v2);
    SetVertex(maVertices[2], rect.left, rect.top, NearScreenZ, c1, u3,
              v3);
    SetVertex(maVertices[3], rect.right, rect.top, NearScreenZ, c2,
              u4, v4);
}

void CSprite2d::Draw(CRect const& rect, CRGBA const& c1,
                     CRGBA const& c2, CRGBA const& c3,
                     CRGBA const& c4) {
    SetQuadRect(maVertices, rect, c1, c2, c3, c4);
    SetTextureState(mpTexture);
    RenderQuad();
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
}

CVector2D RotatePoint(float fX, float fY, float fRadians) {
    // TERAMATI 0x6EE024: cosf then sinf; x' = fnmsub(c, fX, fY*s)
    // and y' = fmadd(c, fY, fX*s) with the cross term rounded
    // first. Explicit fmaf keeps that contraction (plain
    // fX*c - fY*s contracted the other way and differed by
    // >1e-5 under cancellation, wave-2 A/B).
    float c = std::cos(fRadians);
    float s = std::sin(fRadians);
    return CVector2D(std::fma(c, fX, -(fY * s)),
                     std::fma(c, fY, fX * s));
}

void CSprite2d::DrawRotated(CRect& rect, float angle,
                            CRGBA const& colour) {
    float cx = (rect.left + rect.right) * 0.5f;
    float cy = (rect.top + rect.bottom) * 0.5f;
    float halfW = std::fabs(rect.right - rect.left) * 0.5f;
    float halfH = std::fabs(rect.top - rect.bottom) * 0.5f;
    float c = std::cos(angle);
    float s = std::sin(angle);
    // Corners: left/top, right/top, left/bottom, right/bottom
    // (top = cy - halfH), each rotated about the centre.
    auto rot = [&](float dx, float dy) {
        return CVector2D(cx + dx * c - dy * s, cy + dx * s + dy * c);
    };
    CVector2D a = rot(-halfW, -halfH);
    CVector2D b = rot(halfW, -halfH);
    CVector2D d = rot(-halfW, halfH);
    CVector2D e = rot(halfW, halfH);
    Draw(a.x, a.y, b.x, b.y, d.x, d.y, e.x, e.y, colour);
}

void CSprite2d::DrawRotated(CVector2D const& centre, float x1,
                            float y1, float x2, float y2, float x3,
                            float y3, float x4, float y4, float angle,
                            CRGBA const& colour) {
    float c = std::cos(angle);
    float s = std::sin(angle);
    auto rot = [&](float x, float y) {
        float dx = x - centre.x;
        float dy = y - centre.y;
        return CVector2D(centre.x + dx * c - dy * s,
                         centre.y + dx * s + dy * c);
    };
    CVector2D a = rot(x1, y1);
    CVector2D b = rot(x2, y2);
    CVector2D d = rot(x3, y3);
    CVector2D e = rot(x4, y4);
    Draw(a.x, a.y, b.x, b.y, d.x, d.y, e.x, e.y, colour);
}

void CSprite2d::Draw(float x1, float y1, float x2, float y2, float x3,
                     float y3, float x4, float y4,
                     CRGBA const& colour) {
    SetQuadCorners(x1, y1, x2, y2, x3, y3, x4, y4, colour, colour,
                   colour, colour);
    SetTextureState(mpTexture);
    RenderQuad();
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
}

void CSprite2d::SetVertices(float x1, float y1, float x2, float y2,
                            float x3, float y3, float x4, float y4,
                            CRGBA const& c1, CRGBA const& c2,
                            CRGBA const& c3, CRGBA const& c4) {
    SetQuadCorners(x1, y1, x2, y2, x3, y3, x4, y4, c1, c2, c3, c4);
}

void CSprite2d::Draw2DPolygon(float x1, float y1, float x2, float y2,
                              float x3, float y3, float x4, float y4,
                              CRGBA const& colour) {
    SetQuadCorners(x1, y1, x2, y2, x3, y3, x4, y4, colour, colour,
                   colour, colour);
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
    RwRenderStateSet(static_cast<RwRenderState>(7),
                     reinterpret_cast<void*>(1));
    SetAlphaState(colour.a == 0xFF);
    RenderQuad();
}

void CSprite2d::DrawBarChart(float x, float y, uint16 width,
                             uint8 height, float percentage,
                             int8 progressAdd, uint8 drawPercentage,
                             uint8 drawBorder, CRGBA colour1,
                             CRGBA colour2) {
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
    RwRenderStateSet(static_cast<RwRenderState>(7),
                     reinterpret_cast<void*>(1));
    float pct = percentage > 0.0f ? percentage : 0.0f;
    float right = x + static_cast<float>(width);
    float filled = x + pct / 100.0f * static_cast<float>(width);
    float bottom = y + static_cast<float>(height);
    float fillRight = filled < right ? filled : right;
    DrawRect(CRect(x, bottom, fillRight, y), colour1);
    CRGBA dim(colour1.r >> 1, colour1.g >> 1, colour1.b >> 1,
              colour1.a);
    DrawRect(CRect(fillRight, bottom, right, y), dim);
    if (progressAdd != 0) {
        float left = fillRight - static_cast<float>(progressAdd);
        if (left < x - 1.0f)
            left = x - 1.0f;
        CRGBA add(colour2.r, colour2.g, colour2.b, colour1.a);
        DrawRect(CRect(left, bottom, fillRight, y), add);
    }
    if (drawBorder) {
        float border =
            static_cast<float>(RsGlobal.maximumWidth) / 448.0f;
        if (border < 1.0f)
            border = 1.0f;
        CRGBA black(0, 0, 0, colour1.a);
        DrawRect(CRect(x, y + border, right, y), black);
        DrawRect(CRect(x, bottom, right, bottom - border), black);
        DrawRect(CRect(x, bottom, x + border, y), black);
        DrawRect(CRect(right, bottom, right - border, y), black);
    }
    if (drawPercentage) {
        // Original stack buffers: 16-byte text, 12-char GXT.
        char text[16];
        uint16 gxt[12];
        std::sprintf(text, "%d%%", static_cast<int32>(pct));
        AsciiToGxtChar(text, gxt);
        CFont::SetWrapx(x);
        // Quirk: wrap is set to the percentage value itself.
        CFont::SetRightJustifyWrap(percentage);
        CFont::SetColor(CRGBA(0, 0, 0, colour1.a));
        CFont::SetEdge(0);
        CFont::SetFontStyle(1);
        CFont::SetScale(static_cast<float>(height) * 0.04f);
        int32 textX = static_cast<int32>(filled);
        if (x + 50.0f >
            static_cast<float>(static_cast<uint16>(textX))) {
            CFont::SetOrientation(1);
            textX += 5;
        } else {
            CFont::SetOrientation(2);
        }
        CFont::PrintString(
            static_cast<float>(static_cast<uint16>(textX)), y + 2.0f,
            gxt);
    }
}

void CSprite2d::DrawRect(CRect const& rect, CRGBA const& colour) {
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
    SetQuadRect(maVertices, rect, colour, colour, colour, colour);
    SetAlphaState(colour.a == 0xFF);
    RenderQuad();
    RwRenderStateSet(static_cast<RwRenderState>(12), nullptr);
}

void CSprite2d::SetVertices(int32 num, float* screen,
                            CRGBA* colours) {
    for (int32 i = 0; i < num; i++)
        SetVertex(maVertices[i], screen[i * 2], screen[i * 2 + 1],
                  NearScreenZ, colours[i], 1.0f, 1.0f);
}

void CSprite2d::SetMaskVertices(int32 num, float* screen, float z) {
    for (int32 i = 0; i < num; i++) {
        RwOpenGLVertex& v = maVertices[i];
        v.x = screen[i * 2];
        v.y = screen[i * 2 + 1];
        v.z = z;
        v.rhw = RecipNearClip;
        v.r = v.g = v.b = v.a = 0;
        // UVs deliberately untouched (TERAMATI).
    }
}

void CSprite2d::DrawTxRect(CRect const& rect, CRGBA const& colour) {
    SetQuadRect(maVertices, rect, colour, colour, colour, colour);
    RenderQuad();
}

void CSprite2d::DrawRect(CRect const& rect, CRGBA const& c1,
                         CRGBA const& c2, CRGBA const& c3,
                         CRGBA const& c4) {
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
    SetQuadRect(maVertices, rect, c1, c2, c3, c4);
    SetAlphaState(AllOpaque(c1, c2, c3, c4));
    RenderQuad();
}

void CSprite2d::DrawRectXLU(CRect const& rect, CRGBA const& c1,
                            CRGBA const& c2, CRGBA const& c3,
                            CRGBA const& c4) {
    SetQuadRect(maVertices, rect, c1, c2, c3, c4);
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
    RwRenderStateSet(static_cast<RwRenderState>(12),
                     reinterpret_cast<void*>(1));
    RwRenderStateSet(static_cast<RwRenderState>(10),
                     reinterpret_cast<void*>(5));
    RwRenderStateSet(static_cast<RwRenderState>(11),
                     reinterpret_cast<void*>(6));
    RenderQuad();
}

void CSprite2d::DrawAnyRect(float x1, float y1, float x2, float y2,
                            float x3, float y3, float x4, float y4,
                            CRGBA const& c1, CRGBA const& c2,
                            CRGBA const& c3, CRGBA const& c4) {
    SetQuadCorners(x1, y1, x2, y2, x3, y3, x4, y4, c1, c2, c3, c4);
    SetAlphaState(AllOpaque(c1, c2, c3, c4));
    RenderQuad();
}

void CSprite2d::DrawCircleAtNearClip(CVector2D const& centre,
                                     float radius,
                                     CRGBA const& colour, int32 type) {
    SetVertex(maVertices[0], centre.x, centre.y, NearScreenZ, colour,
              0.5f, 0.5f);
    RwRenderStateSet(static_cast<RwRenderState>(1), nullptr);
    RwRenderStateSet(static_cast<RwRenderState>(12),
                     reinterpret_cast<void*>(1));
    if (type < 1)
        return;
    // Integer step in degrees (quirk: 360/type truncates).
    float step = static_cast<float>(360 / type);
    float stepRad = step * 3.1415927410125732f / 180.0f;
    for (int32 i = 0; i < type; i++) {
        float angle = step * static_cast<float>(i) *
                      3.1415927410125732f / 180.0f;
        for (int32 k = 0; k < 2; k++) {
            float a = k == 0 ? angle : angle + stepRad;
            float idx = a * 256.0f / 6.2831854820251465f;
            float cosV = CMathsSinTable[static_cast<uint32>(idx + 64.0f) &
                                        0xFF];
            float sinV =
                CMathsSinTable[static_cast<uint32>(idx) & 0xFF];
            SetVertex(maVertices[1 + k], centre.x + cosV * radius,
                      centre.y + sinV * radius, NearScreenZ, colour,
                      0.5f + cosV * 0.5f, 0.5f + sinV * 0.5f);
        }
        RwIm2DRenderTriangle(maVertices, 3, 2, 1, 0);
    }
}

void CSprite2d::SetVerticesForSniper(CRect const& rect,
                                     CRGBA const& c1,
                                     CRGBA const& c2,
                                     CRGBA const& c3,
                                     CRGBA const& c4) {
    float z = NearScreenZ + 1e-6f;
    SetVertex(maVertices[0], rect.left, rect.bottom, z, c3, 0.0f,
              0.0f);
    SetVertex(maVertices[1], rect.right, rect.bottom, z, c4, 1.0f,
              0.0f);
    SetVertex(maVertices[2], rect.left, rect.top, z, c1, 0.0f, 1.0f);
    SetVertex(maVertices[3], rect.right, rect.top, z, c2, 1.0f, 1.0f);
}
