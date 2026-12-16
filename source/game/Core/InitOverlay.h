#pragma once

#include "../../core/Types.h"

// InitOverlay — the 8 free functions of the original
// Core/Init_overlay.cpp not yet reversed (ledger
// source_file_dwarf = Core/Init_overlay.cpp, status unmapped /
// wrapper-known), reimplemented in InitOverlay.cpp from the
// arm64 disassembly of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the build-intermediates copy; the samptest
// jniLibs copy is patched and hashes differently). The
// CGame/CCamera/CFont/CHud/... members of that TU are already
// reversed in their canonical files. Status: reversed, NOT
// verified on device. Claims are TERAMATI (disassembly/DWARF/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// RwCamera/RpWorld stay incomplete here: their canonical
// layouts live in Renderer/RwWorldObj.h, which cannot be
// included next to the canonical Core headers InitOverlay.cpp
// uses (duplicate RwV3d/RwRGBA/RwRaster; dedupe at
// integration). InitOverlay.cpp reaches RwCamera frame (+0x08),
// frameBuffer (+0x80), zBuffer (+0x88) and RpLight
// object.flags (+0x02) by byte offset (TERAMATI; layouts in
// RwWorldObj.h: RwCamera size 0x1B0, RpLight size 0x68,
// RpWorld size 0xA8).
//
// Integration conflicts (coordinator's call, not done here):
//  - Core/Game.cpp declares CameraCreate/LightsCreate/
//    ValidateVersion/InitModelIndices as file-local EXT aliases
//    (LightsCreate typed void(void*)); drop those and include
//    this header there. Core/MainFree.h declares
//    Initialise3D as RwBool (int32, same mangling/ABI).
//  - Renderer/Lights.h declares pAmbient/pDirect/
//    pExtraDirectionals (defined in Lights.cpp); InitOverlay.cpp
//    re-declares them extern because Lights.h cannot be
//    included next to RwWorldObj.h/Core headers.

struct RwCamera; // bacamera.h, size 0x1B0 (RwWorldObj.h)
struct RpWorld;  // baworld.h, size 0xA8 (RwWorldObj.h)

// 0x55B648, size 32, decl Init_overlay.cpp:224 (DWARF return
// RwBool). Returns 0 without touching CGame when
// RsRwInitialize(param) returns 0; otherwise returns
// CGame::InitialiseRenderWare() masked to one bit (TERAMATI).
int32 Initialise3D(void* param);

// 0x55B838, size 36, decl :424. Initialise3D(nullptr) inlined
// (result discarded), then srand(RsTimer()) as a tail call
// (TERAMATI).
void GameInit();

// 0x55B85C, size 284, decl :458. Opens
// "models\coll\peds.col" ("rb"), seeks to offset 100 and reads
// up to 128 bytes spaced 100 apart (Seek(+99, SEEK_CUR) after
// each), subtracting 0x17 from every byte; a raw 0x17 byte
// stops the loop (and becomes NUL). The decoded text must
// start with "grandtheftauto3" (strncmp 15); then
// strncpy(version_name, text + 15, 0x40) — version_name is
// exactly 0x40 bytes (0xBC278A), so it may stay unterminated —
// and the file is closed. Quirks (TERAMATI): Seek/ReadBytes
// results are ignored; on open failure or prefix mismatch it
// shows LoadingScreen("Invalid version", nullptr, nullptr)
// and spins forever (b .), never closing the file.
void ValidateVersion();

// 0x55B978, size 184, decl :1540 (DWARF return RwCamera*;
// parameter names INFERENSI). RwCameraCreate + RwFrameCreate +
// _rwObjectHasFrameSetFrame, frameBuffer raster
// RwRasterCreate(w, h, 0, 2) and, when createZBuffer != 0,
// zBuffer RwRasterCreate(w, h, 0, 1). Success requires frame,
// frameBuffer and *frameBuffer (raster parent word) non-null,
// plus zBuffer and *zBuffer when requested. Quirk (TERAMATI):
// every failure — including RwCameraCreate itself returning
// null — goes through CameraDestroy(camera) and returns
// nullptr, so CameraDestroy(nullptr) is called.
RwCamera* CameraCreate(int32 width, int32 height,
                       int32 createZBuffer);

// 0x55BDCC, size 544, decl :1610 (DWARF return RpWorld*).
// Null world returns nullptr untouched. Otherwise creates
// pAmbient (RpLightCreate(2), flags byte +0x02 = 1, colour
// {0.25, 0.25, 0.2}), pDirect (type 1, flags = 1, colour
// {1, 0.85, 0.45}, radius 2, frame rotated 160 degrees about
// axis {1, 1, 0} with combine type 1), adds both to the world
// (ambient first), then pExtraDirectionals[0..2] (type 1,
// flags = 0, colour {1, 0.5, 0}, radius 2, framed, added one
// by one). Returns world. Quirks (TERAMATI): no RpLightCreate
// result is null-checked before the flags write, and the
// colour alpha passed to RpLightSetColor is uninitialised
// stack in all five calls.
RpWorld* LightsCreate(RpWorld* world);

// 0x55C2BC, size 8, decl :646 (DWARF return bool): returns
// true, does nothing else (TERAMATI).
bool DoHaspChecks();

// 0x55E6D0, size 1400, decl :4276. Sets 116 MI_*/MODELID_*
// uint16 model-index globals to 0xFFFF, in the exact order of
// the table in InitOverlay.cpp (TERAMATI via GOT relocations).
// Note it does NOT reset every index MatchAllModelStrings
// later resolves (e.g. MI_FENCE/MI_FENCE2/MI_BUOY are absent).
void InitModelIndices();

// 0x55F48C, size 184, decl :1106. Opens "playercoords.txt"
// ("r"); missing file is a silent no-op. Otherwise
// sscanf(CFileLoader::LoadLine(file), "%f%f%f", &x, &y, &z)
// must parse exactly 3 floats and CWorld::Players[0].pPed
// must be non-null; then CStreaming::LoadScene(coords) runs
// and the ped position is written in place (m_pMat->pos at
// matrix +0x30 when a matrix exists, else m_transform pos at
// ped +0x08; CPlaceable::SetPosn inlined, TERAMATI). The file
// is closed on every path that opened it.
void ReadPlayerCoordsFile();
