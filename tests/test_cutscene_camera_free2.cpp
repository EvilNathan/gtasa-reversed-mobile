// Host tests for CutsceneCameraFree2 (reversed, not
// device-verified): FindSplinePathPositionVector/Float.
// External storage only (TheCamera raw buffer reached by the
// TERAMATI +0x860 offset, MAX_CUTJUMP_TIME); no
// libc/libm/std::/new/delete/vtable/typeinfo stubs, no vptr
// is ever constructed or asserted.

#undef NDEBUG
#include "../source/game/Core/CutsceneCameraFree2.h"

#include <cmath>
#include <cstdint>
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

static bool Near(float a, float b) { return std::fabs(a - b) < 1e-5f; }

// ---- external storage (data symbols, defined here) ----
alignas(16) char g_theCamera[0xDB0] asm("TheCamera");
float MAX_CUTJUMP_TIME = 32.0f; // .data initial value, TERAMATI

static void SetOffset(float x, float y, float z) {
    std::memcpy(g_theCamera + 0x860, &x, 4);
    std::memcpy(g_theCamera + 0x864, &y, 4);
    std::memcpy(g_theCamera + 0x868, &z, 4);
}

int main() {
    SetOffset(100.0f, 200.0f, 300.0f);

    // Vector path, count=3, stride 10 from index 1:
    // node = [time, P0 xyz, unused xyz, P1 xyz].
    // Linear segment (prev P1 == prev P0), 1000 ms segment
    // (> MAX_CUTJUMP_TIME, marker must not advance).
    float vpath[64] = {};
    vpath[0] = 3.0f;
    // node0 @1: time 0, P0 (0,0,0), unused, P1 == P0
    vpath[1] = 0.0f;
    // node1 @11: time 1, P0 (10,20,30), P2 slot (7,7,7)
    vpath[11] = 1.0f;
    vpath[12] = 10.0f; vpath[13] = 20.0f; vpath[14] = 30.0f;
    vpath[15] = 7.0f;  vpath[16] = 7.0f;  vpath[17] = 7.0f;
    vpath[18] = 10.0f; vpath[19] = 20.0f; vpath[20] = 30.0f;
    // node2 @21: time 2, P0 (20,40,60)
    vpath[21] = 2.0f;
    vpath[22] = 20.0f; vpath[23] = 40.0f; vpath[24] = 60.0f;

    CVector out;
    uint32 marker = 11;
    FindSplinePathPositionVector(&out, vpath, 500.0f, marker);
    CHECK(marker == 11);
    CHECK(Near(out.x, 105.0f) && Near(out.y, 210.0f) &&
          Near(out.z, 315.0f)); // lerp midpoint + offset

    // t clamps at 0 before the segment.
    marker = 11;
    FindSplinePathPositionVector(&out, vpath, -500.0f, marker);
    CHECK(Near(out.x, 100.0f) && Near(out.y, 200.0f) &&
          Near(out.z, 300.0f));

    // Past the end: t forced to 1, marker untouched.
    marker = 21;
    FindSplinePathPositionVector(&out, vpath, 2500.0f, marker);
    CHECK(marker == 21);
    CHECK(Near(out.x, 120.0f) && Near(out.y, 240.0f) &&
          Near(out.z, 360.0f));

    // Exact end (Timer == lastMs): divisor stays 1000.0f
    // (quirk), t = (2000 - 1000) / 1000 = 1 here; use a
    // prev time of 1.5 to expose t = 0.5 instead of 1.
    vpath[11] = 1.5f;
    marker = 21;
    FindSplinePathPositionVector(&out, vpath, 2000.0f, marker);
    CHECK(Near(out.x, 115.0f) && Near(out.y, 230.0f) &&
          Near(out.z, 345.0f));
    vpath[11] = 1.0f;

    // Bezier segment: prev P1 != prev P0. t = 0.5 weights
    // are 1/8, 3/8, 3/8, 1/8 for P0, P1, P2, P3.
    float bpath[64] = {};
    bpath[0] = 3.0f;
    bpath[1] = 0.0f;                       // node0 time
    bpath[2] = 0.0f; bpath[3] = 0.0f; bpath[4] = 0.0f;   // P0
    bpath[8] = 8.0f; bpath[9] = 16.0f; bpath[10] = 0.0f; // P1
    bpath[11] = 1.0f;                      // node1 time
    bpath[12] = 16.0f; bpath[13] = 16.0f; bpath[14] = 8.0f; // P3
    bpath[15] = 8.0f; bpath[16] = 0.0f; bpath[17] = 16.0f;  // P2
    bpath[21] = 2.0f;
    marker = 11;
    FindSplinePathPositionVector(&out, bpath, 500.0f, marker);
    // x: 3/8*8 + 3/8*8 + 1/8*16 = 8; y: 3/8*16 + 1/8*16 = 8;
    // z: 3/8*16 + 1/8*8 = 7. Plus offset.
    CHECK(Near(out.x, 108.0f) && Near(out.y, 208.0f) &&
          Near(out.z, 307.0f));

    // Short segment (20 ms <= MAX_CUTJUMP_TIME): marker
    // jumps one node, but t still uses the old segmentMs
    // (quirk): t = (10 - 20) / 20 < 0, clamped to 0, so the
    // result is the new prev node's P0.
    float spath[64] = {};
    spath[0] = 3.0f;
    spath[1] = 0.0f;   // node0 time, P0 (0,0,0), P1 == P0
    spath[11] = 0.02f; // node1 time, P0 (10,20,30)
    spath[12] = 10.0f; spath[13] = 20.0f; spath[14] = 30.0f;
    spath[18] = 10.0f; spath[19] = 20.0f; spath[20] = 30.0f;
    spath[21] = 1.0f;  // node2 time, P0 (20,40,60)
    spath[22] = 20.0f; spath[23] = 40.0f; spath[24] = 60.0f;
    marker = 11;
    FindSplinePathPositionVector(&out, spath, 10.0f, marker);
    CHECK(marker == 21);
    CHECK(Near(out.x, 110.0f) && Near(out.y, 220.0f) &&
          Near(out.z, 330.0f));

    // Marker past the end resets to the last node
    // ((41-1)/10 = 4 > count 3); buffer is padded because
    // the original reads pPath[marker] before resetting.
    vpath[41] = 1.0f; // segmentMs read from old marker (quirk)
    marker = 41;
    FindSplinePathPositionVector(&out, vpath, 1500.0f, marker);
    CHECK(marker == 21);
    CHECK(Near(out.x, 115.0f) && Near(out.y, 230.0f) &&
          Near(out.z, 345.0f));

    // NaN Timer: no advance, t NaN clamps to 0 (Vector).
    marker = 11;
    FindSplinePathPositionVector(
        &out, vpath, std::numeric_limits<float>::quiet_NaN(),
        marker);
    CHECK(marker == 11);
    CHECK(Near(out.x, 100.0f) && Near(out.y, 200.0f) &&
          Near(out.z, 300.0f));

    // Float path, count=3, stride 4 from index 1:
    // node = [time, P0, unused, P1]. Linear first segment.
    float fpath[64] = {};
    fpath[0] = 3.0f;
    fpath[1] = 0.0f; fpath[2] = 10.0f; fpath[4] = 10.0f;
    fpath[5] = 1.0f; fpath[6] = 20.0f; fpath[7] = 99.0f;
    fpath[8] = 20.0f;
    fpath[9] = 2.0f; fpath[10] = 40.0f;
    float fout = 0.0f;
    marker = 5;
    FindSplinePathPositionFloat(&fout, fpath, 250.0f, marker);
    CHECK(marker == 5);
    CHECK(Near(fout, 12.5f)); // no offset added

    // Bezier: prev P1 (18) != prev P0 (10), P2 = next
    // unused slot (22), P3 = next P0 (26); t=0.5 weights
    // 1/8,3/8,3/8,1/8 -> 1.25+6.75+8.25+3.25 = 19.5.
    fpath[4] = 18.0f; fpath[7] = 22.0f; fpath[6] = 26.0f;
    marker = 5;
    FindSplinePathPositionFloat(&fout, fpath, 500.0f, marker);
    CHECK(Near(fout, 19.5f));
    fpath[4] = 10.0f; fpath[6] = 20.0f;

    // Past the end and exact end both give the last P0
    // (Float divides by the real segment duration).
    marker = 9;
    FindSplinePathPositionFloat(&fout, fpath, 3000.0f, marker);
    CHECK(marker == 9 && Near(fout, 40.0f));
    marker = 9;
    FindSplinePathPositionFloat(&fout, fpath, 2000.0f, marker);
    CHECK(Near(fout, 40.0f));

    // Short segment advance, same old-segmentMs quirk is
    // absent here: Float recomputes segmentMs after the
    // advance, t = (10 - 20) / 980 < 0 -> new prev P0.
    float sfpath[64] = {};
    sfpath[0] = 3.0f;
    sfpath[1] = 0.0f;  sfpath[2] = 10.0f; sfpath[4] = 10.0f;
    sfpath[5] = 0.02f; sfpath[6] = 20.0f; sfpath[8] = 20.0f;
    sfpath[9] = 1.0f;  sfpath[10] = 40.0f;
    marker = 5;
    FindSplinePathPositionFloat(&fout, sfpath, 10.0f, marker);
    CHECK(marker == 9);
    CHECK(Near(fout, 20.0f));

    // Marker past the end resets ((17-1)/4 = 4 > 3).
    marker = 17;
    FindSplinePathPositionFloat(&fout, fpath, 1500.0f, marker);
    CHECK(marker == 9);
    CHECK(Near(fout, 30.0f));

    // NaN Timer: t NaN clamps to 1 (Float, fminnm/fmaxnm
    // quirk) -> next node's P0.
    marker = 5;
    FindSplinePathPositionFloat(
        &fout, fpath, std::numeric_limits<float>::quiet_NaN(),
        marker);
    CHECK(marker == 5);
    CHECK(Near(fout, 20.0f));

    if (failures == 0) {
        std::printf("test_cutscene_camera_free2: all checks "
                    "passed\n");
    }
    return failures != 0;
}
