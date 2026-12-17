#pragma once

#include "../../core/Types.h"

// CSprite2d — original in Renderer/sprite2d.cpp (DWARF decl
// Renderer/sprite2d.h:22, size 0x08). All 42 ledger CSprite2d
// symbols (ctor/dtor C1/C2/D1/D2 aliases counted separately)
// plus the same-TU free function RotatePoint (0x6EE024) are
// reimplemented in Sprite2d.cpp from the arm64 disassembly of
// the locked target at 0x6ECC84..0x6EF4D0.
// Status: reversed, NOT yet verified on device (see ledger).
// Claims are TERAMATI (DWARF/disassembly of the locked build)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// This header is the canonical definition. Integration
// conflicts (do not edit those files from here; dedupe when
// integrating):
// - HUD/Radar.h, HUD/MenuManager.h, HUD/Widget.h,
//   HUD/TouchInterface.h and HUD/Font.h each carry minimal
//   CSprite2d/CRGBA/CRect copies (member named m_pTexture
//   there, mpTexture in DWARF); replace with an include of
//   this header. Their declared signatures match these.
// - Core/Entity.h (CRect), Core/Range.h (CVector2D),
//   Renderer/PostEffects.h and several other headers define
//   their own CRGBA/CRect/CVector2D; including any of them
//   next to this header is a redefinition until deduped.
// - Core/WaterLevel.cpp declares TempVertexBuffer as an array
//   of 0x24-byte TempVertex; Sprite2d.cpp accesses the same
//   global at byte offset 0x12000 as RwOpenGLVertex[2048]
//   (TERAMATI). One declaration must win at integration.
// - tests/collision_stubs.cpp may weak-stub methods here; the
//   strong definitions in Sprite2d.cpp win.
//
// Vertex order quirk (TERAMATI everywhere): the four quad
// vertices are (left,bottom), (right,bottom), (left,top),
// (right,top) and the four-colour overloads map c3,c4,c1,c2
// onto them — except SetVertices(RwOpenGLVertex*,...), whose
// order is (left,bottom), (right,bottom), (right,top),
// (left,top) with colours c3,c4,c2,c1 and UVs
// (u1,v1),(u2,v2),(u4,v4),(u3,v3). UVs in the rect overloads are inset by
// 1/1024: (eps,eps), (1+eps,eps), (eps,1+eps), (1+eps,1+eps)
// with eps = 0.0009765625f. The 8-float overloads use exact
// 0/1 UVs and take corners (x3,y3),(x4,y4),(x1,y1),(x2,y2).

// CRGBA (Renderer/color.h:13, size 4, inherits RwRGBA r/g/b/a).
// User ctor+dtor declared like the original so by-value CRGBA
// arguments pass by invisible reference (TERAMATI: DrawBarChart
// receives both colours as pointers in x5/x6).
class CRGBA {
public:
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03

    CRGBA() {} // inlined empty in the original (no symbol)
    CRGBA(uint8 r_, uint8 g_, uint8 b_, uint8 a_); // external 0x6C5998
    ~CRGBA() {} // inlined empty in the original (no symbol)
};
VALIDATE_SIZE(CRGBA, 0x4);
VALIDATE_OFFSET(CRGBA, r, 0x0);
VALIDATE_OFFSET(CRGBA, a, 0x3);

// CRect (Maths/Rect.h:12, size 0x10). top is the maximum y in
// the sprite code's usage (vertices pair left/bottom first).
class CRect {
public:
    float left;   // 0x00
    float top;    // 0x04
    float right;  // 0x08
    float bottom; // 0x0C

    CRect() = default;
    CRect(float l, float t, float r, float b)
        : left(l), top(t), right(r), bottom(b) {}
};
VALIDATE_SIZE(CRect, 0x10);
VALIDATE_OFFSET(CRect, left, 0x0);
VALIDATE_OFFSET(CRect, top, 0x4);
VALIDATE_OFFSET(CRect, right, 0x8);
VALIDATE_OFFSET(CRect, bottom, 0xC);

// CVector2D (Maths/Vector2D.h:15, size 0x8).
class CVector2D {
public:
    float x; // 0x00
    float y; // 0x04

    CVector2D() = default;
    CVector2D(float x_, float y_) : x(x_), y(y_) {}
};
VALIDATE_SIZE(CVector2D, 0x8);
VALIDATE_OFFSET(CVector2D, x, 0x0);
VALIDATE_OFFSET(CVector2D, y, 0x4);

// RwOpenGLVertex (RWMBR drvmodel.h:131, size 0x1C); the DWARF
// name in sprite2d.h for maVertices is RwIm2DVertex[8], an
// alias of this struct (mangling uses RwOpenGLVertex).
struct RwOpenGLVertex {
    float x;   // 0x00
    float y;   // 0x04
    float z;   // 0x08
    float rhw; // 0x0C
    uint8 r;   // 0x10
    uint8 g;   // 0x11
    uint8 b;   // 0x12
    uint8 a;   // 0x13
    float s;   // 0x14
    float t;   // 0x18
};
VALIDATE_SIZE(RwOpenGLVertex, 0x1C);
VALIDATE_OFFSET(RwOpenGLVertex, rhw, 0xC);
VALIDATE_OFFSET(RwOpenGLVertex, r, 0x10);
VALIDATE_OFFSET(RwOpenGLVertex, s, 0x14);
VALIDATE_OFFSET(RwOpenGLVertex, t, 0x18);
using RwIm2DVertex = RwOpenGLVertex;

// RwRaster (batextur.h via baraster, size 0x48); only the
// fields this TU reads are named, the rest is padding.
struct RwRaster {
    RwRaster* parent;   // 0x00
    uint8* cpPixels;    // 0x08
    uint8* palette;     // 0x10
    int32 width;        // 0x18
    int32 height;       // 0x1C
    int32 depth;        // 0x20
    int32 stride;       // 0x24
    uint8 pad28[0x48 - 0x28];
};
VALIDATE_SIZE(RwRaster, 0x48);
VALIDATE_OFFSET(RwRaster, width, 0x18);
VALIDATE_OFFSET(RwRaster, height, 0x1C);

// RwTexture (batextur.h:86, size 0x68).
struct RwTexture {
    RwRaster* raster;     // 0x00
    void* dict;           // 0x08 (RwTexDictionary*)
    void* lInDictionary[2]; // 0x10 (RwLLLink)
    char name[32];        // 0x20
    char mask[32];        // 0x40
    uint32 filterAddressing; // 0x60
    int32 refCount;       // 0x64
};
VALIDATE_SIZE(RwTexture, 0x68);
VALIDATE_OFFSET(RwTexture, raster, 0x0);
VALIDATE_OFFSET(RwTexture, filterAddressing, 0x60);
VALIDATE_OFFSET(RwTexture, refCount, 0x64);

// baimmedi.h:285 (DWARF values TERAMATI).
enum RwTextureAddressMode : int32 {
    rwTEXTUREADDRESSNATEXTUREADDRESS = 0,
    rwTEXTUREADDRESSWRAP = 1,
    rwTEXTUREADDRESSMIRROR = 2,
    rwTEXTUREADDRESSCLAMP = 3,
    rwTEXTUREADDRESSBORDER = 4,
    rwTEXTUREADDRESSMODEFORCEENUMSIZEINT = 2147483647,
};

enum RwRenderState : int32;
enum RwPrimitiveType : int32;

class CSprite2d {
public:
    RwTexture* mpTexture; // 0x00

    // Statics (addresses TERAMATI via nm/GOT).
    static RwIm2DVertex maVertices[8]; // 0xD20784
    static float RecipNearClip;        // 0xD20864
    static float NearScreenZ;          // 0xD20868
    static int32 nextBufferVertex;     // 0xD2086C
    static int32 nextBufferIndex;      // 0xD20870

    CSprite2d();  // 0x6ECC84
    ~CSprite2d(); // 0x6ECC8C

    // Empty body in this build (single ret, TERAMATI); the
    // reciprocal is computed in InitPerFrame instead.
    static void SetRecipNearClip(); // 0x6ECCE4
    // nextBufferVertex/Index = 0, RecipNearClip =
    // 1 / Scene camera near plane (+0xA8), NearScreenZ =
    // RwIm2DGetNearScreenZ().
    static void InitPerFrame(); // 0x6ECF00

    // Append a quad to the TempVertexBuffer sprite area
    // (byte offset 0x12000) with indices 0,1,2,3,0,2 relative
    // to nextBufferVertex; flushes (render + reset counters)
    // when the OLD counters exceed 0x7F8 vertices or 0xFF4
    // indices (and old vertex count >= -3). UV order here is
    // (u1,v1) bottom-left, (u2,v2) bottom-right, (u4,v4)
    // top-right, (u3,v3) top-left (TERAMATI).
    static void AddToBuffer(CRect const& rect, CRGBA const& colour,
                            float u1, float v1, float u2, float v2,
                            float u3, float v3, float u4, float v4); // 0x6ECF5C
    static bool IsVertexBufferEmpty(); // 0x6ED428
    // nextBufferVertex > 0x7FC || nextBufferIndex > 0xFFA
    // (different thresholds from the AddToBuffer flush).
    static bool IsVertexBufferFull();  // 0x6ED38C
    // Renders the buffered quads when nextBufferVertex >= 1,
    // then resets both counters (also when not rendering? No:
    // counters are only reset inside the render branch).
    static void RenderVertexBuffer();  // 0x6ED3BC

    void Delete(); // 0x6ECCB8
    // Deletes the old texture first. Names ending in "png"
    // (last 3 chars, no dot check) load via RtPNGImageRead and
    // build a texture manually; anything else goes through
    // RwTextureRead(name, nullptr). nullptr name leaves the
    // sprite textureless.
    void SetTexture(char* name);              // 0x6ECCE8
    void SetTexture(char* name, char* mask);  // 0x6ECE54
    // Declared in DWARF (sprite2d.h:59) but no symbol exists;
    // not implemented (BELUM TERBUKTI body).
    // void SetMask(char* name);
    // Both return mpTexture (nullptr when textureless).
    // SetAddressing writes only byte 1 of filterAddressing
    // as mode | (mode << 4) (quirk, TERAMATI).
    RwTexture* SetAddressingUV(RwTextureAddressMode modeU,
                               RwTextureAddressMode modeV); // 0x6ECEA8
    RwTexture* SetAddressing(RwTextureAddressMode mode);    // 0x6ECED8

    void DrawTriangle(float* screen, float* uv,
                      CRGBA const& colour); // 0x6ED858
    // x,y = top-left-ish origin, w,h extents (v2 = x, y+h).
    void Draw(float x, float y, float w, float h,
              CRGBA const& colour); // 0x6ED440
    void Draw(CRect const& rect, CRGBA const& colour); // 0x6ED6E0
    void Draw(CRect const& rect, CRGBA const& c1, CRGBA const& c2,
              CRGBA const& c3, CRGBA const& c4); // 0x6EDEAC
    void Draw(float x1, float y1, float x2, float y2, float x3,
              float y3, float x4, float y4,
              CRGBA const& colour); // 0x6EE29C
    // Rotate the rect corners about its centre by angle
    // (radians) and Draw(8 floats). Half extents use fabs.
    void DrawRotated(CRect& rect, float angle,
                     CRGBA const& colour); // 0x6EE074
    void DrawRotated(CVector2D const& centre, float x1, float y1,
                     float x2, float y2, float x3, float y3,
                     float x4, float y4, float angle,
                     CRGBA const& colour); // 0x6EE198
    void Draw(CRect const& rect, CRGBA const& colour, float u1,
              float v1, float u2, float v2, float u3, float v3,
              float u4, float v4); // 0x6EDC5C
    // Like Draw(rect, colour) but UVs are shifted by
    // 1/(2*width), 1/(2*height) of the texture raster.
    // Dereferences mpTexture->raster with NO null check and
    // does not reset the texture render state afterwards
    // (quirks, TERAMATI).
    void DrawWithBilinearOffset(CRect const& rect,
                                CRGBA const& colour); // 0x6EDA38

    static void SetVertices(CRect const& rect, CRGBA const& c1,
                            CRGBA const& c2, CRGBA const& c3,
                            CRGBA const& c4); // 0x6ED590
    static void SetVertices(float x1, float y1, float x2, float y2,
                            float x3, float y3, float x4, float y4,
                            CRGBA const& c1, CRGBA const& c2,
                            CRGBA const& c3,
                            CRGBA const& c4); // 0x6EE3C4
    static void SetVertices(CRect const& rect, CRGBA const& c1,
                            CRGBA const& c2, CRGBA const& c3,
                            CRGBA const& c4, float u1, float v1,
                            float u2, float v2, float u3, float v3,
                            float u4, float v4); // 0x6EDDA8
    // z = NearScreenZ + 1.0 here (and in DrawTriangle), not
    // NearScreenZ (quirk, TERAMATI). num < 1 writes nothing.
    static void SetVertices(int32 num, float* screen, float* uv,
                            CRGBA const& colour); // 0x6ED9A4
    // UVs forced to (1,1) for every vertex.
    static void SetVertices(int32 num, float* screen,
                            CRGBA* colours); // 0x6EEAB0
    // Colour bytes zeroed, rhw = RecipNearClip, UV untouched.
    static void SetMaskVertices(int32 num, float* screen,
                                float z); // 0x6EEB34
    // Order (left,bottom),(right,bottom),(right,top),(left,top),
    // colours c3,c4,c2,c1, UVs (u1,v1),(u2,v2),(u4,v4),(u3,v3)
    // (TERAMATI disasm + device A/B).
    static void SetVertices(RwOpenGLVertex* vertices,
                            CRect const& rect, CRGBA const& c1,
                            CRGBA const& c2, CRGBA const& c3,
                            CRGBA const& c4, float u1, float v1,
                            float u2, float v2, float u3, float v3,
                            float u4, float v4); // 0x6ED28C

    // RwRenderStateSet(1, mpTexture ? mpTexture->raster : 0).
    void SetRenderState(); // 0x6ED6C0

    static void DrawRect(CRect const& rect,
                         CRGBA const& colour); // 0x6EE91C
    // No render-state changes at all; assumes the caller set
    // the texture (TERAMATI).
    static void DrawTxRect(CRect const& rect,
                           CRGBA const& colour); // 0x6EEB84
    static void Draw2DPolygon(float x1, float y1, float x2,
                              float y2, float x3, float y3,
                              float x4, float y4,
                              CRGBA const& colour); // 0x6EE4A4
    // bool8 in DWARF is uint8 (same ABI/mangling). percentage
    // is clamped below at 0 only; the text wrap quirk sets
    // CFont::SetRightJustifyWrap(percentage).
    static void DrawBarChart(float x, float y, uint16 width,
                             uint8 height, float percentage,
                             int8 progressAdd, uint8 drawPercentage,
                             uint8 drawBorder, CRGBA colour1,
                             CRGBA colour2); // 0x6EE5E4
    static void DrawRect(CRect const& rect, CRGBA const& c1,
                         CRGBA const& c2, CRGBA const& c3,
                         CRGBA const& c4); // 0x6EECC0
    // Always enables alpha blending (states 12=1, 10=5, 11=6)
    // and never restores them (TERAMATI).
    static void DrawRectXLU(CRect const& rect, CRGBA const& c1,
                            CRGBA const& c2, CRGBA const& c3,
                            CRGBA const& c4); // 0x6EEE8C
    static void DrawAnyRect(float x1, float y1, float x2, float y2,
                            float x3, float y3, float x4, float y4,
                            CRGBA const& c1, CRGBA const& c2,
                            CRGBA const& c3,
                            CRGBA const& c4); // 0x6EF00C
    // type = segment count; step is integer 360/type degrees.
    // Uses CMaths::ms_SinTable (index & 0xFF, +64 for cos).
    static void DrawCircleAtNearClip(CVector2D const& centre,
                                     float radius,
                                     CRGBA const& colour,
                                     int32 type); // 0x6EF150
    // Declared in DWARF (sprite2d.h:153) but no symbol exists;
    // not implemented.
    // static void DrawSpecialRectForSniper(...);
    // z = NearScreenZ + 1e-6f, exact 0/1 UVs.
    static void SetVerticesForSniper(CRect const& rect,
                                     CRGBA const& c1,
                                     CRGBA const& c2,
                                     CRGBA const& c3,
                                     CRGBA const& c4); // 0x6EF3A8
    // Adds 1/(2*width), 1/(2*height) to all four UVs.
    static void OffsetTexCoordForBilinearFiltering(
        float width, float height); // 0x6EDBFC
    // Declared in DWARF (sprite2d.h:47/159) but no symbols
    // exist (inlined / dead); not implemented:
    // static void AddTrilistIndices(RwImVertexIndex*, RwImVertexIndex);
    // static int32 ClipVertices(RwIm2DVertex*, RwIm2DVertex*, int32);
};
VALIDATE_SIZE(CSprite2d, 0x8);
VALIDATE_OFFSET(CSprite2d, mpTexture, 0x0);

// Free function of sprite2d.cpp (DWARF sprite2d.cpp:426,
// return CVector2D): (x cosA - y sinA, x sinA + y cosA).
CVector2D RotatePoint(float fX, float fY, float fRadians); // 0x6EE024
