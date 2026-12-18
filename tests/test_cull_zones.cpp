// Host tests for CCullZones (reversed, not device-verified).
// Symbols already reversed in other TUs get weak stubs up front
// (strong definitions there win); FindPlayerCoors/FindPlayerPed
// are still unmapped, so their stubs are strong.

#include "../source/game/Renderer/CullZones.h"

#include <cmath>
#include <cstdio>

static int failures;
#define CHECK(cond)                                                        \
    do {                                                                   \
        if (!(cond)) {                                                     \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);     \
            failures++;                                                    \
        }                                                                  \
    } while (0)

// ---- stub state -------------------------------------------------------
static CVector g_playerCoors{0.0f, 0.0f, 0.0f};
static CVector g_camPos{0.0f, 0.0f, 0.0f};
static int g_findPedCalls, g_wantedCalls, g_wantedLevel;
static bool g_alive = true;
static char g_ped[16];

// ---- weak stubs (already reversed elsewhere) --------------------------
// CTimer::m_FrameCounter (Core/Timer.cpp).
__attribute__((weak)) uint32 stub_FrameCounter
    asm("_ZN6CTimer14m_FrameCounterE");
// TheCamera + CCamera::GetGameCamPosition (Core/Camera.cpp).
__attribute__((weak)) alignas(16) char stub_TheCamera[16] asm("TheCamera");
__attribute__((weak)) CVector* stub_GetGameCamPosition(void*)
    asm("_ZN7CCamera18GetGameCamPositionEv");
__attribute__((weak)) CVector* stub_GetGameCamPosition(void*) {
    return &g_camPos;
}
// CPed::IsAlive (Peds/Ped.cpp), CPlayerPed::SetWantedLevelNoDrop
// (Peds/PlayerPed.cpp).
__attribute__((weak)) bool stub_IsAlive(const void*)
    asm("_ZNK4CPed7IsAliveEv");
__attribute__((weak)) bool stub_IsAlive(const void*) { return g_alive; }
__attribute__((weak)) void stub_SetWanted(void*, int32)
    asm("_ZN10CPlayerPed20SetWantedLevelNoDropEi");
__attribute__((weak)) void stub_SetWanted(void*, int32 level) {
    g_wantedCalls++;
    g_wantedLevel = level;
}

// ---- strong stubs (unmapped externals) --------------------------------
CVector stub_FindPlayerCoors(int32) asm("_Z15FindPlayerCoorsi");
CVector stub_FindPlayerCoors(int32) { return g_playerCoors; }
void* stub_FindPlayerPed(int32) asm("_Z13FindPlayerPedi");
void* stub_FindPlayerPed(int32) {
    g_findPedCalls++;
    return g_ped;
}

static void Reset() {
    CCullZones::NumAttributeZones = 0;
    CCullZones::NumTunnelAttributeZones = 0;
    CCullZones::NumMirrorAttributeZones = 0;
    CCullZones::CurrentFlags_Player = 0;
    CCullZones::CurrentFlags_Camera = 0;
    CCullZones::bMilitaryZonesDisabled = false;
    g_findPedCalls = g_wantedCalls = g_wantedLevel = 0;
    g_alive = true;
}

// Axis-aligned 20x20 zone centred on (cx, cy), z in (0, 10).
static void AddBox(float cx, float cy, uint16 flags) {
    CCullZones::AddCullZone(CVector(cx, cy, 0.0f), 10.0f, 0.0f, 0.0f, 0.0f,
                            10.0f, 10.0f, flags, 0);
}

int main() {
    // Init quirk: only NumAttributeZones + both CurrentFlags reset.
    Reset();
    CCullZones::NumAttributeZones = 7;
    CCullZones::NumTunnelAttributeZones = 3;
    CCullZones::NumMirrorAttributeZones = 2;
    CCullZones::CurrentFlags_Player = 0x1234;
    CCullZones::CurrentFlags_Camera = 0x5678;
    CCullZones::bMilitaryZonesDisabled = true;
    CCullZones::Init();
    CHECK(CCullZones::NumAttributeZones == 0);
    CHECK(CCullZones::CurrentFlags_Player == 0);
    CHECK(CCullZones::CurrentFlags_Camera == 0);
    CHECK(CCullZones::NumTunnelAttributeZones == 3);
    CHECK(CCullZones::NumMirrorAttributeZones == 2);
    CHECK(CCullZones::bMilitaryZonesDisabled);

    // AddCullZone geometry + truncation toward zero.
    Reset();
    CCullZones::AddCullZone(CVector(100.9f, -50.9f, 0.0f), 10.9f, 1.5f,
                            -2.9f, 0.5f, 20.9f, 30.9f, 0x0005, 123);
    CHECK(CCullZones::NumAttributeZones == 1);
    CHECK(CCullZones::NumTunnelAttributeZones == 0);
    const CZoneDef& z = CCullZones::aAttributeZones[0].ZoneDef;
    CHECK(z.CornerX == 89);  // trunc(100.9 - 10.9 - 0.5)
    CHECK(z.CornerY == -73); // trunc(-50.9 - 1.5 - 20.9)
    CHECK(z.Vec1X == 21 && z.Vec1Y == 3);
    CHECK(z.Vec2X == 1 && z.Vec2Y == 41);
    CHECK(z.MinZ == -2 && z.MaxZ == 30);
    CHECK(CCullZones::aAttributeZones[0].Flags == 5);

    // Tunnel bits 0x880 split off; tunnel keeps full flags,
    // remainder stays attribute.
    Reset();
    AddBox(0.0f, 0.0f, 0x0885);
    CHECK(CCullZones::NumTunnelAttributeZones == 1);
    CHECK(CCullZones::NumAttributeZones == 1);
    CHECK(CCullZones::aTunnelAttributeZones[0].Flags == 0x0885);
    CHECK(CCullZones::aAttributeZones[0].Flags == 0x0005);
    // Only tunnel bits: no attribute zone. Zero flags: nothing.
    Reset();
    AddBox(0.0f, 0.0f, 0x0880);
    CHECK(CCullZones::NumTunnelAttributeZones == 1);
    CHECK(CCullZones::NumAttributeZones == 0);
    CHECK(CCullZones::aTunnelAttributeZones[0].Flags == 0x0880);
    AddBox(0.0f, 0.0f, 0x0000);
    CHECK(CCullZones::NumTunnelAttributeZones == 1);
    CHECK(CCullZones::NumAttributeZones == 0);

    // FindAttributes: OR of containing zones, strict z, inclusive
    // edges, signed Flags sign-extended into the result.
    Reset();
    AddBox(0.0f, 0.0f, 0x0003);
    AddBox(0.0f, 0.0f, 0x8004); // Flags = -32764 as int16
    CHECK(CCullZones::FindAttributesForCoors(CVector(0, 0, 5)) ==
          static_cast<int32>(0xFFFF8007u));
    CHECK(CCullZones::FindAttributesForCoors(CVector(10, 10, 5)) != 0);
    CHECK(CCullZones::FindAttributesForCoors(CVector(-10, -10, 5)) != 0);
    CHECK(CCullZones::FindAttributesForCoors(CVector(10.1f, 0, 5)) == 0);
    CHECK(CCullZones::FindAttributesForCoors(CVector(0, 0, 0)) == 0);
    CHECK(CCullZones::FindAttributesForCoors(CVector(0, 0, 10)) == 0);
    CHECK(CCullZones::FindAttributesForCoors(
              CVector(0, 0, std::nanf(""))) == 0);

    // Tunnel find + AddTunnelAttributeZone (unconditional, even 0).
    Reset();
    CCullZones::AddTunnelAttributeZone(CVector(0, 0, 0), 10.0f, 0.0f, 0.0f,
                                       0.0f, 10.0f, 10.0f, 0x0880);
    CHECK(CCullZones::NumTunnelAttributeZones == 1);
    CHECK(CCullZones::FindTunnelAttributesForCoors(CVector(0, 0, 5)) ==
          0x0880);
    CHECK(CCullZones::FindTunnelAttributesForCoors(CVector(50, 0, 5)) == 0);
    CHECK(CCullZones::FindAttributesForCoors(CVector(0, 0, 5)) == 0);

    // Mirror zone: MirrorV raw, normals * 100 truncated, Flags int8.
    Reset();
    CCullZones::AddMirrorAttributeZone(CVector(0, 0, 0), 10.0f, 0.0f, 0.0f,
                                       0.0f, 10.0f, 10.0f, 0x01FF, 12.5f,
                                       0.999f, -0.5f, 1.0f);
    CHECK(CCullZones::NumMirrorAttributeZones == 1);
    const CMirrorAttributeZone& m = CCullZones::aMirrorAttributeZones[0];
    CHECK(m.MirrorV == 12.5f);
    CHECK(m.MirrorNormalX == 99 && m.MirrorNormalY == -50);
    CHECK(m.MirrorNormalZ == 100);
    CHECK(m.Flags == -1);
    CHECK(CCullZones::FindMirrorAttributesForCoors(CVector(0, 0, 5)) == &m);
    CHECK(CCullZones::FindMirrorAttributesForCoors(CVector(0, 0, 10)) ==
          nullptr);

    // Stairs: only zones with Flags bit 1, at the player position.
    Reset();
    AddBox(0.0f, 0.0f, 0x0001);
    AddBox(0.0f, 0.0f, 0x0002);
    g_playerCoors = CVector(0, 0, 5);
    CHECK(CCullZones::FindZoneWithStairsAttributeForPlayer() ==
          &CCullZones::aAttributeZones[1]);
    g_playerCoors = CVector(100, 0, 5);
    CHECK(CCullZones::FindZoneWithStairsAttributeForPlayer() == nullptr);

    // Bool getters read their exact bits.
    Reset();
    CCullZones::CurrentFlags_Player = 0xFFFF;
    CCullZones::CurrentFlags_Camera = 0xFFFF;
    CHECK(CCullZones::CamCloseInForPlayer() && CCullZones::CamStairsForPlayer());
    CHECK(CCullZones::Cam1stPersonForPlayer() && CCullZones::NoPolice());
    CHECK(CCullZones::PoliceAbandonCars() && CCullZones::InRoomForAudio());
    CHECK(CCullZones::FewerCars() && CCullZones::FewerPeds());
    CHECK(CCullZones::DoINeedToLoadCollision() && CCullZones::CamNoRain());
    CHECK(CCullZones::PlayerNoRain() &&
          CCullZones::DoExtraAirResistanceForPlayer());
    CCullZones::CurrentFlags_Player = 0;
    CCullZones::CurrentFlags_Camera = 0;
    CHECK(!CCullZones::CamCloseInForPlayer() && !CCullZones::NoPolice());
    CHECK(!CCullZones::InRoomForAudio() && !CCullZones::CamNoRain());
    // Camera bits do not leak into player getters and vice versa.
    CCullZones::CurrentFlags_Camera = 0xFFFF;
    CHECK(!CCullZones::PlayerNoRain() && CCullZones::CamNoRain());
    CCullZones::CurrentFlags_Camera = 0;
    CCullZones::CurrentFlags_Player = 0xFFFF;
    CHECK(!CCullZones::CamNoRain() && CCullZones::PlayerNoRain());

    // Update frame 2: camera flags only.
    Reset();
    AddBox(0.0f, 0.0f, 0x0208);
    g_camPos = CVector(0, 0, 5);
    g_playerCoors = CVector(100, 0, 5);
    stub_FrameCounter = 2;
    CCullZones::Update();
    CHECK(CCullZones::CurrentFlags_Camera == 0x0208);
    CHECK(CCullZones::CurrentFlags_Player == 0);
    CHECK(CCullZones::CamNoRain() && CCullZones::InRoomForAudio());

    // Update frame 6: player flags; military bit 0x1000 forces
    // wanted level 5 on a live player (FindPlayerPed called twice).
    Reset();
    AddBox(0.0f, 0.0f, 0x1001);
    g_playerCoors = CVector(0, 0, 5);
    stub_FrameCounter = 6;
    CCullZones::Update();
    CHECK(CCullZones::CurrentFlags_Player == 0x1001);
    CHECK(g_wantedCalls == 1 && g_wantedLevel == 5);
    CHECK(g_findPedCalls == 2);
    // Disabled military zones: no ped lookup at all.
    Reset();
    AddBox(0.0f, 0.0f, 0x1001);
    CCullZones::bMilitaryZonesDisabled = true;
    stub_FrameCounter = 14; // 14 & 7 == 6
    CCullZones::Update();
    CHECK(CCullZones::CurrentFlags_Player == 0x1001);
    CHECK(g_wantedCalls == 0 && g_findPedCalls == 0);
    // Dead player: looked up once, no wanted change.
    Reset();
    AddBox(0.0f, 0.0f, 0x1001);
    g_alive = false;
    stub_FrameCounter = 6;
    CCullZones::Update();
    CHECK(g_wantedCalls == 0 && g_findPedCalls == 1);
    // No military bit: no ped lookup.
    Reset();
    AddBox(0.0f, 0.0f, 0x0001);
    stub_FrameCounter = 6;
    CCullZones::Update();
    CHECK(g_wantedCalls == 0 && g_findPedCalls == 0);
    // Other frames: nothing happens.
    Reset();
    AddBox(0.0f, 0.0f, 0x1001);
    stub_FrameCounter = 3;
    CCullZones::Update();
    CHECK(CCullZones::CurrentFlags_Player == 0);
    CHECK(CCullZones::CurrentFlags_Camera == 0);

    // fcvtzs quirk: huge/NaN inputs saturate then keep low 16 bits.
    Reset();
    CCullZones::AddCullZone(CVector(1.0e20f, std::nanf(""), 0.0f), 0.0f,
                            0.0f, 0.0f, 0.0f, 0.0f, 0.0f, 0x0001, 0);
    CHECK(CCullZones::aAttributeZones[0].ZoneDef.CornerX == -1);
    CHECK(CCullZones::aAttributeZones[0].ZoneDef.CornerY == 0);

    if (failures == 0)
        std::printf("test_cull_zones: all checks passed\n");
    return failures ? 1 : 0;
}
