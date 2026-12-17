#pragma once

#include "BaIntoGl.h" // dgGGlobals (RwRwDeviceGlobals) /
                      // RwMemoryFunctions / RwBool / RwError
                      // (canonical, via RwDevice.h/RwTexture.h)

// DataBlockCb — original RWMBR/SDK/driver/common/datblkcb.cpp
// (datblkcb.h). All 5 ledger symbols of that TU
// (0x239FC0..0x23A324) are reimplemented in DataBlockCb.cpp
// from the arm64 disassembly + DWARF of the locked target
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified before starting on the merged_jni_libs copy; the
// jniLibs copy on disk hashes differently but its disassembly
// of this TU is byte-identical — flagged for the coordinator).
// Status: reversed, NOT yet verified on device (verified only
// by Farhan after a real-device test). Claims are TERAMATI
// (ledger/disassembly/DWARF/nm/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// RwErrorSet/_rwerror are canonically declared in
// RwErrorFree.h (baerr.cpp), but that header cannot be
// included next to BaIntoGl.h (both define RwError), so they
// are redeclared below with identical mangling; dedupe at
// integration. Allocation goes through dgGGlobals.memFuncs
// (+0x08 of RwRwDeviceGlobals, plain symbol dgGGlobals at
// 0x8900F8, TERAMATI via GOT relocation): rwmalloc +0x00,
// rwfree +0x08, rwrealloc +0x10. No function null-checks
// dgGGlobals.memFuncs or the mgr argument.
//
// Model (TERAMATI): dataBlocks is a byte arena of blocks,
// each block is { void (*callback)(void*); uint8 payload[] }
// with the callback at the block offset recorded in
// dataBlockOffsets[] and the payload 8 bytes later.
// CreateBlock bump-allocates (dataBlocksLevel), RecallBlocks
// invokes every callback with its payload pointer,
// EmptyBlocks resets the bump level (keeping the arena for
// reuse, shrinking it occasionally — see below).
//
// Quirks preserved (TERAMATI, details in DataBlockCb.cpp):
// - Block size is (size + 15) & ~7 in wrapping uint32
//   arithmetic (8-byte callback header + payload rounded up
//   to 8; size 0 still consumes 8, huge sizes wrap small).
//   The payload is not zeroed; a null callback is stored
//   as-is and would be called by RecallBlocks.
// - Arena growth is exact-fit: dataBlocksSize becomes
//   level + alignedSize, no slack. The offsets array grows
//   by exactly 5 entries at a time. If the offsets growth
//   fails after the arena growth succeeded, the arena growth
//   stays committed but level/numDataBlockEntries do not
//   advance. Every allocation failure reports
//   RwError{0, _rwerror(0x80000013, byteSize)} and returns
//   nullptr.
// - RecallBlocks: only rwDIRFIFO (1) walks forward; every
//   other direction value (rwDIRNADIR, rwDIRLIFO, garbage)
//   walks in reverse. It clears nothing, returns the mgr,
//   caches the entry count and offsets pointer but reloads
//   dataBlocks on every iteration (a callback swapping
//   mgr->dataBlocks affects later callbacks).
// - EmptyBlocks tracks peakLevel = max(peakLevel, level)
//   (unsigned), then sampleNum = (sampleNum + 1) & 0x3F.
//   Only when sampleNum wraps to 0 (every 64th call) may it
//   shrink: if dataBlocksSize > peakLevel + peakLevel/2
//   (unsigned, wrapping) it reallocs the arena down to
//   peakLevel exactly, or frees it outright when peakLevel
//   is 0. A failed shrink realloc is silent: buffer and
//   size stay, but peakLevel is still reset to 0. Level and
//   entry count are reset on every call; callbacks are not
//   invoked and the offsets array is kept.
// - Destroy frees dataBlocks, then dataBlockOffsets, then
//   the mgr itself, always returns TRUE, and clears only
//   dataBlocks/dataBlocksSize/dataBlockOffsets/
//   dataBlockOffsetSize/numDataBlockEntries along the way
//   (dataBlocksLevel, sampleNum, peakLevel are left as-is
//   in the freed struct).

// baerr.cpp API (canonical declarations in RwErrorFree.h;
// see header note). _rwerror returns its code unchanged.
RwError* RwErrorSet(RwError* code); // 0x27D274
int32 _rwerror(int32 code, ...);    // 0x27D308

// RwRecallDirection (datblkcb.h:26, DWARF enumerators).
enum RwRecallDirection : int32 {
    rwDIRNADIR = 0,
    rwDIRFIFO = 1,
    rwDIRLIFO = 2,
    rwRECALLDIRECTIONFORCEENUMSIZEINT = 2147483647,
};

// RwDataBlockMgr (datblkcb.h:38, size 0x28, DWARF members).
struct RwDataBlockMgr {
    uint8* dataBlocks;          // 0x00 :41 block arena
    uint32 dataBlocksSize;      // 0x08 :42 arena capacity
    uint32 dataBlocksLevel;     // 0x0C :43 bump offset
    uint32* dataBlockOffsets;   // 0x10 :45 block offsets
    uint32 dataBlockOffsetSize; // 0x18 :46 offsets capacity
    uint32 numDataBlockEntries; // 0x1C :47 live blocks
    uint32 sampleNum;           // 0x20 :49 Empty counter & 0x3F
    uint32 peakLevel;           // 0x24 :50 peak level sample
};
VALIDATE_SIZE(RwDataBlockMgr, 0x28);
VALIDATE_OFFSET(RwDataBlockMgr, dataBlocks, 0x00);
VALIDATE_OFFSET(RwDataBlockMgr, dataBlocksSize, 0x08);
VALIDATE_OFFSET(RwDataBlockMgr, dataBlocksLevel, 0x0C);
VALIDATE_OFFSET(RwDataBlockMgr, dataBlockOffsets, 0x10);
VALIDATE_OFFSET(RwDataBlockMgr, dataBlockOffsetSize, 0x18);
VALIDATE_OFFSET(RwDataBlockMgr, numDataBlockEntries, 0x1C);
VALIDATE_OFFSET(RwDataBlockMgr, sampleNum, 0x20);
VALIDATE_OFFSET(RwDataBlockMgr, peakLevel, 0x24);

// ---- datblkcb.cpp API (addresses/sizes TERAMATI) ---------------
// rwmalloc(0x28) + zero; failure reports 0x80000013/0x28.
RwDataBlockMgr* _rwDataBlockMgrCreate(); // 0x239FC0, 104, :56
// Frees arena, offsets, mgr (in that order); returns TRUE.
RwBool _rwDataBlockMgrDestroy(RwDataBlockMgr* mgr); // 0x23A028, 128, :91
// Bump-allocates a block, stores callback at its head,
// returns the payload pointer (block + 8) or nullptr.
void* _rwDataBlockMgrCreateBlock(
    RwDataBlockMgr* mgr, uint32 size,
    void (*callback)(void*)); // 0x23A0A8, 332, :125
// Calls every live block's callback with its payload;
// FIFO only for rwDIRFIFO, reverse otherwise; returns mgr.
RwDataBlockMgr* _rwDataBlockMgrRecallBlocks(
    RwDataBlockMgr* mgr, RwRecallDirection direction); // 0x23A1F4, 132, :215
// Resets level/count; every 64th call may shrink the arena
// to peakLevel (see header note); returns mgr.
RwDataBlockMgr* _rwDataBlockMgrEmptyBlocks(
    RwDataBlockMgr* mgr); // 0x23A278, 172, :255
