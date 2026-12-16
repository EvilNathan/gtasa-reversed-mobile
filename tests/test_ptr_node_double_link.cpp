// Host tests for CPtrNodeDoubleLink (reversed, not
// device-verified). The only external is the pool static
// (Pools.cpp, already reversed), stubbed weak below, first
// and out-of-line, so the strong real definition wins if it
// is ever linked in.

#undef NDEBUG
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <new>

#include "../source/game/Core/PtrNodeDoubleLink.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

#define WEAK __attribute__((weak))

// --- weak stub: pool pointer (Pools.cpp owns it) -------------
WEAK CPtrNodeDoubleLinkPool* CPools::ms_pPtrNodeDoubleLinkPool =
    nullptr;

namespace {

constexpr int32 kSlots = 4;
alignas(CPtrNodeDoubleLink)
    char g_storage[kSlots * sizeof(CPtrNodeDoubleLink)];
uint8 g_flags[kSlots];
CPtrNodeDoubleLinkPool g_pool;

void ResetPool(int32 freeIndex) {
    std::memset(g_storage, 0, sizeof(g_storage));
    for (int32 i = 0; i < kSlots; ++i)
        g_flags[i] = 0x80; // free, generation 0
    g_pool.m_aStorage =
        reinterpret_cast<CPtrNodeDoubleLink*>(g_storage);
    g_pool.m_aFlags = g_flags;
    g_pool.m_nSize = kSlots;
    g_pool.m_nFreeIndex = freeIndex;
    g_pool.m_bOwnsArrays = false;
    g_pool.m_bDealWithNoMemory = false;
    CPools::ms_pPtrNodeDoubleLinkPool = &g_pool;
}

int32 SlotOf(void* ptr) {
    return static_cast<int32>(
        (static_cast<char*>(ptr) - g_storage) /
        sizeof(CPtrNodeDoubleLink));
}

} // namespace

int main() {
    CHECK(sizeof(CPtrNode) == 0x10);
    CHECK(sizeof(CPtrNodeDoubleLink) == 0x18);
    {
        CPtrNodeDoubleLink probe;
        CHECK(reinterpret_cast<char*>(&probe.m_pPrevious) -
                  reinterpret_cast<char*>(&probe) ==
              0x10);
    }

    // Ctor(item): item stored, previous nulled, next left
    // untouched (quirk) — pre-fill the slot to prove it.
    {
        alignas(CPtrNodeDoubleLink) char raw[sizeof(CPtrNodeDoubleLink)];
        for (char& byte : raw)
            *static_cast<volatile char*>(&byte) =
                static_cast<char>(0xAB);
        int item = 0;
        auto* node = ::new (raw) CPtrNodeDoubleLink(&item);
        CHECK(node->m_pVoid == &item);
        CHECK(node->m_pPrevious == nullptr);
        // m_pNext is uninitialised by design (quirk above);
        // read the pre-filled bytes back to prove it.
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wuninitialized"
        std::uintptr_t nextBits = 0;
        std::memcpy(&nextBits, raw + 0x08, sizeof(nextBits));
        CHECK(nextBits ==
              static_cast<std::uintptr_t>(0xABABABABABABABABull));
#pragma GCC diagnostic pop
        // Base view aliases the same storage.
        CPtrNode* base = node;
        CHECK(base->m_pVoid == &item);
    }

    // operator new: scan starts at m_nFreeIndex + 1 (slot 0 is
    // skipped on the first pass when the hint is 0, as after
    // CPools::Initialise), the size argument is ignored,
    // claiming bumps the generation.
    ResetPool(0);
    void* a = CPtrNodeDoubleLink::operator new(1);
    CHECK(SlotOf(a) == 1);
    CHECK(g_pool.m_nFreeIndex == 1);
    CHECK(g_flags[1] == 0x01); // occupied, generation 0 -> 1
    void* b = CPtrNodeDoubleLink::operator new(9999);
    CHECK(SlotOf(b) == 2);
    CHECK(g_flags[2] == 0x01);

    // operator delete: frees the slot, keeps the generation,
    // pulls the hint back to the freed slot.
    CPtrNodeDoubleLink::operator delete(a);
    CHECK(g_flags[1] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);
    // Deleting a slot past the hint does not move the hint,
    // and re-deleting a free slot only rewinds the hint.
    CPtrNodeDoubleLink::operator delete(b);
    CHECK(g_flags[2] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Wfree-nonheap-object"
    CPtrNodeDoubleLink::operator delete(
        g_storage + sizeof(CPtrNodeDoubleLink));
#pragma GCC diagnostic pop
    CHECK(g_flags[1] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);

    // Rescan from hint + 1: slot 2 again, generation 1 -> 2
    // (the freed slot 1 behind the hint is not reused yet).
    void* c = CPtrNodeDoubleLink::operator new(
        sizeof(CPtrNodeDoubleLink));
    CHECK(SlotOf(c) == 2);
    CHECK(g_flags[2] == 0x02);

    // Wrap: fill the rest, then allocation wraps to slot 0.
    void* d = CPtrNodeDoubleLink::operator new(
        sizeof(CPtrNodeDoubleLink));
    CHECK(SlotOf(d) == 3);
    void* e = CPtrNodeDoubleLink::operator new(
        sizeof(CPtrNodeDoubleLink));
    CHECK(SlotOf(e) == 0);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Claim the last free slot (1), then the pool is full:
    // the next new wraps once and returns nullptr, leaving
    // the hint at 0 (no exception, quirk).
    void* f = CPtrNodeDoubleLink::operator new(
        sizeof(CPtrNodeDoubleLink));
    CHECK(SlotOf(f) == 1);
    CHECK(g_flags[1] == 0x02);
    CHECK(CPtrNodeDoubleLink::operator new(
              sizeof(CPtrNodeDoubleLink)) == nullptr);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Generation wraps 0x7F -> 0 on claim.
    ResetPool(0);
    g_flags[1] = 0xFF; // free, generation 0x7F
    void* g = CPtrNodeDoubleLink::operator new(
        sizeof(CPtrNodeDoubleLink));
    CHECK(SlotOf(g) == 1);
    CHECK(g_flags[1] == 0x00);

    // Hint at the last slot: first candidate wraps to slot 0.
    ResetPool(kSlots - 1);
    void* h = CPtrNodeDoubleLink::operator new(
        sizeof(CPtrNodeDoubleLink));
    CHECK(SlotOf(h) == 0);
    CHECK(g_pool.m_nFreeIndex == 0);

    // Occupied slots are skipped, including across the wrap.
    ResetPool(2);
    g_flags[3] = 0x05; // occupied
    g_flags[0] = 0x06; // occupied
    void* i = CPtrNodeDoubleLink::operator new(
        sizeof(CPtrNodeDoubleLink));
    CHECK(SlotOf(i) == 1);
    CHECK(g_flags[1] == 0x01);

    // Full new-expression round trip through the pool.
    ResetPool(0);
    int item = 0;
    auto* node = new CPtrNodeDoubleLink(&item);
    CHECK(SlotOf(node) == 1);
    CHECK(node->m_pVoid == &item);
    CHECK(node->m_pPrevious == nullptr);
    delete node; // pool free only; no dtor symbol in original
    CHECK(g_flags[1] == 0x81);
    CHECK(g_pool.m_nFreeIndex == 1);

    if (failures == 0)
        std::printf("test_ptr_node_double_link: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
