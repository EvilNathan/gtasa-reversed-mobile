#pragma once

#include "PlayerInfo.h" // canonical CPlayerInfo/CVector, fwd CVehicle/CEntity/CWanted

// PlayerFree — the 11 free functions of the original
// Core/player.cpp not yet reversed (ledger
// source_file_dwarf='Core/player.cpp', status != reversed),
// reimplemented in PlayerFree.cpp from the arm64 disassembly of
// the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims
// are TERAMATI (DWARF/disassembly/relocations) unless marked
// INFERENSI / BELUM TERBUKTI. Return types are DWARF
// (player.cpp decl lines in PlayerFree.cpp); parameter names
// are INFERENSI from use.
//
// Index rule (most functions): player < 0 resolves to
// CWorld::PlayerInFocus (uint8 at 0xBDCAE8), else player is
// used as-is into CWorld::Players[2] (0xBDC738, stride 0x1D8 =
// sizeof(CPlayerInfo)). No bounds check anywhere (quirk kept).
// The exceptions that index Players with the RAW argument are
// noted per function below — that asymmetry is TERAMATI and
// preserved, including Players[-1] reads for player == -1.
//
// Ped/vehicle fields are reached by raw offset in the .cpp
// (same practice as PlayerInfo.cpp): Peds/Ped.h cannot be
// included next to PlayerInfo.h (both define CPlayerPedData),
// and the offsets are the canonical ones from Ped.h /
// Vehicle.h / Physical.h / Placeable.h, noted at each use.

// 0x4EFDEC, size 104. Null when no ped or ped not in a vehicle
// (CPedFlags bInVehicle, byte +0x585 bit 0) — even if a remote
// vehicle exists. With includeRemote, a non-null
// Players[idx].pRemoteVehicle wins; otherwise (or when it is
// null) the ped's m_pMyVehicle (+0x708, may itself be null).
CVehicle* FindPlayerVehicle(int32 player, bool includeRemote);

// 0x4EFE54, size 84. The ped's vehicle only when its
// m_baseVehicleType (+0x734) == 6 (train, INFERENSI); null for
// no ped / not in vehicle / no vehicle / other base type.
CVehicle* FindPlayerTrain(int32 player);

// 0x4EFEA8, size 112. Position by value of the vehicle when in
// one (and m_pMyVehicle non-null), else of the ped; position is
// matrix translation (+0x30) when a matrix exists, else the
// simple-transform translation (+0x08). Null ped: (0,0,0).
CVector FindPlayerCoors(int32 player);

// 0x4F0378, size 68. Reference to m_vecMoveSpeed (+0x68,
// CPhysical) of the ped-or-vehicle entity. Quirk: no null-ped
// check (crashes like the original when pPed is null).
const CVector& FindPlayerSpeed(int32 player);

// 0x4F03BC, size 88. Player-in-focus only: ped exists, is in a
// vehicle, Players[focus].pRemoteVehicle exists and its
// m_vehicleType (+0x738) == 4 (plane, INFERENSI).
bool IsPlayerRemotePlane();

// 0x4F0414, size 64. Ped-or-vehicle entity (vehicle only when
// in-vehicle flag set and m_pMyVehicle non-null). Quirk: no
// null-ped check.
CEntity* FindPlayerEntity(int32 player);

// 0x4F0454, size 44. Players[idx].PlayerPedData.m_Wanted
// (+0x08). The ped itself is never dereferenced.
CWanted* FindPlayerWanted(int32 player);

// 0x4F0480, size 140. Reference to a position (matrix
// translation or transform translation, as FindPlayerCoors):
// TheCamera (0xBBA8D0) when CCarCtrl::
// bCarsGeneratedAroundCamera (0x97684D) is set; else
// Players[idx].pRemoteVehicle when non-null; else the vehicle
// of the PLAYER-IN-FOCUS ped (quirk: focus, not idx — TERAMATI
// umull on the un-resolved focus byte) when that ped is in a
// vehicle with m_pMyVehicle non-null; else Players[idx].pPed
// with NO null check (quirk: crashes on null ped, unlike the
// _NoSniperShift variant).
const CVector& FindPlayerCentreOfWorld(int32 player);

// 0x4F050C, size 156. As above, but with the opposite index
// quirks (all TERAMATI): the remote vehicle and the fallback
// ped are read from Players[player] RAW (player == -1 reads
// Players[-1]), while the in-vehicle check uses the resolved
// index; a null fallback ped returns the static NullVec
// (_ZL7NullVec at 0xBC3B00, zero) instead of crashing.
const CVector& FindPlayerCentreOfWorld_NoSniperShift(int32 player);

// 0x4F06C0, size 116. Heading of, in order: Players[player]
// RAW pRemoteVehicle; else the resolved player's vehicle when
// in one; else Players[player] RAW pPed (quirk: -1 reads
// Players[-1].pPed, no null check). With a matrix:
// atan2f(-matrix.xy, matrix.yy); else transform heading
// (+0x14).
float FindPlayerHeading(int32 player);

// 0x4F0734, size 60. Z of the player-in-focus ped's own
// position (vehicle ignored). Quirk: no null-ped check.
float FindPlayerHeight();
