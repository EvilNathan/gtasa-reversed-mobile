// Host tests for StoreTemplate.cpp (the nine CStore<T, N>
// destructor instantiations of Templates/Store.h). The only
// external is CPedModelInfo::~CPedModelInfo, already reversed
// in ModelInfo/PedWeaponTimeModelInfo.cpp, so the single stub
// below is weak and recording (out-of-line, so the real TU wins
// when linked into gtarev); no libc/libm/std::/global
// new/delete or vtable/typeinfo stubs. Stores are raw storage
// at the DWARF layout, so no real ctor runs and no vptr is
// asserted; the D2 symbols are called directly through their
// mangled names, exactly as __cxa_atexit would.
// Build (standalone):
//   g++ -std=c++17 -Wall -Wextra -O2 -DNDEBUG
//       tests/test_store_template.cpp
//       source/game/Core/StoreTemplate.cpp
//       -o /tmp/test_store_template
#undef NDEBUG
#include <cstdio>
#include <cstring>

#include "../source/game/Core/StoreTemplate.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__, #cond);  \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// --- recording state for the element destructor ----------------
static int pedDtorCalls = 0;
static CPedModelInfo* pedDtorOrder[278];
static CColModel* pedDtorHitCol[278];

// --- weak stub: already reversed --------------------------------
// CPedModelInfo::~CPedModelInfo (D1; the real body deletes
// m_pHitColModel). Records instead of deleting the sentinels.
extern "C" __attribute__((weak)) void
stub_CPedModelInfoD1(CPedModelInfo* self)
    asm("_ZN13CPedModelInfoD1Ev");
extern "C" __attribute__((weak)) void
stub_CPedModelInfoD1(CPedModelInfo* self) {
    if (pedDtorCalls < 278) {
        pedDtorOrder[pedDtorCalls] = self;
        pedDtorHitCol[pedDtorCalls] = self->m_pHitColModel;
    }
    ++pedDtorCalls;
}

// --- the nine D2 symbols under test ----------------------------
#define DECLARE_D2(name, store, mangled)                                \
    extern "C" void name(store*) asm(mangled);                          \
    extern "C" void name(store*)

DECLARE_D2(AtomicStoreD2, CAtomicModelStore,
           "_ZN6CStoreI16CAtomicModelInfoLi14000EED2Ev");
DECLARE_D2(DamageAtomicStoreD2, CDamageAtomicModelStore,
           "_ZN6CStoreI22CDamageAtomicModelInfoLi70EED2Ev");
DECLARE_D2(LodAtomicStoreD2, CLodAtomicModelStore,
           "_ZN6CStoreI19CLodAtomicModelInfoLi1EED2Ev");
DECLARE_D2(TimeStoreD2, CTimeModelStore,
           "_ZN6CStoreI14CTimeModelInfoLi169EED2Ev");
DECLARE_D2(LodTimeStoreD2, CLodTimeModelStore,
           "_ZN6CStoreI17CLodTimeModelInfoLi1EED2Ev");
DECLARE_D2(WeaponStoreD2, CWeaponModelStore,
           "_ZN6CStoreI16CWeaponModelInfoLi51EED2Ev");
DECLARE_D2(ClumpStoreD2, CClumpModelStore,
           "_ZN6CStoreI15CClumpModelInfoLi92EED2Ev");
DECLARE_D2(VehicleStoreD2, CVehicleModelStore,
           "_ZN6CStoreI17CVehicleModelInfoLi212EED2Ev");
DECLARE_D2(PedStoreD2, CPedModelStore,
           "_ZN6CStoreI13CPedModelInfoLi278EED2Ev");

#undef DECLARE_D2

alignas(16) static char pedStoreBuf[sizeof(CPedModelStore)];

int main() {
    // Layout: 8 + N * sizeof(T), items at +0x08 (also pinned by
    // the VALIDATE_* asserts in StoreTemplate.h).
    CHECK(sizeof(CAtomicModelStore) == 0xF6188);
    CHECK(sizeof(CDamageAtomicModelStore) == 0x15E8);
    CHECK(sizeof(CLodAtomicModelStore) == 0x58);
    CHECK(sizeof(CTimeModelStore) == 0x34D8);
    CHECK(sizeof(CLodTimeModelStore) == 0x58);
    CHECK(sizeof(CWeaponModelStore) == 0x1190);
    CHECK(sizeof(CClumpModelStore) == 0x1CC8);
    CHECK(sizeof(CVehicleModelStore) == 0x589C8);
    CHECK(sizeof(CPedModelStore) == 0x8258);
    CHECK(sizeof(CPedModelInfo) == 0x78);

    // Eight bare-ret destructors: `this` is never dereferenced
    // in the original, so nullptr must be safe.
    AtomicStoreD2(nullptr);
    DamageAtomicStoreD2(nullptr);
    LodAtomicStoreD2(nullptr);
    TimeStoreD2(nullptr);
    LodTimeStoreD2(nullptr);
    WeaponStoreD2(nullptr);
    ClumpStoreD2(nullptr);
    VehicleStoreD2(nullptr);
    CHECK(pedDtorCalls == 0);

    // CPed store: all 278 elements destroyed in reverse order,
    // m_count ignored (quirk TERAMATI 0x45D144: the loop bound
    // is the constant 278, m_count is never read).
    std::memset(pedStoreBuf, 0, sizeof(pedStoreBuf));
    CPedModelStore* store =
        reinterpret_cast<CPedModelStore*>(pedStoreBuf);
    store->m_count = 0; // nothing "added", still all destroyed
    for (int32 i = 0; i < 278; ++i)
        store->m_items[i].m_pHitColModel =
            reinterpret_cast<CColModel*>(
                static_cast<std::uintptr_t>(0x1000 + i));

    PedStoreD2(store);

    CHECK(pedDtorCalls == 278);
    for (int32 k = 0; k < 278; ++k) {
        const int32 i = 277 - k; // reverse order
        CHECK(pedDtorOrder[k] == &store->m_items[i]);
        CHECK(pedDtorHitCol[k] ==
              reinterpret_cast<CColModel*>(
                  static_cast<std::uintptr_t>(0x1000 + i)));
    }
    CHECK(store->m_count == 0); // untouched

    // A negative/garbage m_count changes nothing either.
    pedDtorCalls = 0;
    store->m_count = -5;
    PedStoreD2(store);
    CHECK(pedDtorCalls == 278);
    CHECK(pedDtorOrder[0] == &store->m_items[277]);
    CHECK(pedDtorOrder[277] == &store->m_items[0]);
    CHECK(store->m_count == -5);

    if (failures == 0)
        std::printf("test_store_template: all checks passed\n");
    return failures == 0 ? 0 : 1;
}
