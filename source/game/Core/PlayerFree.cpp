#include "PlayerFree.h"

#include "Entity.h" // canonical CPlaceable/CMatrix layout (m_transform/m_pMat)

#include <cmath>
#include <cstddef>

// PlayerFree — reimplemented from the arm64 disassembly of the
// locked target build (SHA-256 12527bfd...c6af11), functions at
// 0x4EFDEC..0x4EFEF4, 0x4F0378..0x4F0770. DWARF decl lines in
// player.cpp: FindPlayerCoors 1465, FindPlayerSpeed 1489,
// IsPlayerRemotePlane 1533, FindPlayerEntity 1554,
// FindPlayerTrain 1578, FindPlayerWanted 1609,
// FindPlayerCentreOfWorld 1622,
// FindPlayerCentreOfWorld_NoSniperShift 1653,
// FindPlayerHeading 1705, FindPlayerHeight 1721
// (FindPlayerVehicle's abstract origin was not read; its
// CVehicle* return is TERAMATI from the body and every caller
// declaration in-tree). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Quirks are kept as-is (see PlayerFree.h).
//
// Data globals are reached through asm-labelled aliases with
// the original mangled names (addresses TERAMATI from GOT
// relocations). Ped/vehicle fields use raw offsets — the
// canonical Ped.h/Vehicle.h/Physical.h offsets — because
// Ped.h's CPlayerPedData collides with PlayerInfo.h's.

extern CPlayerInfo ext_Players[] asm("_ZN6CWorld7PlayersE"); // 0xBDC738
extern uint8 ext_PlayerInFocus asm("_ZN6CWorld13PlayerInFocusE"); // 0xBDCAE8
extern bool ext_bCarsGeneratedAroundCamera
    asm("_ZN8CCarCtrl26bCarsGeneratedAroundCameraE"); // 0x97684D
extern char ext_TheCamera[] asm("TheCamera");         // 0xBBA8D0

namespace {

// _ZL7NullVec at 0xBC3B00 (.bss, zero; internal linkage in the
// original too). Whether anything ever writes it is
// BELUM TERBUKTI; it is only returned by
// FindPlayerCentreOfWorld_NoSniperShift in this TU.
const CVector NullVec{0.0f, 0.0f, 0.0f};

template <typename T>
T& Field(void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}

// player < 0 -> player in focus, else player (TERAMATI csel).
int32 Resolve(int32 player) {
    return player < 0 ? ext_PlayerInFocus : player;
}

// CPedFlags bInVehicle: byte +0x585 bit 0 (Ped.h m_nPedFlags
// at 0x584, bInVehicle is bit 8 of its first word).
bool InVehicle(const void* ped) {
    return (Field<uint8>(const_cast<void*>(ped), 0x585) & 1) != 0;
}
// Ped.h m_pMyVehicle.
CVehicle* MyVehicle(const void* ped) {
    return Field<CVehicle*>(const_cast<void*>(ped), 0x708);
}
// Vehicle.h m_baseVehicleType / m_vehicleType.
int32 BaseVehicleType(const void* vehicle) {
    return Field<int32>(const_cast<void*>(vehicle), 0x734);
}
int32 VehicleType(const void* vehicle) {
    return Field<int32>(const_cast<void*>(vehicle), 0x738);
}

// Position reference: matrix translation (CMatrix tx/ty/tz at
// +0x30) when m_pMat exists, else m_transform.m_translate
// (Placeable.h: m_transform +0x08, m_pMat +0x18). No null
// check, as in the original.
const CVector& PosRef(void* entity) {
    CPlaceable* placeable = reinterpret_cast<CPlaceable*>(entity);
    return placeable->m_pMat
               ? Field<CVector>(placeable->m_pMat, 0x30)
               : placeable->m_transform.m_translate;
}

// Ped-or-its-vehicle entity (vehicle only when the in-vehicle
// flag is set and m_pMyVehicle is non-null).
void* PedOrVehicle(void* ped) {
    if (InVehicle(ped)) {
        if (CVehicle* vehicle = MyVehicle(ped))
            return vehicle;
    }
    return ped;
}

// The in-vehicle vehicle of a possibly-null ped, else nullptr
// (the CentreOfWorld middle step).
CVehicle* CheckedVehicle(void* ped) {
    if (ped && InVehicle(ped))
        return MyVehicle(ped);
    return nullptr;
}

} // namespace

// 0x4EFDEC.
CVehicle* FindPlayerVehicle(int32 player, bool includeRemote) {
    const int32 idx = Resolve(player);
    void* ped = ext_Players[idx].pPed;
    if (!ped || !InVehicle(ped))
        return nullptr;
    if (includeRemote) {
        if (CVehicle* remote = ext_Players[idx].pRemoteVehicle)
            return remote;
    }
    return MyVehicle(ped);
}

// 0x4EFE54.
CVehicle* FindPlayerTrain(int32 player) {
    void* ped = ext_Players[Resolve(player)].pPed;
    if (!ped || !InVehicle(ped))
        return nullptr;
    CVehicle* vehicle = MyVehicle(ped);
    if (!vehicle)
        return nullptr;
    return BaseVehicleType(vehicle) == 6 ? vehicle : nullptr;
}

// 0x4EFEA8.
CVector FindPlayerCoors(int32 player) {
    void* ped = ext_Players[Resolve(player)].pPed;
    if (!ped)
        return CVector{0.0f, 0.0f, 0.0f};
    return PosRef(PedOrVehicle(ped));
}

// 0x4F0378. No null-ped check (quirk kept). Physical.h
// m_vecMoveSpeed at +0x68.
const CVector& FindPlayerSpeed(int32 player) {
    void* ped = ext_Players[Resolve(player)].pPed;
    return Field<CVector>(PedOrVehicle(ped), 0x68);
}

// 0x4F03BC.
bool IsPlayerRemotePlane() {
    const uint8 focus = ext_PlayerInFocus;
    void* ped = ext_Players[focus].pPed;
    if (!ped || !InVehicle(ped))
        return false;
    CVehicle* remote = ext_Players[focus].pRemoteVehicle;
    if (!remote)
        return false;
    return VehicleType(remote) == 4;
}

// 0x4F0414. No null-ped check (quirk kept).
CEntity* FindPlayerEntity(int32 player) {
    void* ped = ext_Players[Resolve(player)].pPed;
    return reinterpret_cast<CEntity*>(PedOrVehicle(ped));
}

// 0x4F0454.
CWanted* FindPlayerWanted(int32 player) {
    return ext_Players[Resolve(player)].PlayerPedData.m_Wanted;
}

// 0x4F0480. Middle step uses the player-in-focus ped even
// when player names the other slot (quirk kept); fallback ped
// is not null-checked (quirk kept).
const CVector& FindPlayerCentreOfWorld(int32 player) {
    if (ext_bCarsGeneratedAroundCamera)
        return PosRef(ext_TheCamera);
    const int32 idx = Resolve(player);
    if (CVehicle* remote = ext_Players[idx].pRemoteVehicle)
        return PosRef(remote);
    if (CVehicle* vehicle =
            CheckedVehicle(ext_Players[ext_PlayerInFocus].pPed))
        return PosRef(vehicle);
    return PosRef(ext_Players[idx].pPed);
}

// 0x4F050C. Remote vehicle and fallback ped use the RAW
// player index (quirk kept: -1 reads Players[-1]); the
// in-vehicle step uses the resolved index; null fallback ped
// yields NullVec.
const CVector& FindPlayerCentreOfWorld_NoSniperShift(int32 player) {
    if (ext_bCarsGeneratedAroundCamera)
        return PosRef(ext_TheCamera);
    if (CVehicle* remote = ext_Players[player].pRemoteVehicle)
        return PosRef(remote);
    if (CVehicle* vehicle =
            CheckedVehicle(ext_Players[Resolve(player)].pPed))
        return PosRef(vehicle);
    void* ped = ext_Players[player].pPed;
    if (!ped)
        return NullVec;
    return PosRef(ped);
}

// 0x4F06C0. Remote vehicle and fallback ped use the RAW
// player index (quirk kept); atan2f is the real libm PLT call
// (0x21C930) of the original.
float FindPlayerHeading(int32 player) {
    void* entity = ext_Players[player].pRemoteVehicle;
    if (!entity) {
        entity = CheckedVehicle(ext_Players[Resolve(player)].pPed);
        if (!entity)
            entity = ext_Players[player].pPed;
    }
    CPlaceable* placeable = reinterpret_cast<CPlaceable*>(entity);
    if (placeable->m_pMat)
        return ::atan2f(-placeable->m_pMat->xy,
                        placeable->m_pMat->yy);
    return placeable->m_transform.m_heading;
}

// 0x4F0734. Focus ped only, vehicle ignored, no null check
// (quirks kept).
float FindPlayerHeight() {
    return PosRef(ext_Players[ext_PlayerInFocus].pPed).z;
}
