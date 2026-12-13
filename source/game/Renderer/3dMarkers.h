#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "../Maths/Matrix.h"

// C3dMarkers / C3dMarker — original in Renderer/specialfx.cpp
// (DWARF decl Renderer/specialfx.h:208 C3dMarker size 0xB8,
// :259 C3dMarkers size 1, all members static). All 21 ledger
// C3dMarkers symbols are reimplemented in 3dMarkers.cpp from the
// arm64 disassembly of the locked target (0x582210..0x582370 and
// 0x6E371C..0x6E8314). The 6 C3dMarker symbols are a separate
// ledger class: declared here, defined elsewhere (external).
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly) unless marked otherwise.
//
// Integration conflicts (dedupe when integrating):
// - CRGBA/RwRGBA are defined here (4 bytes r/g/b/a);
//   Renderer/Sprite2d.h defines its own CRGBA. One must win.
// - Radar.cpp/TheScripts.cpp declare local C3dMarkers stubs with
//   a COLMISSIONMARKER member that does not exist in DWARF/nm
//   of the locked build (no such symbol); not reproduced here.
// - m_colDiamondMat is declared in DWARF (specialfx.h:318) but
//   has NO symbol in the binary (nm: only m_colDiamond at
//   0xCFD264, m_angleDiamond at 0xCFD268), so it is declared
//   without a definition, matching the original.
//
// Quirks preserved (TERAMATI, see .cpp): sentinel m_nType==0x101
// marks a free slot; PlaceMarkerCone ignores its alpha argument
// (uses m_colDiamond.a) and only places at distance >= 1.6;
// PlaceMarkerSet divides alpha by 3 and forces rotateRate=1;
// User3dMarkerSet calls CHudColours::GetRGBA three times;
// SaveUser3dMarkers mallocs/copies/frees per slot; render-state
// save slots live inside CPostEffects::ms_imf+0x140..; the
// atomic colour callback returns nullptr (first atomic only);
// direction arrows are one-shot (bActive cleared after draw).

struct RpClump;
struct RpAtomic;
struct RpMaterial;
struct RwObject;

// RwRGBA / CRGBA (4 bytes; CRGBA inherits RwRGBA in original).
struct RwRGBA {
    uint8 r, g, b, a;
};
VALIDATE_SIZE(RwRGBA, 0x4);
VALIDATE_OFFSET(RwRGBA, a, 0x3);

class CRGBA {
public:
    uint8 r, g, b, a;
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// C3dMarker (specialfx.h:208, size 0xB8).
class C3dMarker {
public:
    CMatrix m_mat;              // 0x00
    RwObject* m_pRwObject;      // 0x50 (RpAtomic* in practice)
    RpMaterial* m_pMaterial;    // 0x58
    uint16 m_nType;             // 0x60 (0x101 = free sentinel)
    bool m_bIsUsed;             // 0x62
    bool m_bIsActive;           // 0x63
    uint32 m_pad64;             // 0x64
    uint64 m_nIdentifier;       // 0x68 (u_native)
    RwRGBA rwColour;            // 0x70
    uint16 m_nPulsePeriod;      // 0x74
    int16 m_nRotateRate;        // 0x76
    uint32 m_nStartTime;        // 0x78
    float m_fPulseFraction;     // 0x7C
    float m_fStdSize;           // 0x80
    float m_fSize;              // 0x84
    float m_fBrightness;        // 0x88
    float m_fCameraRange;       // 0x8C
    CVector m_normal;           // 0x90
    int16 m_LastMapReadX;       // 0x9C
    int16 m_LastMapReadY;       // 0x9E
    float m_LastMapReadResultZ; // 0xA0
    float m_roofHeight;         // 0xA4
    CVector m_lastPosition;     // 0xA8
    uint32 m_OnScreenTestTime;  // 0xB4

    // External (C3dMarker ledger class, not this batch).
    uint8 AddMarker(unsigned long long id, uint16 type, float size, uint8 r,
                    uint8 g, uint8 b, uint8 a, uint16 pulsePeriod,
                    float pulseFraction, int16 rotateRate);
    void DeleteMarkerObject();
    void Render();
    void UpdateZCoordinate(CVector pos, float size);
    bool IsZCoordinateUpToDate();
    void SetZCoordinateIfNotUpToDate(float z);
};
VALIDATE_SIZE(C3dMarker, 0xB8);
VALIDATE_OFFSET(C3dMarker, m_mat, 0x0);
VALIDATE_OFFSET(C3dMarker, m_pRwObject, 0x50);
VALIDATE_OFFSET(C3dMarker, m_pMaterial, 0x58);
VALIDATE_OFFSET(C3dMarker, m_nType, 0x60);
VALIDATE_OFFSET(C3dMarker, m_bIsUsed, 0x62);
VALIDATE_OFFSET(C3dMarker, m_bIsActive, 0x63);
VALIDATE_OFFSET(C3dMarker, m_nIdentifier, 0x68);
VALIDATE_OFFSET(C3dMarker, rwColour, 0x70);
VALIDATE_OFFSET(C3dMarker, m_nPulsePeriod, 0x74);
VALIDATE_OFFSET(C3dMarker, m_nRotateRate, 0x76);
VALIDATE_OFFSET(C3dMarker, m_nStartTime, 0x78);
VALIDATE_OFFSET(C3dMarker, m_fPulseFraction, 0x7C);
VALIDATE_OFFSET(C3dMarker, m_fStdSize, 0x80);
VALIDATE_OFFSET(C3dMarker, m_fSize, 0x84);
VALIDATE_OFFSET(C3dMarker, m_fBrightness, 0x88);
VALIDATE_OFFSET(C3dMarker, m_fCameraRange, 0x8C);
VALIDATE_OFFSET(C3dMarker, m_normal, 0x90);
VALIDATE_OFFSET(C3dMarker, m_LastMapReadX, 0x9C);
VALIDATE_OFFSET(C3dMarker, m_LastMapReadY, 0x9E);
VALIDATE_OFFSET(C3dMarker, m_LastMapReadResultZ, 0xA0);
VALIDATE_OFFSET(C3dMarker, m_roofHeight, 0xA4);
VALIDATE_OFFSET(C3dMarker, m_lastPosition, 0xA8);
VALIDATE_OFFSET(C3dMarker, m_OnScreenTestTime, 0xB4);

// C3dMarkers (specialfx.h:259, size 1, all static).
class C3dMarkers {
public:
    static uint8 IgnoreRenderLimit; // bool8, 0xCFD26C

    struct user3dMarkers { // specialfx.h:268, size 0x1C
        bool bActive;      // 0x00
        uint8 m_pad01[3];  // 0x01
        CVector pos;       // 0x04
        int32 r, g, b;     // 0x10
    };
    static user3dMarkers ms_user3dMarkers[5]; // 0xCFE428
    static RwRGBA m_user3dMarkerColor;        // 0xCFE4B4

    struct directionArrows { // specialfx.h:293, size 0x30
        bool bActive;        // 0x00
        uint8 m_pad01[3];    // 0x01
        CVector pos;         // 0x04
        float fSize;         // 0x10
        CVector normal;      // 0x14
        int32 r, g, b, a;    // 0x20
    };
    static directionArrows ms_directionArrows[5]; // 0xCFE4B8

    static RpClump* m_pRpClumpArray[7];    // 0xCFBB28
    static C3dMarker m_aMarkerArray[32];   // 0xCFBB60
    static int32 NumActiveMarkers;         // 0xCFD260
    static CRGBA m_colDiamond;             // 0xCFD264
    static CRGBA m_colDiamondMat;          // DWARF only, no symbol
    static float m_angleDiamond;           // 0xCFD268

    static int32 User3dMarkerFindFirstFreeSlot();       // 0x6E371C
    static int32 User3dMarkerSet(float x, float y, float z,
                                 int32 colour);         // 0x6E3778
    static void User3dMarkerDelete(int32 slot);         // 0x6E386C
    static void User3dMarkerDeleteAll();                // 0x6E388C
    static void User3dMarkersDraw();                    // 0x6E38AC
    static RpAtomic* User3dMarkerAtomicCB(RpAtomic* atomic,
                                          void* data);  // 0x6E3A58
    static bool LoadUser3dMarkers();                    // 0x582210
    static bool SaveUser3dMarkers();                    // 0x582270
    static void DirectionArrowsInit();                  // 0x6E3A7C
    static int32 DirectionArrowFindFirstFreeSlot();     // 0x6E3A9C
    static void DirectionArrowSet(CVector pos, float size,
                                  int32 r, int32 g, int32 b,
                                  int32 a, float nx, float ny,
                                  float nz);            // 0x6E3AF8
    static void DirectionArrowsDraw();                  // 0x6E3B84
    static void Init();                                 // 0x6E41DC
    static void Shutdown();                             // 0x6E4504
    static void Update();                               // 0x6E504C
    static void Render();                               // 0x6E5844
    static void ForceRender(uint8 force);               // 0x6E7968
    static RpClump* LoadMarker(const char* name);       // 0x6E78A8
    static void PlaceMarkerCone(unsigned long long id, CVector& pos, float size,
                                uint8 r, uint8 g, uint8 b, uint8 a,
                                uint16 pulsePeriod,
                                float pulseFraction,
                                int16 rotateRate,
                                uint8 flag);            // 0x6E7978
    static C3dMarker* PlaceMarker(unsigned long long id, uint16 type,
                                  CVector& pos, float size,
                                  uint8 r, uint8 g, uint8 b,
                                  uint8 a, uint16 pulsePeriod,
                                  float pulseFraction,
                                  int16 rotateRate, float nx,
                                  float ny, float nz,
                                  bool flag);           // 0x6E7A50
    static C3dMarker* PlaceMarkerSet(unsigned long long id, uint16 type,
                                     CVector& pos, float size,
                                     uint8 r, uint8 g, uint8 b,
                                     uint8 a, uint16 pulsePeriod,
                                     float pulseFraction,
                                     int16 rotateRate); // 0x6E82CC
};
VALIDATE_SIZE(C3dMarkers, 0x1);
VALIDATE_SIZE(C3dMarkers::user3dMarkers, 0x1C);
VALIDATE_OFFSET(C3dMarkers::user3dMarkers, bActive, 0x0);
VALIDATE_OFFSET(C3dMarkers::user3dMarkers, pos, 0x4);
VALIDATE_OFFSET(C3dMarkers::user3dMarkers, r, 0x10);
VALIDATE_OFFSET(C3dMarkers::user3dMarkers, b, 0x18);
VALIDATE_SIZE(C3dMarkers::directionArrows, 0x30);
VALIDATE_OFFSET(C3dMarkers::directionArrows, bActive, 0x0);
VALIDATE_OFFSET(C3dMarkers::directionArrows, pos, 0x4);
VALIDATE_OFFSET(C3dMarkers::directionArrows, fSize, 0x10);
VALIDATE_OFFSET(C3dMarkers::directionArrows, normal, 0x14);
VALIDATE_OFFSET(C3dMarkers::directionArrows, r, 0x20);
VALIDATE_OFFSET(C3dMarkers::directionArrows, a, 0x2C);
