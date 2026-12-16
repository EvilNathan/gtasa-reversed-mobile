// Host tests for FxFrustumInfo_c (Fx/FxFrustumInfo.cpp). No
// device, no game process. The only external, FxSphere_c's
// ctor (already reversed in Fx/FxSphere.cpp), is stubbed weak
// at the front, out-of-line, so the real implementation wins
// when linked. IsCollision itself calls nothing external.
// No libc/libm/std::/new/delete or vtable/typeinfo stubs.
#undef NDEBUG
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <limits>
#include <new>

#include "../source/game/Fx/FxFrustumInfo.h"

static int failures = 0;
#define CHECK(cond)                                                     \
    do {                                                                \
        if (!(cond)) {                                                  \
            std::printf("FAIL %s:%d: %s\n", __FILE__, __LINE__, #cond); \
            ++failures;                                                 \
        }                                                               \
    } while (0)

// ---- weak stub: already reversed elsewhere ------------------
// Mirrors FxSphere.cpp: zeroes m_lastPlaneRejected only
// (m_center is zeroed by RwV3d's NSDMI, documented deviation).
__attribute__((weak)) FxSphere_c::FxSphere_c()
    : m_lastPlaneRejected(0) {}

// ---- helpers -------------------------------------------------
// Frustum: bounding sphere at origin, radius 10; every plane
// normal (1,0,0), m_dist 0, so plane distance == centre.x and
// a unit sphere at the origin passes everything.
static FxFrustumInfo_c MakeFrustum() {
    FxFrustumInfo_c f;
    f.m_boundingSphere.m_center = {0.0f, 0.0f, 0.0f};
    f.m_boundingSphere.m_radius = 10.0f;
    for (int i = 0; i < 4; ++i) {
        f.m_planes[i].m_normal = {1.0f, 0.0f, 0.0f};
        f.m_planes[i].m_dist = 0.0f;
    }
    return f;
}

static FxSphere_c MakeSphere(float x, float y, float z, float r,
                             int32 lastPlaneRejected) {
    FxSphere_c s;
    s.m_center = {x, y, z};
    s.m_radius = r;
    s.m_lastPlaneRejected = lastPlaneRejected;
    return s;
}

// Make plane i reject a unit sphere at the origin (dist 5 > 1);
// passing planes keep dist 0.
static void RejectPlane(FxFrustumInfo_c& f, int i) {
    f.m_planes[i].m_dist = -5.0f;
}

int main() {
    // Default ctor (implicit in original): runs FxSphere_c's
    // ctor on m_boundingSphere, leaves m_planes untouched.
    {
        alignas(FxFrustumInfo_c) uint8 buf[sizeof(FxFrustumInfo_c)];
        std::memset(buf, 0xA5, sizeof(buf));
        void* storage = buf;
        __asm__ volatile("" : "+r"(storage) ::"memory");
        FxFrustumInfo_c* f = ::new (storage) FxFrustumInfo_c;
        __asm__ volatile("" : "+r"(storage) ::"memory");
        int32 lastPlaneRejected;
        std::memcpy(&lastPlaneRejected, buf + 0x10, sizeof(int32));
        CHECK(lastPlaneRejected == 0);
        // m_planes: m_normal zeroed only by RwV3d's NSDMI
        // (documented deviation, see header); each m_dist
        // keeps the byte pattern, as in the original.
        bool planesOk = true;
        for (int p = 0; p < 4; ++p) {
            for (int i = 0; i < 12; ++i)
                planesOk = planesOk && buf[0x14 + p * 0x10 + i] == 0;
            for (int i = 12; i < 16; ++i)
                planesOk =
                    planesOk && buf[0x14 + p * 0x10 + i] == 0xA5;
        }
        CHECK(planesOk);
        f->~FxFrustumInfo_c();
    }

    // Full pass: returns 1, m_lastPlaneRejected unchanged
    // (even out of range — only & 3 is read).
    {
        FxFrustumInfo_c f = MakeFrustum();
        FxSphere_c s = MakeSphere(0, 0, 0, 1.0f, 6);
        CHECK(f.IsCollision(&s) == 1);
        CHECK(s.m_lastPlaneRejected == 6);
    }

    // Bounding-sphere gate: separated and exactly tangent
    // (distSq == sum^2, strict) return 0 without touching
    // m_lastPlaneRejected, even if planes would reject too.
    {
        FxFrustumInfo_c f = MakeFrustum();
        RejectPlane(f, 0);
        FxSphere_c apart = MakeSphere(12, 0, 0, 1.0f, 2);
        CHECK(f.IsCollision(&apart) == 0);
        CHECK(apart.m_lastPlaneRejected == 2);
        FxSphere_c tangent = MakeSphere(11, 0, 0, 1.0f, 2);
        CHECK(f.IsCollision(&tangent) == 0); // 121 >= 11^2
        CHECK(tangent.m_lastPlaneRejected == 2);
        // Just inside the bounding sphere, planes pass.
        FxFrustumInfo_c g = MakeFrustum();
        FxSphere_c inside = MakeSphere(10.5f, 0, 0, 1.0f, 2);
        // Plane distance 10.5 > radius 1: rejected by plane
        // starting at index 2.
        CHECK(g.IsCollision(&inside) == 0);
        CHECK(inside.m_lastPlaneRejected == 2);
        inside.m_center = {0.5f, 0, 0};
        CHECK(g.IsCollision(&inside) == 1); // dist 0.5 <= 1
        CHECK(inside.m_lastPlaneRejected == 2);
    }

    // Plane tangent passes (dist == radius, strict >).
    {
        FxFrustumInfo_c f = MakeFrustum();
        FxSphere_c s = MakeSphere(1, 0, 0, 1.0f, 0);
        CHECK(f.IsCollision(&s) == 1);
        s.m_center.x = 1.5f;
        CHECK(f.IsCollision(&s) == 0);
        CHECK(s.m_lastPlaneRejected == 0);
    }

    // Start index = m_lastPlaneRejected & 3, wrapping: with
    // all planes rejecting, the first one checked is stored.
    for (int32 start : {0, 1, 2, 3, 4, 7, -1, -4}) {
        FxFrustumInfo_c f = MakeFrustum();
        for (int i = 0; i < 4; ++i)
            RejectPlane(f, i);
        FxSphere_c s = MakeSphere(0, 0, 0, 1.0f, start);
        CHECK(f.IsCollision(&s) == 0);
        CHECK(s.m_lastPlaneRejected == (start & 3));
    }

    // Wrap order: start at 2, planes 2 passes, 3 rejects
    // (before 0/1 are reached); then 3 passes, 0 rejects.
    {
        FxFrustumInfo_c f = MakeFrustum();
        RejectPlane(f, 0);
        RejectPlane(f, 1);
        RejectPlane(f, 3);
        FxSphere_c s = MakeSphere(0, 0, 0, 1.0f, 2);
        CHECK(f.IsCollision(&s) == 0);
        CHECK(s.m_lastPlaneRejected == 3);
        f.m_planes[3].m_dist = 0.0f;
        CHECK(f.IsCollision(&s) == 0); // 3 pass, 0 rejects
        CHECK(s.m_lastPlaneRejected == 0);
        f.m_planes[0].m_dist = 0.0f;
        CHECK(f.IsCollision(&s) == 0); // 0 pass, 1 rejects
        CHECK(s.m_lastPlaneRejected == 1);
        f.m_planes[1].m_dist = 0.0f;
        CHECK(f.IsCollision(&s) == 1);
        CHECK(s.m_lastPlaneRejected == 1); // unchanged on pass
    }

    // General plane: normal (1,2,3), centre (1,1,1) ->
    // dot 6; m_dist 5 -> dist 1 == radius passes, 4.5 -> 1.5
    // rejects. Radius compared, not subtracted beforehand.
    {
        FxFrustumInfo_c f = MakeFrustum();
        for (int i = 0; i < 4; ++i) {
            f.m_planes[i].m_normal = {1.0f, 2.0f, 3.0f};
            f.m_planes[i].m_dist = 5.0f;
        }
        FxSphere_c s = MakeSphere(1, 1, 1, 1.0f, 0);
        CHECK(f.IsCollision(&s) == 1);
        f.m_planes[0].m_dist = 4.5f;
        CHECK(f.IsCollision(&s) == 0);
        CHECK(s.m_lastPlaneRejected == 0);
    }

    // Negative sphere radius is not sanitised: bounding sum
    // 10 + (-1) still passes at origin, plane dist 0 > -1
    // rejects.
    {
        FxFrustumInfo_c f = MakeFrustum();
        FxSphere_c s = MakeSphere(0, 0, 0, -1.0f, 1);
        CHECK(f.IsCollision(&s) == 0);
        CHECK(s.m_lastPlaneRejected == 1);
    }

    // NaN quirks (b.ge / b.gt fall through): NaN centre,
    // NaN radius, NaN bounding radius and NaN plane normal
    // all end up returning 1 with m_lastPlaneRejected intact,
    // unlike FxSphere_c::IsCollision which returns 0 on NaN.
    {
        const float nan = std::numeric_limits<float>::quiet_NaN();
        FxFrustumInfo_c f = MakeFrustum();
        FxSphere_c nanCentre = MakeSphere(nan, 0, 0, 1.0f, 2);
        CHECK(f.IsCollision(&nanCentre) == 1);
        CHECK(nanCentre.m_lastPlaneRejected == 2);
        FxSphere_c nanRadius = MakeSphere(0, 0, 0, nan, 2);
        CHECK(f.IsCollision(&nanRadius) == 1);
        CHECK(nanRadius.m_lastPlaneRejected == 2);
        FxSphere_c s = MakeSphere(0, 0, 0, 1.0f, 2);
        f.m_boundingSphere.m_radius = nan;
        CHECK(f.IsCollision(&s) == 1);
        f = MakeFrustum();
        for (int i = 0; i < 4; ++i)
            f.m_planes[i].m_normal.x = nan;
        CHECK(f.IsCollision(&s) == 1);
        CHECK(s.m_lastPlaneRejected == 2);
    }

    if (failures == 0)
        std::printf("test_fx_frustum_info: all checks passed\n");
    return failures ? 1 : 0;
}
