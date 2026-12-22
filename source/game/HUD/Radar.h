#pragma once

#include "../../core/Types.h"
#include "../Core/Entity.h" // CRect (Maths/Rect.h layout, size 0x10)
#include "../Core/Range.h"  // CVector2D
#include "../Core/Vector.h" // CVector

// CRadar — FrontEnd/Radar.cpp in the original (DWARF Radar.h:244,
// byte_size 1, all-static; Save/Load in SaveLoad/savegame_overlay.cpp).
// All 65 ledger CRadar symbols reimplemented in Radar.cpp from the
// arm64 disassembly of the locked target build (SHA-256 12527bfd...),
// plus the same-TU free helpers ClipRadarTileCoords /
// IsPointInsideRadar / GetTextureCorners / LineRadarBoxCollision and
// the SaveLoad helpers CopyTo/FromRadarTraceSerialize.
// Status: reversed, NOT yet verified on device.
//
// Static storage below is owned by this repo for now; each comment
// gives the original address (libGTASA+offset) so it can later be
// bound to the real global. Types/sizes/enum values are DWARF
// (TERAMATI) unless marked INFERENSI / BELUM TERBUKTI. bool8 in DWARF
// is uint8 here (same ABI/mangling); plain bool stays bool.
//
// NOTE (integration/dedupe, coordinator):
// - CRGBA and CSprite2d below are minimal copies (layout TERAMATI
//   from use: CRGBA 4 bytes r/g/b/a, CSprite2d one texture pointer,
//   size 8 from RadarBlipSprites[64] = 0x200 bytes). Camera.cpp has
//   a local CRGBA; dedupe into Renderer headers when they land.
//   Including a future real CRGBA/CSprite2d header next to this one
//   is a redefinition until then.
// - CRect comes from Core/Entity.h; ColAccel.h/ColStore.h carry
//   their own copies (pre-existing conflict, not widened here).
// - DWARF declares CRadar::GetBlipDifferenceToPlayer (Radar.h:355)
//   but no symbol exists in the binary/ledger; not implemented.

class CEntryExit;

// CRGBA (Renderer/RGBA.h in the original, size 4). The user-provided
// dtor makes it non-trivially-copyable, so by-value arguments pass
// by invisible reference exactly like the original (TERAMATI:
// DrawRotatingRadarSprite receives CRGBA as a pointer in x1; batch66
// _av without the dtor rev read the colour from the pointer low32,
// alpha 28 vs orig 255 -- the other HUD CRGBA copies all carry it).
class CRGBA {
public:
    uint8 r = 0; // 0x00
    uint8 g = 0; // 0x01
    uint8 b = 0; // 0x02
    uint8 a = 0; // 0x03

    CRGBA() = default;
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_); // external
    ~CRGBA() {} // inlined empty in the original (no symbol)
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// CSprite2d minimal (size 8, one texture pointer at 0x00 TERAMATI:
// DrawRadarSection passes *(void**)texture as the raster render
// state). Only the methods CRadar calls are declared.
class CSprite2d {
public:
    void* m_pTexture = nullptr; // 0x00 (RwTexture*)

    void Delete();
    void SetTexture(char* name);
    void Draw(CRect const& rect, CRGBA const& colour);
    // x1..y4 corners, colour by const ref (TERAMATI call site).
    void Draw(float x1, float y1, float x2, float y2, float x3, float y3,
              float x4, float y4, CRGBA const& colour);
    static void DrawCircleAtNearClip(CVector2D const& pos, float radius,
                              CRGBA const& colour, int32 type);

    static void DrawRect(CRect const& rect, CRGBA const& colour);
    static void Draw2DPolygon(float x1, float y1, float x2, float y2,
                              float x3, float y3, float x4, float y4,
                              CRGBA const& colour);
    static void SetVertices(int32 num, float* screen, float* uv,
                            CRGBA const& colour);
    static void SetVertices(CRect const& rect, CRGBA const& c1,
                            CRGBA const& c2, CRGBA const& c3,
                            CRGBA const& c4);
    static void SetMaskVertices(int32 num, float* screen, float z);

    static float NearScreenZ;   // external
};
VALIDATE_SIZE(CSprite2d, 0x8);

// DWARF Radar.h, size 4 (TERAMATI).
enum eBlipType {
    BLIPTYPE_UNUSED = 0,
    BLIPTYPE_CAR = 1,
    BLIPTYPE_CHAR = 2,
    BLIPTYPE_OBJECT = 3,
    BLIPTYPE_COORDS = 4,
    BLIPTYPE_CONTACT = 5,
    BLIPTYPE_SEARCHLIGHT = 6,
    BLIPTYPE_PICKUP = 7,
    BLIPTYPE_AIRSTRIP = 8,
};

// DWARF Radar.h, size 4 (TERAMATI).
enum eBlipDisplay {
    BLIPDISPLAY_NEITHER = 0,
    BLIPDISPLAY_MARKERONLY = 1,
    BLIPDISPLAY_BLIPONLY = 2,
    BLIPDISPLAY_BOTH = 3,
};

// sRadarTrace (DWARF Radar.h:183, typedef :217, size 0x30 TERAMATI).
// The two bitfield bytes at 0x29/0x2A are kept raw (a C++ bitfield
// layout is implementation-defined); Radar.cpp accesses them through
// mask helpers. Bit assignment TERAMATI from DWARF + disassembly:
//   byte 0x29: bit0 bBright, bit1 bTrackingBlip, bit2 bShortRange,
//              bit3 bFriendly, bit4 bBlipRemain, bit5 bBlipFade,
//              bits6-7 nCoordBlipAppearance
//   byte 0x2A: bits0-1 nBlipDisplayFlag, bits2-5 BlipType,
//              bits6-7 unnamed (preserved via mask 0xC000 on the
//              halfword at 0x29 by clear/set paths)
struct sRadarTrace {
    uint32 nColour;          // 0x00
    int32 PoolIndex;         // 0x04
    CVector position;        // 0x08
    uint16 ReferenceIndex;   // 0x14
    uint8 pad16[2];          // 0x16
    float fBlipMarkerScale;  // 0x18
    int16 nBlipScale;        // 0x1C
    uint8 pad1E[2];          // 0x1E
    CEntryExit* pEntryExit;  // 0x20
    int8 nBlipSprite;        // 0x28
    uint8 flagBytes[2];      // 0x29 (bitfields, see above)
    uint8 pad2B;             // 0x2B
    uint8 pad2C[4];          // 0x2C
};
VALIDATE_SIZE(sRadarTrace, 0x30);
VALIDATE_OFFSET(sRadarTrace, nColour, 0x00);
VALIDATE_OFFSET(sRadarTrace, PoolIndex, 0x04);
VALIDATE_OFFSET(sRadarTrace, position, 0x08);
VALIDATE_OFFSET(sRadarTrace, ReferenceIndex, 0x14);
VALIDATE_OFFSET(sRadarTrace, fBlipMarkerScale, 0x18);
VALIDATE_OFFSET(sRadarTrace, nBlipScale, 0x1C);
VALIDATE_OFFSET(sRadarTrace, pEntryExit, 0x20);
VALIDATE_OFFSET(sRadarTrace, nBlipSprite, 0x28);
VALIDATE_OFFSET(sRadarTrace, flagBytes, 0x29);

// sRadarTraceSerialize (SaveLoad, size 0x28 TERAMATI from Save/Load
// buffer size and CopyTo/From offsets). Same fields as sRadarTrace
// except pEntryExit is a 32-bit pool handle+1 and the flag halfword
// sits unaligned at 0x25.
struct sRadarTraceSerialize {
    uint32 nColour;          // 0x00
    int32 PoolIndex;         // 0x04
    CVector position;        // 0x08
    uint16 ReferenceIndex;   // 0x14
    uint8 pad16[2];          // 0x16
    float fBlipMarkerScale;  // 0x18
    int16 nBlipScale;        // 0x1C
    uint8 pad1E[2];          // 0x1E
    int32 pEntryExit;        // 0x20 (handle, 0 = none)
    int8 nBlipSprite;        // 0x24
    uint8 flagBytes[2];      // 0x25
    uint8 pad27;             // 0x27
};
VALIDATE_SIZE(sRadarTraceSerialize, 0x28);
VALIDATE_OFFSET(sRadarTraceSerialize, pEntryExit, 0x20);
VALIDATE_OFFSET(sRadarTraceSerialize, nBlipSprite, 0x24);
VALIDATE_OFFSET(sRadarTraceSerialize, flagBytes, 0x25);

// Same-TU free helpers (FrontEnd/Radar.cpp, ledger class empty).
bool ClipRadarTileCoords(int32& x, int32& y);            // 0x5281E8
bool IsPointInsideRadar(CVector2D const& point);         // 0x52848C
void GetTextureCorners(int32 x, int32 y, CVector2D* out); // 0x5284CC
int32 LineRadarBoxCollision(CVector2D& out, CVector2D const& a,
                            CVector2D const& b);         // 0x528514
// SaveLoad/savegame_overlay.cpp helpers.
void CopyToRadarTraceSerialize(sRadarTraceSerialize* out,
                               sRadarTrace& in);         // 0x57FB00
void CopyFromRadarTraceSerialize(sRadarTrace* out,
                                 sRadarTraceSerialize& in); // 0x57FBE4

class CRadar {
public:
    static CVector2D vec2DRadarOrigin;        // 0xC24608
    static int16 MapLegendList[250];          // 0xC21518
    static uint16 MapLegendCounter;           // 0xC2170C
    static CRGBA ArrowBlipColour[6];          // 0xC2170E
    static sRadarTrace ms_RadarTrace[250];    // 0xC21728
    static float m_radarRange;                // 0xC24610
    static CRect m_radarRect;                 // 0xC24614
    static int32 airstrip_blip;               // 0xC24624
    static uint8 airstrip_location;           // 0xC24628
    static CSprite2d RadarBlipSprites[64];    // 0xC24630

    static void Initialise();                          // 0x523118
    static void ClearActualBlip(int32 index);          // 0x5231F4
    static void Shutdown();                            // 0x523238
    static void RemoveRadarSections();                 // 0x523370
    static void LoadTextures();                        // 0x523480
    static int32 GetNewUniqueBlipIndex(int32 index);   // 0x5234FC
    static int32 GetActualBlipArrayIndex(int32 id);    // 0x52352C
    static void DrawMap();                             // 0x523578
    static void CalculateCachedSinCos();               // 0x5237EC
    static void DrawRadarMap();                        // 0x5239C8
    static void InitFrontEndMap();                     // 0x523D34
    static void DrawBlips(float size);                 // 0x523EA8
    static void SetupAirstripBlips();                  // 0x524654
    static void TransformRadarPointToScreenSpace(
        CVector2D& out, CVector2D const& in);          // 0x524A30
    static void TransformRealWorldPointToRadarSpace(
        CVector2D& out, CVector2D const& in);          // 0x524AD0
    static float LimitRadarPoint(CVector2D& point);    // 0x524B2C
    static void DrawRadarSprite(uint16 sprite, float x, float y,
                                uint8 alpha);          // 0x524B6C
    static uint8 DisplayThisBlip(int32 sprite,
                                 int8 ignored);        // 0x524D90
    static void DrawCoordBlip(int32 index, uint8 bDrawBlip,
                              int32 alpha, float size); // 0x524E04
    static void DrawEntityBlip(int32 index, uint8 bDrawBlip,
                               int32 alpha, float size); // 0x5252C0
    static void DrawYouAreHereSprite(float x, float y); // 0x5262A0
    static void DrawRotatingRadarSprite(CSprite2d* sprite, float x,
                                        float y, float angle,
                                        float size, CRGBA colour); // 0x5263B8
    static uint32 GetRadarTraceColour(uint32 index, uint8 bright,
                                      uint8 friendly); // 0x52660C
    static void ShowRadarMarker(CVector position, uint32 colour,
                                float scale);          // 0x5266D4
    static uint8 CalculateBlipAlpha(float dist);       // 0x5267F4
    static uint8 HasThisBlipBeenRevealed(int32 index); // 0x526848
    static void ShowRadarTraceWithHeight(
        float x, float y, uint32 scale, uint8 r, uint8 g, uint8 b,
        uint8 a, uint8 height);                        // 0x5268B8
    static void AddBlipToLegendList(uint8 flag, int32 index); // 0x526CAC
    static void DrawLegend(int32 x, int32 y, int32 code);     // 0x526E78
    static void SetMapCentreToPlayerCoords();          // 0x5271D4
    static void Draw3dMarkers();                       // 0x5272DC
    static void LimitToMap(float* x, float* y);        // 0x5277EC
    // NB argument order is (in, out), unlike the other transforms
    // (TERAMATI 0x527900 reads x0, writes x1; caller 0x3687E8).
    static void TransformScreenSpaceToRadarPoint(
        CVector2D& in, CVector2D& out);                // 0x527900
    static void TransformRadarPointToRealWorldSpace(
        CVector2D& out, CVector2D const& in);          // 0x52793C
    static void TransformRealWorldToTexCoordSpace(
        CVector2D& out, CVector2D const& in, int32 sectionX,
        int32 sectionY);                               // 0x5279A4
    static int32 SetCoordBlip(eBlipType type, CVector position,
                              uint32 colour, eBlipDisplay display,
                              char* name);             // 0x527A04
    static int32 SetShortRangeCoordBlip(eBlipType type, CVector position,
                                        uint32 colour,
                                        eBlipDisplay display,
                                        char* name);   // 0x527A94
    static int32 SetEntityBlip(eBlipType type, int32 poolIndex,
                               uint32 colour, eBlipDisplay display,
                               char* name);            // 0x527B68
    static void SetRadarMarkerState(int32 id, uint8 state); // 0x527BFC (empty)
    static void ClearBlipForEntity(eBlipType type, int32 poolIndex); // 0x527C00
    static void ClearBlip(int32 id);                   // 0x527C60
    static void ChangeBlipColour(int32 id, uint32 colour);   // 0x527CD4
    static void ChangeBlipBrightness(int32 id, int32 brightness); // 0x527D20
    static void ChangeBlipScale(int32 id, int32 scale);      // 0x527D74
    static void ChangeBlipDisplay(int32 id, eBlipDisplay display); // 0x527DD4
    static void SetBlipSprite(int32 id, int32 sprite);       // 0x527E1C
    static void SetBlipAlwaysDisplayInZoom(int32 id, uint8 state); // 0x527E68
    static void SetBlipFade(int32 id, uint8 state);          // 0x527EB0
    static void SetCoordBlipAppearance(int32 id, uint8 appearance); // 0x527EF8
    static void SetBlipFriendly(int32 id, uint8 state);      // 0x527F58
    static void SetBlipEntryExit(int32 id, CEntryExit* entryExit); // 0x527FA0
    static void ShowRadarTrace(float x, float y, uint32 scale, uint8 r,
                               uint8 g, uint8 b, uint8 a);   // 0x527FEC
    static void SetupRadarRect(int32 x, int32 y);            // 0x5281A0
    static void RequestMapSection(int32 x, int32 y);         // 0x528240
    static void RemoveMapSection(int32 x, int32 y);          // 0x5282F4
    static void StreamRadarSections(int32 x, int32 y);       // 0x528340
    static int32 ClipRadarPoly(CVector2D* out,
                               CVector2D const* in);         // 0x5286D0
    static void DrawRadarSection(int32 x, int32 y, int32 alpha); // 0x528A44
    static void DrawRadarSectionMap(int32 x, int32 y, CRect rect,
                                    float alpha);            // 0x528DB4
    static void DrawAreaOnRadar(CRect const& rect, CRGBA const& colour,
                                bool flag);                  // 0x528EC4
    static void DrawRadarGangOverlay(bool flag);             // 0x5291BC
    static void DrawRadarMask();                             // 0x5293F8
    static void StreamRadarSections(CVector const& position); // 0x52975C
    static bool Save();                                      // 0x57FCC8
    static bool Load();                                      // 0x57FEB0
};
VALIDATE_SIZE(CRadar, 0x1);
