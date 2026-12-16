#include "StuntJumpManagerSaveLoad.h"

#include <cstdlib>
#include <cstring>

// Reimplemented from arm64 disassembly of the locked target build:
//   CStuntJumpManager::Save 0x581440, ::Load 0x5814F8.
// Externals (TERAMATI via PLT/GOT relocations): malloc, free,
// memcpy (libc); CGenericGameStorage::_SaveDataToWorkBuffer
// 0x575490 / _LoadDataFromWorkBuffer 0x575588; globals
// CStuntJumpManager::m_iNumJumps 0xA058C4,
// mp_poolStuntJumps 0xA058A8. No other statics are touched:
// m_iNumCompleted, mp_Active, m_bActive, m_bHitReward, m_iTimer
// and m_jumpState are neither saved nor restored.
//
// Quirks kept (TERAMATI):
// - Both always return true; the bool results of the work-buffer
//   calls are ignored, and neither the pool pointer nor any
//   malloc result is null-checked.
// - Save writes m_iNumJumps as the record count but then writes
//   one record per OCCUPIED slot found by scanning a hardcoded
//   256 slots (not pool m_nSize), so count and records can
//   disagree in either direction, and occupied slots at indices
//   >= m_nSize (up to 255) are still written. Each record goes
//   through its own malloc(0x44)+memcpy+free round trip; the
//   count through malloc(4)+free. The pool pointer is reloaded
//   every iteration.
// - Load allocates each record's slot with the same inlined
//   CPool::New scan as AddOne (free index advances first, wraps
//   once, flag generation increments), appending to whatever is
//   already in the pool — existing slots are not cleared. When
//   the pool is full (or storage is null and the chosen index is
//   0) the element pointer is nullptr and _LoadDataFromWorkBuffer
//   is still called with it (the real one then memcpys into
//   nullptr unless storage has failed). Afterwards m_iNumJumps
//   is overwritten with the saved count even if fewer (or no)
//   slots were allocated, and even when the count is 0 or
//   negative (no records read then; the negative value is kept).
// - The count local is an uninitialised stack slot in the
//   original; if _LoadDataFromWorkBuffer writes nothing (e.g.
//   ms_bFailed) the value used is stack garbage there. It is
//   initialised to 0 here, a deliberate safe deviation in that
//   case only (BELUM TERBUKTI what the original reads).

namespace {

// Inlined CPool<CStuntJump>::New, same scan as AddOne
// (Control/StuntJumpManager.cpp) but yielding nullptr instead of
// -1 when the pool is full; the flag byte of a storage-null
// slot 0 is still consumed, exactly as in AddOne.
CStuntJump* AllocSlot() {
    CStuntJumpPool* pool = CStuntJumpManager::mp_poolStuntJumps;
    int32 index = pool->m_nFreeIndex;
    bool wrapped = false;
    for (;;) {
        ++index;
        if (index == pool->m_nSize) {
            pool->m_nFreeIndex = 0;
            if (wrapped)
                return nullptr;
            index = 0;
            wrapped = true;
        }
        pool->m_nFreeIndex = index;
        const int8 flag = static_cast<int8>(pool->m_aFlags[index]);
        if (flag >= 0)
            continue; // occupied
        pool->m_aFlags[index] = static_cast<uint8>(flag & 0x7F);
        const uint8 used = pool->m_aFlags[pool->m_nFreeIndex];
        pool->m_aFlags[pool->m_nFreeIndex] = static_cast<uint8>(
            (used & 0x80) | ((used + 1) & 0x7F));
        break;
    }
    return reinterpret_cast<CStuntJump*>(
        reinterpret_cast<char*>(pool->m_aStorage) +
        pool->m_nFreeIndex * sizeof(CStuntJump));
}

} // namespace

// 0x581440.
bool CStuntJumpManager::Save() {
    auto* count = static_cast<int32*>(std::malloc(4));
    *count = m_iNumJumps;
    CGenericGameStorage::_SaveDataToWorkBuffer(count, 4);
    std::free(count);
    for (int32 i = 0; i < 256; ++i) {
        CStuntJumpPool* pool = mp_poolStuntJumps;
        if (static_cast<int8>(pool->m_aFlags[i]) < 0)
            continue; // free slot
        const char* src =
            reinterpret_cast<const char*>(pool->m_aStorage) +
            i * sizeof(CStuntJump);
        void* record = std::malloc(sizeof(CStuntJump));
        std::memcpy(record, src, sizeof(CStuntJump));
        CGenericGameStorage::_SaveDataToWorkBuffer(
            record, static_cast<int32>(sizeof(CStuntJump)));
        std::free(record);
    }
    return true;
}

// 0x5814F8.
bool CStuntJumpManager::Load() {
    int32 count = 0; // uninitialised stack in the original (above)
    CGenericGameStorage::_LoadDataFromWorkBuffer(&count, 4);
    for (int32 i = 0; i < count; ++i) {
        CStuntJump* jump = AllocSlot();
        CGenericGameStorage::_LoadDataFromWorkBuffer(
            jump, static_cast<int32>(sizeof(CStuntJump)));
    }
    m_iNumJumps = count;
    return true;
}
