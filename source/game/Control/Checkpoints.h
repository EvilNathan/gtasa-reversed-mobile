#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"        // CVector
#include "../Renderer/PostEffects.h" // RwRGBA, RwRenderState

// CCheckpoint / CCheckpoints — original in Renderer/specialfx.h
// (DWARF decl specialfx.h:364 / :383, sizes 0x38 / 0x01, the
// latter all-static), bodies in Renderer/specialfx.cpp. Placed
// under Control/ per task assignment. All 8 ledger CCheckpoints
// symbols reimplemented in Checkpoints.cpp from the arm64
// disassembly of the locked target build (SHA-256 12527bfd...).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// CONFLICTS for the coordinator (do not include together):
// - Scripts/TheScripts.cpp and tests/test_the_scripts.cpp carry
//   placeholder `class CCheckpoints` with PlaceMarker taking
//   CVector*/CVector*/int32 (wrong: DWARF/disasm show
//   CVector&/CVector&/int16, mangled ...R7CVectorS1_fhhhhtfs)
//   and void* return (original returns CCheckpoint*).
// - tests/collision_stubs.cpp stubs that wrong PlaceMarker
//   mangling (...P7CVectorS1_fhhhhtfi); DeleteCP stub matches.
// - CCheckpoint::Render (0x6E8314, 1204 bytes) is a separate
//   ledger class, still unmapped; only declared here.
// - RwRGBA is reused from Renderer/PostEffects.h; other local
//   definitions exist (see that header). Dedupe at integration.

class CCheckpoint {
public:
    // DWARF specialfx.h:367-379 (TERAMATI types/order/offsets).
    uint16 m_nType;          // 0x00
    bool m_bIsUsed;          // 0x02
    bool m_rotFlag;          // 0x03
    uint32 m_nIdentifier;    // 0x04
    RwRGBA rwColour;         // 0x08
    uint16 m_nPulsePeriod;   // 0x0C
    int16 m_nRotateRate;     // 0x0E
    CVector m_pos;           // 0x10
    CVector m_pointDir;      // 0x1C
    float m_fPulseFraction;  // 0x28
    float m_fSize;           // 0x2C
    float m_fCameraRange;    // 0x30
    float m_multiSize;       // 0x34

    void Render(); // 0x6E8314, not reversed here (see above)
};

VALIDATE_SIZE(CCheckpoint, 0x38);
VALIDATE_OFFSET(CCheckpoint, m_nType, 0x00);
VALIDATE_OFFSET(CCheckpoint, m_bIsUsed, 0x02);
VALIDATE_OFFSET(CCheckpoint, m_rotFlag, 0x03);
VALIDATE_OFFSET(CCheckpoint, m_nIdentifier, 0x04);
VALIDATE_OFFSET(CCheckpoint, rwColour, 0x08);
VALIDATE_OFFSET(CCheckpoint, m_nPulsePeriod, 0x0C);
VALIDATE_OFFSET(CCheckpoint, m_nRotateRate, 0x0E);
VALIDATE_OFFSET(CCheckpoint, m_pos, 0x10);
VALIDATE_OFFSET(CCheckpoint, m_pointDir, 0x1C);
VALIDATE_OFFSET(CCheckpoint, m_fPulseFraction, 0x28);
VALIDATE_OFFSET(CCheckpoint, m_fSize, 0x2C);
VALIDATE_OFFSET(CCheckpoint, m_fCameraRange, 0x30);
VALIDATE_OFFSET(CCheckpoint, m_multiSize, 0x34);

class CCheckpoints {
public:
    // DWARF specialfx.h:386-387; original globals
    // m_aCheckPtArray 0xCFD270, NumActiveCPts 0xCFD970
    // (GOT relocations, TERAMATI). NumActiveCPts is only ever
    // zeroed by Init in these 8 functions: PlaceMarker does not
    // increment it and DeleteCP does not decrement it (quirk).
    static CCheckpoint m_aCheckPtArray[32];
    static int32 NumActiveCPts;

    static void Init();     // 0x6E4424
    static void Shutdown(); // 0x6E87C8, empty (single ret)
    static void Update();   // 0x6E4D78
    // First identifier match wins; m_bIsUsed is NOT checked, so
    // id 0 matches the first unused/deleted slot (quirk).
    static void UpdatePos(uint32 id, CVector& pos);   // 0x6E87CC
    static void SetHeading(uint32 id, float heading); // 0x6E8838
    static void Render();                             // 0x6E5A30
    // Parameter names INFERENSI; types/order DWARF TERAMATI.
    // m_rotFlag and m_multiSize are left untouched (quirk).
    static CCheckpoint* PlaceMarker(uint32 id, uint16 type,
                                    CVector& pos, CVector& pointTo,
                                    float size, uint8 r, uint8 g,
                                    uint8 b, uint8 a,
                                    uint16 pulsePeriod,
                                    float pulseFraction,
                                    int16 rotateRate); // 0x6E88C8
    static void DeleteCP(uint32 id, uint16 type);      // 0x6E8B30
};

VALIDATE_SIZE(CCheckpoints, 0x1);
