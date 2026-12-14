// CWeaponEffects — see WeaponEffects.h. Reimplemented from the
// arm64 disassembly of the locked target (0x708BD8..0x709BA4).
// Status: reversed, NOT verified on device. Quirks of the
// original are kept and marked TERAMATI where they occur.

#include "WeaponEffects.h"

#include "../Core/GameLogic.h"   // CGameLogic::IsCoopGameGoingOn
#include "../Core/Timer.h"       // CTimer::m_snTimeInMilliseconds
#include "../Renderer/Sprite.h"  // CSprite, RwV3d, RwTexture
#include "../Renderer/TxdStore.h" // CTxdStore

#include <cmath>
#include <cstdint>

CWeaponEffects gCrossHair[2];              // 0xD2B070
RwTexture* gpCrossHairTex;                 // 0xD2B0C8
RwTexture* gpCrossHairTexFlight[2];        // 0xD2B0D0

// Externals not yet reversed (minimal asm-labelled decls), plus
// reversed symbols reached by alias because their headers cannot
// be included alongside Renderer/Sprite.h (CVector2D is defined
// by both Renderer/Sprite2d.h and Core/Range.h, TERAMATI).
RwTexture* RwTextureRead(const char* name, const char* maskName); // 0x2742C8
void RwTextureDestroy(RwTexture* texture);                        // 0x273E2C
int32 RwRenderStateSet(RwRenderState state, void* value);         // 0x27D668

extern char ext_TheCamera[] asm("TheCamera"); // CCamera, 0xBBA8D0
extern char ext_Players[] asm("_ZN6CWorld7PlayersE"); // CPlayerInfo[2], 0xBDC738
struct RsGlobalView {
    uint8 pad[0x8];
    int32 maximumWidth;  // 0x08
    int32 maximumHeight; // 0x0C
};
extern RsGlobalView ext_RsGlobal asm("RsGlobal"); // 0xC9B320

float ext_GetWeaponRadiusOnScreen(void* ped)
    asm("_ZN10CPlayerPed23GetWeaponRadiusOnScreenEv"); // 0x5C4528
int8 ext_GetWeaponSkill(void* ped)
    asm("_ZN4CPed14GetWeaponSkillEv"); // 0x597464
void* ext_GetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea"); // 0x709BA8
void* ext_FindNearestTargetEntityWithScreenCoors(float x, float y,
                                                 float range, CVector pos,
                                                 float* outX, float* outY)
    asm("_ZN7CWeapon38FindNearestTargetEntityWithScreenCoorsEfff7CVectorPfS1_"); // 0x7086D0
void ext_PlayerCrossHairRender(void* crossHair, int32 playerIndex)
    asm("_ZN16CPlayerCrossHair6RenderEi"); // 0x4F0CBC

namespace {

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) + off);
}

void SetState(int32 state, std::uintptr_t value) {
    RwRenderStateSet(static_cast<RwRenderState>(state),
                     reinterpret_cast<void*>(value));
}

// CPlaceable position (TERAMATI offsets): matrix pointer at
// +0x18, position at matrix+0x30, else inline position at +0x08.
CVector EntityPos(const void* entity) {
    const char* matrix = At<const char*>(entity, 0x18);
    const char* pos = matrix ? matrix + 0x30
                             : static_cast<const char*>(entity) + 0x08;
    return At<CVector>(pos, 0);
}

// Shared w/h rescale of the type-1 and mode-49 paths (TERAMATI):
// if 20/h > 1 both outputs are scaled by 20/h.
void RescaleScreenSize(float& w, float& h) {
    const float factor = 20.0f / h;
    if (factor > 1.0f) {
        h = factor * h;
        w = factor * w;
    }
}

} // namespace

CWeaponEffects::CWeaponEffects() {}
CWeaponEffects::~CWeaponEffects() {}

void CWeaponEffects::Init() {
    for (auto& slot : gCrossHair) {
        slot.m_bRender = false;
        slot.clearTargetTimer = 0;
        slot.m_vecTargetPos = CVector(0.0f, 0.0f, 0.0f);
        slot.m_red = 0xFF;
        slot.m_green = 0;
        slot.m_blue = 0;
        slot.m_alpha = 0x7F;
        slot.m_fScale = 1.0f;
        slot.m_fRotate = 0.0f;
        // Quirk (TERAMATI): m_fRadius (+0x20) is NOT written by
        // Init; it keeps whatever the BSS/previous value was.
        slot.m_bLockedOn = 0.0f;
        slot.m_type = 0;
    }
    CTxdStore::PushCurrentTxd();
    CTxdStore::SetCurrentTxd(CTxdStore::FindTxdSlot("particle"), nullptr);
    gpCrossHairTex = RwTextureRead("target256", "target256m");
    gpCrossHairTexFlight[0] = RwTextureRead("lockon", "lockonA");
    gpCrossHairTexFlight[1] = RwTextureRead("lockonFire", "lockonFireA");
    CTxdStore::PopCurrentTxd();
}

void CWeaponEffects::Shutdown() {
    // Order and interleaved nulling TERAMATI.
    RwTextureDestroy(gpCrossHairTexFlight[1]);
    gpCrossHairTexFlight[1] = nullptr;
    RwTextureDestroy(gpCrossHairTexFlight[0]);
    gpCrossHairTexFlight[0] = nullptr;
    RwTextureDestroy(gpCrossHairTex);
    gpCrossHairTex = nullptr;
}

uint8 CWeaponEffects::IsLockedOn(int32 playerIndex) {
    return static_cast<uint8>(
        static_cast<int32>(gCrossHair[playerIndex].m_bLockedOn));
}

void CWeaponEffects::MarkTarget(int32 playerIndex, CVector pos, uint8 r,
                                uint8 g, uint8 b, uint8 a, float scale,
                                uint8 type) {
    CWeaponEffects& slot = gCrossHair[playerIndex];
    slot.m_bRender = true;
    slot.m_vecTargetPos = pos;
    slot.m_red = r;
    slot.m_green = g;
    slot.m_blue = b;
    slot.m_alpha = a;
    slot.m_fScale = scale;
    slot.clearTargetTimer = 0xFFFFFFFFu;
    slot.m_type = type;
    // m_fRotate / m_fRadius / m_bLockedOn untouched (TERAMATI).
}

void CWeaponEffects::ClearCrossHair(int32 playerIndex) {
    gCrossHair[playerIndex].clearTargetTimer =
        CTimer::m_snTimeInMilliseconds + 400;
}

void CWeaponEffects::ClearCrossHairs() {
    gCrossHair[0].m_bRender = false;
    gCrossHair[1].m_bRender = false;
}

void CWeaponEffects::ClearCrossHairImmediately(int32 playerIndex) {
    CWeaponEffects& slot = gCrossHair[playerIndex];
    slot.clearTargetTimer = CTimer::m_snTimeInMilliseconds - 100;
    slot.m_bRender = false;
}

void CWeaponEffects::ClearAllCrosshairs() {
    const uint32 timer = CTimer::m_snTimeInMilliseconds - 100;
    gCrossHair[0].m_bRender = false;
    gCrossHair[0].clearTargetTimer = timer;
    gCrossHair[1].clearTargetTimer = timer;
    gCrossHair[1].m_bRender = false;
}

void CWeaponEffects::Render() {
    // Function statics of the original (nm, TERAMATI):
    // pEntityTargetted 0xD2B0E0, TimeEntityFound 0xD2B0E8,
    // increment 0xD2B0EC (float[2]), newx 0xD2B0F4, newy
    // 0xD2B0F8, increFlag 0x88F6C4 (.data, bool[2] = {1,1}).
    static void* pEntityTargetted;
    static uint32 TimeEntityFound;
    static float increment[2];
    static float newx;
    static float newy;
    static bool increFlag[2] = {true, true};

    // TheCamera.m_WideScreenOn (+0x43, TERAMATI): whole render,
    // including the player crosshairs below, is skipped.
    if (At<uint8>(ext_TheCamera, 0x43))
        return;

    // CTimer is re-read at every use in the original (TERAMATI).
    auto timerNow = [] { return CTimer::m_snTimeInMilliseconds; };

    for (int32 i = 0; i < 2; i++) {
        CWeaponEffects& slot = gCrossHair[i];
        void* ped = At<void*>(ext_Players, i * 0x1D8); // Players[i].pPed

        if (slot.clearTargetTimer != 0) {
            if (slot.clearTargetTimer < timerNow()) {
                slot.m_bRender = false;
                slot.clearTargetTimer = 0;
                increment[i] = 0.0f;
            }
            if (slot.clearTargetTimer != 0xFFFFFFFFu)
                increment[i] = 0.0f;
        } else {
            increment[i] = 0.0f;
        }

        if (!ped) {
            slot.m_bRender = false;
            continue;
        }
        if (!slot.m_bRender)
            continue;

        if (slot.m_type == 1) {
            // Flight lock-on marker.
            const RwV3d pos{slot.m_vecTargetPos.x, slot.m_vecTargetPos.y,
                            slot.m_vecTargetPos.z};
            RwV3d screen{};
            float w = 0.0f, h = 0.0f;
            if (!CSprite::CalcScreenCoors(pos, &screen, &w, &h, true, true)) {
                SetState(8, 1);
                SetState(6, 1);
                continue;
            }
            RescaleScreenSize(w, h);
            SetState(8, 0);
            SetState(6, 0);
            SetState(12, 1);
            SetState(10, 5);
            SetState(11, 6);
            SetState(1, reinterpret_cast<std::uintptr_t>(
                            gpCrossHairTexFlight[0]->raster));
            const float sizeX = std::fmin(w, 28.0f) * 1.8f;
            const float sizeY = std::fmin(h, 20.0f) * 1.8f;
            CSprite::RenderOneXLUSprite_Rotate_Aspect(
                screen.x, screen.y, screen.z, sizeX * 0.95f, sizeY * 0.95f,
                0, 0, 0, 255, 0.01f, 0.0f, 255);
            CSprite::RenderOneXLUSprite_Rotate_Aspect(
                screen.x, screen.y, screen.z, sizeX * 1.05f, sizeY * 1.05f,
                0, 0, 0, 255, 0.01f, 0.0f, 255);
            CSprite::RenderOneXLUSprite_Rotate_Aspect(
                screen.x, screen.y, screen.z, sizeX, sizeY, slot.m_red,
                slot.m_green, slot.m_blue, 255, 0.01f, 0.0f, slot.m_alpha);
            SetState(1, reinterpret_cast<std::uintptr_t>(
                            gpCrossHairTexFlight[1]->raster));
            const float angle =
                static_cast<float>(timerNow() & 0x3FF) * 0.0061359233f;
            slot.m_fRadius =
                std::fmax(std::fma(-angle, 20.0f, slot.m_fRadius), 0.0f);
            slot.m_bLockedOn = slot.m_fRadius == 0.0f ? 1.0f : 0.0f;
            newx = std::sin(angle) * slot.m_fRadius;
            newy = std::cos(angle) * slot.m_fRadius;
            const float smallX = std::fmin(w, 28.0f) * 0.8f;
            const float smallY = std::fmin(h, 20.0f) * 0.8f;
            CSprite::RenderOneXLUSprite_Rotate_Aspect(
                screen.x - newx, screen.y - newy, screen.z, smallX * 0.95f,
                smallY * 0.95f, 0, 0, 0, 255, 0.01f, angle, 255);
            CSprite::RenderOneXLUSprite_Rotate_Aspect(
                screen.x - newx, screen.y - newy, screen.z, smallX * 1.05f,
                smallY * 1.05f, 0, 0, 0, 255, 0.01f, angle, 255);
            CSprite::RenderOneXLUSprite_Rotate_Aspect(
                screen.x - newx, screen.y - newy, screen.z, smallX, smallY,
                slot.m_red, slot.m_green, slot.m_blue, 255, 0.01f, angle,
                slot.m_alpha);
            SetState(8, 1);
            SetState(6, 1);
            continue;
        }

        // Type 0 (and any other type, TERAMATI): ped lock-on.
        SetState(8, 0);
        SetState(6, 0);
        SetState(12, 1);
        SetState(1, 0);
        RwV3d screen{};
        float w = 0.0f, h = 0.0f;
        // Quirk (TERAMATI): IsCoopGameGoingOn is called twice,
        // once per bool argument.
        const bool notCoopFar = !CGameLogic::IsCoopGameGoingOn();
        const bool notCoopNear = !CGameLogic::IsCoopGameGoingOn();
        const RwV3d pos{slot.m_vecTargetPos.x, slot.m_vecTargetPos.y,
                        slot.m_vecTargetPos.z};
        CSprite::CalcScreenCoors(pos, &screen, &w, &h, notCoopFar,
                                 notCoopNear);

        const bool onScreen =
            screen.x >= 0.0f &&
            screen.x <= static_cast<float>(ext_RsGlobal.maximumWidth) &&
            screen.y >= 0.0f &&
            screen.y <= static_cast<float>(ext_RsGlobal.maximumHeight);

        if (onScreen) {
            slot.m_fScale =
                std::fmax(std::fmin(slot.m_fScale, 1.2f), 0.3f);
            if (screen.z < 2.5f)
                screen.z = 2.5f;
            const float radius = ext_GetWeaponRadiusOnScreen(ped);
            float inner, outer;
            if (radius > 0.0f) {
                inner = radius * 30.0f;
                outer = std::fma(slot.m_fScale, 20.0f, inner);
            } else {
                inner = slot.m_fScale * 5.0f;
                outer = slot.m_fScale * 25.0f;
            }
            SetState(10, 1);
            SetState(11, 1);
            for (int32 j = 0; j < 3; j++) {
                const float base = static_cast<float>(j) * 120.0f;
                const float a0 = base * 3.1415927f / 180.0f + slot.m_fRotate;
                const float a1 =
                    (base + 15.0f) * 3.1415927f / 180.0f + slot.m_fRotate;
                const float a2 =
                    (base - 15.0f) * 3.1415927f / 180.0f + slot.m_fRotate;
                const float r1 = inner + increment[i];
                const float r2 = outer + increment[i];
                float x1 = std::fma(-r1, std::sin(a0), screen.x);
                float y1 = std::fma(-r1, std::cos(a0), screen.y);
                float x2 = std::fma(-r2, std::sin(a1), screen.x);
                float y2 = std::fma(-r2, std::cos(a1), screen.y);
                float x3 = std::fma(-r2, std::sin(a2), screen.x);
                float y3 = std::fma(-r2, std::cos(a2), screen.y);
                CSprite::RenderOneXLUSprite_Triangle(
                    x1, y1, x2, y2, x3, y3, screen.z, 0, 0, 0, 255, 1.0f,
                    slot.m_alpha);
                const float cx = (x1 + x2 + x3) / 3.0f;
                const float cy = (y1 + y2 + y3) / 3.0f;
                x1 = std::fma(x1 - cx, 0.75f, cx);
                y1 = std::fma(y1 - cy, 0.75f, cy);
                x2 = std::fma(x2 - cx, 0.75f, cx);
                y2 = std::fma(y2 - cy, 0.75f, cy);
                x3 = std::fma(x3 - cx, 0.75f, cx);
                y3 = std::fma(y3 - cy, 0.75f, cy);
                SetState(10, 5);
                SetState(11, 6);
                SetState(20, 1);
                CSprite::RenderOneXLUSprite_Triangle(
                    x1, y1, x2, y2, x3, y3, screen.z, slot.m_red,
                    slot.m_green, slot.m_blue, 255, 1.0f, slot.m_alpha);
            }
            if (slot.clearTargetTimer + 1 < 2) {
                slot.m_fRotate += 0.05f;
            } else {
                slot.m_fRotate += 0.75f;
                increment[i] += 2.0f;
                slot.m_fScale *= 0.9f;
            }
            if (slot.m_fRotate > 6.2831855f)
                slot.m_fRotate = 0.0f;
            if (slot.clearTargetTimer == 0) {
                if (increFlag[i]) {
                    increment[i] =
                        std::fma(slot.m_fScale, 2.0f, increment[i]);
                    if (increment[i] > slot.m_fScale * 20.0f)
                        increFlag[i] = false;
                } else {
                    increment[i] -= 2.0f;
                    if (increment[i] < 0.0f)
                        increFlag[i] = true;
                }
            }
        } else if (CGameLogic::IsCoopGameGoingOn()) {
            // Off-screen in co-op: direction triangles at the
            // screen edge (camera matrix at TheCamera+0x970,
            // right +0x00, at +0x20, pos +0x30; TERAMATI).
            const char* cam = ext_TheCamera + 0x970;
            const CVector right = At<CVector>(cam, 0x00);
            const CVector at = At<CVector>(cam, 0x20);
            const CVector camPos = At<CVector>(cam, 0x30);
            auto angleOf = [&](CVector p) {
                const CVector d{p.x - camPos.x, p.y - camPos.y,
                                p.z - camPos.z};
                return std::atan2(d.x * at.x + d.y * at.y + d.z * at.z,
                                  d.x * right.x + d.y * right.y +
                                      d.z * right.z);
            };
            const float ang1 = angleOf(slot.m_vecTargetPos);
            const float ang2 = angleOf(EntityPos(ped));
            const float halfW =
                static_cast<float>(ext_RsGlobal.maximumWidth) * 0.5f;
            const float halfH =
                static_cast<float>(ext_RsGlobal.maximumHeight) * 0.5f;
            const float cx = std::fma(-std::cos(ang1), halfW, halfW);
            const float cy = std::fma(-std::sin(ang1), halfH, halfH);
            const float dx = std::cos(ang2) * 15.0f;
            const float dy = std::sin(ang2) * 15.0f;
            const float hx = std::sin(ang2) * 7.5f;
            const float hy = std::cos(ang2) * 7.5f;
            CSprite::RenderOneXLUSprite_Triangle(
                cx + dx, cy + dy, cx + dx + hx, cy + dy - hy, cx + dx - hx,
                cy + dy + hy, 2.5f, 0, 0, 0, 255, 1.0f, 255);
            // Quirk (TERAMATI): centre x is computed in double.
            const float cx2 = static_cast<float>(
                static_cast<double>(cx) + std::cos(ang2) * 1.5);
            const float cy2 = std::fma(std::sin(ang2), 1.5f, cy);
            CSprite::RenderOneXLUSprite_Triangle(
                cx2, cy2, std::fma(hx + dx, 0.8f, cx2),
                std::fma(dy - hy, 0.8f, cy2), std::fma(dx - hx, 0.8f, cx2),
                std::fma(dy + hy, 0.8f, cy2), 2.5f, slot.m_red, slot.m_green,
                slot.m_blue, 255, 0.8f, 255);
        }
        SetState(12, 0);
        SetState(8, 1);
        SetState(6, 1);
    }

    // Heat-seeking / flight crosshair when the active cam mode
    // is 49 (CCam::Mode at Cams[ActiveCam]+0x0E, Cams at
    // TheCamera+0x178, stride 0x228; TERAMATI).
    const uint8 activeCam = At<uint8>(ext_TheCamera, 0x5F);
    const char* cam = ext_TheCamera + 0x178 + activeCam * 0x228;
    if (At<int16>(cam, 0x0E) == 49) {
        SetState(8, 0);
        SetState(6, 0);
        SetState(12, 1);
        SetState(10, 5);
        SetState(11, 6);
        SetState(1, reinterpret_cast<std::uintptr_t>(gpCrossHairTex->raster));

        void* ped0 = At<void*>(ext_Players, 0);
        void* chosen = At<void*>(ext_Players, 0x1D8);
        if (ped0) {
            // Field names BELUM TERBUKTI: +0x708 object whose
            // +0x5A0 back-pointer is compared to ped0.
            void* obj = At<void*>(ped0, 0x708);
            if (obj && At<void*>(obj, 0x5A0) == ped0)
                chosen = ped0;
        }
        // Quirk (TERAMATI): chosen is dereferenced (weapon slot
        // +0x8DC, weapons at +0x730 stride 0x20, ammoTotal at
        // weapon+0x0C) before the null check further below.
        auto weaponOf = [](void* ped) {
            const int8 slotIndex = At<int8>(ped, 0x8DC);
            return static_cast<char*>(ped) + 0x730 + slotIndex * 0x20;
        };
        if (At<int32>(weaponOf(chosen), 0x0C) != 0) {
            const float width =
                static_cast<float>(ext_RsGlobal.maximumWidth);
            const float height =
                static_cast<float>(ext_RsGlobal.maximumHeight);
            const float x =
                std::fma(At<float>(cam, 0xE0), width, width) * 0.5f;
            const float y =
                std::fma(At<float>(cam, 0xE4), height, height) * 0.5f;
            const float angle =
                static_cast<float>(timerNow() & 0x3FF) * 0.0061359233f;
            CSprite::RenderOneXLUSprite_Rotate_Aspect(
                x, y, 100.0f, 20.0f, 20.0f, 255, 128, 0, 128, 0.01f, angle,
                255);
        }

        void* entity = nullptr;
        if (chosen) {
            const int32 weaponType = At<int32>(weaponOf(chosen), 0x00);
            void* info =
                ext_GetWeaponInfo(weaponType, ext_GetWeaponSkill(chosen));
            const float range = At<float>(info, 0x08) * 2.0f;
            entity = ext_FindNearestTargetEntityWithScreenCoors(
                At<float>(cam, 0xE0), At<float>(cam, 0xE4), range,
                EntityPos(chosen), nullptr, nullptr);
        }
        if (entity != pEntityTargetted) {
            pEntityTargetted = entity;
            TimeEntityFound = timerNow();
        }
        if (entity && At<int32>(weaponOf(chosen), 0x0C) != 0) {
            const CVector pos = EntityPos(entity);
            const RwV3d rwPos{pos.x, pos.y, pos.z};
            RwV3d screen{};
            float w = 0.0f, h = 0.0f;
            if (CSprite::CalcScreenCoors(rwPos, &screen, &w, &h, true,
                                         true)) {
                RescaleScreenSize(w, h);
                const int32 dt =
                    static_cast<int32>(timerNow() - TimeEntityFound);
                const float scale = std::fmax(
                    std::fma(static_cast<float>(dt), -0.001953125f, 3.0f),
                    1.0f);
                const int32 alpha = dt > 743 ? 255 : dt / 4 + 70;
                const float angle =
                    static_cast<float>(timerNow() & 0x3FF) * 0.0061359233f;
                // Quirk (TERAMATI): red and intensity both take
                // the fade value; alpha stays 255.
                CSprite::RenderOneXLUSprite_Rotate_Aspect(
                    screen.x, screen.y, screen.z, scale * w, scale * h,
                    static_cast<uint8>(alpha), 0, 0,
                    static_cast<int16>(alpha), 0.01f, angle, 255);
            }
        }
        SetState(8, 1);
        SetState(6, 1);
    }

    // Players[i].CrossHair at +0x194 (TERAMATI).
    ext_PlayerCrossHairRender(ext_Players + 0x194, 0);
    ext_PlayerCrossHairRender(ext_Players + 0x1D8 + 0x194, 1);
}
