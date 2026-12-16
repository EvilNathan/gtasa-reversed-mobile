#pragma once

// CCheckpoint::Render (0x6E8314, 1204 bytes, ledger class
// CCheckpoint, 1 symbol) reimplemented in Checkpoint.cpp from
// the arm64 disassembly of the locked target build
// (libGTASA.so SHA-256 12527bfd...). Status: reversed, NOT yet
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The canonical CCheckpoint definition (DWARF specialfx.h:364,
// size 0x38, VALIDATE_SIZE/OFFSET for every member) already
// lives in Control/Checkpoints.h, so it is reused here instead
// of duplicated (ponytail). That header also declares Render().
//
// Integration conflicts (do not edit those files from here):
// - Renderer/3dMarkers.h and Renderer/Sprite.h each define
//   their own RwRGBA, so they cannot be included next to
//   Control/Checkpoints.h (which pulls RwRGBA from
//   Renderer/PostEffects.h); Checkpoint.cpp reaches
//   C3dMarkers::PlaceMarker / ms_directionArrows and the
//   CSprite functions through asm-labelled externals with
//   identical mangling instead.
// - tests/test_checkpoints.cpp defines a strong recording
//   CCheckpoint::Render stub (written when Render was
//   unmapped); it will duplicate this definition if linked
//   together and must be dropped at integration.
// - Renderer/SpecialFX.cpp reaches Render via an asm alias
//   (ext_Checkpoint_Render); replace with this header.

#include "../Control/Checkpoints.h" // CCheckpoint (canonical)
