// CCullZones — Renderer/zonecull.cpp in the original.
// Reimplemented from the arm64 disassembly at 0x6F3B70..0x6F45A4 of
// the locked target build (SHA-256 12527bfd...). Status: reversed,
// NOT yet verified on device. TERAMATI unless marked otherwise.

#include "CullZones.h"

int32 CCullZones::NumAttributeZones;
int32 CCullZones::NumMirrorAttributeZones;
int32 CCullZones::NumTunnelAttributeZones;
int32 CCullZones::CurrentFlags_Camera;
int32 CCullZones::CurrentFlags_Player;
bool CCullZones::bRenderCullzones;
bool CCullZones::bMilitaryZonesDisabled;
CAttributeZone CCullZones::aAttributeZones[1300];
CAttributeZone CCullZones::aTunnelAttributeZones[40];
CMirrorAttributeZone CCullZones::aMirrorAttributeZones[72];

// External symbols (asm labels; PLT/GOT targets TERAMATI).
extern uint32 ext_FrameCounter asm("_ZN6CTimer14m_FrameCounterE");
extern char ext_TheCamera[] asm("TheCamera");
extern CVector* ext_GetGameCamPosition(void* camera)
    asm("_ZN7CCamera18GetGameCamPositionEv");
extern CVector ext_FindPlayerCoors(int32 player)
    asm("_Z15FindPlayerCoorsi");
extern void* ext_FindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
extern bool ext_PedIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
extern void ext_SetWantedLevelNoDrop(void* ped, int32 level)
    asm("_ZN10CPlayerPed20SetWantedLevelNoDropEi");

namespace {

// fcvtzs + strh/strb semantics: truncate toward zero, NaN -> 0,
// saturate to int32, then keep the low bits.
int32 FloatToInt32(float f) {
    if (!(f == f))
        return 0;
    if (f >= 2147483648.0f)
        return INT32_MAX;
    if (f <= -2147483648.0f)
        return INT32_MIN;
    return static_cast<int32>(f);
}
int16 FloatToInt16(float f) {
    return static_cast<int16>(static_cast<uint16>(
        static_cast<uint32>(FloatToInt32(f))));
}
int8 FloatToInt8(float f) {
    return static_cast<int8>(
        static_cast<uint8>(static_cast<uint32>(FloatToInt32(f))));
}

// CZoneDef::IsPointWithin (0x6F3E68), inlined at every call site.
// z bounds are strict (NaN z fails); edge dots are inclusive
// (NaN dot passes) — both from the original branch conditions.
bool IsPointWithin(const CZoneDef& zone, CVector pos) {
    if (!(pos.z > zone.MinZ) || !(pos.z < zone.MaxZ))
        return false;
    const float dx = pos.x - zone.CornerX;
    const float dy = pos.y - zone.CornerY;
    const float dot1 = dx * zone.Vec1X + dy * zone.Vec1Y;
    if (dot1 < 0.0f ||
        dot1 > static_cast<float>(zone.Vec1X * zone.Vec1X +
                                  zone.Vec1Y * zone.Vec1Y))
        return false;
    const float dot2 = dx * zone.Vec2X + dy * zone.Vec2Y;
    if (dot2 < 0.0f ||
        dot2 > static_cast<float>(zone.Vec2X * zone.Vec2X +
                                  zone.Vec2Y * zone.Vec2Y))
        return false;
    return true;
}

int32 FindFlags(const CAttributeZone* zones, int32 count, CVector pos) {
    int32 flags = 0;
    for (int32 i = 0; i < count; i++)
        if (IsPointWithin(zones[i].ZoneDef, pos))
            flags |= zones[i].Flags; // int16 sign-extended (quirk)
    return flags;
}

void FillZoneDef(CZoneDef& zone, const CVector& pos, float halfVec1X,
                 float halfVec1Y, float minZ, float halfVec2X,
                 float halfVec2Y, float maxZ) {
    zone.CornerX = FloatToInt16(pos.x - halfVec1X - halfVec2X);
    zone.CornerY = FloatToInt16(pos.y - halfVec1Y - halfVec2Y);
    zone.Vec1X = FloatToInt16(halfVec1X + halfVec1X);
    zone.Vec1Y = FloatToInt16(halfVec1Y + halfVec1Y);
    zone.Vec2X = FloatToInt16(halfVec2X + halfVec2X);
    zone.Vec2Y = FloatToInt16(halfVec2Y + halfVec2Y);
    zone.MinZ = FloatToInt16(minZ);
    zone.MaxZ = FloatToInt16(maxZ);
}

} // namespace

void CCullZones::Init() { // 0x6F3B70
    // Quirk: tunnel/mirror counts and both bools are left alone.
    NumAttributeZones = 0;
    CurrentFlags_Player = 0;
    CurrentFlags_Camera = 0;
}

void CCullZones::Update() { // 0x6F3B98
    switch (ext_FrameCounter & 7) {
    case 6:
        CurrentFlags_Player = FindAttributesForCoors(ext_FindPlayerCoors(-1));
        if ((CurrentFlags_Player & 0x1000) && !bMilitaryZonesDisabled &&
            ext_PedIsAlive(ext_FindPlayerPed(-1)))
            ext_SetWantedLevelNoDrop(ext_FindPlayerPed(-1), 5);
        break;
    case 2:
        CurrentFlags_Camera =
            FindAttributesForCoors(*ext_GetGameCamPosition(ext_TheCamera));
        break;
    }
}

int32 CCullZones::FindAttributesForCoors(CVector pos) { // 0x6F3C44
    return FindFlags(aAttributeZones, NumAttributeZones, pos);
}

int32 CCullZones::FindTunnelAttributesForCoors(CVector pos) { // 0x6F3F28
    return FindFlags(aTunnelAttributeZones, NumTunnelAttributeZones, pos);
}

CMirrorAttributeZone*
CCullZones::FindMirrorAttributesForCoors(CVector pos) { // 0x6F4024
    for (int32 i = 0; i < NumMirrorAttributeZones; i++)
        if (IsPointWithin(aMirrorAttributeZones[i].ZoneDef, pos))
            return &aMirrorAttributeZones[i];
    return nullptr;
}

CAttributeZone* CCullZones::FindZoneWithStairsAttributeForPlayer() { // 0x6F410C
    const CVector pos = ext_FindPlayerCoors(-1);
    for (int32 i = 0; i < NumAttributeZones; i++)
        if ((aAttributeZones[i].Flags & 2) &&
            IsPointWithin(aAttributeZones[i].ZoneDef, pos))
            return &aAttributeZones[i];
    return nullptr;
}

void CCullZones::AddCullZone(const CVector& pos, float halfVec1X,
                             float halfVec1Y, float minZ, float halfVec2X,
                             float halfVec2Y, float maxZ, uint16 flags,
                             int16) { // 0x6F4210, trailing int16 unused
    // Tunnel bits (0x880) split off into a tunnel zone first; the
    // remainder, if any, becomes a normal attribute zone.
    if (flags & 0x880) {
        CAttributeZone& zone = aTunnelAttributeZones[NumTunnelAttributeZones++];
        FillZoneDef(zone.ZoneDef, pos, halfVec1X, halfVec1Y, minZ, halfVec2X,
                    halfVec2Y, maxZ);
        // TERAMATI (r4 cull_zones @16 orig=82 rev=02; disasm
        // 0x6F42A0): tunnel zone keeps the FULL flags; only the
        // remainder for the normal zone is masked with 0xF77F.
        zone.Flags = static_cast<int16>(flags);
        flags = static_cast<uint16>(flags & 0xF77F);
    }
    if (flags) {
        CAttributeZone& zone = aAttributeZones[NumAttributeZones++];
        FillZoneDef(zone.ZoneDef, pos, halfVec1X, halfVec1Y, minZ, halfVec2X,
                    halfVec2Y, maxZ);
        zone.Flags = static_cast<int16>(flags);
    }
}

void CCullZones::AddTunnelAttributeZone(const CVector& pos, float halfVec1X,
                                        float halfVec1Y, float minZ,
                                        float halfVec2X, float halfVec2Y,
                                        float maxZ, uint16 flags) { // 0x6F4354
    CAttributeZone& zone = aTunnelAttributeZones[NumTunnelAttributeZones++];
    FillZoneDef(zone.ZoneDef, pos, halfVec1X, halfVec1Y, minZ, halfVec2X,
                halfVec2Y, maxZ);
    zone.Flags = static_cast<int16>(flags);
}

void CCullZones::AddMirrorAttributeZone(const CVector& pos, float halfVec1X,
                                        float halfVec1Y, float minZ,
                                        float halfVec2X, float halfVec2Y,
                                        float maxZ, uint16 flags,
                                        float mirrorV, float normalX,
                                        float normalY, float normalZ) { // 0x6F43E8
    CMirrorAttributeZone& zone =
        aMirrorAttributeZones[NumMirrorAttributeZones++];
    FillZoneDef(zone.ZoneDef, pos, halfVec1X, halfVec1Y, minZ, halfVec2X,
                halfVec2Y, maxZ);
    zone.MirrorV = mirrorV;
    zone.MirrorNormalX = FloatToInt8(normalX * 100.0f);
    zone.MirrorNormalY = FloatToInt8(normalY * 100.0f);
    zone.MirrorNormalZ = FloatToInt8(normalZ * 100.0f);
    zone.Flags = static_cast<int8>(flags);
}

bool CCullZones::CamCloseInForPlayer() { // 0x6F44B4
    return CurrentFlags_Player & 1;
}
bool CCullZones::CamStairsForPlayer() { // 0x6F44C8
    return CurrentFlags_Player & 2;
}
bool CCullZones::Cam1stPersonForPlayer() { // 0x6F44DC
    return CurrentFlags_Player & 4;
}
bool CCullZones::NoPolice() { // 0x6F44F0
    return CurrentFlags_Player & 0x10;
}
bool CCullZones::PoliceAbandonCars() { // 0x6F4504
    return CurrentFlags_Player & 0x100;
}
bool CCullZones::InRoomForAudio() { // 0x6F4518
    return CurrentFlags_Camera & 0x200;
}
bool CCullZones::FewerCars() { // 0x6F452C
    return CurrentFlags_Player & 0x8000;
}
bool CCullZones::FewerPeds() { // 0x6F4540
    return CurrentFlags_Player & 0x400;
}
bool CCullZones::DoINeedToLoadCollision() { // 0x6F4554
    return CurrentFlags_Player & 0x40;
}
bool CCullZones::CamNoRain() { // 0x6F4568
    return CurrentFlags_Camera & 8;
}
bool CCullZones::PlayerNoRain() { // 0x6F457C
    return CurrentFlags_Player & 8;
}
bool CCullZones::DoExtraAirResistanceForPlayer() { // 0x6F4590
    return CurrentFlags_Player & 0x4000;
}
