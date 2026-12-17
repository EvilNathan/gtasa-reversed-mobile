// DataBlockCb — RWMBR/SDK/driver/common/datblkcb.cpp, 5/5
// ledger symbols. See DataBlockCb.h for layouts and quirks.
// All branch conditions, comparison signedness (all unsigned
// here) and update order below mirror the arm64 disassembly
// (TERAMATI).
#include "DataBlockCb.h"

#include <cstring>

namespace {

// Shared allocation-failure tail of Create/CreateBlock:
// RwError{0, _rwerror(0x80000013, byteSize)} via RwErrorSet,
// then nullptr. byteSize is the full size_t request
// (TERAMATI: x1 at the shared error path).
void* AllocFail(unsigned long byteSize) {
    RwError error{0, _rwerror(static_cast<int32>(0x80000013u),
                              byteSize)};
    RwErrorSet(&error);
    return nullptr;
}

} // namespace

// 0x239FC0 (datblkcb.cpp:56)
RwDataBlockMgr* _rwDataBlockMgrCreate() {
    auto* mgr = static_cast<RwDataBlockMgr*>(
        dgGGlobals.memFuncs->rwmalloc(0x28));
    if (!mgr)
        return static_cast<RwDataBlockMgr*>(AllocFail(0x28));
    std::memset(mgr, 0, 0x28);
    return mgr;
}

// 0x23A028 (datblkcb.cpp:91): dataBlocksSize is cleared
// between the two frees; dataBlocksLevel/sampleNum/
// peakLevel are never cleared (quirk, mgr is freed anyway).
RwBool _rwDataBlockMgrDestroy(RwDataBlockMgr* mgr) {
    if (mgr->dataBlocks) {
        dgGGlobals.memFuncs->rwfree(mgr->dataBlocks);
        mgr->dataBlocks = nullptr;
    }
    uint32* offsets = mgr->dataBlockOffsets;
    mgr->dataBlocksSize = 0;
    if (offsets) {
        dgGGlobals.memFuncs->rwfree(offsets);
        mgr->dataBlockOffsets = nullptr;
    }
    mgr->dataBlockOffsetSize = 0;
    mgr->numDataBlockEntries = 0;
    dgGGlobals.memFuncs->rwfree(mgr);
    return 1;
}

// 0x23A0A8 (datblkcb.cpp:125)
void* _rwDataBlockMgrCreateBlock(RwDataBlockMgr* mgr, uint32 size,
                                 void (*callback)(void*)) {
    // 8-byte callback header + payload rounded up to 8,
    // wrapping uint32 arithmetic (quirk).
    uint32 aligned = (size + 15u) & ~7u;
    if (mgr->dataBlocksLevel + aligned > mgr->dataBlocksSize) {
        uint32 need = mgr->dataBlocksLevel + aligned;
        uint8* blocks = mgr->dataBlocks
            ? static_cast<uint8*>(dgGGlobals.memFuncs->rwrealloc(
                  mgr->dataBlocks, need))
            : static_cast<uint8*>(
                  dgGGlobals.memFuncs->rwmalloc(need));
        if (!blocks)
            return AllocFail(need);
        mgr->dataBlocks = blocks;
        mgr->dataBlocksSize = mgr->dataBlocksLevel + aligned;
    }
    if (mgr->numDataBlockEntries >= mgr->dataBlockOffsetSize) {
        // Grow by exactly 5 entries; byte size computed as
        // (uint32)(cap + 5) << 2 in 64 bits (TERAMATI).
        unsigned long byteSize =
            static_cast<unsigned long>(mgr->dataBlockOffsetSize + 5u)
            << 2;
        uint32* offsets = mgr->dataBlockOffsets
            ? static_cast<uint32*>(dgGGlobals.memFuncs->rwrealloc(
                  mgr->dataBlockOffsets, byteSize))
            : static_cast<uint32*>(
                  dgGGlobals.memFuncs->rwmalloc(byteSize));
        if (!offsets)
            return AllocFail(byteSize);
        mgr->dataBlockOffsets = offsets;
        mgr->dataBlockOffsetSize += 5;
    }
    mgr->dataBlockOffsets[mgr->numDataBlockEntries] =
        mgr->dataBlocksLevel;
    uint8* block = mgr->dataBlocks + mgr->dataBlocksLevel;
    *reinterpret_cast<void (**)(void*)>(block) = callback;
    mgr->numDataBlockEntries += 1;
    mgr->dataBlocksLevel += aligned;
    return block + 8;
}

// 0x23A1F4 (datblkcb.cpp:215): count and offsets pointer are
// cached, dataBlocks is reloaded every iteration (TERAMATI).
RwDataBlockMgr* _rwDataBlockMgrRecallBlocks(
    RwDataBlockMgr* mgr, RwRecallDirection direction) {
    uint32 num = mgr->numDataBlockEntries;
    uint32* offsets = mgr->dataBlockOffsets;
    if (direction == rwDIRFIFO) {
        for (uint32 i = 0; i < num; ++i) {
            uint8* block = mgr->dataBlocks + *offsets++;
            auto callback =
                *reinterpret_cast<void (**)(void*)>(block);
            callback(block + 8);
        }
    } else if (num != 0) {
        // Every non-FIFO value walks in reverse (quirk).
        offsets += num - 1;
        for (uint32 i = 0; i < num; ++i) {
            uint8* block = mgr->dataBlocks + *offsets--;
            auto callback =
                *reinterpret_cast<void (**)(void*)>(block);
            callback(block + 8);
        }
    }
    return mgr;
}

// 0x23A278 (datblkcb.cpp:255)
RwDataBlockMgr* _rwDataBlockMgrEmptyBlocks(RwDataBlockMgr* mgr) {
    if (mgr->dataBlocksLevel > mgr->peakLevel)
        mgr->peakLevel = mgr->dataBlocksLevel;
    mgr->sampleNum = (mgr->sampleNum + 1) & 0x3F;
    if (mgr->sampleNum == 0) {
        uint32 peak = mgr->peakLevel;
        if (mgr->dataBlocksSize > peak + (peak >> 1)) {
            if (peak != 0) {
                uint8* blocks =
                    static_cast<uint8*>(dgGGlobals.memFuncs->rwrealloc(
                        mgr->dataBlocks, peak));
                if (blocks) {
                    mgr->dataBlocks = blocks;
                    mgr->dataBlocksSize = mgr->peakLevel;
                }
                // Failed shrink: silent, buffer/size kept.
            } else {
                dgGGlobals.memFuncs->rwfree(mgr->dataBlocks);
                mgr->dataBlocks = nullptr;
                mgr->dataBlocksSize = mgr->peakLevel; // 0
            }
        }
        mgr->peakLevel = 0;
    }
    mgr->dataBlocksLevel = 0;
    mgr->numDataBlockEntries = 0;
    return mgr;
}
