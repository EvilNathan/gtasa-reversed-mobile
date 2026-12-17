// Host tests for PlayerPedFree2 (LOSBlockedBetweenPeds,
// GetTouchDistance). Recording fakes for the two externals;
// both are already reversed elsewhere, so the stubs are weak
// (attribute in front). No libc/libm/std:: stubs, no vptr
// assertions: entities are raw zeroed buffers with fields
// poked at their canonical offsets. Reversed != verified:
// these tests pin the behaviour read from the disassembly,
// not device behaviour.
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <limits>

#include "game/Peds/PlayerPedFree2.h"

namespace {

struct Raw {
    alignas(16) char b[0x1000];
    Raw() { std::memset(b, 0, sizeof(b)); }
};
template <typename T>
void Put(void* p, int offset, T value) {
    std::memcpy(static_cast<char*>(p) + offset, &value, sizeof(T));
}

Raw g_from, g_to, g_other, g_matrix;
int g_boneCalls = 0;
void* g_bonePed[16] = {};
uint32 g_boneId[16] = {};
bool g_boneFlag[16] = {};
int g_losCalls = 0;
CVector g_losStart, g_losEnd;
bool g_losBools[8] = {};
bool g_losResult = false;
CEntity* g_losHit = nullptr;

void Reset() {
    g_from = Raw();
    g_to = Raw();
    g_other = Raw();
    g_matrix = Raw();
    g_boneCalls = 0;
    g_losCalls = 0;
    g_losResult = false;
    g_losHit = nullptr;
}
CEntity* From() { return reinterpret_cast<CEntity*>(g_from.b); }
CEntity* To() { return reinterpret_cast<CEntity*>(g_to.b); }

} // namespace

// Weak: CPed::GetBonePosition is reversed in Peds/Ped.cpp.
__attribute__((weak)) void FakeGetBonePosition(void* ped, RwV3d& out,
                                               uint32 bone, bool flag)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
__attribute__((weak)) void FakeGetBonePosition(void* ped, RwV3d& out,
                                               uint32 bone, bool flag) {
    assert(g_boneCalls < 16);
    g_bonePed[g_boneCalls] = ped;
    g_boneId[g_boneCalls] = bone;
    g_boneFlag[g_boneCalls] = flag;
    ++g_boneCalls;
    if (ped == g_from.b)
        out = RwV3d{10.0f, 11.0f, 12.0f};
    else
        out = RwV3d{20.0f, 21.0f, 22.0f};
}

// Weak: CWorld::ProcessLineOfSight is reversed in Core/World.cpp.
__attribute__((weak)) bool FakeProcessLineOfSight(
    const CVector& start, const CVector& end, CColPoint&, CEntity*& hit,
    bool b0, bool b1, bool b2, bool b3, bool b4, bool b5, bool b6,
    bool b7)
    asm("_ZN6CWorld18ProcessLineOfSightERK7CVectorS2_R9CColPoint"
        "RP7CEntitybbbbbbbb");
__attribute__((weak)) bool FakeProcessLineOfSight(
    const CVector& start, const CVector& end, CColPoint&, CEntity*& hit,
    bool b0, bool b1, bool b2, bool b3, bool b4, bool b5, bool b6,
    bool b7) {
    ++g_losCalls;
    g_losStart = start;
    g_losEnd = end;
    g_losBools[0] = b0;
    g_losBools[1] = b1;
    g_losBools[2] = b2;
    g_losBools[3] = b3;
    g_losBools[4] = b4;
    g_losBools[5] = b5;
    g_losBools[6] = b6;
    g_losBools[7] = b7;
    hit = g_losHit;
    return g_losResult;
}

namespace {

void TestLosNonPedEndpoints() {
    Reset();
    // from: type 2 (vehicle), no matrix -> simple transform.
    Put<uint8>(g_from.b, 0x5A, 2);
    Put<float>(g_from.b, 0x08, 1.0f);
    Put<float>(g_from.b, 0x0C, 2.0f);
    Put<float>(g_from.b, 0x10, 3.0f);
    // to: type 1 (building) with matrix -> translation +0x30.
    Put<uint8>(g_to.b, 0x5A, 1);
    Put<void*>(g_to.b, 0x18, g_matrix.b);
    Put<float>(g_matrix.b, 0x30, 4.0f);
    Put<float>(g_matrix.b, 0x34, 5.0f);
    Put<float>(g_matrix.b, 0x38, 6.0f);
    // Simple transform of `to` must be ignored (matrix wins).
    Put<float>(g_to.b, 0x08, 99.0f);

    g_losResult = true;
    g_losHit = reinterpret_cast<CEntity*>(g_other.b);
    assert(LOSBlockedBetweenPeds(From(), To()));
    assert(g_boneCalls == 0);
    assert(g_losCalls == 1);
    assert(g_losStart.x == 1.0f && g_losStart.y == 2.0f &&
           g_losStart.z == 3.0f);
    assert(g_losEnd.x == 4.0f && g_losEnd.y == 5.0f &&
           g_losEnd.z == 6.0f);
    const bool want[8] = {true, false, false, true,
                          false, false, false, true};
    for (int i = 0; i < 8; ++i)
        assert(g_losBools[i] == want[i]);

    // Hit is `to` itself: not blocked.
    g_losHit = To();
    assert(!LOSBlockedBetweenPeds(From(), To()));
    // No hit at all: not blocked, whatever the entity out is.
    g_losResult = false;
    g_losHit = reinterpret_cast<CEntity*>(g_other.b);
    assert(!LOSBlockedBetweenPeds(From(), To()));
    g_losHit = nullptr;
    assert(!LOSBlockedBetweenPeds(From(), To()));
}

void TestLosPedEndpoints() {
    Reset();
    // Type 3 with status bits set above it still counts as ped.
    Put<uint8>(g_from.b, 0x5A, static_cast<uint8>(3 | (20 << 3)));
    Put<uint8>(g_to.b, 0x5A, 3);
    g_losResult = true;
    g_losHit = reinterpret_cast<CEntity*>(g_other.b);

    // Neither ducking: bone positions verbatim.
    assert(LOSBlockedBetweenPeds(From(), To()));
    assert(g_boneCalls == 2);
    assert(g_bonePed[0] == g_from.b && g_bonePed[1] == g_to.b);
    assert(g_boneId[0] == 4 && g_boneId[1] == 4);
    assert(!g_boneFlag[0] && !g_boneFlag[1]);
    assert(g_losStart.z == 12.0f && g_losEnd.z == 22.0f);

    // Both ducking (byte +0x587 bit 2): only `from` rises.
    Put<uint8>(g_from.b, 0x587, 0x04);
    Put<uint8>(g_to.b, 0x587, 0x04);
    assert(LOSBlockedBetweenPeds(From(), To()));
    assert(g_losStart.x == 10.0f && g_losStart.y == 11.0f);
    assert(std::fabs(g_losStart.z - 12.35f) < 1e-6f);
    assert(g_losEnd.z == 22.0f);

    // Other bits of that byte do not count.
    Put<uint8>(g_from.b, 0x587, 0xFB);
    assert(LOSBlockedBetweenPeds(From(), To()));
    assert(g_losStart.z == 12.0f);
}

void TestTouchInside() {
    float dist = -1.0f;
    // Centre (50,50), midZ 4: distance is |midZ| alone.
    assert(GetTouchDistance(false, 50.0f, 50.0f, 20.0f,
                            CVector(50.0f, 40.0f, 3.0f),
                            CVector(50.0f, 60.0f, 5.0f), &dist));
    assert(dist == 4.0f);
    // Leading bool is unread: same result with true.
    dist = -1.0f;
    assert(GetTouchDistance(true, 50.0f, 50.0f, 20.0f,
                            CVector(50.0f, 40.0f, 3.0f),
                            CVector(50.0f, 60.0f, 5.0f), &dist));
    assert(dist == 4.0f);
    // 3-4-5 in the tap plane, z terms cancel to 0.
    assert(GetTouchDistance(false, 53.0f, 54.0f, 20.0f,
                            CVector(50.0f, 40.0f, -2.0f),
                            CVector(50.0f, 60.0f, 2.0f), &dist));
    assert(dist == 5.0f);
}

void TestTouchRejects() {
    const CVector head(50.0f, 40.0f, 0.0f), foot(50.0f, 60.0f, 0.0f);
    // Box edges: head-half = (40,30), foot+half = (60,70).
    // Equality on any edge rejects and leaves *out untouched.
    const float taps[][2] = {{40.0f, 50.0f}, {39.0f, 50.0f},
                             {50.0f, 30.0f}, {50.0f, 29.0f},
                             {60.0f, 50.0f}, {61.0f, 50.0f},
                             {50.0f, 70.0f}, {50.0f, 71.0f}};
    for (const auto& tap : taps) {
        float dist = -7.0f;
        assert(!GetTouchDistance(false, tap[0], tap[1], 20.0f, head,
                                 foot, &dist));
        assert(dist == -7.0f);
    }
    // Null out pointer rejects even for a centred tap.
    assert(!GetTouchDistance(false, 50.0f, 50.0f, 20.0f, head, foot,
                             nullptr));
    // Negative size inverts the box: low edge already past tap.
    float dist = -7.0f;
    assert(!GetTouchDistance(false, 50.0f, 50.0f, -20.0f, head, foot,
                             &dist));
    assert(dist == -7.0f);
}

void TestTouchNanQuirks() {
    const float nan = std::numeric_limits<float>::quiet_NaN();
    const CVector head(50.0f, 40.0f, 0.0f), foot(50.0f, 60.0f, 0.0f);
    float dist = -7.0f;
    // NaN tap rejects at the x-high check.
    assert(!GetTouchDistance(false, nan, 50.0f, 20.0f, head, foot,
                             &dist));
    assert(dist == -7.0f);
    // NaN foot edge rejects.
    assert(!GetTouchDistance(false, 50.0f, 50.0f, 20.0f, head,
                             CVector(nan, 60.0f, 0.0f), &dist));
    assert(dist == -7.0f);
    // NaN head edge passes the low check and yields NaN distance.
    assert(GetTouchDistance(false, 50.0f, 50.0f, 20.0f,
                            CVector(nan, 40.0f, 0.0f), foot, &dist));
    assert(std::isnan(dist));
}

} // namespace

int main() {
    TestLosNonPedEndpoints();
    TestLosPedEndpoints();
    TestTouchInside();
    TestTouchRejects();
    TestTouchNanQuirks();
    std::printf("test_player_ped_free2: ok\n");
    return 0;
}
