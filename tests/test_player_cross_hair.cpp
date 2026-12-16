// Host tests for CPlayerCrossHair (reversed, not
// device-verified). Reversed externals get weak out-of-line
// stubs (real objects win when linked); not-yet-reversed
// bases get strong inert storage / recording stubs. No
// libc/libm/std::/new/delete/vtable/typeinfo stubs.

#undef NDEBUG
#include <cassert>

#include "../source/game/Core/Camera.h"
#include "../source/game/Core/Pad.h"
#include "../source/game/Core/Timer.h"
#include "../source/game/HUD/PlayerCrossHair.h"
#include "../source/game/Weapons/Weapon.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,      \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

static bool Near(float a, float b) {
    return std::fabs(a - b) < 1e-4f;
}

// --- Recording state ---
static int16 g_steerLR, g_steerUD, g_carGun;
static int g_padCalls;
static bool g_carGunArgs[2];
static int g_shakeCalls;
static float g_shakeAmount;
static void* g_shakeCamera;
static int g_fovCalls;
static float g_fov = 90.0f;
static int g_weaponCtorCalls;
static int32 g_weaponType, g_weaponAmmo;
static int g_fireCalls;
static void* g_fireOwner;
static CVector g_fireOrigin, g_fireMuzzle, g_fireTarget;
static bool g_fireOriginSame, g_fireTargetNull, g_fireAltNull;
static bool g_fireBool7, g_fireBool8;
static bool g_doomDuringFire;
static void (*g_fireHook)();

struct StateCall {
    int32 state;
    void* value;
};
static StateCall g_states[32];
static int g_stateCalls;
struct SpriteCall {
    float x, y, z, sizeX, sizeY, rhw, angle;
    uint8 r, g, b, alpha;
    int16 intensity;
};
static SpriteCall g_sprites[128];
static int g_spriteCalls;

// --- Weak stubs for reversed externals ---
__attribute__((weak)) float CTimer::ms_fTimeStep;
__attribute__((weak)) uint32 CTimer::m_snTimeInMilliseconds;

__attribute__((weak)) int16 CPad::GetSteeringLeftRight() {
    g_padCalls++;
    return g_steerLR;
}
__attribute__((weak)) int16 CPad::GetSteeringUpDown() {
    g_padCalls++;
    return g_steerUD;
}
__attribute__((weak)) int16 CPad::GetCarGunFired(bool a, bool b) {
    g_padCalls++;
    g_carGunArgs[0] = a;
    g_carGunArgs[1] = b;
    return g_carGun;
}
__attribute__((weak)) float CCamera::FindCamFOV() {
    g_fovCalls++;
    return g_fov;
}
__attribute__((weak)) CWeapon::CWeapon(eWeaponType type,
                                       int32 ammo) {
    g_weaponCtorCalls++;
    g_weaponType = type;
    g_weaponAmmo = ammo;
    m_eWeaponType = type;
    m_nAmmoTotal = ammo;
}
__attribute__((weak)) bool CWeapon::FireInstantHit(
    CEntity* owner, CVector* origin, CVector* muzzle,
    CEntity* target, CVector* targetPos, CVector* altPos,
    bool arg7, bool arg8) {
    g_fireCalls++;
    g_fireOwner = owner;
    g_fireOrigin = *origin;
    g_fireMuzzle = *muzzle;
    g_fireOriginSame = origin == muzzle;
    g_fireTargetNull = target == nullptr;
    g_fireTarget = *targetPos;
    g_fireAltNull = altPos == nullptr;
    g_fireBool7 = arg7;
    g_fireBool8 = arg8;
    uint64 flags = *reinterpret_cast<uint64*>(
        static_cast<uint8*>(g_fireOwner) + 0x584);
    g_doomDuringFire = (flags & (1ULL << 57)) != 0;
    if (g_fireHook != nullptr)
        g_fireHook();
    return true;
}
void stub_RenderSprite(float x, float y, float z,
                              float sizeX, float sizeY, uint8 r,
                              uint8 g, uint8 b, int16 intensity,
                              float rhw, float angle, uint8 alpha)
    asm("_ZN7CSprite32RenderOneXLUSprite_Rotate_Aspect"
        "Efffffhhhsffh");
__attribute__((weak)) void stub_RenderSprite(
    float x, float y, float z, float sizeX, float sizeY,
    uint8 r, uint8 g, uint8 b, int16 intensity, float rhw,
    float angle, uint8 alpha) {
    g_sprites[g_spriteCalls++] = {x, y, z, sizeX, sizeY, rhw,
                                  angle, r, g, b, alpha,
                                  intensity};
}

// TheCamera: weak raw storage, never constructed (no vptr).
alignas(16) __attribute__((weak)) uint8
    g_theCameraStorage[sizeof(CCamera)] asm("TheCamera");

// --- Strong inert bases not yet reversed ---
uint8 g_players[2 * 0x1D8] asm("_ZN6CWorld7PlayersE");
uint8 g_mobileSettings[37 * 0x28]
    asm("_ZN14MobileSettings8settingsE");
float g_aspectRatio asm("_ZN5CDraw15ms_fAspectRatioE");
void* g_gpCoronaTexture[10] asm("gpCoronaTexture");
struct RsGlobalLayout {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
RsGlobalLayout g_rsGlobal asm("RsGlobal");

void stub_CamShakeNoPos(CCamera* camera, float amount)
    asm("_Z13CamShakeNoPosP7CCameraf");
void stub_CamShakeNoPos(CCamera* camera, float amount) {
    g_shakeCalls++;
    g_shakeCamera = camera;
    g_shakeAmount = amount;
}
int32 stub_RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv");
int32 stub_RwRenderStateSet(int32 state, void* value) {
    g_states[g_stateCalls++] = {state, value};
    return 0;
}

// --- Fixtures ---
static CCamera* Camera() {
    return reinterpret_cast<CCamera*>(g_theCameraStorage);
}
static void SetPlayerPed(int32 index, void* ped) {
    *reinterpret_cast<void**>(g_players + index * 0x1D8) = ped;
}
static void SetInvertLook(int32 value) {
    *reinterpret_cast<int32*>(g_mobileSettings + 0x268) = value;
}
static uint64& PedFlags(void* ped) {
    return *reinterpret_cast<uint64*>(static_cast<uint8*>(ped) +
                                      0x584);
}
static CPad* Pad() {
    alignas(16) static uint8 storage[sizeof(CPad)];
    return reinterpret_cast<CPad*>(storage);
}
static void ResetCalls() {
    g_padCalls = g_shakeCalls = g_fovCalls = 0;
    g_weaponCtorCalls = g_fireCalls = 0;
    g_stateCalls = g_spriteCalls = 0;
    g_fireHook = nullptr;
}

alignas(16) static uint8 g_ped[0x600];
alignas(16) static uint8 g_ped2[0x600];

int main() {
    std::memset(g_theCameraStorage, 0, sizeof(g_theCameraStorage));
    std::memset(g_ped, 0, sizeof(g_ped));
    std::memset(g_ped2, 0, sizeof(g_ped2));
    CPlayerCrossHair hair{false, 0.25f, -0.25f};

    // Inactive: Update and Render touch nothing.
    ResetCalls();
    g_steerLR = g_steerUD = 1000;
    g_carGun = 1;
    hair.Update(0, Pad());
    hair.Render(0);
    CHECK(g_padCalls == 0 && g_stateCalls == 0 &&
          g_spriteCalls == 0);
    CHECK(hair.TargetX == 0.25f && hair.TargetY == -0.25f);

    // Steering: timeStep 2, steer 300 -> +0.2 per axis.
    hair.bActivated = true;
    hair.TargetX = hair.TargetY = 0.0f;
    CTimer::ms_fTimeStep = 2.0f;
    g_steerLR = g_steerUD = 300;
    g_carGun = 0;
    SetInvertLook(0);
    ResetCalls();
    hair.Update(0, Pad());
    CHECK(Near(hair.TargetX, 0.2f));
    CHECK(Near(hair.TargetY, 0.2f));
    CHECK(g_padCalls == 3);
    CHECK(!g_carGunArgs[0] && !g_carGunArgs[1]);
    CHECK(g_shakeCalls == 0 && g_fireCalls == 0);

    // InvertLook flips Y only.
    SetInvertLook(1);
    hair.Update(0, Pad());
    CHECK(Near(hair.TargetX, 0.4f));
    CHECK(Near(hair.TargetY, 0.0f));
    SetInvertLook(0);

    // Clamp to +/-0.9, NaN to -0.9 (quirk).
    g_steerLR = 30000;
    g_steerUD = -30000;
    hair.Update(0, Pad());
    CHECK(hair.TargetX == 0.9f);
    CHECK(hair.TargetY == -0.9f);
    g_steerLR = g_steerUD = 0;
    hair.TargetX = hair.TargetY =
        std::numeric_limits<float>::quiet_NaN();
    hair.Update(0, Pad());
    CHECK(hair.TargetX == -0.9f);
    CHECK(hair.TargetY == -0.9f);

    // Fire: identity-ish camera basis, translate (10,20,30),
    // no m_pMat so vecFirePos is m_transform.m_translate.
    CCamera* cam = Camera();
    cam->m_transform.m_translate = {1.0f, 2.0f, 3.0f};
    cam->m_pMat = nullptr;
    CMatrix& mat = cam->m_cameraMatrix;
    mat.xx = 1.0f; mat.yx = 0.0f; mat.zx = 0.0f;
    mat.xy = 0.0f; mat.yy = 1.0f; mat.zy = 0.0f;
    mat.xz = 0.0f; mat.yz = 0.0f; mat.zz = 1.0f;
    mat.tx = 10.0f; mat.ty = 20.0f; mat.tz = 30.0f;
    g_aspectRatio = 2.0f;
    g_fov = 90.0f;
    hair.TargetX = 0.5f;
    hair.TargetY = -0.25f;
    g_carGun = -1; // (uint16)-1 != 0, fires
    SetPlayerPed(1, g_ped);
    PedFlags(g_ped) = (1ULL << 57) | 0x1234ULL;
    ResetCalls();
    hair.Update(1, Pad());
    CHECK(g_shakeCalls == 1);
    CHECK(g_shakeCamera == cam);
    CHECK(g_shakeAmount == 0.2f);
    CHECK(g_fovCalls == 2); // once per axis, no reuse
    CHECK(g_weaponCtorCalls == 1);
    CHECK(g_weaponType == WEAPONTYPE_M4);
    CHECK(g_weaponAmmo == 5000);
    CHECK(g_fireCalls == 1);
    CHECK(g_fireOwner == g_ped);
    CHECK(g_fireOriginSame);
    CHECK(g_fireOrigin.x == 1.0f && g_fireOrigin.y == 2.0f &&
          g_fireOrigin.z == 3.0f);
    CHECK(g_fireTargetNull && g_fireAltNull);
    CHECK(g_fireBool7 && g_fireBool8);
    float tanHalf = std::tan(90.0f * 0.0174532924f * 0.5f);
    // dir = up - TargetX*tan*right = (-0.5t, 1, 0);
    // TargetCoors = t + (dir - fwd*(TargetY*t/aspect))*200.
    CHECK(Near(g_fireTarget.x, 10.0f - 0.5f * tanHalf * 200.0f));
    CHECK(Near(g_fireTarget.y, 220.0f));
    CHECK(Near(g_fireTarget.z,
               30.0f - (-0.25f * tanHalf / 2.0f) * 200.0f));
    // bDoomAim cleared during, restored after, rest intact.
    CHECK(!g_doomDuringFire);
    CHECK(PedFlags(g_ped) == ((1ULL << 57) | 0x1234ULL));

    // Fire with m_pMat: vecFirePos from its translation.
    // bTemp false; hook swaps Players[1].pPed and sets the
    // new ped's bDoomAim + another bit: restore (false)
    // lands on the new ped, other bit survives (quirk).
    alignas(16) static uint8 matStorage[sizeof(CMatrix)];
    std::memset(matStorage, 0, sizeof(matStorage));
    CMatrix* pMat = reinterpret_cast<CMatrix*>(matStorage);
    pMat->tx = 7.0f; pMat->ty = 8.0f; pMat->tz = 9.0f;
    cam->m_pMat = pMat;
    PedFlags(g_ped) = 0x55ULL;
    PedFlags(g_ped2) = 0;
    ResetCalls();
    g_fireHook = []() {
        SetPlayerPed(1, g_ped2);
        PedFlags(g_ped2) = (1ULL << 57) | 0x800ULL;
    };
    hair.Update(1, Pad());
    CHECK(g_fireOrigin.x == 7.0f && g_fireOrigin.y == 8.0f &&
          g_fireOrigin.z == 9.0f);
    CHECK(PedFlags(g_ped) == 0x55ULL);
    CHECK(PedFlags(g_ped2) == 0x800ULL);
    cam->m_pMat = nullptr;

    // Render player 0: states, 60 sprites, colours, trail.
    static void* fakeRaster;
    static void* fakeTexture[1] = {&fakeRaster};
    g_gpCoronaTexture[8] = fakeTexture;
    g_rsGlobal.maximumWidth = 800;
    g_rsGlobal.maximumHeight = 600;
    CTimer::m_snTimeInMilliseconds = 0; // Scale = 1
    hair.TargetX = 0.5f;
    hair.TargetY = -0.5f;
    ResetCalls();
    hair.Render(0);
    CHECK(g_stateCalls == 8);
    CHECK(g_states[0].state == 8 && g_states[0].value == nullptr);
    CHECK(g_states[1].state == 6 && g_states[1].value == nullptr);
    CHECK(g_states[2].state == 12 &&
          g_states[2].value == reinterpret_cast<void*>(1));
    CHECK(g_states[3].state == 10 &&
          g_states[3].value == reinterpret_cast<void*>(5));
    CHECK(g_states[4].state == 11 &&
          g_states[4].value == reinterpret_cast<void*>(8));
    CHECK(g_states[5].state == 1 &&
          g_states[5].value == &fakeRaster);
    CHECK(g_states[6].state == 8 &&
          g_states[6].value == reinterpret_cast<void*>(1));
    CHECK(g_states[7].state == 6 &&
          g_states[7].value == reinterpret_cast<void*>(1));
    CHECK(g_spriteCalls == 60);
    // Centre (600,150), radius 20, corner (+a,+a).
    const SpriteCall& s0 = g_sprites[0];
    CHECK(Near(s0.x, 600.0f + 20.0f * 0.707106769f));
    CHECK(Near(s0.y, 150.0f + 20.0f * 0.707106769f));
    CHECK(s0.z == 10.0f && s0.sizeX == 15.0f &&
          s0.sizeY == 15.0f);
    CHECK(s0.r == 0 && s0.g == 255 && s0.b == 50);
    CHECK(s0.intensity == 255 && s0.alpha == 255);
    CHECK(s0.rhw == 0.01f && s0.angle == 0.0f);
    // Corner 3 (-b,-c) keeps the ulp-different constants.
    CHECK(Near(g_sprites[2].x, 600.0f - 20.0f * 0.707106888f));
    CHECK(Near(g_sprites[2].y, 150.0f - 20.0f * 0.70710665f));
    // Radius steps 20/30/40 within one history point.
    CHECK(Near(g_sprites[4].x, 600.0f + 30.0f * 0.707106769f));
    CHECK(Near(g_sprites[8].x, 600.0f + 40.0f * 0.707106769f));

    // Second render at centre: history[1] is the old point,
    // colours halved once there, Scale still from [0] time.
    hair.TargetX = hair.TargetY = 0.0f;
    ResetCalls();
    hair.Render(0);
    CHECK(g_spriteCalls == 60);
    CHECK(Near(g_sprites[0].x, 400.0f + 20.0f * 0.707106769f));
    CHECK(Near(g_sprites[0].y, 300.0f + 20.0f * 0.707106769f));
    const SpriteCall& trail = g_sprites[12]; // C=1, Bla=0
    CHECK(Near(trail.x, 600.0f + 20.0f * 0.707106769f));
    CHECK(Near(trail.y, 150.0f + 20.0f * 0.707106769f));
    CHECK(trail.r == 0 && trail.g == 127 && trail.b == 25);
    // C=4: halved four times.
    CHECK(g_sprites[48].g == 15 && g_sprites[48].b == 3);

    // Pulse: time 256 -> sin(~pi/2) ~ 1, Scale ~ 1.2.
    CTimer::m_snTimeInMilliseconds = 256;
    ResetCalls();
    hair.Render(0);
    float scale = 1.0f + std::sin(256.0f * 0.00613592332f) * 0.2f;
    CHECK(Near(g_sprites[0].x,
               400.0f + scale * 20.0f * 0.707106769f));

    // Player 1 colours: R=50, G=0, B=255, halving likewise.
    CTimer::m_snTimeInMilliseconds = 0;
    ResetCalls();
    hair.Render(1);
    CHECK(g_sprites[0].r == 50 && g_sprites[0].g == 0 &&
          g_sprites[0].b == 255);
    CHECK(g_sprites[12].r == 25 && g_sprites[12].b == 127);

    if (failures == 0)
        std::printf("test_player_cross_hair: all checks passed\n");
    return failures != 0;
}
