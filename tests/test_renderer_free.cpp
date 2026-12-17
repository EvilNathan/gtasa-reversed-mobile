// Host tests for RendererFree (reversed, not
// device-verified). Externals already reversed in other TUs
// (GetFirstAtomic, emu_ArraysGetID) get weak stubs; the
// strong definitions there win when integrated. No
// libc/libm/std:: stubs: std::fma/isnan/isinf are real.

#include "../source/game/Renderer/RendererFree.h"
#include "../source/game/Core/Entity.h" // CEntity::m_pRwObject

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

#undef NDEBUG
static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

template <typename T>
static T& At(void* base, std::ptrdiff_t offset) {
    return *reinterpret_cast<T*>(
        reinterpret_cast<uintptr_t>(base) + offset);
}

// ---- weak stubs (already reversed elsewhere) ------------------
static void* g_firstAtomic;
static void* g_firstAtomicArg;
static int g_firstAtomicCalls;
__attribute__((weak)) void* StubGetFirstAtomic(void* clump)
    asm("_Z14GetFirstAtomicP7RpClump");
void* StubGetFirstAtomic(void* clump) {
    g_firstAtomicCalls++;
    g_firstAtomicArg = clump;
    return g_firstAtomic;
}

static unsigned long long g_arraysArg;
static int g_arraysCalls;
__attribute__((weak)) unsigned long long
StubArraysGetID(unsigned long long arrays)
    asm("_Z15emu_ArraysGetIDy");
unsigned long long StubArraysGetID(unsigned long long arrays) {
    g_arraysCalls++;
    g_arraysArg = arrays;
    return arrays + 1000; // distinguishable mapping
}

// ---- fake entity / atomic / geometry / repEntry ---------------
// Only the offsets GetBufferID reads are populated:
// entity+0x20 m_pRwObject, rwObject+0x00 type,
// atomic+0x30 geometry, geometry+0x98 repEntry,
// repEntry+0x5C first mesh vertexBufferRef (unaligned).
struct Fake {
    alignas(16) char entity[0x60];
    alignas(16) char rwObject[0x60];
    alignas(16) char atomic[0xA8];
    alignas(16) char geometry[0xA8];
    alignas(16) char repEntry[0x90];

    Fake() { Reset(1, 7); }
    void Reset(uint8 type, unsigned long long vertexBufferRef) {
        std::memset(entity, 0, sizeof(entity));
        std::memset(rwObject, 0, sizeof(rwObject));
        std::memset(atomic, 0, sizeof(atomic));
        std::memset(geometry, 0, sizeof(geometry));
        std::memset(repEntry, 0xEE, sizeof(repEntry));
        At<void*>(entity, 0x20) = rwObject;
        At<uint8>(rwObject, 0x00) = type;
        At<void*>(atomic, 0x30) = geometry;
        At<void*>(rwObject, 0x30) = geometry; // type 1: rwObject is the atomic
        At<void*>(geometry, 0x98) = repEntry;
        std::memcpy(repEntry + 0x5C, &vertexBufferRef,
                    sizeof(vertexBufferRef));
        g_firstAtomic = atomic;
        g_firstAtomicArg = nullptr;
        g_firstAtomicCalls = 0;
        g_arraysArg = 0;
        g_arraysCalls = 0;
    }
    CEntity* Entity() {
        return reinterpret_cast<CEntity*>(entity);
    }
};

static void TestGetBufferID() {
    Fake f;

    // Atomic (type 1) used directly, no GetFirstAtomic.
    CHECK(GetBufferID(f.Entity()) == 1007);
    CHECK(g_firstAtomicCalls == 0);
    CHECK(g_arraysCalls == 1 && g_arraysArg == 7);

    // Any other type is treated as a clump.
    const uint8 clumpTypes[] = {0, 2, 255};
    for (uint8 type : clumpTypes) {
        f.Reset(type, 42);
        CHECK(GetBufferID(f.Entity()) == 1042);
        CHECK(g_firstAtomicCalls == 1);
        CHECK(g_firstAtomicArg == f.rwObject);
        CHECK(g_arraysArg == 42);
    }

    // No RwObject / geometry / repEntry -> 0, emu not called.
    f.Reset(1, 7);
    At<void*>(f.entity, 0x20) = nullptr;
    CHECK(GetBufferID(f.Entity()) == 0 && g_arraysCalls == 0);

    f.Reset(1, 7);
    At<void*>(f.rwObject, 0x30) = nullptr;
    CHECK(GetBufferID(f.Entity()) == 0 && g_arraysCalls == 0);

    f.Reset(1, 7);
    At<void*>(f.geometry, 0x98) = nullptr;
    CHECK(GetBufferID(f.Entity()) == 0 && g_arraysCalls == 0);

    // Clump path with null geometry also returns 0.
    f.Reset(2, 7);
    At<void*>(f.atomic, 0x30) = nullptr;
    CHECK(GetBufferID(f.Entity()) == 0);
    CHECK(g_firstAtomicCalls == 1 && g_arraysCalls == 0);

    // vertexBufferRef 0 is forwarded, not treated as absent.
    f.Reset(1, 0);
    CHECK(GetBufferID(f.Entity()) == 1000);
    CHECK(g_arraysCalls == 1 && g_arraysArg == 0);
}

static void TestSortLODs() {
    Fake a, b;
    CEntity* pa = a.Entity();
    CEntity* pb = b.Entity();

    // ids are ref + 1000 via the stub.
    a.Reset(1, 10);
    b.Reset(1, 20);
    CHECK(sortLODs(&pa, &pb) == -2); // idA < idB
    CHECK(sortLODs(&pb, &pa) == 0);  // idA > idB, never > 0
    b.Reset(1, 10);
    CHECK(sortLODs(&pa, &pb) == -1); // equal: still "a first"

    // Unsigned comparison: a huge id is greater, not negative.
    a.Reset(1, ~0ULL - 1000); // id wraps to ~0ULL
    b.Reset(1, 0);            // id 1000
    CHECK(sortLODs(&pa, &pb) == 0);
    CHECK(sortLODs(&pb, &pa) == -2);

    // Both without RwObject: 0 == 0 -> -1.
    a.Reset(1, 5);
    b.Reset(1, 5);
    At<void*>(a.entity, 0x20) = nullptr;
    At<void*>(b.entity, 0x20) = nullptr;
    CHECK(sortLODs(&pa, &pb) == -1);
    // One without: 0 < 1005 -> -2, reversed -> 0.
    b.Reset(1, 5);
    CHECK(sortLODs(&pa, &pb) == -2);
    CHECK(sortLODs(&pb, &pa) == 0);
}

static void TestCalcNewDelta() {
    RwV2d a{1.0f, 2.0f}, b{4.0f, 8.0f};
    CHECK(CalcNewDelta(&a, &b) == 0.5f);  // 3 / 6
    CHECK(CalcNewDelta(&b, &a) == 0.5f);  // -3 / -6
    RwV2d c{0.0f, 0.0f}, d{-2.0f, 4.0f};
    CHECK(CalcNewDelta(&c, &d) == -0.5f);

    // dy == 0: inf with the sign of dx, NaN for 0/0.
    RwV2d e{0.0f, 1.0f}, f{2.0f, 1.0f}, g{-2.0f, 1.0f};
    CHECK(std::isinf(CalcNewDelta(&e, &f)) &&
          CalcNewDelta(&e, &f) > 0);
    CHECK(std::isinf(CalcNewDelta(&e, &g)) &&
          CalcNewDelta(&e, &g) < 0);
    CHECK(std::isnan(CalcNewDelta(&e, &e))); // alias, 0/0
}

static void TestLimitFrustumVector() {
    // t = (10 - 0) / (4 - 0) = 2.5; vec = base + 2.5 * delta.
    CVector vec(2.0f, 4.0f, 4.0f);
    LimitFrustumVector(vec, CVector(0.0f, 0.0f, 0.0f), 10.0f);
    CHECK(vec.x == 5.0f && vec.y == 10.0f && vec.z == 10.0f);

    // Non-zero base, limit between base and vec (t = 0.5).
    vec = CVector(10.0f, 20.0f, 30.0f);
    LimitFrustumVector(vec, CVector(2.0f, 4.0f, 10.0f), 20.0f);
    CHECK(vec.x == 6.0f && vec.y == 12.0f && vec.z == 20.0f);

    // Limit behind the base: negative t extrapolates back.
    vec = CVector(0.0f, 0.0f, 10.0f);
    LimitFrustumVector(vec, CVector(1.0f, 2.0f, 0.0f), -10.0f);
    CHECK(vec.x == 2.0f && vec.y == 4.0f && vec.z == -10.0f);

    // dz == 0 with limit != base.z: t = inf, components NaN
    // or inf as fma propagates (dx != 0 here).
    vec = CVector(1.0f, 0.0f, 5.0f);
    LimitFrustumVector(vec, CVector(0.0f, 0.0f, 5.0f), 10.0f);
    CHECK(std::isinf(vec.x) && vec.x > 0);
    CHECK(std::isnan(vec.y)); // fma(inf, 0, 0)
    CHECK(std::isnan(vec.z)); // fma(0, inf, 5)

    // Alias vec == base: all deltas 0, everything NaN.
    vec = CVector(1.0f, 2.0f, 3.0f);
    LimitFrustumVector(vec, vec, 10.0f);
    CHECK(std::isnan(vec.x) && std::isnan(vec.y) &&
          std::isnan(vec.z));

    // NaN limit propagates.
    vec = CVector(2.0f, 4.0f, 4.0f);
    LimitFrustumVector(
        vec, CVector(0.0f, 0.0f, 0.0f),
        std::numeric_limits<float>::quiet_NaN());
    CHECK(std::isnan(vec.x) && std::isnan(vec.y) &&
          std::isnan(vec.z));
}

int main() {
    TestGetBufferID();
    TestSortLODs();
    TestCalcNewDelta();
    TestLimitFrustumVector();
    if (failures) {
        std::printf("%d failure(s)\n", failures);
        return 1;
    }
    std::printf("all RendererFree tests passed\n");
    return 0;
}
