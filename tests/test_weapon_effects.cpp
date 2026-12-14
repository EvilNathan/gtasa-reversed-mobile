// Host tests for CWeaponEffects (reversed, NOT verified on
// device). Externals stubbed here; stubs for symbols already
// reversed in other repo files are weak (attribute in front,
// out-of-line definitions), stubs for not-yet-reversed symbols
// that also have weak inert stubs in tests/collision_stubs.cpp
// are strong so the meaningful stub wins when linked together.
#include "../source/game/Weapons/WeaponEffects.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <string>
#include <utility>
#include <vector>

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)
#define CHECK_F(a, b) CHECK(std::fabs((a) - (b)) < 1e-4f)

template <typename T>
static T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}

// ---- fake state ------------------------------------------------------
alignas(16) static char g_camera[0xDB0];
alignas(16) static char g_players[0x370];
alignas(16) static char g_ped0[0x1000];
alignas(16) static char g_ped1[0x1000];
alignas(16) static char g_entity[0x100];
alignas(16) static char g_info[0x40];
alignas(16) static char g_tex[3][0x68];

static std::vector<std::pair<int, std::uintptr_t>> g_states;
static std::vector<std::string> g_calls;
static int g_sprites = 0;
static int g_triangles = 0;
static float g_lastSprite[7];
static int g_lastSpriteColour[5];
static float g_lastTriangle[7];
static int g_lastTriangleColour[5];
static bool g_calcOk = true;
static float g_screen[3] = {100.0f, 100.0f, 10.0f};
static float g_calcW = 10.0f, g_calcH = 10.0f;
static bool g_coop = false;
static float g_radius = 0.0f;
static void* g_foundEntity = nullptr;
static int g_crossHairRenders = 0;

// ---- strong stubs: not yet reversed (weak inert copies exist
// in tests/collision_stubs.cpp) --------------------------------------
extern "C" char stub_TheCamera[] asm("TheCamera");
alignas(16) char stub_TheCamera[0xDB0] = {};
extern "C" char stub_Players[] asm("_ZN6CWorld7PlayersE");
alignas(16) char stub_Players[0x370] = {};
struct RsGlobalView {
    uint8 pad[0x8];
    int32 maximumWidth;
    int32 maximumHeight;
};
extern "C" RsGlobalView stub_RsGlobal asm("RsGlobal");
RsGlobalView stub_RsGlobal = {};

void* stub_RwTextureRead(const char* name, const char* mask)
    asm("_Z13RwTextureReadPKcS0_");
void* stub_RwTextureRead(const char* name, const char* mask) {
    g_calls.push_back(std::string("read:") + name + "/" + mask);
    if (!std::strcmp(name, "target256"))
        return g_tex[0];
    if (!std::strcmp(name, "lockon"))
        return g_tex[1];
    return g_tex[2];
}
void stub_RwTextureDestroy(void* tex) asm("_Z16RwTextureDestroyP9RwTexture");
void stub_RwTextureDestroy(void* tex) {
    g_calls.push_back("destroy:" +
                      std::to_string(((char*)tex - (char*)g_tex) / 0x68));
}
int32 stub_RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 stub_RwRenderStateSet(int32 state, void* value) {
    g_states.push_back({state, reinterpret_cast<std::uintptr_t>(value)});
    return 0;
}
void* stub_GetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
void* stub_GetWeaponInfo(int32, int8) { return g_info; }
void stub_PlayerCrossHairRender(void*, int32 index)
    asm("_ZN16CPlayerCrossHair6RenderEi");
void stub_PlayerCrossHairRender(void*, int32) { g_crossHairRenders++; }

// ---- weak stubs: already reversed elsewhere ---------------------------
__attribute__((weak)) uint32 stub_timer
    asm("_ZN6CTimer22m_snTimeInMillisecondsE") = 0;

__attribute__((weak)) void stub_PushCurrentTxd()
    asm("_ZN9CTxdStore14PushCurrentTxdEv");
__attribute__((weak)) void stub_PushCurrentTxd() {
    g_calls.push_back("push");
}
__attribute__((weak)) void stub_PopCurrentTxd()
    asm("_ZN9CTxdStore13PopCurrentTxdEv");
__attribute__((weak)) void stub_PopCurrentTxd() { g_calls.push_back("pop"); }
__attribute__((weak)) int32 stub_FindTxdSlot(const char* name)
    asm("_ZN9CTxdStore11FindTxdSlotEPKc");
__attribute__((weak)) int32 stub_FindTxdSlot(const char* name) {
    g_calls.push_back(std::string("find:") + name);
    return 7;
}
__attribute__((weak)) void stub_SetCurrentTxd(int32 slot, const char* db)
    asm("_ZN9CTxdStore13SetCurrentTxdEiPKc");
__attribute__((weak)) void stub_SetCurrentTxd(int32 slot, const char* db) {
    g_calls.push_back("set:" + std::to_string(slot) + ":" +
                      (db ? db : "null"));
}
__attribute__((weak)) bool stub_CalcScreenCoors(const float*, float* screen,
                                                float* w, float* h, bool,
                                                bool)
    asm("_ZN7CSprite15CalcScreenCoorsERK5RwV3dPS0_PfS4_bb");
__attribute__((weak)) bool stub_CalcScreenCoors(const float*, float* screen,
                                                float* w, float* h, bool,
                                                bool) {
    screen[0] = g_screen[0];
    screen[1] = g_screen[1];
    screen[2] = g_screen[2];
    *w = g_calcW;
    *h = g_calcH;
    return g_calcOk;
}
__attribute__((weak)) void stub_RotateAspect(float x, float y, float z,
                                             float sx, float sy, uint8 r,
                                             uint8 g, uint8 b, int16 inten,
                                             float rhw, float angle,
                                             uint8 alpha)
    asm("_ZN7CSprite32RenderOneXLUSprite_Rotate_AspectEfffffhhhsffh");
__attribute__((weak)) void stub_RotateAspect(float x, float y, float z,
                                             float sx, float sy, uint8 r,
                                             uint8 g, uint8 b, int16 inten,
                                             float rhw, float angle,
                                             uint8 alpha) {
    g_sprites++;
    g_lastSprite[0] = x; g_lastSprite[1] = y; g_lastSprite[2] = z;
    g_lastSprite[3] = sx; g_lastSprite[4] = sy; g_lastSprite[5] = rhw;
    g_lastSprite[6] = angle;
    g_lastSpriteColour[0] = r; g_lastSpriteColour[1] = g;
    g_lastSpriteColour[2] = b; g_lastSpriteColour[3] = inten;
    g_lastSpriteColour[4] = alpha;
}
__attribute__((weak)) void stub_Triangle(float x1, float y1, float x2,
                                         float y2, float x3, float y3,
                                         float z, uint8 r, uint8 g, uint8 b,
                                         int16 inten, float rhw, uint8 alpha)
    asm("_ZN7CSprite27RenderOneXLUSprite_TriangleEfffffffhhhsfh");
__attribute__((weak)) void stub_Triangle(float x1, float y1, float x2,
                                         float y2, float x3, float y3,
                                         float z, uint8 r, uint8 g, uint8 b,
                                         int16 inten, float rhw, uint8 alpha) {
    g_triangles++;
    g_lastTriangle[0] = x1; g_lastTriangle[1] = y1; g_lastTriangle[2] = x2;
    g_lastTriangle[3] = y2; g_lastTriangle[4] = x3; g_lastTriangle[5] = y3;
    g_lastTriangle[6] = z;
    g_lastTriangleColour[0] = r; g_lastTriangleColour[1] = g;
    g_lastTriangleColour[2] = b; g_lastTriangleColour[3] = inten;
    g_lastTriangleColour[4] = alpha;
    (void)rhw;
}
__attribute__((weak)) bool stub_IsCoop()
    asm("_ZN10CGameLogic17IsCoopGameGoingOnEv");
__attribute__((weak)) bool stub_IsCoop() { return g_coop; }
__attribute__((weak)) float stub_GetWeaponRadiusOnScreen(void*)
    asm("_ZN10CPlayerPed23GetWeaponRadiusOnScreenEv");
__attribute__((weak)) float stub_GetWeaponRadiusOnScreen(void*) {
    return g_radius;
}
__attribute__((weak)) int8 stub_GetWeaponSkill(void*)
    asm("_ZN4CPed14GetWeaponSkillEv");
__attribute__((weak)) int8 stub_GetWeaponSkill(void*) { return 1; }
__attribute__((weak)) void* stub_FindNearest(float, float, float, CVector,
                                             float*, float*)
    asm("_ZN7CWeapon38FindNearestTargetEntityWithScreenCoorsEfff7CVectorPfS1_");
__attribute__((weak)) void* stub_FindNearest(float, float, float, CVector,
                                             float*, float*) {
    return g_foundEntity;
}

// ---- helpers ----------------------------------------------------------
static void ResetWorld() {
    std::memset(g_camera, 0, sizeof(g_camera));
    std::memset(g_players, 0, sizeof(g_players));
    std::memset(g_ped0, 0, sizeof(g_ped0));
    std::memset(g_ped1, 0, sizeof(g_ped1));
    std::memset(g_entity, 0, sizeof(g_entity));
    std::memset(g_info, 0, sizeof(g_info));
    std::memcpy(stub_TheCamera, g_camera, sizeof(g_camera));
    std::memcpy(stub_Players, g_players, sizeof(g_players));
    stub_RsGlobal.maximumWidth = 800;
    stub_RsGlobal.maximumHeight = 600;
    g_states.clear();
    g_calls.clear();
    g_sprites = 0;
    g_triangles = 0;
    g_calcOk = true;
    g_screen[0] = 100.0f; g_screen[1] = 100.0f; g_screen[2] = 10.0f;
    g_calcW = 10.0f; g_calcH = 10.0f;
    g_coop = false;
    g_radius = 0.0f;
    g_foundEntity = nullptr;
    g_crossHairRenders = 0;
    stub_timer = 10000;
    for (int i = 0; i < 3; i++)
        At<void*>(g_tex[i], 0) =
            reinterpret_cast<void*>(std::uintptr_t(0x1000 + i));
}
static void SetPed(int i, void* ped) {
    At<void*>(stub_Players, i * 0x1D8) = ped;
}

int main() {
    // Init / Shutdown.
    ResetWorld();
    gCrossHair[0].m_fRadius = 42.0f;
    gCrossHair[1].m_fRadius = 43.0f;
    CWeaponEffects::Init();
    for (int i = 0; i < 2; i++) {
        CHECK(!gCrossHair[i].m_bRender);
        CHECK(gCrossHair[i].clearTargetTimer == 0);
        CHECK(gCrossHair[i].m_red == 255 && gCrossHair[i].m_green == 0 &&
              gCrossHair[i].m_blue == 0 && gCrossHair[i].m_alpha == 127);
        CHECK_F(gCrossHair[i].m_fScale, 1.0f);
        CHECK_F(gCrossHair[i].m_fRotate, 0.0f);
        CHECK_F(gCrossHair[i].m_bLockedOn, 0.0f);
        CHECK(gCrossHair[i].m_type == 0);
    }
    // Quirk: m_fRadius not written by Init.
    CHECK_F(gCrossHair[0].m_fRadius, 42.0f);
    CHECK_F(gCrossHair[1].m_fRadius, 43.0f);
    CHECK(g_calls.size() == 7);
    CHECK(g_calls[0] == "push" && g_calls[1] == "find:particle" &&
          g_calls[2] == "set:7:null" &&
          g_calls[3] == "read:target256/target256m" &&
          g_calls[4] == "read:lockon/lockonA" &&
          g_calls[5] == "read:lockonFire/lockonFireA" &&
          g_calls[6] == "pop");
    CHECK(gpCrossHairTex == (RwTexture*)g_tex[0]);
    CHECK(gpCrossHairTexFlight[0] == (RwTexture*)g_tex[1]);
    CHECK(gpCrossHairTexFlight[1] == (RwTexture*)g_tex[2]);
    g_calls.clear();
    CWeaponEffects::Shutdown();
    CHECK(g_calls.size() == 3 && g_calls[0] == "destroy:2" &&
          g_calls[1] == "destroy:1" && g_calls[2] == "destroy:0");
    CHECK(!gpCrossHairTex && !gpCrossHairTexFlight[0] &&
          !gpCrossHairTexFlight[1]);

    // MarkTarget / IsLockedOn / Clear*.
    ResetWorld();
    CWeaponEffects::Init();
    CWeaponEffects::MarkTarget(1, CVector(1, 2, 3), 10, 20, 30, 40, 2.5f, 1);
    CHECK(gCrossHair[1].m_bRender && gCrossHair[1].m_type == 1);
    CHECK(gCrossHair[1].clearTargetTimer == 0xFFFFFFFFu);
    CHECK_F(gCrossHair[1].m_vecTargetPos.y, 2.0f);
    CHECK_F(gCrossHair[1].m_fScale, 2.5f);
    gCrossHair[1].m_bLockedOn = 1.9f;
    CHECK(CWeaponEffects::IsLockedOn(1) == 1);
    gCrossHair[1].m_bLockedOn = 0.5f;
    CHECK(CWeaponEffects::IsLockedOn(1) == 0);
    CWeaponEffects::ClearCrossHair(1);
    CHECK(gCrossHair[1].clearTargetTimer == 10400);
    CWeaponEffects::ClearCrossHairImmediately(1);
    CHECK(gCrossHair[1].clearTargetTimer == 9900);
    CHECK(!gCrossHair[1].m_bRender);
    gCrossHair[0].m_bRender = true;
    gCrossHair[1].m_bRender = true;
    CWeaponEffects::ClearCrossHairs();
    CHECK(!gCrossHair[0].m_bRender && !gCrossHair[1].m_bRender);
    CWeaponEffects::ClearAllCrosshairs();
    CHECK(gCrossHair[0].clearTargetTimer == 9900 &&
          gCrossHair[1].clearTargetTimer == 9900);

    // Render: widescreen skips everything.
    ResetWorld();
    CWeaponEffects::Init();
    stub_TheCamera[0x43] = 1;
    CWeaponEffects::Render();
    CHECK(g_sprites == 0 && g_triangles == 0 && g_crossHairRenders == 0);

    // Render: no ped clears m_bRender; player crosshairs still run.
    ResetWorld();
    CWeaponEffects::Init();
    CWeaponEffects::MarkTarget(0, CVector(0, 0, 0), 255, 0, 0, 127, 1, 0);
    CWeaponEffects::Render();
    CHECK(!gCrossHair[0].m_bRender);
    CHECK(g_crossHairRenders == 2);

    // Render: expired clear timer.
    ResetWorld();
    CWeaponEffects::Init();
    SetPed(0, g_ped0);
    CWeaponEffects::MarkTarget(0, CVector(0, 0, 0), 255, 0, 0, 127, 1, 0);
    gCrossHair[0].clearTargetTimer = 9999; // < timer
    CWeaponEffects::Render();
    CHECK(!gCrossHair[0].m_bRender && gCrossHair[0].clearTargetTimer == 0);
    CHECK(g_triangles == 0);

    // Render type 1: six sprites, radius decay, lock-on flag.
    ResetWorld();
    CWeaponEffects::Init();
    SetPed(0, g_ped0);
    CWeaponEffects::MarkTarget(0, CVector(0, 0, 0), 10, 20, 30, 40, 1, 1);
    gCrossHair[0].m_fRadius = 100.0f;
    stub_timer = 512; // angle = 512 * 0.0061359233 = pi
    CWeaponEffects::Render();
    CHECK(g_sprites == 6);
    // w=h=10 rescaled by 20/10=2 -> 20; last sprite sizeX =
    // min(20,28)*0.8 = 16, sizeY = min(20,20)*0.8 = 16.
    CHECK_F(g_lastSprite[3], 16.0f);
    CHECK_F(g_lastSprite[4], 16.0f);
    CHECK(g_lastSpriteColour[0] == 10 && g_lastSpriteColour[4] == 40);
    CHECK_F(gCrossHair[0].m_fRadius, 100.0f - 3.1415927f * 20.0f);
    CHECK_F(gCrossHair[0].m_bLockedOn, 0.0f);
    gCrossHair[0].m_fRadius = 1.0f;
    CWeaponEffects::Render();
    CHECK_F(gCrossHair[0].m_fRadius, 0.0f);
    CHECK_F(gCrossHair[0].m_bLockedOn, 1.0f);
    CHECK(CWeaponEffects::IsLockedOn(0) == 1);

    // Render type 0 on-screen: 3 black + 3 coloured triangles,
    // rotate advances 0.05 while clearTargetTimer == -1.
    ResetWorld();
    CWeaponEffects::Init();
    SetPed(0, g_ped0);
    CWeaponEffects::MarkTarget(0, CVector(0, 0, 0), 10, 20, 30, 40, 1, 0);
    CWeaponEffects::Render();
    CHECK(g_triangles == 6);
    CHECK(g_lastTriangleColour[0] == 10 && g_lastTriangleColour[4] == 40);
    CHECK_F(gCrossHair[0].m_fRotate, 0.05f);
    CHECK_F(gCrossHair[0].m_fScale, 1.0f);

    // Render type 0 off-screen: nothing without co-op, two
    // direction triangles with co-op.
    ResetWorld();
    CWeaponEffects::Init();
    SetPed(0, g_ped0);
    At<CVector>(g_ped0, 0x08) = CVector(0, 0, 0);
    CWeaponEffects::MarkTarget(0, CVector(10, 0, 0), 10, 20, 30, 40, 1, 0);
    g_screen[0] = -50.0f;
    CWeaponEffects::Render();
    CHECK(g_triangles == 0);
    g_coop = true;
    // Camera right = +x, at = +y, pos = origin.
    At<CVector>(stub_TheCamera, 0x970) = CVector(1, 0, 0);
    At<CVector>(stub_TheCamera, 0x990) = CVector(0, 1, 0);
    At<CVector>(stub_TheCamera, 0x9A0) = CVector(0, 0, 0);
    CWeaponEffects::Render();
    CHECK(g_triangles == 2);
    CHECK(g_lastTriangleColour[0] == 10 && g_lastTriangleColour[4] == 255);

    // Mode 49: flight crosshair + found entity sprite.
    ResetWorld();
    CWeaponEffects::Init();
    SetPed(0, g_ped0);
    SetPed(1, g_ped1);
    stub_TheCamera[0x5F] = 0; // ActiveCam
    At<int16>(stub_TheCamera, 0x178 + 0x0E) = 49;
    At<float>(stub_TheCamera, 0x178 + 0xE0) = 0.0f; // X_Targetting
    At<float>(stub_TheCamera, 0x178 + 0xE4) = 0.0f; // Y_Targetting
    // chosen = Players[1].pPed (ped0 has no +0x708 object).
    At<int8>(g_ped1, 0x8DC) = 0;
    At<int32>(g_ped1, 0x730 + 0x0C) = 5; // ammoTotal
    At<float>(g_info, 0x08) = 30.0f;
    g_foundEntity = g_entity;
    CWeaponEffects::Render();
    CHECK(g_sprites == 2); // centre sprite + entity sprite
    CHECK_F(g_lastSprite[0], 100.0f);
    // dt = 0 -> alpha = 70 for both red and intensity.
    CHECK(g_lastSpriteColour[0] == 70 && g_lastSpriteColour[3] == 70);
    CHECK(g_lastSpriteColour[4] == 255);
    // Second frame 1000ms later: alpha saturates at 255.
    stub_timer += 1000;
    CWeaponEffects::Render();
    CHECK(g_lastSpriteColour[0] == 255 && g_lastSpriteColour[3] == 255);

    if (failures == 0)
        std::printf("test_weapon_effects: all checks passed\n");
    return failures ? 1 : 0;
}
