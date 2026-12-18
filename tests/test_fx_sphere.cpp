// Host tests for FxSphere_c (Fx/FxSphere.cpp). No device, no
// game process. Externals already reversed elsewhere
// (CMemoryMgr::Malloc/Free, FxMemoryPool_c::GetMem, g_fxMan)
// are stubbed weak at the front, out-of-line, so the real
// implementations win when linked. FxSphere_c has no base
// class, so there are no unreversed-base stubs. No
// libc/libm/std::/new/delete or vtable/typeinfo stubs.
#undef NDEBUG
#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>
#include <new>

#include "../source/game/Core/MemoryMgr.h"
#include "../source/game/Fx/FxMemoryPool.h"
#include "../source/game/Fx/FxSphere.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stubs: already reversed elsewhere -----------------
static unsigned long lastMallocSize = 0;
static int mallocCalls = 0;
static void* lastFreePtr = nullptr;
static int freeCalls = 0;
static void* lastPoolThis = nullptr;
static int32 lastPoolSize = 0;
static int32 lastPoolAlign = 0;
static int poolCalls = 0;
alignas(16) static uint8 mallocBuffer[0x40];
alignas(16) static uint8 poolBuffer[0x40];

extern uint8 g_fxMan[] asm("g_fxMan");
__attribute__((weak)) alignas(16) uint8 g_fxManData[0x118]
    asm("g_fxMan");

__attribute__((weak)) void* CMemoryMgr::Malloc(unsigned long size) {
    lastMallocSize = size;
    ++mallocCalls;
    return mallocBuffer;
}

__attribute__((weak)) void CMemoryMgr::Free(void* ptr) {
    lastFreePtr = ptr;
    ++freeCalls;
}

__attribute__((weak)) uint8* FxMemoryPool_c::GetMem(int32 size,
                                                     int32 align) {
    lastPoolThis = this;
    lastPoolSize = size;
    lastPoolAlign = align;
    ++poolCalls;
    return poolBuffer;
}

// ---- helpers -------------------------------------------------
static FxSphere_c MakeSphere(float x, float y, float z, float r) {
    FxSphere_c s;
    s.m_center = {x, y, z};
    s.m_radius = r;
    return s;
}

int main() {
    // ctor zeroes m_lastPlaneRejected; radius keeps whatever
    // was in memory (quirk, TERAMATI). Centre is also zeroed
    // here only because canonical RwV3d carries NSDMI — a
    // documented deviation from the original, which leaves
    // it uninitialised (see FxSphere.h).
    {
        // Byte image: centre/radius are uninitialised by the
        // ctor, so pin them as raw bytes and read back as raw
        // bytes (not asserted as live members).
        struct Image {
            float center[3];
            float radius;
            int32 lastPlaneRejected;
        };
        Image image{{1.0f, 2.0f, 3.0f}, 4.0f, 99};
        alignas(FxSphere_c) uint8 buf[sizeof(FxSphere_c)];
        std::memcpy(buf, &image, sizeof(image));
        // Barrier: keep the optimiser from treating the
        // placement-new storage as clobbered.
        void* storage = buf;
        __asm__ volatile("" : "+r"(storage) :: "memory");
        FxSphere_c* s = ::new (storage) FxSphere_c;
        __asm__ volatile("" : "+r"(storage) :: "memory");
        Image after;
        std::memcpy(&after, buf, sizeof(after));
        CHECK(after.lastPlaneRejected == 0);
        CHECK(after.center[0] == 0.0f && after.center[1] == 0.0f &&
              after.center[2] == 0.0f); // RwV3d NSDMI deviation
        CHECK(after.radius == 4.0f);
        s->~FxSphere_c();
    }

    // operator new: flag == 0 -> g_fxMan pool (+0x100),
    // GetMem((int32)size, 4); size truncation preserved.
    {
        void* mem = FxSphere_c::operator new(sizeof(FxSphere_c), 0);
        CHECK(mem == poolBuffer);
        CHECK(poolCalls == 1);
        CHECK(lastPoolThis == g_fxMan + 0x100);
        CHECK(lastPoolSize == 0x14);
        CHECK(lastPoolAlign == 4);
        CHECK(mallocCalls == 0);

        FxSphere_c::operator new(0x100000014UL, 0);
        CHECK(lastPoolSize == 0x14); // truncated to int32
    }

    // operator new: any nonzero flag -> CMemoryMgr::Malloc
    // with the full unsigned long size.
    {
        void* mem = FxSphere_c::operator new(sizeof(FxSphere_c), 1);
        CHECK(mem == mallocBuffer);
        CHECK(mallocCalls == 1);
        CHECK(lastMallocSize == sizeof(FxSphere_c));
        CHECK(poolCalls == 2); // unchanged

        FxSphere_c::operator new(0x100000014UL, -1);
        CHECK(lastMallocSize == 0x100000014UL); // not truncated
    }

    // operator delete always forwards to CMemoryMgr::Free,
    // including pool memory and nullptr (quirk).
    {
        void* volatile poolMem = poolBuffer;
        FxSphere_c::operator delete(poolMem);
        CHECK(freeCalls == 1 && lastFreePtr == poolBuffer);
        FxSphere_c::operator delete(nullptr);
        CHECK(freeCalls == 2 && lastFreePtr == nullptr);
    }

    // IsCollision: overlap / tangent (strict <) / separated.
    {
        FxSphere_c a = MakeSphere(0, 0, 0, 2.0f);
        FxSphere_c overlap = MakeSphere(3, 0, 0, 2.0f);
        FxSphere_c tangent = MakeSphere(4, 0, 0, 2.0f);
        FxSphere_c apart = MakeSphere(5, 0, 0, 2.0f);
        CHECK(a.IsCollision(&overlap) == 1);
        CHECK(a.IsCollision(&tangent) == 0); // distSq == sum^2
        CHECK(a.IsCollision(&apart) == 0);
        CHECK(a.IsCollision(&a) == 1); // self, distSq 0 < 16

        // 3D distance: (1,2,2) -> distSq 9; radii 1+2=3 -> 9,
        // tangent in 3D; radii 1+2.5 -> 12.25 collides.
        FxSphere_c diag = MakeSphere(1, 2, 2, 2.0f);
        FxSphere_c unit = MakeSphere(0, 0, 0, 1.0f);
        CHECK(unit.IsCollision(&diag) == 0);
        diag.m_radius = 2.5f;
        CHECK(unit.IsCollision(&diag) == 1);

        // Zero radii at same centre: 0 < 0 is false.
        FxSphere_c z1 = MakeSphere(1, 1, 1, 0.0f);
        FxSphere_c z2 = MakeSphere(1, 1, 1, 0.0f);
        CHECK(z1.IsCollision(&z2) == 0);

        // Negative radius not sanitised: sum -1+2=1, dist 0.5.
        FxSphere_c neg = MakeSphere(0, 0, 0, -1.0f);
        FxSphere_c nearS = MakeSphere(0.5f, 0, 0, 2.0f);
        CHECK(neg.IsCollision(&nearS) == 1);

        // NaN centre/radius -> 1: cset lt is true for
        // unordered (N != V, TERAMATI 0x43EC84).
        const float nan = std::numeric_limits<float>::quiet_NaN();
        FxSphere_c nanS = MakeSphere(nan, 0, 0, 100.0f);
        CHECK(a.IsCollision(&nanS) == 1);
        FxSphere_c nanR = MakeSphere(0, 0, 0, nan);
        CHECK(a.IsCollision(&nanR) == 1);
    }

    // GetDistToPlane: dot(normal, centre) - m_dist; radius
    // ignored (quirk).
    {
        FxPlane_c plane;
        plane.m_normal = {0, 0, 1};
        plane.m_dist = 5.0f;
        FxSphere_c s = MakeSphere(10, 20, 8, 100.0f);
        CHECK(s.GetDistToPlane(&plane) == 3.0f); // not 3 - 100
        s.m_center.z = 5.0f;
        CHECK(s.GetDistToPlane(&plane) == 0.0f);
        s.m_center.z = 2.0f;
        CHECK(s.GetDistToPlane(&plane) == -3.0f);

        // General normal: (1,2,3).(4,5,6) = 4+10+18 = 32.
        plane.m_normal = {1, 2, 3};
        plane.m_dist = 2.0f;
        FxSphere_c t = MakeSphere(4, 5, 6, 0.0f);
        CHECK(t.GetDistToPlane(&plane) == 30.0f);
    }

    if (failures == 0)
        std::printf("test_fx_sphere: all checks passed\n");
    return failures ? 1 : 0;
}
