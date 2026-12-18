#pragma once

#include "../../core/Types.h"
#include "Vector.h"

// CHeliCamSettings — original class defined inside Core/Camera.cpp
// (DWARF decl Camera.cpp:17533, byte_size 0x9C, no vtable: first
// member at offset 0; DWARF carries no member list). All 3 ledger
// symbols are reimplemented in HeliCamSettings.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11): RandomiseABit 0x4C09FC, Reset 0x4C0ACC,
// SetDefault 0x4C0AFC. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Layout below is reconstructed from those three bodies plus the
// only user of the sole instance gHCM @ 0xBBBA98 (BSS, 0x9C),
// CCam::Process_DW_HeliChaseCam 0x4AC06C, where SetDefault /
// RandomiseABit / Reset are inlined (no direct BL to any of the
// three out-of-line bodies exists in .text — TERAMATI). Offsets
// and field widths are TERAMATI; member names are INFERENSI from
// that usage, original names BELUM TERBUKTI. Fields whose role
// could not be pinned keep neutral m_fieldXX names.
//
// Ctor (DWARF decl Camera.cpp:17573) has no out-of-line symbol;
// inlined at the gHCM global-init site (0x234BB4) it writes
// exactly the SetDefault values and nothing else (TERAMATI), so
// the inline ctor below just calls SetDefault(). Deviation:
// CVector's default member initialisers also zero m_vecEnd /
// m_vecStart / m_vecSaved here, which the original ctor leaves
// untouched (harmless for gHCM, BSS-zeroed anyway).
//
// Integration conflict (do not edit that file from here; dedupe
// when integrating): Cam.cpp defines `uint8 gHCM[0x9C]
// asm("gHCM")` and reaches it by raw offset. Remove that
// definition (HeliCamSettings.cpp owns the typed one) and
// rewrite those accesses via this header.
class CHeliCamSettings {
public:
    CVector m_vecEnd;        // 0x00 interp. end (INFERENSI)
    CVector m_vecStart;      // 0x0C interp. start (INFERENSI)
    float m_fDistEnd;        // 0x18 default 50, randomised
    float m_fDistStart;      // 0x1C default 30, randomised
    float m_fHeightOffset;   // 0x20 default 55, randomised
    float m_fSideOffset;     // 0x24 default 50, randomised
    float m_field28;         // 0x28 default 0.05, randomised
    float m_fFovStart;       // 0x2C default 70 (INFERENSI)
    float m_fFovEnd;         // 0x30 default 22 (INFERENSI)
    float m_field34;         // 0x34 default 1, interp. divisor
    float m_field38;         // 0x38 default 0, unused by user
    float m_field3C;         // 0x3C default 10, unused by user
    bool m_bField40;         // 0x40
    uint8 m_pad41[3];        // 0x41
    int32 m_counter44;       // 0x44 default/reset from 0x48
    int32 m_counterMax48;    // 0x48 default 30 (INFERENSI)
    CVector m_vecSaved;      // 0x4C saved position (INFERENSI)
    int32 m_numAttempts58;   // 0x58 default 8 (INFERENSI)
    bool m_bField5C;         // 0x5C
    uint8 m_pad5D[3];        // 0x5D
    int32 m_counterMax60;    // 0x60 default 60 (INFERENSI)
    int32 m_counter64;       // 0x64 default/reset from 0x60
    float m_fDistZoomStart;  // 0x68 default 100 (INFERENSI)
    float m_fDistZoomEnd;    // 0x6C default 110 (INFERENSI)
    float m_fZoomAmount;     // 0x70 default 10 (TERAMATI 0x4C0B34)
    float m_fMinDist;        // 0x74 default 5 (INFERENSI)
    float m_field78;         // 0x78 default 12
    float m_field7C;         // 0x7C default 48, reset 0x2C-0x30
    bool m_bField80;         // 0x80
    bool m_bNoFovZoom;       // 0x81 (INFERENSI)
    uint8 m_pad82[2];        // 0x82
    float m_fFovZoomFrom;    // 0x84 (INFERENSI)
    bool m_bZoomTriggered;   // 0x88 (INFERENSI)
    uint8 m_pad89[3];        // 0x89
    int32 m_timeZoomStart;   // 0x8C (INFERENSI)
    int32 m_timeZoomEnd;     // 0x90 (INFERENSI)
    float m_fZoomThreshold;  // 0x94 default 0.75 (INFERENSI)
    int32 m_zoomDuration;    // 0x98 default 4000 (INFERENSI)

    CHeliCamSettings() { SetDefault(); } // inlined, no symbol
    ~CHeliCamSettings() = default;       // inlined, no symbol

    void RandomiseABit(); // 0x4C09FC
    void Reset();         // 0x4C0ACC
    void SetDefault();    // 0x4C0AFC
};

VALIDATE_SIZE(CHeliCamSettings, 0x9C);
VALIDATE_OFFSET(CHeliCamSettings, m_vecEnd, 0x00);
VALIDATE_OFFSET(CHeliCamSettings, m_vecStart, 0x0C);
VALIDATE_OFFSET(CHeliCamSettings, m_fDistEnd, 0x18);
VALIDATE_OFFSET(CHeliCamSettings, m_fDistStart, 0x1C);
VALIDATE_OFFSET(CHeliCamSettings, m_fHeightOffset, 0x20);
VALIDATE_OFFSET(CHeliCamSettings, m_fSideOffset, 0x24);
VALIDATE_OFFSET(CHeliCamSettings, m_field28, 0x28);
VALIDATE_OFFSET(CHeliCamSettings, m_fFovStart, 0x2C);
VALIDATE_OFFSET(CHeliCamSettings, m_fFovEnd, 0x30);
VALIDATE_OFFSET(CHeliCamSettings, m_field34, 0x34);
VALIDATE_OFFSET(CHeliCamSettings, m_field38, 0x38);
VALIDATE_OFFSET(CHeliCamSettings, m_field3C, 0x3C);
VALIDATE_OFFSET(CHeliCamSettings, m_bField40, 0x40);
VALIDATE_OFFSET(CHeliCamSettings, m_counter44, 0x44);
VALIDATE_OFFSET(CHeliCamSettings, m_counterMax48, 0x48);
VALIDATE_OFFSET(CHeliCamSettings, m_vecSaved, 0x4C);
VALIDATE_OFFSET(CHeliCamSettings, m_numAttempts58, 0x58);
VALIDATE_OFFSET(CHeliCamSettings, m_bField5C, 0x5C);
VALIDATE_OFFSET(CHeliCamSettings, m_counterMax60, 0x60);
VALIDATE_OFFSET(CHeliCamSettings, m_counter64, 0x64);
VALIDATE_OFFSET(CHeliCamSettings, m_fDistZoomStart, 0x68);
VALIDATE_OFFSET(CHeliCamSettings, m_fDistZoomEnd, 0x6C);
VALIDATE_OFFSET(CHeliCamSettings, m_fZoomAmount, 0x70);
VALIDATE_OFFSET(CHeliCamSettings, m_fMinDist, 0x74);
VALIDATE_OFFSET(CHeliCamSettings, m_field78, 0x78);
VALIDATE_OFFSET(CHeliCamSettings, m_field7C, 0x7C);
VALIDATE_OFFSET(CHeliCamSettings, m_bField80, 0x80);
VALIDATE_OFFSET(CHeliCamSettings, m_bNoFovZoom, 0x81);
VALIDATE_OFFSET(CHeliCamSettings, m_fFovZoomFrom, 0x84);
VALIDATE_OFFSET(CHeliCamSettings, m_bZoomTriggered, 0x88);
VALIDATE_OFFSET(CHeliCamSettings, m_timeZoomStart, 0x8C);
VALIDATE_OFFSET(CHeliCamSettings, m_timeZoomEnd, 0x90);
VALIDATE_OFFSET(CHeliCamSettings, m_fZoomThreshold, 0x94);
VALIDATE_OFFSET(CHeliCamSettings, m_zoomDuration, 0x98);

extern CHeliCamSettings gHCM asm("gHCM"); // 0xBBBA98
