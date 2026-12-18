// CHeliCamSettings — see HeliCamSettings.h for scope/status.
// Bodies follow the arm64 disassembly of the locked target
// build; addresses in comments are the original entry points.
#include "HeliCamSettings.h"

#include <cmath>
#include <cstdlib>

// Typed definition (0xBBBA98). Cam.cpp still carries the old
// uint8[0x9C] definition; dedupe at integration (see header).
CHeliCamSettings gHCM asm("gHCM");

// 0x4C09FC. Five libc rand() calls (PLT 0x229460, GOT slot
// 0x845AE0, R_AARCH64_JUMP_SLOT rand@LIBC — TERAMATI), one per
// field, in offset order. Each factor is
// fma(rand() * 2^-31, scale, base) — fmadd in the original, so
// std::fmaf keeps the single rounding. Quirks kept: the
// divisor is 2^31, not RAND_MAX, so the factor never reaches
// its top end (m_fDistEnd x[0.1, 1.5), m_fDistStart /
// m_fHeightOffset / m_fSideOffset x[0.5, 1.0), m_field28
// x[0.5, 2.0)); repeated calls keep shrinking the middle three
// fields toward zero, nothing restores them here.
void CHeliCamSettings::RandomiseABit() {
    m_fDistEnd *= std::fmaf(static_cast<float>(std::rand()) * 0x1p-31f,
                            1.4f, 0.1f);
    m_fDistStart *= std::fmaf(static_cast<float>(std::rand()) * 0x1p-31f,
                              0.5f, 0.5f);
    m_fHeightOffset *=
        std::fmaf(static_cast<float>(std::rand()) * 0x1p-31f, 0.5f, 0.5f);
    m_fSideOffset *=
        std::fmaf(static_cast<float>(std::rand()) * 0x1p-31f, 0.5f, 0.5f);
    m_field28 *= std::fmaf(static_cast<float>(std::rand()) * 0x1p-31f,
                           1.5f, 0.5f);
}

// 0x4C0ACC. Only these seven writes (TERAMATI): the randomised
// fields, vectors, m_vecSaved, m_fFovZoomFrom and the zoom
// times all survive a Reset untouched. m_bField80/m_bNoFovZoom
// are cleared by one strh at +0x80 in the original.
void CHeliCamSettings::Reset() {
    m_bField40 = false;
    m_bField5C = false;
    m_bField80 = false;
    m_bNoFovZoom = false;
    m_bZoomTriggered = false;
    m_counter44 = m_counterMax48;
    m_counter64 = m_counterMax60;
    m_field7C = m_fFovStart - m_fFovEnd;
}

// 0x4C0AFC. Writes every field listed below and nothing else
// (TERAMATI): m_vecEnd/m_vecStart, m_vecSaved, m_fFovZoomFrom,
// m_timeZoomStart/m_timeZoomEnd and all padding keep whatever
// they held. Same body the inlined ctor runs at 0x234BB4.
void CHeliCamSettings::SetDefault() {
    m_fDistEnd = 50.0f;
    m_fDistStart = 30.0f;
    m_fHeightOffset = 55.0f;
    m_fSideOffset = 50.0f;
    m_field28 = 0.05f;
    m_fFovStart = 70.0f;
    m_fFovEnd = 22.0f;
    m_field34 = 1.0f;
    m_field38 = 0.0f;
    m_field3C = 10.0f;
    m_bField40 = false;
    m_counter44 = 30;
    m_counterMax48 = 30;
    m_numAttempts58 = 8;
    m_bField5C = false;
    m_counterMax60 = 60;
    m_counter64 = 60;
    m_fDistZoomStart = 100.0f;
    m_fDistZoomEnd = 110.0f;
    m_fZoomAmount = 10.0f; // INFERENSI r17: diff @0x72 orig=20 rev=00 (10.0f byte2)
    m_fMinDist = 5.0f;
    m_field78 = 12.0f;
    m_field7C = 48.0f;
    m_bField80 = false;
    m_bNoFovZoom = false;
    m_bZoomTriggered = false;
    m_fZoomThreshold = 0.75f;
    m_zoomDuration = 4000;
}
