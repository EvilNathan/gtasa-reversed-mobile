// Host tests for CSprite2d (reversed, not device-verified).
// External symbols are stubbed here only; symbols already
// reversed in the repo (CRGBA ctor, CFont methods,
// AsciiToGxtChar, CMaths::ms_SinTable) are weak.

#include "../source/game/Renderer/Sprite2d.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <vector>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.001f)

// ---- recording stubs ----------------------------------------------
struct StateCall {
    int32 state;
    void* value;
};
static std::vector<StateCall> g_states;
static int g_primCalls;
static int g_primCount;
static RwOpenGLVertex g_primVerts[4];
static int g_indexedCalls;
static int g_indexedVerts;
static int g_indexedIndices;
static int g_triangleCalls;
static int g_textureDestroyCalls;
static int g_textureReadCalls;
static char g_lastTextureName[64];
static int g_pngCalls;
static char g_setName[64];

struct RwImage {
    int32 dummy;
};
static RwTexture g_fakeTexture;
static RwRaster g_fakeRaster;
static RwImage g_fakeImage;

RwTexture* RwTextureRead(const char* name, const char*) {
    g_textureReadCalls++;
    std::strncpy(g_lastTextureName, name, sizeof(g_lastTextureName) - 1);
    return &g_fakeTexture;
}
void RwTextureDestroy(RwTexture*) { g_textureDestroyCalls++; }
char* RsPathnameCreate(const char* name) {
    return const_cast<char*>(name);
}
void RsPathnameDestroy(char*) {}
RwImage* RtPNGImageRead(const char*) {
    g_pngCalls++;
    return &g_fakeImage;
}
int32 RwImageFindRasterFormat(RwImage*, int32, int32* a, int32* b,
                              int32* c, int32* d) {
    *a = 64;
    *b = 32;
    *c = 32;
    *d = 7;
    return 0;
}
static int32 g_rasterArgs[4];
RwRaster* RwRasterCreate(int32 a, int32 b, int32 c, int32 d) {
    g_rasterArgs[0] = a;
    g_rasterArgs[1] = b;
    g_rasterArgs[2] = c;
    g_rasterArgs[3] = d;
    g_fakeRaster.width = a;
    g_fakeRaster.height = b;
    return &g_fakeRaster;
}
RwRaster* RwRasterSetFromImage(RwRaster* r, RwImage*) { return r; }
RwTexture* RwTextureCreate(RwRaster* r) {
    g_fakeTexture.raster = r;
    g_fakeTexture.refCount = 1;
    return &g_fakeTexture;
}
RwTexture* RwTextureSetName(RwTexture* t, const char* name) {
    std::strncpy(g_setName, name, sizeof(g_setName) - 1);
    return t;
}
void RwImageDestroy(RwImage*) {}
int32 RwRenderStateSet(RwRenderState state, void* value) {
    g_states.push_back({static_cast<int32>(state), value});
    return 0;
}
void RwIm2DRenderPrimitive_BUGFIX(RwPrimitiveType,
                                  RwOpenGLVertex* vertices,
                                  int32 count) {
    g_primCalls++;
    g_primCount = count;
    for (int i = 0; i < 4 && i < count; i++)
        g_primVerts[i] = vertices[i];
}
void RwIm2DRenderIndexedPrimitive_BUGFIX(RwPrimitiveType,
                                         RwOpenGLVertex*, int32 count,
                                         uint16*, int32 indexCount) {
    g_indexedCalls++;
    g_indexedVerts = count;
    g_indexedIndices = indexCount;
}
void RwIm2DRenderTriangle(RwOpenGLVertex*, int32, int32, int32,
                          int32) {
    g_triangleCalls++;
}
float RwIm2DGetNearScreenZ() { return 0.25f; }

// Weak stubs for already-reversed symbols.
__attribute__((weak)) CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
__attribute__((weak)) CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_,
                                   uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
__attribute__((weak)) CRGBA::~CRGBA() {}

static float g_fontWrap;
static float g_fontRightWrap;
static int g_fontOrientation;
static float g_fontPrintX;
static float g_fontPrintY;
class CFont {
public:
    static void SetWrapx(float w);
    static void SetRightJustifyWrap(float w);
    static void SetColor(CRGBA);
    static void SetEdge(int8);
    static void SetFontStyle(uint8);
    static void SetScale(float);
    static void SetOrientation(uint8);
    static void PrintString(float, float, uint16*);
};
__attribute__((weak)) void CFont::SetWrapx(float w) { g_fontWrap = w; }
__attribute__((weak)) void CFont::SetRightJustifyWrap(float w) {
    g_fontRightWrap = w;
}
__attribute__((weak)) void CFont::SetColor(CRGBA) {}
__attribute__((weak)) void CFont::SetEdge(int8) {}
__attribute__((weak)) void CFont::SetFontStyle(uint8) {}
__attribute__((weak)) void CFont::SetScale(float) {}
__attribute__((weak)) void CFont::SetOrientation(uint8 o) {
    g_fontOrientation = o;
}
__attribute__((weak)) void CFont::PrintString(float x, float y,
                                              uint16*) {
    g_fontPrintX = x;
    g_fontPrintY = y;
}
static char g_gxtText[16];
__attribute__((weak)) void AsciiToGxtChar(const char* text,
                                          uint16* gxt) {
    std::strncpy(g_gxtText, text, sizeof(g_gxtText) - 1);
    gxt[0] = 0;
}

// Globals the TU expects.
RwOpenGLVertex TempVertexBuffer[8192];
uint16 TempBufferRenderIndexList[8192];
__attribute__((weak)) float CMathsSinTable[256]
    asm("_ZN6CMaths11ms_SinTableE");
alignas(8) unsigned char SceneStorage[64] asm("Scene");
alignas(8) unsigned char RsGlobalStorage[64] asm("RsGlobal");

static void ResetLog() {
    g_states.clear();
    g_primCalls = 0;
    g_indexedCalls = 0;
    g_triangleCalls = 0;
}

int main() {
    CSprite2d::NearScreenZ = 0.5f;
    CSprite2d::RecipNearClip = 2.0f;
    CRGBA red(255, 0, 0, 255), green(0, 255, 0, 128),
        blue(0, 0, 255, 255), white(255, 255, 255, 255);

    // Ctor / Delete / addressing.
    CSprite2d sprite;
    CHECK(sprite.mpTexture == nullptr);
    CHECK(sprite.SetAddressing(rwTEXTUREADDRESSWRAP) == nullptr);
    g_fakeTexture = RwTexture{};
    g_fakeTexture.filterAddressing = 0x1234;
    sprite.mpTexture = &g_fakeTexture;
    CHECK(sprite.SetAddressing(rwTEXTUREADDRESSCLAMP) ==
          &g_fakeTexture);
    // Only byte 1 written: 0x33 (3 | 3<<4), low byte kept.
    CHECK(g_fakeTexture.filterAddressing == 0x3334);
    sprite.SetAddressingUV(rwTEXTUREADDRESSWRAP,
                           rwTEXTUREADDRESSMIRROR);
    CHECK((g_fakeTexture.filterAddressing & 0xF00) == 0x100);
    CHECK((g_fakeTexture.filterAddressing & 0xF000) == 0x2000);
    sprite.Delete();
    CHECK(sprite.mpTexture == nullptr);
    CHECK(g_textureDestroyCalls == 1);
    sprite.Delete();
    CHECK(g_textureDestroyCalls == 1);

    // SetVertices rect: order + colour map c3,c4,c1,c2 + eps UV.
    CSprite2d::SetVertices(CRect(10, 40, 30, 20), red, green, blue,
                           white);
    auto* v = CSprite2d::maVertices;
    CHECK_F(v[0].x, 10);
    CHECK_F(v[0].y, 20); // bottom
    CHECK(v[0].b == 255 && v[0].r == 0); // c3 blue
    CHECK_F(v[1].x, 30);
    CHECK(v[1].r == 255 && v[1].g == 255); // c4 white
    CHECK_F(v[2].y, 40);                   // top
    CHECK(v[2].r == 255 && v[2].g == 0);   // c1 red
    CHECK(v[3].g == 255 && v[3].a == 128); // c2 green
    CHECK_F(v[0].s, 0.0009765625f);
    CHECK_F(v[3].s, 1.0009765625f);
    CHECK_F(v[0].z, 0.5f);
    CHECK_F(v[0].rhw, 2.0f);

    // SetVertices(RwOpenGLVertex*): colour map c3,c4,c2,c1.
    RwOpenGLVertex verts[4];
    CSprite2d::SetVertices(verts, CRect(0, 10, 10, 0), red, green,
                           blue, white, 0, 0, 1, 0, 0, 1, 1, 1);
    CHECK(verts[2].g == 255); // c2, not c1
    CHECK(verts[3].r == 255 && verts[3].g == 0); // c1

    // Draw rect: texture state set, prim 4, state reset.
    ResetLog();
    sprite.Draw(CRect(0, 10, 10, 0), red);
    CHECK(g_primCalls == 1 && g_primCount == 4);
    CHECK(g_states.size() == 2);
    CHECK(g_states[0].state == 1 && g_states[0].value == nullptr);
    CHECK(g_states[1].state == 1 && g_states[1].value == nullptr);

    // DrawRect alpha state + reset of state 12.
    ResetLog();
    CSprite2d::DrawRect(CRect(0, 10, 10, 0), green); // a=128
    CHECK(g_states.size() == 3);
    CHECK(g_states[1].state == 12 &&
          g_states[1].value == reinterpret_cast<void*>(1));
    CHECK(g_states[2].state == 12 && g_states[2].value == nullptr);
    ResetLog();
    CSprite2d::DrawRect(CRect(0, 10, 10, 0), red); // a=255
    CHECK(g_states[1].value == nullptr);

    // DrawTxRect: no state changes.
    ResetLog();
    CSprite2d::DrawTxRect(CRect(0, 10, 10, 0), red);
    CHECK(g_primCalls == 1 && g_states.empty());

    // Draw2DPolygon states 1,7,12.
    ResetLog();
    CSprite2d::Draw2DPolygon(0, 0, 10, 0, 0, 10, 10, 10, red);
    CHECK(g_states.size() == 3);
    CHECK(g_states[1].state == 7);
    CHECK_F(v[0].x, 0);  // corner 3
    CHECK_F(v[2].x, 0);  // corner 1
    CHECK_F(v[0].s, 0.0f);

    // Triangle / SetVertices(int): z = NearScreenZ + 1.
    float screen[6] = {1, 2, 3, 4, 5, 6};
    float uv[6] = {0, 0, 1, 0, 0, 1};
    CSprite2d::SetVertices(3, screen, uv, red);
    CHECK_F(v[0].z, 1.5f);
    CHECK_F(v[2].x, 5);
    CSprite2d::SetVertices(0, screen, uv, red); // no-op, no crash

    // SetMaskVertices: colour zeroed, UV untouched.
    v[0].s = 0.75f;
    CSprite2d::SetMaskVertices(1, screen, 9.0f);
    CHECK_F(v[0].z, 9.0f);
    CHECK(v[0].r == 0 && v[0].a == 0);
    CHECK_F(v[0].s, 0.75f);

    // OffsetTexCoordForBilinearFiltering.
    CSprite2d::SetVertices(CRect(0, 10, 10, 0), red, red, red, red);
    CSprite2d::OffsetTexCoordForBilinearFiltering(100, 50);
    CHECK_F(v[0].s, 0.0009765625f + 0.005f);
    CHECK_F(v[0].t, 0.0009765625f + 0.01f);

    // AddToBuffer + buffer counters / indices / flush.
    CSprite2d::nextBufferVertex = 0;
    CSprite2d::nextBufferIndex = 0;
    CHECK(CSprite2d::IsVertexBufferEmpty());
    CHECK(!CSprite2d::IsVertexBufferFull());
    ResetLog();
    CSprite2d::AddToBuffer(CRect(0, 10, 10, 0), red, 0, 0, 1, 0, 0, 1,
                           1, 1);
    CHECK(CSprite2d::nextBufferVertex == 4);
    CHECK(CSprite2d::nextBufferIndex == 6);
    CHECK(TempBufferRenderIndexList[0] == 0);
    CHECK(TempBufferRenderIndexList[3] == 3);
    CHECK(TempBufferRenderIndexList[4] == 0);
    CHECK(TempBufferRenderIndexList[5] == 2);
    auto* buffer = reinterpret_cast<RwOpenGLVertex*>(
        reinterpret_cast<char*>(TempVertexBuffer) + 0x12000);
    CHECK_F(buffer[2].x, 10); // top-right third
    CHECK_F(buffer[2].y, 10);
    CHECK_F(buffer[2].s, 1); // u4
    CHECK_F(buffer[3].s, 0); // u3
    CHECK(g_indexedCalls == 0);
    CSprite2d::RenderVertexBuffer();
    CHECK(g_indexedCalls == 1 && g_indexedVerts == 4 &&
          g_indexedIndices == 6);
    CHECK(CSprite2d::nextBufferVertex == 0);
    // Flush when old vertex count > 0x7F8.
    CSprite2d::nextBufferVertex = 0x7F9;
    CSprite2d::nextBufferIndex = 0;
    ResetLog();
    CSprite2d::AddToBuffer(CRect(0, 10, 10, 0), red, 0, 0, 1, 0, 0, 1,
                           1, 1);
    CHECK(g_indexedCalls == 1);
    CHECK(CSprite2d::nextBufferVertex == 0);
    CSprite2d::nextBufferVertex = 0x7FD;
    CHECK(CSprite2d::IsVertexBufferFull());
    CSprite2d::nextBufferVertex = 0;
    CSprite2d::nextBufferIndex = 0xFFB;
    CHECK(CSprite2d::IsVertexBufferFull());
    CSprite2d::nextBufferIndex = 0;

    // InitPerFrame via fake Scene camera.
    static unsigned char camera[0xB0];
    *reinterpret_cast<float*>(camera + 0xA8) = 0.5f;
    *reinterpret_cast<void**>(SceneStorage + 8) = camera;
    CSprite2d::nextBufferVertex = 9;
    CSprite2d::InitPerFrame();
    CHECK(CSprite2d::nextBufferVertex == 0);
    CHECK_F(CSprite2d::RecipNearClip, 2.0f);
    CHECK_F(CSprite2d::NearScreenZ, 0.25f);
    CSprite2d::NearScreenZ = 0.5f;

    // SetTexture: non-png, png (with slash), mask overload.
    char name1[] = "hud";
    sprite.SetTexture(name1);
    CHECK(g_textureReadCalls == 1);
    CHECK(std::strcmp(g_lastTextureName, "hud") == 0);
    char name2[] = "texdb/hud.png";
    sprite.SetTexture(name2);
    CHECK(g_pngCalls == 1);
    CHECK(std::strcmp(g_setName, "hud") == 0);
    CHECK(g_rasterArgs[0] == 64 && g_rasterArgs[1] == 32);
    CHECK(sprite.mpTexture->refCount == 2); // created 1, ++ in code
    char name3[] = "a";
    char mask[] = "b";
    sprite.SetTexture(name3, mask);
    CHECK(g_textureReadCalls == 2);
    sprite.SetTexture(nullptr, mask);
    CHECK(sprite.mpTexture == nullptr);
    sprite.mpTexture = nullptr;

    // DrawWithBilinearOffset UV shift (raster 64x32).
    g_fakeTexture.raster = &g_fakeRaster;
    g_fakeRaster.width = 64;
    g_fakeRaster.height = 32;
    sprite.mpTexture = &g_fakeTexture;
    ResetLog();
    sprite.DrawWithBilinearOffset(CRect(0, 10, 10, 0), red);
    CHECK_F(v[0].s, 0.0009765625f + 1.0f / 128.0f);
    CHECK_F(v[0].t, 0.0009765625f + 1.0f / 64.0f);
    CHECK(g_states.size() == 1); // no reset (quirk)
    sprite.mpTexture = nullptr;

    // RotatePoint / DrawRotated.
    CVector2D p = RotatePoint(1, 0, 3.14159265f / 2);
    CHECK_F(p.x, 0);
    CHECK_F(p.y, 1);
    ResetLog();
    CRect rect(0, 10, 20, 0);
    sprite.DrawRotated(rect, 0.0f, red);
    CHECK(g_primCalls == 1);
    // Unrotated: Draw(8f) puts corner 3 (left, cy+halfH) in v0
    // and corner 2 (right, cy-halfH) in v3.
    CHECK_F(g_primVerts[0].x, 0);
    CHECK_F(g_primVerts[0].y, 10);
    CHECK_F(g_primVerts[3].x, 20);
    CHECK_F(g_primVerts[3].y, 0);

    // DrawBarChart: fill + dim + border(4) rects, text.
    *reinterpret_cast<int32*>(RsGlobalStorage + 0xC) = 896;
    ResetLog();
    CSprite2d::DrawBarChart(100, 50, 200, 10, 25.0f, 0, 1, 1,
                            CRGBA(200, 100, 50, 255),
                            CRGBA(0, 0, 255, 255));
    CHECK(g_primCalls == 6);
    CHECK(std::strcmp(g_gxtText, "25%") == 0);
    CHECK_F(g_fontWrap, 100);
    CHECK_F(g_fontRightWrap, 25.0f); // quirk
    // filled = 100 + 25% of 200 = 150; x+50=150 is not > 150,
    // so orientation 2 and printX = 150.
    CHECK(g_fontOrientation == 2);
    CHECK_F(g_fontPrintX, 150);
    CHECK_F(g_fontPrintY, 52);

    // DrawCircleAtNearClip: 4 segments, sin table filled.
    for (int i = 0; i < 256; i++)
        CMathsSinTable[i] =
            std::sin(static_cast<float>(i) * 6.2831855f / 256.0f);
    ResetLog();
    CSprite2d::DrawCircleAtNearClip(CVector2D(100, 100), 10, red, 4);
    CHECK(g_triangleCalls == 4);
    CHECK_F(v[0].x, 100);
    CHECK_F(v[0].s, 0.5f);
    ResetLog();
    CSprite2d::DrawCircleAtNearClip(CVector2D(0, 0), 10, red, 0);
    CHECK(g_triangleCalls == 0);

    // SetVerticesForSniper z offset + exact UV.
    CSprite2d::SetVerticesForSniper(CRect(0, 10, 10, 0), red, green,
                                    blue, white);
    CHECK_F(v[0].z, 0.5f + 1e-6f);
    CHECK_F(v[0].s, 0.0f);
    CHECK_F(v[3].t, 1.0f);

    CSprite2d::SetRecipNearClip(); // empty, no crash

    if (failures == 0)
        std::printf("test_sprite2d: all checks passed\n");
    return failures ? 1 : 0;
}
