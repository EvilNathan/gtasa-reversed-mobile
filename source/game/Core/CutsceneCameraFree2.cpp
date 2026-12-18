#include "CutsceneCameraFree2.h"

#include <cmath>
// Definisi storage TU ini (audit adapter dua-sisi):
// sebelumnya hanya extern di semua TU, sehingga referensi
// rev mengikat objek libGTASA.so asli dan rev_<nama>
// adapter tidak ada. Ukuran/alamat/init symtab+.data asli
// persis (TERAMATI); .bss nol.
extern "C" { float MAX_CUTJUMP_TIME = 32.0f; } // 0x88B7A8 .data

// Bodies from the arm64 disassembly (see the header for the
// path layout, marker rules and quirks). Reversed, NOT
// verified on device. fmaf is used where the original has
// fmadd/fmsub so the rounding matches (TERAMATI).

namespace {

// fcvtzu w, s: saturating float -> uint32, NaN -> 0.
uint32 CountFromFloat(float value) {
    if (!(value > 0.0f)) {
        return 0;
    }
    if (value >= 4294967296.0f) {
        return 0xFFFFFFFFu;
    }
    return static_cast<uint32>(value);
}

// Cubic Bezier component with the original's grouping:
// u^3*P0 + 3t*u^2*P1, then += u*(3t^2*P2), then += t^3*P3.
float Bezier(float p0, float p1, float p2, float p3, float t,
             float u, float t3, float u3) {
    float result = std::fmaf(u3, p0, 3.0f * t * (u * u) * p1);
    result = std::fmaf(u, 3.0f * (t * t) * p2, result);
    return std::fmaf(t3, p3, result);
}

} // namespace

// 0x54DDFC (596 B), cutscenecamera.cpp:109.
void FindSplinePathPositionVector(CVector* pResult, float* pPath,
                                  float Timer, uint32& ArrayMarker) {
    const uint32 count = CountFromFloat(pPath[0]);
    const uint32 lastMarker = count * 10 - 9;
    uint32 marker = ArrayMarker;
    const float lastMs = pPath[lastMarker] * 1000.0f;
    // Quirk: stays 1000.0f when lastMs <= Timer (see header).
    float segmentMs = 1000.0f;
    if (lastMs > Timer) {
        segmentMs = (pPath[marker] - pPath[marker - 10]) * 1000.0f;
        if ((marker - 1) / 10 > count) {
            marker = lastMarker;
            ArrayMarker = marker;
        } else if (segmentMs <= MAX_CUTJUMP_TIME) {
            marker = (marker + 9) / 10 > count ? lastMarker
                                               : marker + 10;
            ArrayMarker = marker;
        }
    }

    float t = std::fmaf(pPath[marker - 10], -1000.0f, Timer) /
              segmentMs;
    if (t > 1.0f) {
        t = 1.0f;
    } else if (!(t >= 0.0f)) {
        t = 0.0f; // also NaN (ordered compares, quirk)
    }
    if (lastMs < Timer) {
        t = 1.0f;
    }

    const float* prev = pPath + (marker - 10); // time, P0, ?, P1
    const float* next = pPath + marker;        // time, P3, P2, ?
    CVector result;
    if (prev[7] == prev[1] && prev[8] == prev[2] &&
        prev[9] == prev[3]) {
        result.x = std::fmaf(t, next[1] - prev[1], prev[1]);
        result.y = std::fmaf(t, next[2] - prev[2], prev[2]);
        result.z = std::fmaf(t, next[3] - prev[3], prev[3]);
    } else {
        const float u = 1.0f - t;
        const float t3 = t * (t * t);
        const float u3 = u * (u * u);
        result.x = Bezier(prev[1], prev[7], next[4], next[1], t, u,
                          t3, u3);
        result.y = Bezier(prev[2], prev[8], next[5], next[2], t, u,
                          t3, u3);
        result.z = Bezier(prev[3], prev[9], next[6], next[3], t, u,
                          t3, u3);
    }
    result.x += TheCamera.m_vecCutSceneOffset.x;
    result.y += TheCamera.m_vecCutSceneOffset.y;
    result.z += TheCamera.m_vecCutSceneOffset.z;
    *pResult = result;
}

// 0x54E050 (316 B), cutscenecamera.cpp:238.
void FindSplinePathPositionFloat(float* pResult, float* pPath,
                                 float Timer, uint32& ArrayMarker) {
    const uint32 count = CountFromFloat(pPath[0]);
    const uint32 lastMarker = count * 4 - 3;
    uint32 marker = ArrayMarker;
    const float lastMs = pPath[lastMarker] * 1000.0f;
    if (lastMs > Timer) {
        if ((marker - 1) / 4 > count) {
            marker = lastMarker;
            ArrayMarker = marker;
        } else if ((pPath[marker] - pPath[marker - 4]) * 1000.0f <=
                   MAX_CUTJUMP_TIME) {
            marker = (marker + 3) / 4 > count ? lastMarker
                                              : marker + 4;
            ArrayMarker = marker;
        }
    }

    const float segmentMs =
        (pPath[marker] - pPath[marker - 4]) * 1000.0f;
    float t = std::fmaf(-pPath[marker - 4], 1000.0f, Timer) /
              segmentMs;
    // fminnm/fmaxnm: NaN t clamps to 1 (quirk, see header).
    t = std::fmax(std::fmin(t, 1.0f), 0.0f);
    if (lastMs < Timer) {
        t = 1.0f;
    }

    const float* prev = pPath + (marker - 4); // time, P0, ?, P1
    const float* next = pPath + marker;       // time, P3, P2, ?
    if (prev[3] == prev[1]) {
        *pResult = std::fmaf(t, next[1] - prev[1], prev[1]);
    } else {
        const float u = 1.0f - t;
        const float t3 = t * (t * t);
        const float u3 = u * (u * u);
        *pResult =
            Bezier(prev[1], prev[3], next[2], next[1], t, u, t3, u3);
    }
}
