// Host tests for MiscFree3 (the last 6 ledger free
// functions; reversed, not device-verified). Weak stubs for
// the already-reversed dependencies (pipeline setup, CWorld
// tests, CTimer clock); no libc/libm/std::/new/delete/
// vtable/typeinfo stubs, and no vptr assertions — CCamera
// is exercised through a raw buffer at the canonical
// offsets +0x60/+0x130.

#undef NDEBUG
#include "../source/game/Core/MiscFree3.h"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <limits>

static int failures;
#define CHECK(cond)                                                \
    do {                                                           \
        if (!(cond)) {                                             \
            std::printf("FAIL %s:%d %s\n", __FILE__, __LINE__,     \
                        #cond);                                    \
            failures++;                                            \
        }                                                          \
    } while (0)

// ---- weak stubs: reversed dependencies ----
static RpAtomic* ctlPipeArg;
static RpAtomic* ctlPipeRet;
static int ctlPipeCalls;
__attribute__((weak)) RpAtomic* stubCustomPipeAtomicSetup(
    RpAtomic* atomic)
    asm("_ZN24CCustomCarEnvMapPipeline21CustomPipeAtomicSetupEP8RpAtomic");
__attribute__((weak)) RpAtomic* stubCustomPipeAtomicSetup(
    RpAtomic* atomic) {
    ctlPipeCalls++;
    ctlPipeArg = atomic;
    return ctlPipeRet;
}

struct SphereCall {
    CVector pos;
    float radius;
    void* ignore;
    bool flags[6];
    int calls;
    void* ret;
} ctlSphere;
__attribute__((weak)) void* stubTestSphereAgainstWorld(
    CVector pos, float radius, void* ignore, bool b0,
    bool b1, bool b2, bool b3, bool b4, bool b5)
    asm("_ZN6CWorld22TestSphereAgainstWorldE7CVectorfP7CEntitybbbbbb");
__attribute__((weak)) void* stubTestSphereAgainstWorld(
    CVector pos, float radius, void* ignore, bool b0,
    bool b1, bool b2, bool b3, bool b4, bool b5) {
    ctlSphere.pos = pos;
    ctlSphere.radius = radius;
    ctlSphere.ignore = ignore;
    ctlSphere.flags[0] = b0;
    ctlSphere.flags[1] = b1;
    ctlSphere.flags[2] = b2;
    ctlSphere.flags[3] = b3;
    ctlSphere.flags[4] = b4;
    ctlSphere.flags[5] = b5;
    ctlSphere.calls++;
    return ctlSphere.ret;
}

struct LosCall {
    CVector start, end;
    bool flags[7];
    int calls;
    bool ret;
} ctlLos;
__attribute__((weak)) bool stubGetIsLineOfSightClear(
    const CVector& start, const CVector& end, bool b0,
    bool b1, bool b2, bool b3, bool b4, bool b5, bool b6)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
__attribute__((weak)) bool stubGetIsLineOfSightClear(
    const CVector& start, const CVector& end, bool b0,
    bool b1, bool b2, bool b3, bool b4, bool b5, bool b6) {
    ctlLos.start = start;
    ctlLos.end = end;
    ctlLos.flags[0] = b0;
    ctlLos.flags[1] = b1;
    ctlLos.flags[2] = b2;
    ctlLos.flags[3] = b3;
    ctlLos.flags[4] = b4;
    ctlLos.flags[5] = b5;
    ctlLos.flags[6] = b6;
    ctlLos.calls++;
    return ctlLos.ret;
}

__attribute__((weak)) uint32 ctlTimeMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");

static bool near(float a, float b) {
    return std::fabs(a - b) < 1e-5f;
}

int main() {
    // customCarPipelineSetupAtomicCB: forwards the atomic,
    // ignores data, returns the pipeline result.
    alignas(16) char atomicBuf[0xA8];
    alignas(16) char retBuf[0xA8];
    auto* atomic = reinterpret_cast<RpAtomic*>(atomicBuf);
    ctlPipeRet = reinterpret_cast<RpAtomic*>(retBuf);
    ctlPipeCalls = 0;
    CHECK(customCarPipelineSetupAtomicCB(atomic, nullptr) ==
          ctlPipeRet);
    CHECK(ctlPipeArg == atomic && ctlPipeCalls == 1);
    CHECK(customCarPipelineSetupAtomicCB(nullptr, atomicBuf) ==
          ctlPipeRet);
    CHECK(ctlPipeArg == nullptr && ctlPipeCalls == 2);

    // IsTeleportPointValid: sphere hit short-circuits.
    const CVector start{1.0f, 2.0f, 3.0f};
    const CVector end{4.0f, 5.0f, 6.0f};
    ctlSphere = {};
    ctlLos = {};
    ctlSphere.ret = atomicBuf; // non-null: blocked
    ctlLos.ret = true;
    CHECK(!IsTeleportPointValid(start, end));
    CHECK(ctlSphere.calls == 1 && ctlLos.calls == 0);
    CHECK(ctlSphere.pos.x == 4.0f && ctlSphere.pos.y == 5.0f &&
          ctlSphere.pos.z == 6.0f);
    CHECK(ctlSphere.radius == 0.35f);
    CHECK(ctlSphere.ignore == nullptr);
    CHECK(ctlSphere.flags[0] && ctlSphere.flags[1] &&
          ctlSphere.flags[2] && ctlSphere.flags[3] &&
          ctlSphere.flags[4] && !ctlSphere.flags[5]);

    // Sphere clear: result is the LOS test verbatim.
    ctlSphere.ret = nullptr;
    CHECK(IsTeleportPointValid(start, end));
    CHECK(ctlLos.calls == 1);
    CHECK(ctlLos.start.x == 1.0f && ctlLos.end.z == 6.0f);
    CHECK(ctlLos.flags[0] && ctlLos.flags[1] &&
          !ctlLos.flags[2] && ctlLos.flags[3] &&
          ctlLos.flags[4] && !ctlLos.flags[5] &&
          !ctlLos.flags[6]);
    ctlLos.ret = false;
    CHECK(!IsTeleportPointValid(start, end));

    // ModifyStringLabelForControlSetting: "_x" -> "_L".
    char label[16];
    auto modify = [&](const char* s) {
        std::strcpy(label, s);
        ModifyStringLabelForControlSetting(label);
        return label;
    };
    CHECK(std::strcmp(modify("AB_C"), "AB_L") == 0);
    CHECK(std::strcmp(modify("A_B"), "A_L") == 0);
    CHECK(std::strcmp(modify("XYZ_9"), "XYZ_L") == 0);
    CHECK(std::strcmp(modify("A__"), "A_L") == 0);
    CHECK(std::strcmp(modify("ABC_"), "ABC_") == 0);
    CHECK(std::strcmp(modify("_B"), "_B") == 0); // len < 3
    CHECK(std::strcmp(modify("AB"), "AB") == 0);
    CHECK(std::strcmp(modify(""), "") == 0);
    CHECK(std::strcmp(modify("ABC"), "ABC") == 0);

    // DoesLineSegmentIntersect.
    CHECK(DoesLineSegmentIntersect(0, 0, 2, 2, 0, 2, 2, 0));
    CHECK(!DoesLineSegmentIntersect(0, 0, 1, 0, 0, 1, 1, 1));
    CHECK(DoesLineSegmentIntersect(0, 0, 2, 0, 1, 0, 1, 2));
    CHECK(DoesLineSegmentIntersect(0, 0, 2, 0, 1, 0, 3, 0));
    // Quirk: collinear but disjoint still true.
    CHECK(DoesLineSegmentIntersect(0, 0, 1, 0, 2, 0, 3, 0));
    CHECK(!DoesLineSegmentIntersect(0, 0, 1, 1, 2, 0, 3, 1));
    // Degenerate point segment: on the line (even its
    // extension) true, off it false.
    CHECK(DoesLineSegmentIntersect(5, 5, 5, 5, 0, 0, 1, 1));
    CHECK(!DoesLineSegmentIntersect(5, 6, 5, 6, 0, 0, 1, 1));
    const float nan = std::numeric_limits<float>::quiet_NaN();
    CHECK(!DoesLineSegmentIntersect(nan, 0, 2, 2, 0, 2, 2, 0));
    CHECK(!DoesLineSegmentIntersect(0, 0, 2, 2, 0, 2, 2, nan));

    // FindClosestPtOnLine.
    RwV3d out{}, a{0, 0, 0}, b{10, 0, 0}, p{3, 4, 0};
    FindClosestPtOnLine(&out, &a, &b, &p);
    CHECK(near(out.x, 3) && near(out.y, 0) && near(out.z, 0));
    p = {-5, 4, 0}; // clamp to start
    FindClosestPtOnLine(&out, &a, &b, &p);
    CHECK(near(out.x, 0) && near(out.y, 0));
    p = {15, 4, 0}; // clamp to end
    FindClosestPtOnLine(&out, &a, &b, &p);
    CHECK(near(out.x, 10) && near(out.y, 0));
    a = {1, 2, 3};
    b = {1, 2, 3}; // zero-length: t = NaN -> 0, out = start
    p = {9, 9, 9};
    FindClosestPtOnLine(&out, &a, &b, &p);
    CHECK(out.x == 1 && out.y == 2 && out.z == 3);
    a = {0, 0, 0};
    b = {2, 2, 2};
    p = {2, 0, 0}; // t = 1/3
    FindClosestPtOnLine(&out, &a, &b, &p);
    CHECK(near(out.x, 2.0f / 3) && near(out.y, 2.0f / 3) &&
          near(out.z, 2.0f / 3));
    // Aliasing out == start and out == end.
    a = {0, 0, 0};
    b = {10, 10, 0};
    p = {10, 0, 0};
    FindClosestPtOnLine(&a, &a, &b, &p);
    CHECK(near(a.x, 5) && near(a.y, 5) && near(a.z, 0));
    a = {0, 0, 0};
    b = {10, 10, 0};
    FindClosestPtOnLine(&b, &a, &b, &p);
    CHECK(near(b.x, 5) && near(b.y, 5) && near(b.z, 0));

    // CamShakeNoPos through a raw CCamera-sized buffer.
    alignas(16) unsigned char cam[0xDB0];
    auto setCam = [&](uint32 startMs, float force) {
        std::memset(cam, 0, sizeof(cam));
        std::memcpy(cam + 0x60, &startMs, 4);
        std::memcpy(cam + 0x130, &force, 4);
    };
    auto camStart = [&] {
        uint32 v;
        std::memcpy(&v, cam + 0x60, 4);
        return v;
    };
    auto camForce = [&] {
        float v;
        std::memcpy(&v, cam + 0x130, 4);
        return v;
    };
    auto* camera = reinterpret_cast<CCamera*>(cam);

    // No decay yet, weaker shake: nothing refreshed.
    ctlTimeMs = 1000;
    setCam(1000, 1.0f);
    CamShakeNoPos(camera, 0.5f);
    CHECK(camForce() == 1.0f && camStart() == 1000);
    // Equal shake: still no refresh (skip on >=).
    CamShakeNoPos(camera, 1.0f);
    CHECK(camForce() == 1.0f && camStart() == 1000);
    // Stronger: stored with the current time.
    CamShakeNoPos(camera, 1.5f);
    CHECK(camForce() == 1.5f && camStart() == 1000);
    // 500 ms later force decayed to ~1.0; 1.2 wins.
    ctlTimeMs = 1500;
    CamShakeNoPos(camera, 1.2f);
    CHECK(camForce() == 1.2f && camStart() == 1500);
    // Long decay clamps at 0; a 0 shake does not refresh,
    // a positive one does.
    ctlTimeMs = 100000;
    CamShakeNoPos(camera, 0.0f);
    CHECK(camForce() == 1.2f && camStart() == 1500);
    CamShakeNoPos(camera, 0.25f);
    CHECK(camForce() == 0.25f && camStart() == 100000);
    // Stored force above the cap decays to 2, not 5.
    ctlTimeMs = 2000;
    setCam(2000, 5.0f);
    CamShakeNoPos(camera, 1.5f);
    CHECK(camForce() == 5.0f && camStart() == 2000);
    CamShakeNoPos(camera, 2.5f);
    CHECK(camForce() == 2.5f && camStart() == 2000);
    // NaN stored force decays to 2 (fminnm), so 1.0 loses.
    setCam(2000, nan);
    CamShakeNoPos(camera, 1.0f);
    CHECK(std::isnan(camForce()) && camStart() == 2000);
    // NaN new force is stored (skip only on >=).
    setCam(2000, 0.5f);
    CamShakeNoPos(camera, nan);
    CHECK(std::isnan(camForce()) && camStart() == 2000);
    // Unsigned wraparound of now - start.
    ctlTimeMs = 10;
    setCam(0xFFFFFFF6u, 1.0f); // elapsed 20 ms
    CamShakeNoPos(camera, 0.99f); // decayed ~0.98 < 0.99
    CHECK(camForce() == 0.99f && camStart() == 10);

    if (failures == 0)
        std::printf("test_misc_free3: all checks passed\n");
    return failures ? 1 : 0;
}
