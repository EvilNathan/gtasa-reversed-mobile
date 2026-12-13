// Host tests for CSprite (reversed, not device-verified).
// External symbols are stubbed here only; symbols already
// reversed in the repo (CMatrix operator*, CRGBA ctor/dtor)
// are weak.

#include "../source/game/Renderer/Sprite.h"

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

// ---- minimal mirrors of Sprite.cpp externals ----------------------
class CVector {
public:
    float x, y, z;
};
class CMatrix {
public:
    uint8 pad[0x40];
};
static CVector g_viewOffset{0, 0, 0};
__attribute__((weak)) CVector operator*(CMatrix const&,
                                        CVector const& vec) {
    return {vec.x + g_viewOffset.x, vec.y + g_viewOffset.y,
            vec.z + g_viewOffset.z};
}
__attribute__((weak)) CRGBA::CRGBA() : r(0), g(0), b(0), a(0) {}
__attribute__((weak)) CRGBA::CRGBA(uint8 r_, uint8 g_, uint8 b_,
                                   uint8 a_)
    : r(r_), g(g_), b(b_), a(a_) {}
__attribute__((weak)) CRGBA::~CRGBA() {}

class CDraw {
public:
    static float ms_fNearClipZ;
    static float ms_fFarClipZ;
    static float ms_fFOV;
};
float CDraw::ms_fNearClipZ = 0.5f;
float CDraw::ms_fFarClipZ = 100.0f;
float CDraw::ms_fFOV = 70.0f;

struct SpriteCamera {
    uint8 pad0[0x8];
    RwV3d translate;
    uint8 pad14[0x18 - 0x14];
    CMatrix* m_pMat;
    uint8 pad20[0xE0 - 0x20];
    float CamFrontXNorm;
    float CamFrontYNorm;
    uint8 padE8[0xA10 - 0xE8];
    CMatrix m_viewMatrix;
};
extern SpriteCamera TheCamera asm("TheCamera");
SpriteCamera TheCamera;

struct SpriteRsGlobal {
    uint8 pad[0x8];
    int32 maximumWidth;
    int32 maximumHeight;
};
extern SpriteRsGlobal RsGlobal asm("RsGlobal");
SpriteRsGlobal RsGlobal{{}, 800, 600};

struct SpriteScene {
    void* pad0;
    struct Camera {
        uint8 pad[0xA8];
        float nearPlane;
    }* camera;
};
static SpriteScene::Camera g_sceneCamera;
extern SpriteScene Scene asm("Scene");
SpriteScene Scene{nullptr, &g_sceneCamera};

extern uint8 TempVertexBuffer[] asm("TempVertexBuffer");
uint8 TempVertexBuffer[0x12000 + 512 * 0x70];
extern uint16 TempBufferRenderIndexList[]
    asm("TempBufferRenderIndexList");
uint16 TempBufferRenderIndexList[512 * 6];

static RwOpenGLVertex* BufferVerts() {
    return reinterpret_cast<RwOpenGLVertex*>(TempVertexBuffer +
                                             0x12000);
}

// ---- recording stubs ----------------------------------------------
struct StateCall {
    int32 state;
    void* value;
};
static std::vector<StateCall> g_states;
static int g_primCalls;
static int32 g_primType;
static int32 g_primCount;
static RwOpenGLVertex g_primVerts[4];
static int g_indexedCalls;
static int32 g_indexedType;
static int32 g_indexedVerts;
static int32 g_indexedIndices;
static uint16 g_indexedFirst[6];

int32 RwRenderStateSet(RwRenderState state, void* value) {
    g_states.push_back({static_cast<int32>(state), value});
    return 0;
}
void RwIm2DRenderPrimitive_BUGFIX(RwPrimitiveType type,
                                  RwOpenGLVertex* vertices,
                                  int32 count) {
    g_primCalls++;
    g_primType = static_cast<int32>(type);
    g_primCount = count;
    for (int i = 0; i < 4 && i < count; i++)
        g_primVerts[i] = vertices[i];
}
void RwIm2DRenderIndexedPrimitive_BUGFIX(RwPrimitiveType type,
                                         RwOpenGLVertex*, int32 count,
                                         uint16* indices,
                                         int32 indexCount) {
    g_indexedCalls++;
    g_indexedType = static_cast<int32>(type);
    g_indexedVerts = count;
    g_indexedIndices = indexCount;
    for (int i = 0; i < 6 && i < indexCount; i++)
        g_indexedFirst[i] = indices[i];
}
float RwIm2DGetNearScreenZ() { return 0.25f; }
float RwIm2DGetFarScreenZ() { return 0.75f; }
uint32 OS_ScreenGetWidth() { return 1600; }
uint32 OS_ScreenGetHeight() { return 900; }

static void Reset() {
    g_states.clear();
    g_primCalls = g_indexedCalls = 0;
    CSprite::FlushSpriteBuffer();
    g_indexedCalls = 0;
    g_states.clear();
}

int main() {
    // CalcScreenCoors.
    g_viewOffset = {0, 0, 0};
    RwV3d pos{1, 2, 10}, screen{};
    float w = 0, h = 0;
    CHECK(CSprite::CalcScreenCoors(pos, &screen, &w, &h, true, true));
    CHECK_F(screen.x, 80.0f);
    CHECK_F(screen.y, 120.0f);
    CHECK_F(screen.z, 10.0f);
    CHECK_F(w, 80.0f * (50.0f / 70.0f) *
                   (1.4285715f / (1600.0f / 900.0f)));
    CHECK_F(h, 60.0f);
    RwV3d nearPos{1, 2, 1.0f}; // <= near + 1
    CHECK(!CSprite::CalcScreenCoors(nearPos, &screen, nullptr,
                                    nullptr, true, true));
    CHECK_F(screen.x, 1.0f); // left as view point
    CHECK(CSprite::CalcScreenCoors(nearPos, &screen, nullptr,
                                   nullptr, true, false));
    RwV3d farPos{1, 2, 100.0f}; // >= far
    CHECK(!CSprite::CalcScreenCoors(farPos, &screen, nullptr,
                                    nullptr, true, true));
    CHECK(CSprite::CalcScreenCoors(farPos, &screen, nullptr, nullptr,
                                   false, true));

    // CalcHorizonCoors: cam at (0,0,0), front (0,1) -> point
    // (0,3000,0); view offset makes z = 10.
    TheCamera.translate = {0, 0, 0};
    TheCamera.m_pMat = nullptr;
    TheCamera.CamFrontXNorm = 0.0f;
    TheCamera.CamFrontYNorm = 1.0f;
    g_viewOffset = {0, 0, 10};
    CHECK_F(CSprite::CalcHorizonCoors(), 3000.0f * 60.0f);
    g_viewOffset = {0, 0, 0};

    // Init buffers.
    g_sceneCamera.nearPlane = 0.5f;
    CSprite::InitSpriteBuffer2D();
    CHECK_F(CSprite::m_f2DNearScreenZ, 0.25f);
    CHECK_F(CSprite::m_f2DFarScreenZ, 0.75f);
    CHECK_F(CSprite::m_fRecipNearClipPlane, 2.0f);

    // Buffered plain sprite with left clip.
    Reset();
    CSprite::m_bFlushSpriteBufferSwitchZTest = 1;
    CSprite::RenderBufferedOneXLUSprite(10, 300, 10, 20, 10, 255, 128,
                                        0, 256, 0.1f, 200);
    CHECK(CSprite::m_bFlushSpriteBufferSwitchZTest == 0);
    RwOpenGLVertex* bv = BufferVerts();
    CHECK_F(bv[0].x, 0.0f);
    CHECK_F(bv[0].s, -10.0f / 20 * -0.5f);
    CHECK_F(bv[2].x, 30.0f);
    CHECK_F(bv[2].s, 1.0f);
    CHECK(bv[0].r == 255 && bv[0].g == 128 && bv[0].a == 200);
    CHECK_F(bv[0].rhw, 0.1f);
    CSprite::FlushSpriteBuffer();
    CHECK(g_indexedCalls == 1 && g_indexedType == 3);
    CHECK(g_indexedVerts == 4 && g_indexedIndices == 6);
    CHECK(g_indexedFirst[0] == 0 && g_indexedFirst[1] == 1 &&
          g_indexedFirst[2] == 2 && g_indexedFirst[3] == 3 &&
          g_indexedFirst[4] == 0 && g_indexedFirst[5] == 2);
    CHECK(g_states.empty()); // switch flag was cleared by 3D entry
    CSprite::FlushSpriteBuffer(); // empty: no-op
    CHECK(g_indexedCalls == 1);

    // Immediate plain sprite, flipped UV bases + clip rewrite.
    Reset();
    CSprite::RenderOneXLUSprite(400, 300, 10, 20, 10, 10, 20, 30, 128,
                                0.2f, 90, 1, 0, 0.25f, 0.75f);
    CHECK(g_primCalls == 1 && g_primType == 4 && g_primCount == 4);
    CHECK_F(g_primVerts[0].s, 0.25f); // flipU: 1 - 0.75
    CHECK_F(g_primVerts[2].s, 0.25f);
    CHECK_F(g_primVerts[0].t, 0.25f);
    CHECK_F(g_primVerts[1].t, 0.25f);
    CHECK(g_primVerts[0].r == 5 && g_primVerts[0].a == 90);

    // Buffered rotate aspect: order, stale v[3].t, off-screen.
    Reset();
    bv[3].t = 7.0f;
    CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(
        400, 300, 10, 20, 10, 255, 255, 255, 256, 0.1f, 0.0f, 255);
    CHECK_F(bv[0].x, 380.0f);
    CHECK_F(bv[0].y, 290.0f);
    CHECK_F(bv[2].x, 420.0f);
    CHECK_F(bv[2].y, 310.0f);
    CHECK_F(bv[3].s, 1.0f);
    CHECK_F(bv[3].t, 7.0f); // stale
    CSprite::RenderBufferedOneXLUSprite_Rotate_Aspect(
        -100, 300, 10, 20, 10, 255, 255, 255, 256, 0.1f, 0.0f, 255);
    CSprite::FlushSpriteBuffer();
    CHECK(g_indexedVerts == 4); // off-screen one dropped

    // Triangle fade: z 1.8 -> factor trunc(0.5*255)=127.
    Reset();
    CSprite::RenderOneXLUSprite_Triangle(0, 0, 10, 0, 0, 10, 1.2f,
                                         255, 255, 255, 256, 0.1f,
                                         255);
    CHECK(g_primCalls == 0); // below 1.3 dropped
    CSprite::RenderOneXLUSprite_Triangle(0, 0, 10, 0, 0, 10, 1.8f,
                                         255, 0, 0, 256, 0.1f, 255);
    CHECK(g_primCalls == 1 && g_primType == 3 && g_primCount == 3);
    // r: (127*255>>8)=126, intensity (127*256>>8)=127,
    // colour (127*126>>8)=62.
    CHECK(g_primVerts[0].r == 62);

    // Immediate aspect: rhw forced 1, swapped last corners,
    // stale v[2].t (0.25 left by the plain sprite above is
    // overwritten by the triangle? No: triangle keeps UVs, but
    // its verts[2].t is still the plain sprite's 0.25).
    Reset();
    CSprite::RenderOneXLUSprite_Rotate_Aspect(400, 300, 10, 20, 10,
                                              255, 255, 255, 256,
                                              0.123f, 0.0f, 255);
    CHECK_F(g_primVerts[0].rhw, 1.0f);
    CHECK_F(g_primVerts[2].x, 420.0f);
    CHECK_F(g_primVerts[2].y, 290.0f); // (+,-) third
    CHECK_F(g_primVerts[3].y, 310.0f);
    CHECK_F(g_primVerts[2].t, 0.25f); // stale
    CHECK_F(g_primVerts[3].t, 1.0f);

    // Dimension at angle 0 and 90 degrees (buffered).
    Reset();
    CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension(
        400, 300, 10, 20, 10, 255, 255, 255, 256, 0.1f, 0.0f, 255);
    CHECK_F(bv[0].x, 380.0f);
    CHECK_F(bv[0].y, 290.0f);
    CHECK_F(bv[2].x, 420.0f);
    CHECK_F(bv[2].y, 310.0f);
    CSprite::FlushSpriteBuffer();
    CSprite::RenderBufferedOneXLUSprite_Rotate_Dimension(
        400, 300, 10, 20, 10, 255, 255, 255, 256, 0.1f,
        1.5707963f, 255);
    CHECK_F(bv[0].x, 390.0f); // x - sin*sizeY
    CHECK_F(bv[0].y, 320.0f); // y + sin*sizeX
    CSprite::FlushSpriteBuffer();

    // Immediate dimension: no fade, rhw kept.
    Reset();
    CSprite::RenderOneXLUSprite_Rotate_Dimension(
        400, 300, 1.0f, 20, 10, 255, 255, 255, 256, 0.3f, 0.0f, 255);
    CHECK(g_primCalls == 1);
    CHECK_F(g_primVerts[0].rhw, 0.3f);
    CHECK(g_primVerts[0].r == 255);

    // 2Colours gradient along +x at angle 0.
    Reset();
    CSprite::RenderBufferedOneXLUSprite_Rotate_2Colours(
        400, 300, 10, 20, 10, 200, 0, 0, 0, 100, 0, 1.0f, 0.0f,
        0.1f, 0.0f, 77);
    CHECK(bv[0].r == 0 && bv[0].g == 100);   // t=0 -> colour2
    CHECK(bv[2].r == 200 && bv[2].g == 0);   // t=1 -> colour1
    CHECK(bv[0].a == 77);
    CSprite::FlushSpriteBuffer();
    Reset();
    CSprite::RenderOneXLUSprite_Rotate_2Colours(
        400, 300, 10, 20, 10, 200, 0, 0, 0, 100, 0, 1.0f, 0.0f,
        0.1f, 0.0f, 77);
    CHECK(g_primVerts[0].g == 100 && g_primVerts[3].r == 200);

    // 2D buffered: switch flag set, stale v[1].t, Z-switch flush.
    Reset();
    bv[1].t = 9.0f;
    RwRGBA colour{255, 128, 0, 33};
    CSprite::RenderBufferedOneXLUSprite2D(400, 300, 20, 10, colour,
                                          256, 44);
    CHECK(CSprite::m_bFlushSpriteBufferSwitchZTest == 1);
    CHECK_F(bv[0].x, 380.0f);
    CHECK_F(bv[0].y, 290.0f);
    CHECK_F(bv[2].x, 420.0f);
    CHECK_F(bv[2].y, 310.0f);
    CHECK_F(bv[0].z, 0.25f);
    CHECK_F(bv[0].rhw, 2.0f);
    CHECK_F(bv[1].s, 1.0f);
    CHECK_F(bv[1].t, 9.0f); // stale
    CHECK(bv[0].a == 44);   // alpha arg, not colour.a
    CSprite::FlushSpriteBuffer();
    CHECK(g_states.size() == 2 && g_states[0].state == 6 &&
          g_states[0].value == nullptr &&
          g_states[1].value == reinterpret_cast<void*>(1));

    // Set4Vertices2D rect + float mapping.
    RwOpenGLVertex quad[4];
    std::memset(quad, 0, sizeof(quad));
    CRect rect(10, 40, 30, 20); // left, top, right, bottom
    CRGBA c1(1, 0, 0, 255), c2(2, 0, 0, 255), c3(3, 0, 0, 255),
        c4(4, 0, 0, 255);
    CSprite::Set4Vertices2D(quad, rect, c1, c2, c3, c4);
    CHECK_F(quad[0].x, 10.0f);
    CHECK_F(quad[0].y, 20.0f);
    CHECK(quad[0].r == 3 && quad[1].r == 4 && quad[2].r == 2 &&
          quad[3].r == 1);
    CHECK_F(quad[2].s, 1.0f);
    CHECK_F(quad[2].t, 1.0f);
    CHECK_F(quad[3].t, 1.0f);
    CSprite::Set4Vertices2D(quad, 1, 2, 3, 4, 5, 6, 7, 8, c1, c2, c3,
                            c4);
    CHECK_F(quad[0].x, 5.0f);
    CHECK_F(quad[1].x, 7.0f);
    CHECK_F(quad[2].x, 3.0f);
    CHECK_F(quad[3].x, 1.0f);

    // Immediate 2D: state wrap + indexed draw.
    Reset();
    CSprite::RenderOneXLUSprite2D(400, 300, 20, 10, colour, 256, 44);
    CHECK(g_indexedCalls == 1 && g_indexedVerts == 4 &&
          g_indexedIndices == 6);
    CHECK(g_indexedFirst[3] == 0 && g_indexedFirst[4] == 2 &&
          g_indexedFirst[5] == 3);
    CHECK(g_states.size() == 2 && g_states[0].value == nullptr);

    // 2D rotate dimension, buffered + immediate.
    Reset();
    CSprite::RenderBufferedOneXLUSprite2D_Rotate_Dimension(
        400, 300, 20, 10, colour, 256, 0.0f, 44);
    CHECK(CSprite::m_bFlushSpriteBufferSwitchZTest == 1);
    CHECK_F(bv[0].x, 380.0f);
    CHECK_F(bv[2].y, 310.0f);
    CSprite::FlushSpriteBuffer();
    Reset();
    CSprite::RenderOneXLUSprite2D_Rotate_Dimension(400, 300, 20, 10,
                                                   colour, 256, 0.0f,
                                                   44);
    CHECK(g_indexedCalls == 1 && g_states.size() == 2);

    // Auto-flush at 512 buffered sprites.
    Reset();
    for (int i = 0; i < 512; i++)
        CSprite::RenderBufferedOneXLUSprite2D(400, 300, 20, 10,
                                              colour, 256, 44);
    CHECK(g_indexedCalls == 1);
    CHECK(g_indexedVerts == 2048 && g_indexedIndices == 3072);
    CSprite::FlushSpriteBuffer();
    CHECK(g_indexedCalls == 1); // count was reset

    CSprite::Initialise();
    CSprite::Draw3DSprite(0, 0, 0, 0, 0, 0, 0, 0, 0);

    if (failures == 0)
        std::printf("test_sprite: all checks passed\n");
    return failures ? 1 : 0;
}
