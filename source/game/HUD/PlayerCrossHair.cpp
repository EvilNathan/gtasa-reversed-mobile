// CPlayerCrossHair — see PlayerCrossHair.h. Reimplemented
// from the arm64 disassembly of the locked target build;
// addresses in comments are that build's. Status: reversed,
// NOT yet verified on device.

#include "PlayerCrossHair.h"

#include "../Core/Camera.h" // CCamera, TheCamera, CMatrix fields
#include "../Core/Pad.h"    // CPad steering / car-gun queries
#include "../Core/Timer.h"  // CTimer::ms_fTimeStep / m_snTime...
#include "../Weapons/Weapon.h" // CWeapon, WEAPONTYPE_M4

#include <cmath>

namespace player_cross_hair_ext {

// Externals reached by asm label: their canonical headers
// (MobileSettings.h / Sprite.h / Coronas.h) redefine
// CVector2D / CRect / RwV3d against the headers above
// (TERAMATI by compiling), and CDraw / CWorld / RsGlobal have
// no canonical header yet. Dedupe on integration.
extern float ext_ms_fAspectRatio
    asm("_ZN5CDraw15ms_fAspectRatioE"); // 0xCC7F00
// CWorld::Players[2], stride 0x1D8 (CPlayerInfo), pPed at +0.
extern uint8 ext_Players[] asm("_ZN6CWorld7PlayersE"); // 0xBDC738
// MobileSettings::settings[37], stride 0x28, value at +0x10;
// MS_InvertLook = 15, so its value is at +0x268.
extern uint8 ext_mobileSettings[]
    asm("_ZN14MobileSettings8settingsE"); // 0x8BEB38
void ext_CamShakeNoPos(CCamera* camera, float amount)
    asm("_Z13CamShakeNoPosP7CCameraf"); // 0x4B4818
int32 ext_RwRenderStateSet(int32 state, void* value)
    asm("_Z16RwRenderStateSet13RwRenderStatePv"); // 0x27D668
void ext_RenderOneXLUSprite_Rotate_Aspect(
    float x, float y, float z, float sizeX, float sizeY,
    uint8 r, uint8 g, uint8 b, int16 intensity, float rhw,
    float angle, uint8 alpha)
    asm("_ZN7CSprite32RenderOneXLUSprite_Rotate_Aspect"
        "Efffffhhhsffh"); // 0x6EADC8
// RwTexture* gpCoronaTexture[10]; slot 8's raster is the
// first field of the texture (TERAMATI: [slot8] loaded).
extern void* ext_gpCoronaTexture[10] asm("gpCoronaTexture");
// RsGlobal (0xC9B320): int32 maximumWidth/Height at +8/+0xC.
struct RsGlobalLayout {
    uint8 pad00[8];
    int32 maximumWidth;
    int32 maximumHeight;
};
extern RsGlobalLayout ext_RsGlobal asm("RsGlobal");

} // namespace player_cross_hair_ext

namespace {

// Render trail history (player.cpp:2254-2256, DWARF
// float[2][5] / float[2][5] / UInt32[2][5] at
// 0xBC3B24/0xBC3B4C/0xBC3B74, contiguous in .bss).
float OldTargetX[2][5];
float OldTargetY[2][5];
// Quirk (TERAMATI): the shift reads OldTime[2][C], one row
// past the declared [2][5] — in the original that reads the
// 4 padding bytes and the CPools pointers after it. The
// third row here only backs that read safely; its values
// (zero) differ from the original's adjacent .bss, and the
// shifted values are never read back (Scale uses [idx][0]),
// so the difference is unobservable through Render. Whether
// the source really wrote [2] is BELUM TERBUKTI.
uint32 OldTime[3][5];

void* PlayerPed(int32 PlayerIndex) {
    return *reinterpret_cast<void**>(player_cross_hair_ext::ext_Players +
                                      PlayerIndex * 0x1D8);
}

} // namespace

// 0x4EFF18. Steering moves the target, clamped to +/-0.9;
// car-gun fire shakes the camera and fires a temporary M4
// from the camera position through the crosshair point.
void CPlayerCrossHair::Update(int32 PlayerIndex, CPad* pPad) {
    if (!bActivated)
        return;

    // TimeStep is loaded before each pad query (TERAMATI).
    float timeStep = CTimer::ms_fTimeStep;
    TargetX += timeStep *
               static_cast<float>(pPad->GetSteeringLeftRight()) /
               3000.0f;
    // MobileSettings::Get(MS_InvertLook), inlined.
    int32 invertLook =
        *reinterpret_cast<int32*>(player_cross_hair_ext::ext_mobileSettings + 0x268);
    timeStep = CTimer::ms_fTimeStep;
    float deltaY = timeStep *
                   static_cast<float>(pPad->GetSteeringUpDown()) /
                   3000.0f;
    TargetY += invertLook != 0 ? -deltaY : deltaY;

    // Branch shape TERAMATI: NaN fails both compares the
    // original emits (gt, then ge as the inverse of lt), so
    // NaN lands on -0.9f. !(x >= -0.9f) reproduces that.
    if (TargetX > 0.9f)
        TargetX = 0.9f;
    else if (!(TargetX >= -0.9f))
        TargetX = -0.9f;
    if (TargetY > 0.9f)
        TargetY = 0.9f;
    else if (!(TargetY >= -0.9f))
        TargetY = -0.9f;

    if (pPad->GetCarGunFired(false, false) == 0)
        return;

    player_cross_hair_ext::ext_CamShakeNoPos(&TheCamera, 0.2f);

    // TargetCoors (player.cpp:2217): camera-matrix basis
    // columns (xx,yx,zx) / (xy,yy,zy) / (xz,yz,zz) at
    // m_cameraMatrix+0x00/+0x10/+0x20, translation at +0x30.
    // FindCamFOV + tanf are evaluated twice, once per axis
    // (TERAMATI, no reuse). 0.0174532924f is the .rodata
    // degrees-to-radians constant (0x713DC0).
    const CMatrix& mat = TheCamera.m_cameraMatrix;
    float tanX = std::tan(TheCamera.FindCamFOV() *
                          0.0174532924f * 0.5f);
    CVector dir{mat.xy - TargetX * mat.xx * tanX,
                mat.yy - TargetX * mat.yx * tanX,
                mat.zy - TargetX * mat.zx * tanX};
    float tanY = TargetY *
                 std::tan(TheCamera.FindCamFOV() *
                          0.0174532924f * 0.5f);
    tanY /= player_cross_hair_ext::ext_ms_fAspectRatio;
    CVector TargetCoors{mat.tx + (dir.x - mat.xz * tanY) * 200.0f,
                        mat.ty + (dir.y - mat.yz * tanY) * 200.0f,
                        mat.tz + (dir.z - mat.zz * tanY) * 200.0f};

    CWeapon tempWeapon(WEAPONTYPE_M4, 5000);

    // vecFirePos = TheCamera.GetPosition(), inlined:
    // m_pMat translation when allocated, else m_transform.
    CVector vecFirePos =
        TheCamera.m_pMat != nullptr
            ? CVector{TheCamera.m_pMat->tx, TheCamera.m_pMat->ty,
                      TheCamera.m_pMat->tz}
            : TheCamera.m_transform.m_translate;

    // bTemp = ped->m_nPedFlags.bDoomAim (bit 57 of the
    // flags at CPed+0x584, TERAMATI), cleared for the shot
    // and restored after. The restore re-reads
    // Players[PlayerIndex].pPed (TERAMATI), so it lands on
    // the then-current ped if the shot swapped it; other
    // flag bits changed by the shot survive (reload).
    void* ped = PlayerPed(PlayerIndex);
    uint64& flags =
        *reinterpret_cast<uint64*>(static_cast<uint8*>(ped) +
                                   0x584);
    bool bTemp = (flags & (1ULL << 57)) != 0;
    flags &= ~(1ULL << 57);
    tempWeapon.FireInstantHit(
        reinterpret_cast<CEntity*>(ped), &vecFirePos, &vecFirePos,
        nullptr, &TargetCoors, nullptr, true, true);
    uint64& flagsAfter = *reinterpret_cast<uint64*>(
        static_cast<uint8*>(PlayerPed(PlayerIndex)) + 0x584);
    if (bTemp)
        flagsAfter |= 1ULL << 57;
    else
        flagsAfter &= ~(1ULL << 57);
}

// 0x4F0CBC. Shifts the 5-frame trail history, then draws
// 5 history points x 3 radii x 4 corners of corona sprites,
// colours halving per history step.
void CPlayerCrossHair::Render(int32 PlayerIndex) {
    if (!bActivated)
        return;

    // RwRenderState: 8 zWrite, 6 zTest, 12 vertexAlpha,
    // 10 srcBlend=5, 11 dstBlend=8, 1 texture raster.
    player_cross_hair_ext::ext_RwRenderStateSet(8, nullptr);
    player_cross_hair_ext::ext_RwRenderStateSet(6, nullptr);
    player_cross_hair_ext::ext_RwRenderStateSet(12, reinterpret_cast<void*>(1));
    player_cross_hair_ext::ext_RwRenderStateSet(10, reinterpret_cast<void*>(5));
    player_cross_hair_ext::ext_RwRenderStateSet(11, reinterpret_cast<void*>(8));
    player_cross_hair_ext::ext_RwRenderStateSet(
        1, *reinterpret_cast<void**>(player_cross_hair_ext::ext_gpCoronaTexture[8]));

    for (int32 C = 3; C >= 0; C--) {
        OldTargetX[PlayerIndex][C + 1] =
            OldTargetX[PlayerIndex][C];
        OldTargetY[PlayerIndex][C + 1] =
            OldTargetY[PlayerIndex][C];
        OldTime[PlayerIndex][C + 1] = OldTime[2][C]; // quirk
    }
    OldTargetX[PlayerIndex][0] = TargetX;
    OldTargetY[PlayerIndex][0] = TargetY;
    OldTime[PlayerIndex][0] = CTimer::m_snTimeInMilliseconds;

    // Player 0 green, any other index blue/pink (TERAMATI:
    // a single cmp against 0, no bounds check).
    uint32 R = PlayerIndex == 0 ? 0 : 50;
    uint32 G = PlayerIndex == 0 ? 255 : 0;
    uint32 B = PlayerIndex == 0 ? 50 : 255;

    // Corner offsets for Rotation = 0.78539819f (DWARF
    // const 0x3F490FDB). The .rodata cos/sin constants
    // differ by 1-2 ulp per corner (TERAMATI at
    // 0x7505B8..0x7505C8); kept exact.
    static const float kCorner[4][2] = {
        {0.707106769f, 0.707106769f},
        {0.707106769f, -0.707106769f},
        {-0.707106888f, -0.70710665f},
        {-0.707106888f, 0.70710665f},
    };

    for (int32 C = 0; C < 5; C++) {
        if (C != 0) {
            R >>= 1;
            G >>= 1;
            B >>= 1;
        }
        // Quirk (TERAMATI): Scale always pulses from the
        // current frame's time, OldTime[idx][0], reloaded
        // per history step — the trail does not age.
        // 0.00613592332f is the .rodata constant (0x7505B4).
        float Scale =
            1.0f + std::sin(static_cast<float>(
                                OldTime[PlayerIndex][0] & 0x3FF) *
                            0.00613592332f) *
                       0.2f;
        for (int32 Bla = 0; Bla < 3; Bla++) {
            float radius =
                Scale * (20.0f + static_cast<float>(Bla) * 10.0f);
            for (int32 Four = 0; Four < 4; Four++) {
                // RsGlobal / history reloaded per sprite in
                // the original (TERAMATI).
                float width =
                    static_cast<float>(player_cross_hair_ext::ext_RsGlobal.maximumWidth);
                float height =
                    static_cast<float>(player_cross_hair_ext::ext_RsGlobal.maximumHeight);
                float centreX =
                    width + OldTargetX[PlayerIndex][C] * width;
                float centreY =
                    height + OldTargetY[PlayerIndex][C] * height;
                float X = radius * kCorner[Four][0] +
                          centreX * 0.5f;
                float Y = radius * kCorner[Four][1] +
                          centreY * 0.5f;
                player_cross_hair_ext::ext_RenderOneXLUSprite_Rotate_Aspect(
                    X, Y, 10.0f, 15.0f, 15.0f,
                    static_cast<uint8>(R),
                    static_cast<uint8>(G),
                    static_cast<uint8>(B), 255, 0.01f, 0.0f, 255);
            }
        }
    }

    player_cross_hair_ext::ext_RwRenderStateSet(8, reinterpret_cast<void*>(1));
    player_cross_hair_ext::ext_RwRenderStateSet(6, reinterpret_cast<void*>(1));
}
