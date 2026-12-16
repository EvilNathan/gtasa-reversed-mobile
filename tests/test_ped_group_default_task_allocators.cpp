// Host tests for CPedGroupDefaultTaskAllocators::Get
// (reversed, NOT verified on device). The four singletons
// defined in the .cpp reference their derived vtables
// (provided by their own TUs at integration), so the build
// uses -fno-rtti plus -Wl,--unresolved-symbols=ignore-all;
// no vptr is asserted and no virtual is called. The two
// follow singletons have no definition yet (duplicate-base
// header conflict, see the .h), so they are weak 8-byte
// storage stubs carrying the original mangled names; only
// their addresses are checked. No libc/libm/std::/global
// new/delete/vtable/typeinfo stubs.
#undef NDEBUG
#include <climits>
#include <cstdio>

#include "game/Peds/PedGroupDefaultTaskAllocators.h"

namespace {
int g_failures = 0;
void Check(bool ok, const char* expr, int line) {
    if (!ok) {
        std::printf("FAIL line %d: %s\n", line, expr);
        ++g_failures;
    }
}
#define CHECK(expr) Check((expr), #expr, __LINE__)
} // namespace

// Weak storage for the two not-yet-defined singletons.
__attribute__((weak)) alignas(8) char
    stub_followAnyMeansAllocator[8] __asm__(
        "_ZN30CPedGroupDefaultTaskAllocators26ms_"
        "followAnyMeansAllocatorE") = {};
__attribute__((weak)) alignas(8) char
    stub_followLimitedAllocator[8] __asm__(
        "_ZN30CPedGroupDefaultTaskAllocators25ms_"
        "followLimitedAllocatorE") = {};

int main() {
    using Allocators = CPedGroupDefaultTaskAllocators;

    // Layout pinned in the header; restated for the record.
    CHECK(sizeof(Allocators) == 1);

    // Identity + order: index == GetType() value, with
    // sitInLeaderCar (4) before random (5).
    CHECK(static_cast<const void*>(Allocators::Get(0)) ==
          static_cast<const void*>(
              &Allocators::ms_followAnyMeansAllocator));
    CHECK(static_cast<const void*>(Allocators::Get(1)) ==
          static_cast<const void*>(
              &Allocators::ms_followLimitedAllocator));
    CHECK(Allocators::Get(2) == &Allocators::ms_standStillAllocator);
    CHECK(Allocators::Get(3) == &Allocators::ms_chatAllocator);
    CHECK(Allocators::Get(4) ==
          &Allocators::ms_sitInLeaderCarAllocator);
    CHECK(Allocators::Get(5) == &Allocators::ms_randomAllocator);

    // All six distinct and non-null.
    const CPedGroupDefaultTaskAllocator* all[6];
    for (int32 i = 0; i < 6; i++) {
        all[i] = Allocators::Get(i);
        CHECK(all[i] != nullptr);
        for (int32 j = 0; j < i; j++)
            CHECK(all[i] != all[j]);
    }

    // Out of range -> nullptr (unsigned compare quirk:
    // negatives are out of range too, no clamping).
    CHECK(Allocators::Get(-1) == nullptr);
    CHECK(Allocators::Get(6) == nullptr);
    CHECK(Allocators::Get(INT_MIN) == nullptr);
    CHECK(Allocators::Get(INT_MAX) == nullptr);

    if (g_failures == 0)
        std::printf("test_ped_group_default_task_allocators: OK\n");
    return g_failures == 0 ? 0 : 1;
}
