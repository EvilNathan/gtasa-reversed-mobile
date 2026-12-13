// Host tests for CMemoryMgr. Links the real MemoryMgr.cpp and
// MemoryHeap.cpp (both reversed); CFileMgr/CTimer are reversed
// elsewhere, so they get weak stubs here, and PC_Scratch is
// provided as the external the scratch pad is carved from.
//
// InternalMalloc, GetLargestFreeBlock and GetSizeOfHoles are not
// exercised: the main/small heaps are never initialised in the
// locked build (CMemoryHeap::Init's only caller is
// InitScratchPad), so those paths fault on zeroed free lists in
// the original too (TERAMATI; BELUM TERBUKTI on device).
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "../source/game/Animation/MemoryHeap.h"
#include "../source/game/Core/MemoryMgr.h"
#include "../source/game/Core/Timer.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- external stubs -----------------------------------------------------
char PC_Scratch[0x10000];
int32 memMoved = 0;

__attribute__((weak)) unsigned long long
CFileMgr::OpenFileForWriting(const char*) {
    return 0;
}
__attribute__((weak)) void CFileMgr::Write(unsigned long long, char*,
                                           int32) {}
__attribute__((weak)) void CFileMgr::CloseFile(unsigned long long) {}
__attribute__((weak)) void CTimer::Stop() {}
__attribute__((weak)) void CTimer::Update() {}

int main() {
    // Empty/identity functions.
    CMemoryMgr::Init();
    CMemoryMgr::Shutdown();
    CMemoryMgr::LockScratchPad();
    CMemoryMgr::ReleaseScratchPad();
    CMemoryMgr::PrintFrequencies();
    CMemoryMgr::SetRestrictMemoryMove(true);
    CMemoryMgr::SetRestrictMemoryMove(false);
    int dummy = 0;
    void* other = nullptr;
    CHECK(CMemoryMgr::MoveMemory(&dummy) == &dummy);
    CHECK(CMemoryMgr::MoveMemory(&dummy, &other, 16) == &dummy);

    // Public allocation goes straight to libc.
    char* p = static_cast<char*>(CMemoryMgr::Malloc(64));
    CHECK(p != nullptr);
    std::memset(p, 0xAB, 64);
    p = static_cast<char*>(CMemoryMgr::Realloc(p, 128));
    CHECK(p != nullptr && static_cast<uint8>(p[63]) == 0xAB);
    CMemoryMgr::Free(p);
    CMemoryMgr::Free(nullptr);
    char* z = static_cast<char*>(CMemoryMgr::Calloc(16, 4));
    CHECK(z != nullptr);
    for (int i = 0; i < 64; ++i)
        CHECK(z[i] == 0);
    CMemoryMgr::Free(z);

    // MallocAlign/FreeAlign round-trip.
    void* a = CMemoryMgr::MallocAlign(100, 64);
    CHECK(a != nullptr);
    CHECK(reinterpret_cast<std::uintptr_t>(a) % 64 == 0);
    std::memset(a, 0xCD, 100);
    CMemoryMgr::FreeAlign(a);

    // Scratch pad, before tracking arrays exist: refId is -1
    // (PushMemId never touches the scratch heap), so only the
    // totals move and the null per-id arrays are not touched.
    CMemoryMgr::InitScratchPad();
    const int32 used0 = CMemoryMgr::m_memUsed;
    const int32 blocks0 = CMemoryMgr::m_blocksUsed;
    char* s = static_cast<char*>(CMemoryMgr::MallocFromScratchPad(0x40));
    CHECK(s >= PC_Scratch && s < PC_Scratch + 0x4000);
    CHECK(CMemoryMgr::m_memUsed == used0 + 0x40 + 0x18);
    CHECK(CMemoryMgr::m_blocksUsed == blocks0 + 1);
    std::memset(s, 0x5A, 0x40);

    void* sa = CMemoryMgr::MallocAlignFromScratchPad(32, 64);
    CHECK(reinterpret_cast<std::uintptr_t>(sa) % 64 == 0);
    CHECK(sa >= PC_Scratch && sa < PC_Scratch + 0x4000);

    // InternalRealloc of a scratch block stays in the scratch
    // heap and does not move the CMemoryMgr totals.
    const int32 used1 = CMemoryMgr::m_memUsed;
    char* s2 =
        static_cast<char*>(CMemoryMgr::InternalRealloc(s, 0x20));
    CHECK(s2 == s);
    CHECK(static_cast<uint8>(s2[0x1F]) == 0x5A);
    char* s3 =
        static_cast<char*>(CMemoryMgr::InternalRealloc(s2, 0x200));
    CHECK(s3 >= PC_Scratch && s3 < PC_Scratch + 0x4000);
    CHECK(static_cast<uint8>(s3[0x1F]) == 0x5A);
    CHECK(CMemoryMgr::m_memUsed == used1);

    // Tracking init: id becomes 1, memUsed resets, blocksUsed
    // does not (quirk), arrays zeroed.
    const int32 blocks1 = CMemoryMgr::m_blocksUsed;
    CMemoryMgr::InitMemoryTracking(4);
    CHECK(CMemoryMgr::m_id == 1);
    CHECK(CMemoryMgr::m_memUsed == 0);
    CHECK(CMemoryMgr::m_blocksUsed == blocks1);
    for (int32 i = 0; i < 4; ++i) {
        CHECK(CMemoryMgr::GetMemoryUsed(i) == 0);
        CHECK(CMemoryMgr::GetBlocksUsed(i) == 0);
    }

    // RegisterMalloc/RegisterFree with a fabricated header:
    // blockSize 0x20, refId 2 -> 0x38 bytes under id 2.
    alignas(16) static char buf[0x100];
    char* fake = buf + 0x40;
    const int32 fakeSize = 0x20;
    const int16 fakeId = 2;
    std::memcpy(fake - 0x18, &fakeSize, sizeof fakeSize);
    std::memcpy(fake - 0xE, &fakeId, sizeof fakeId);
    CMemoryMgr::RegisterMalloc(fake);
    CHECK(CMemoryMgr::m_memUsed == 0x38);
    CHECK(CMemoryMgr::GetMemoryUsed(2) == 0x38);
    CHECK(CMemoryMgr::GetBlocksUsed(2) == 1);
    CMemoryMgr::RegisterFree(fake);
    CHECK(CMemoryMgr::m_memUsed == 0);
    CHECK(CMemoryMgr::GetMemoryUsed(2) == 0);
    CHECK(CMemoryMgr::GetBlocksUsed(2) == 0);
    CMemoryMgr::RegisterFree(nullptr); // no-op, no crash

    // refId -1 counts toward totals only.
    const int16 noId = -1;
    std::memcpy(fake - 0xE, &noId, sizeof noId);
    const int32 blocks2 = CMemoryMgr::m_blocksUsed;
    CMemoryMgr::RegisterMalloc(fake);
    CHECK(CMemoryMgr::m_memUsed == 0x38);
    CHECK(CMemoryMgr::m_blocksUsed == blocks2 + 1);
    CHECK(CMemoryMgr::GetMemoryUsed(2) == 0);
    CMemoryMgr::RegisterFree(fake);
    CHECK(CMemoryMgr::m_memUsed == 0);

    // Push/PopMemId stack.
    const int32 count0 = CMemoryMgr::m_idStack.m_count;
    CMemoryMgr::PushMemId(3);
    CHECK(CMemoryMgr::m_id == 3);
    CHECK(CMemoryMgr::m_idStack.m_count == count0 + 1);
    CMemoryMgr::PushMemId(2);
    CHECK(CMemoryMgr::m_id == 2);
    CMemoryMgr::PopMemId();
    CHECK(CMemoryMgr::m_id == 3);
    CMemoryMgr::PopMemId();
    CHECK(CMemoryMgr::m_id == 1);
    CHECK(CMemoryMgr::m_idStack.m_count == count0);

    if (failures == 0)
        std::printf("test_memory_mgr: all checks passed\n");
    return failures ? 1 : 0;
}
