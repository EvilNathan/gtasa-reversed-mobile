#pragma once

#include "Sprite2d.h"

// CSprite — original in Renderer/Sprite.cpp (DWARF decl
// Renderer/Sprite.h:89, size 0x01, all-static). All 22 ledger
// CSprite functions reimplemented in Sprite.cpp from the arm64
// disassembly of the locked target at 0x6E9DF0..0x6ECC84.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// CRGBA/CRect/RwOpenGLVertex come from Sprite2d.h (canonical).
// Integration conflicts (dedupe when integrating, do not edit
// those files from here):
// - RwRGBA below duplicates Renderer/PostEffects.h,
//   Renderer/ShadowCamera.h, ModelInfo/VehicleModelInfo.h,
//   Objects/ProcObjects.h and Peds/ClothesBuilder.h.
// - RwV3d below duplicates Maths/Quaternion.h.
// - Sprite.cpp declares minimal CMatrix/CVector/CDraw/RsGlobal/
//   Scene/TheCamera views; Core/Camera.h, Maths/Matrix.h and
//   Core/Vector.h are the fuller copies.
// - TempVertexBuffer is accessed at byte offset 0x12000 as
//   RwOpenGLVertex[2048] (same as Sprite2d.cpp; Core/
//   WaterLevel.cpp declares it as 0x24-byte TempVertex[]).
//
// Vertex order quirk (TERAMATI): buffered quads are
// (-,-),(-,+),(+,+),(+,-) in local signs, while the immediate
// 3D RenderOne* rotate variants swap the last two:
// (-,-),(-,+),(+,-),(+,+). The 2D variants (buffered and
// immediate, indexed) use the buffered order. UVs are
// (0,0),(0,1),(1,1),(1,0) for 3D rotate and (0,0),(1,0),(1,1),
// (0,1) for 2D, but one t component is never written and keeps
// the stale buffer value: v[3].t in buffered 3D rotate,
// v[2].t in immediate 3D rotate, v[1].t in buffered 2D.
// RenderOneXLUSprite_Triangle writes no UVs at all.

// RwRGBA (bacolor.h, size 0x04). Trivial, but always passed by
// reference in this TU (TERAMATI).
struct RwRGBA {
    uint8 r; // 0x00
    uint8 g; // 0x01
    uint8 b; // 0x02
    uint8 a; // 0x03
};
VALIDATE_SIZE(RwRGBA, 0x4);
VALIDATE_OFFSET(RwRGBA, r, 0x0);
VALIDATE_OFFSET(RwRGBA, a, 0x3);

// RwV3d (batypes.h, size 0x0C).
struct RwV3d {
    float x; // 0x00
    float y; // 0x04
    float z; // 0x08
};
VALIDATE_SIZE(RwV3d, 0xC);
VALIDATE_OFFSET(RwV3d, x, 0x0);
VALIDATE_OFFSET(RwV3d, z, 0x8);

class CSprite {
public:
    // Statics (addresses TERAMATI via nm).
    static float m_f2DNearScreenZ;        // 0xD20700
    static float m_f2DFarScreenZ;         // 0xD20704
    static float m_fRecipNearClipPlane;   // 0xD20708
    // bool8 in DWARF (uint8). Set to 0 by every buffered 3D
    // entry point and to 1 by the buffered 2D ones, before any
    // early-out; FlushSpriteBuffer switches Z test off/on
    // around the draw when it is nonzero (TERAMATI).
    static uint8 m_bFlushSpriteBufferSwitchZTest; // 0xD2070C

    // Empty bodies in this build (single ret, TERAMATI).
    static void Initialise(); // 0x6E9DF0
    static void Draw3DSprite(float x, float y, float z, float w,
                             float h, float u1, float v1, float u2,
                             float v2); // 0x6E9DF4, params BELUM TERBUKTI

    // screen = TheCamera.m_viewMatrix * pos. Returns false
    // (screen left as the view-space point) when
    // z <= CDraw::ms_fNearClipZ + 1 and checkNear, or when
    // z >= CDraw::ms_fFarClipZ and checkFar (param names
    // INFERENSI from the branch structure). Otherwise
    // screen.x/y are scaled by RsGlobal width/height over z
    // (screen.z unchanged), and the optional size outputs are
    // width/z resp. height/z, then *w *= (50 / ms_fFOV) *
    // (1.4285715f / (OS width / OS height)) and
    // *h *= 70 / ms_fFOV (quirks, TERAMATI).
    static bool CalcScreenCoors(RwV3d const& pos, RwV3d* screen,
                                float* w, float* h, bool checkFar,
                                bool checkNear); // 0x6E9DF8
    // Horizon screen y: camera position + 3000 *
    // (CamFrontXNorm, CamFrontYNorm, 0) through the view
    // matrix, y * height / z, no z check (TERAMATI).
    static float CalcHorizonCoors(); // 0x6E9F68

    // Draws the buffered quads (4 verts / 6 indices each from
    // TempVertexBuffer+0x12000 / TempBufferRenderIndexList)
    // when at least one is buffered, then resets the count.
    // With m_bFlushSpriteBufferSwitchZTest it wraps the draw
    // in RwRenderStateSet(6, 0) / (6, 1) (TERAMATI).
    static void FlushSpriteBuffer(); // 0x6E9FE8
    // m_f2DNear/FarScreenZ = RwIm2DGetNear/FarScreenZ(). Does
    // NOT reset the buffered count (quirk, TERAMATI).
    static void InitSpriteBuffer(); // 0x6EA094
    // As above, plus m_fRecipNearClipPlane =
    // 1 / Scene camera near plane (TERAMATI).
    static void InitSpriteBuffer2D(); // 0x6EA0C4

    // Buffered 3D sprites append to the sprite buffer and
    // flush it when the previous count was >= 511. Colours are
    // (intensity * component) >> 8, alpha unscaled. Vertex z is
    // the perspective mapping of the z argument with a 0.95
    // factor (see Sprite.cpp). The non-rotated variants clip
    // each corner to the screen, rewriting the clipped UV
    // component from scratch (u = x / sizeX * -0.5 on the left,
    // (x - width) * -0.5 / sizeX + 1 on the right, likewise v);
    // the rotated variants only early-out when the whole quad
    // is off one side (TERAMATI).
    static void RenderBufferedOneXLUSprite(
        float x, float y, float z, float sizeX, float sizeY,
        uint8 r, uint8 g, uint8 b, int16 intensity, float rhw,
        uint8 alpha); // 0x6EA118
    // Immediate variant. flipU/flipV (names INFERENSI) select
    // the u/v base values from {u1, 1 - u2} (param names BELUM
    // TERBUKTI); clipping still rewrites UVs to the 0..1-based
    // formulas above (quirk, TERAMATI).
    static void RenderOneXLUSprite(float x, float y, float z,
                                   float sizeX, float sizeY, uint8 r,
                                   uint8 g, uint8 b, int16 intensity,
                                   float rhw, uint8 alpha, uint8 flipU,
                                   uint8 flipV, float u1,
                                   float u2); // 0x6EA5AC
    // Rotate_Aspect rotates with sizeX for x and sizeY for y
    // separately; Rotate_Dimension cross-multiplies
    // (cos*sizeX +/- sin*sizeY). The immediate Aspect variant
    // additionally fades colours/intensity out between z 2.3
    // and 1.3 (returning below 1.3) and forces rhw = 1.0,
    // ignoring its rhw argument (quirks, TERAMATI).
    static void RenderBufferedOneXLUSprite_Rotate_Aspect(
        float x, float y, float z, float sizeX, float sizeY,
        uint8 r, uint8 g, uint8 b, int16 intensity, float rhw,
        float angle, uint8 alpha); // 0x6EA80C
    // Immediate triangle; same z fade as Aspect, UVs untouched.
    static void RenderOneXLUSprite_Triangle(
        float x1, float y1, float x2, float y2, float x3, float y3,
        float z, uint8 r, uint8 g, uint8 b, int16 intensity,
        float rhw, uint8 alpha); // 0x6EAC84
    static void RenderOneXLUSprite_Rotate_Aspect(
        float x, float y, float z, float sizeX, float sizeY,
        uint8 r, uint8 g, uint8 b, int16 intensity, float rhw,
        float angle, uint8 alpha); // 0x6EADC8
    static void RenderBufferedOneXLUSprite_Rotate_Dimension(
        float x, float y, float z, float sizeX, float sizeY,
        uint8 r, uint8 g, uint8 b, int16 intensity, float rhw,
        float angle, uint8 alpha); // 0x6EB0BC
    static void RenderOneXLUSprite_Rotate_Dimension(
        float x, float y, float z, float sizeX, float sizeY,
        uint8 r, uint8 g, uint8 b, int16 intensity, float rhw,
        float angle, uint8 alpha); // 0x6EB540
    // Two-colour gradient: per-vertex t =
    // clamp(0.5 * (dxCoeff * dirX + dyCoeff * dirY) + 0.5)
    // over the unit rotation coefficients, colour =
    // trunc((1 - t) * colour2 + t * colour1) (TERAMATI;
    // dirX/dirY names INFERENSI).
    static void RenderBufferedOneXLUSprite_Rotate_2Colours(
        float x, float y, float z, float sizeX, float sizeY,
        uint8 r1, uint8 g1, uint8 b1, uint8 r2, uint8 g2, uint8 b2,
        float dirX, float dirY, float rhw, float angle,
        uint8 alpha); // 0x6EB7C8
    static void RenderOneXLUSprite_Rotate_2Colours(
        float x, float y, float z, float sizeX, float sizeY,
        uint8 r1, uint8 g1, uint8 b1, uint8 r2, uint8 g2, uint8 b2,
        float dirX, float dirY, float rhw, float angle,
        uint8 alpha); // 0x6EBD64

    // 2D sprites: z = m_f2DNearScreenZ, rhw =
    // m_fRecipNearClipPlane, no clipping or early-out. The
    // immediate variants wrap an indexed draw (indices
    // 0,1,2,0,2,3) in RwRenderStateSet(6, 0) / (6, 1)
    // (TERAMATI).
    static void RenderBufferedOneXLUSprite2D(
        float x, float y, float sizeX, float sizeY,
        RwRGBA const& colour, int16 intensity,
        uint8 alpha); // 0x6EC108
    // Vertices (left,bottom)c3, (right,bottom)c4,
    // (right,top)c2, (left,top)c1 with UVs (0,0),(1,0),(1,1),
    // (0,1) (TERAMATI).
    static void Set4Vertices2D(RwOpenGLVertex* vertices,
                               CRect const& rect, CRGBA const& c1,
                               CRGBA const& c2, CRGBA const& c3,
                               CRGBA const& c4); // 0x6EC414
    static void RenderOneXLUSprite2D(float x, float y, float sizeX,
                                     float sizeY,
                                     RwRGBA const& colour,
                                     int16 intensity,
                                     uint8 alpha); // 0x6EC51C
    static void RenderBufferedOneXLUSprite2D_Rotate_Dimension(
        float x, float y, float sizeX, float sizeY,
        RwRGBA const& colour, int16 intensity, float angle,
        uint8 alpha); // 0x6EC658
    // Vertices (x3,y3)c3, (x4,y4)c4, (x2,y2)c2, (x1,y1)c1,
    // UVs as the rect overload (TERAMATI).
    static void Set4Vertices2D(RwOpenGLVertex* vertices, float x1,
                               float y1, float x2, float y2, float x3,
                               float y3, float x4, float y4,
                               CRGBA const& c1, CRGBA const& c2,
                               CRGBA const& c3,
                               CRGBA const& c4); // 0x6EC9EC
    static void RenderOneXLUSprite2D_Rotate_Dimension(
        float x, float y, float sizeX, float sizeY,
        RwRGBA const& colour, int16 intensity, float angle,
        uint8 alpha); // 0x6ECAC4
};
VALIDATE_SIZE(CSprite, 0x1);
