// Host tests for CGrassRenderer (reversed, not device-verified).
// Externals are stubbed here only; symbols already reversed in
// other TUs (Fx_c::GetFxQuality, g_fx) get weak stubs.

#include "../source/game/Renderer/GrassRenderer.h"

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

static int failures;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            failures++;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 0.0001f)

// ---- stub state -----------------------------------------------------
static int32 g_quality = 2;
static int g_renderCalls, g_translateCalls, g_matrixUpdateCalls;
static int g_setTextureCalls, g_forAllMaterialsCalls;
static CVector g_lastPos;
static RwTexture* g_lastTexture;

// Fake RenderWare objects at the TERAMATI offsets.
struct FakeFrame {
    uint8 pad0[0x20];
    RwMatrixTag modelling;
    uint8 pad1[0x68];
};
struct FakeMaterial {
    RwTexture* texture;
    RwRGBA color;
};
static FakeFrame g_frame;
static FakeMaterial g_material;
static uint8 g_atomicBuf[0xA8];
static RpAtomic* g_atomic =
    reinterpret_cast<RpAtomic*>(g_atomicBuf);
static RpAtomic* g_tab[1] = {g_atomic};

static RpAtomic* RenderCB(RpAtomic* atomic) {
    g_renderCalls++;
    return atomic;
}

// ---- weak stubs (already reversed elsewhere) ------------------------
__attribute__((weak)) alignas(16) char stub_g_fx[256] asm("g_fx") = {};
__attribute__((weak)) int32 stub_getFxQuality(void*)
    asm("_ZN4Fx_c12GetFxQualityEv");
__attribute__((weak)) int32 stub_getFxQuality(void*) {
    return g_quality;
}

// ---- strong stubs (RenderWare, not reversed) ------------------------
struct RwFrame;
enum RwOpCombineType : int32;
RwFrame* RwFrameTranslate(RwFrame* frame, const RwV3d* offset,
                          RwOpCombineType) {
    g_translateCalls++;
    g_lastPos = CVector(offset->x, offset->y, offset->z);
    return frame;
}
RwMatrixTag* RwMatrixUpdate(RwMatrixTag* matrix) {
    g_matrixUpdateCalls++;
    return matrix;
}
RpGeometry* RpGeometryForAllMaterials(
    RpGeometry* geometry, RpMaterial* (*cb)(RpMaterial*, void*),
    void* data) {
    g_forAllMaterialsCalls++;
    cb(reinterpret_cast<RpMaterial*>(&g_material), data);
    return geometry;
}
RpMaterial* RpMaterialSetTexture(RpMaterial* material,
                                 RwTexture* texture) {
    g_setTextureCalls++;
    g_lastTexture = texture;
    reinterpret_cast<FakeMaterial*>(material)->texture = texture;
    return material;
}

// ---- helpers --------------------------------------------------------
static void Reset() {
    CGrassRenderer::FlushTriPlantBuffer();
    CGrassRenderer::SetGlobalCameraPos(CVector(0, 0, 0));
    CGrassRenderer::SetCloseFarAlphaDist(0.0f, 10.0f);
    CGrassRenderer::SetGlobalWindBending(0.0f);
    g_quality = 2;
    g_renderCalls = g_translateCalls = g_matrixUpdateCalls = 0;
    g_setTextureCalls = g_forAllMaterialsCalls = 0;
    std::memset(static_cast<void*>(&g_frame), 0, sizeof(g_frame));
    g_frame.modelling.right.x = 1.0f;
    g_frame.modelling.up.y = 1.0f;
    g_frame.modelling.at.z = 1.0f;
    std::memset(&g_material, 0, sizeof(g_material));
    std::memset(g_atomicBuf, 0, sizeof(g_atomicBuf));
    *reinterpret_cast<FakeFrame**>(g_atomicBuf + 0x8) = &g_frame;
    *reinterpret_cast<void**>(g_atomicBuf + 0x30) =
        reinterpret_cast<void*>(static_cast<uintptr_t>(0x6000));
    *reinterpret_cast<RpAtomic * (**)(RpAtomic*)>(g_atomicBuf +
                                                 0x70) = RenderCB;
}

static PPTriPlant MakePlant(float centerX, uint16 numPlants) {
    PPTriPlant p{};
    p.V1 = p.V2 = p.V3 = CVector(centerX, 0, 0);
    p.center = CVector(centerX, 0, 0);
    p.model_id = 0;
    p.num_plants = numPlants;
    p.scale = {1.0f, 1.0f};
    p.texture_ptr = nullptr;
    p.color = {128, 64, 32, 200};
    p.intensity = 255;
    p.seed = 12345.0f;
    return p;
}

static float Rand01() {
    return static_cast<float>(rand()) * (1.0f / 2147483648.0f);
}

int main() {
    // Setters / trivial functions.
    Reset();
    CHECK(CGrassRenderer::Initialise());
    CGrassRenderer::Shutdown();
    CGrassRenderer::SetCurrentScanCode(7);
    { CGrassRenderer renderer; }
    CGrassRenderer::SetGlobalCameraPos(CVector(1, 2, 3));
    CHECK_F(CGrassRenderer::m_vecCameraPos.y, 2.0f);
    CGrassRenderer::SetCloseFarAlphaDist(4.0f, 40.0f);
    CHECK_F(CGrassRenderer::m_closeDist, 4.0f);
    CHECK_F(CGrassRenderer::m_farDist, 40.0f);
    CGrassRenderer::SetGlobalWindBending(0.75f);
    CHECK_F(CGrassRenderer::m_windBending, 0.75f);

    // Plant model tab bounds.
    CHECK(CGrassRenderer::SetPlantModelsTab(0, g_tab) == 1);
    CHECK(CGrassRenderer::GetPlantModelsTab(0) == g_tab);
    CHECK(CGrassRenderer::SetPlantModelsTab(4, g_tab) == 0);
    CHECK(CGrassRenderer::GetPlantModelsTab(4) == nullptr);
    CHECK(CGrassRenderer::GetPlantModelsTab(0xFFFFFFFFu) ==
          nullptr);

    // DrawTriPlants: empty / negative count.
    Reset();
    PPTriPlant plant = MakePlant(5.0f, 1);
    CHECK(CGrassRenderer::DrawTriPlants(&plant, 0, g_tab,
                                        nullptr) == 1);
    CHECK(CGrassRenderer::DrawTriPlants(&plant, -3, g_tab,
                                        nullptr) == 1);
    CHECK(g_renderCalls == 0 && g_forAllMaterialsCalls == 0);

    // Beyond farDist+20: skipped before srand, RNG untouched.
    Reset();
    plant = MakePlant(31.0f, 1);
    srand(42);
    int expected = rand();
    srand(42);
    CHECK(CGrassRenderer::DrawTriPlants(&plant, 1, g_tab,
                                        nullptr) == 1);
    CHECK(g_forAllMaterialsCalls == 0 && g_renderCalls == 0);
    CHECK(rand() == expected);

    // Alpha fade + intensity colour scaling, quality > 1.
    Reset();
    plant = MakePlant(20.0f, 0); // fade (30-20)/20 * 200 = 100
    CGrassRenderer::DrawTriPlants(&plant, 1, g_tab, nullptr);
    CHECK(g_material.color.r == 127); // (255*128)>>8
    CHECK(g_material.color.g == 63);
    CHECK(g_material.color.b == 31);
    CHECK(g_material.color.a == 100);
    CHECK(g_renderCalls == 0); // num_plants == 0

    // Low quality halves farDist: fade (25-20)/20 * 200 = 50.
    Reset();
    g_quality = 0;
    plant = MakePlant(20.0f, 0);
    CGrassRenderer::DrawTriPlants(&plant, 1, g_tab, nullptr);
    CHECK(g_material.color.a == 50);

    // Inside farDist: alpha unchanged.
    Reset();
    plant = MakePlant(5.0f, 0);
    CGrassRenderer::DrawTriPlants(&plant, 1, g_tab, nullptr);
    CHECK(g_material.color.a == 200);

    // Texture callback: set only when it changes.
    Reset();
    plant = MakePlant(5.0f, 0);
    plant.texture_ptr =
        reinterpret_cast<RwTexture*>(static_cast<uintptr_t>(0x1234));
    CGrassRenderer::DrawTriPlants(&plant, 1, g_tab, nullptr);
    CHECK(g_setTextureCalls == 1);
    CHECK(g_lastTexture == plant.texture_ptr);
    CGrassRenderer::DrawTriPlants(&plant, 1, g_tab, nullptr);
    CHECK(g_setTextureCalls == 1);
    plant.texture_ptr = nullptr;
    CGrassRenderer::DrawTriPlants(&plant, 1, g_tab, nullptr);
    CHECK(g_setTextureCalls == 2);

    // Too close to camera: not drawn, 3 rand() consumed each.
    Reset();
    CGrassRenderer::SetCloseFarAlphaDist(100.0f, 10.0f);
    plant = MakePlant(0.0f, 2);
    plant.seed = 777.0f;
    CGrassRenderer::DrawTriPlants(&plant, 1, g_tab, nullptr);
    CHECK(g_renderCalls == 0 && g_translateCalls == 0);
    srand(777);
    for (int i = 0; i < 2 * 5; i++)
        rand();
    expected = rand();
    // Re-run and compare the following rand().
    Reset();
    CGrassRenderer::SetCloseFarAlphaDist(100.0f, 10.0f);
    CGrassRenderer::DrawTriPlants(&plant, 1, g_tab, nullptr);
    CHECK(rand() == expected);

    // Scatter position, scale and wind from the seeded sequence.
    Reset();
    CGrassRenderer::SetGlobalWindBending(0.5f);
    g_frame.modelling.up.y = 2.0f;
    g_frame.modelling.at.z = 3.0f;
    plant = MakePlant(0.0f, 1);
    plant.V1 = CVector(0, 0, 0);
    plant.V2 = CVector(10, 0, 0);
    plant.V3 = CVector(0, 10, 0);
    plant.seed = 1234.0f;
    plant.scale = {2.0f, 3.0f};
    plant.scale_var_xy = 0.5f;
    plant.scale_var_z = 0.25f;
    plant.wind_bend_scale = 0.4f;
    plant.wind_bend_var = 0.1f;
    CGrassRenderer::DrawTriPlants(&plant, 1, g_tab, nullptr);
    CHECK(g_renderCalls == 1 && g_translateCalls == 1);
    CHECK(g_matrixUpdateCalls == 1);
    srand(1234);
    float r1 = Rand01(), r2 = Rand01();
    float w2 = r1, w3 = r2;
    if (r1 + r2 > 1.0f) {
        w2 = 1.0f - r1;
        w3 = 1.0f - r2;
    }
    CHECK_F(g_lastPos.x, 10.0f * w2);
    CHECK_F(g_lastPos.y, 10.0f * w3);
    CHECK_F(g_lastPos.z, 0.0f);
    float scaleXY = 0.5f * Rand01() + 2.0f;
    float scaleZ = 0.25f * Rand01() + 3.0f;
    float wind = 0.5f * 0.4f;
    wind += 0.1f * Rand01() * wind;
    CHECK_F(g_frame.modelling.right.x, scaleXY);
    CHECK_F(g_frame.modelling.up.y, 2.0f * scaleXY);
    CHECK_F(g_frame.modelling.at.z, 3.0f * scaleZ);
    CHECK_F(g_frame.modelling.at.x, wind);
    CHECK_F(g_frame.modelling.at.y, wind);

    // Buffer: 32 plants auto-flush, explicit flush for the rest.
    Reset();
    CHECK(CGrassRenderer::SetPlantModelsTab(0, g_tab) == 1);
    CHECK(CGrassRenderer::SetPlantModelsTab(1, g_tab) == 1);
    plant = MakePlant(5.0f, 1);
    for (int i = 0; i < 32; i++)
        CGrassRenderer::AddTriPlant(&plant, 0);
    CHECK(g_renderCalls == 32);
    CGrassRenderer::AddTriPlant(&plant, 0);
    CHECK(g_renderCalls == 32);
    CGrassRenderer::FlushTriPlantBuffer();
    CHECK(g_renderCalls == 33);
    CGrassRenderer::FlushTriPlantBuffer(); // empty: no-op
    CHECK(g_renderCalls == 33);

    // Changing the model set flushes the previous buffer first.
    CGrassRenderer::AddTriPlant(&plant, 0);
    CGrassRenderer::AddTriPlant(&plant, 1);
    CHECK(g_renderCalls == 34);
    CGrassRenderer::FlushTriPlantBuffer();
    CHECK(g_renderCalls == 35);

    // Flush restores the caller's RNG sequence.
    CGrassRenderer::AddTriPlant(&plant, 0); // set back to 0
    CGrassRenderer::FlushTriPlantBuffer();
    srand(99);
    int seedValue = rand();
    srand(static_cast<uint32>(seedValue));
    expected = rand();
    srand(99);
    CGrassRenderer::AddTriPlant(&plant, 0);
    CGrassRenderer::FlushTriPlantBuffer();
    CHECK(rand() == expected);

    if (failures == 0)
        std::printf("test_grass_renderer: all checks passed\n");
    return failures ? 1 : 0;
}
