#pragma once

#include "../../core/Types.h"

// CWorldScan — Renderer/worldscan.cpp in the original (DWARF
// worldscan.h:19, byte_size 0x01: empty class, both members
// static). Both ledger symbols reimplemented in WorldScan.cpp
// from the arm64 disassembly of the locked target build
// (SHA-256 12527bfd...): ScanWorld 0x6F31F0 (2160 bytes),
// SetExtraRectangleToScan 0x6F3A60 (272 bytes).
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// No canonical header owned CWorldScan before this batch.
// RwV2d is only forward-declared here: several Renderer/Fx
// headers already define their own `struct RwV2d { float x, y; }`
// (CustomBuildingDNPipeline.h, GrassRenderer.h, ...), so a
// definition here would collide when headers are combined;
// WorldScan.cpp and the test complete the type locally. The
// mangling only needs the name (TERAMATI, ledger).
//
// File-scope globals (TERAMATI, nm -S on the target):
//   NumExtraBlocks 0xD2193C, size 4
//   ExtraBlocksX   0xD21940, size 0x10 (int32[4])
//   ExtraBlocksY   0xD21950, size 0x10 (int32[4])
// Neither function bounds-checks against the 4 entries
// (TERAMATI): SetExtraRectangleToScan appends at
// NumExtraBlocks unconditionally, so queueing more than 4
// blocks overruns into the neighbouring globals in the
// original. Callers are expected to stay within 4 (INFERENSI;
// the caller contract itself is BELUM TERBUKTI).
//
// Quirks preserved (TERAMATI, details in WorldScan.cpp):
// - ScanWorld removes exact-duplicate points in place in the
//   caller's array (first copy kept), reorders the rest by
//   polar angle around the lowest-y point into a fixed local
//   buffer of 5 points (stack sp+0x20..0x48, 5 used-flags),
//   then scanline-fills integer (x, y) blocks via callback.
//   More than 5 distinct points overrun that buffer in the
//   original; the fixed size is kept here.
// - Fewer than 3 ordered points returns early WITHOUT
//   flushing or clearing the extra blocks.
// - Blocks already queued via SetExtraRectangleToScan that
//   the scanline also emits are removed from the queue (so
//   they are not emitted twice); after a removal the queue
//   scan resumes at index 5, skipping indices 0..4, so a
//   duplicate queued at a low index can survive and still be
//   emitted by the final flush. Remaining queued blocks are
//   emitted after the scan and NumExtraBlocks is reset to 0.
// - SetExtraRectangleToScan(minX, maxX, minY, maxY) queues
//   x in [floor(minX), ceil(maxX)), y in [floor(minY),
//   ceil(maxY)) (parameter names INFERENSI from the stores:
//   the first range goes to ExtraBlocksX, the second to
//   ExtraBlocksY); an empty x range queues nothing, an empty
//   y range still walks x but queues nothing.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Core/WaterLevel.cpp and tests/test_water_level.cpp call
//   ScanWorld through a wrong asm alias
//   (_ZN10CWorldScan9ScanWorldEPK9CVector2DiPFviiE, const
//   CVector2D*) that does not exist in the target; the real
//   symbol takes RwV2d*. tests/collision_stubs.cpp weak-stubs
//   both spellings; the strong definition here wins for the
//   real one.
// - Core/Renderer.cpp declares its own local RwV2d and an
//   ext_ScanWorld asm alias for the real symbol.

struct RwV2d;

class CWorldScan {
public:
    static void ScanWorld(RwV2d* points, int32 count,
                          void (*callback)(int32, int32));
    static void SetExtraRectangleToScan(float minX, float maxX,
                                        float minY, float maxY);
};

VALIDATE_SIZE(CWorldScan, 0x1);

extern int32 NumExtraBlocks;
extern int32 ExtraBlocksX[4];
extern int32 ExtraBlocksY[4];
