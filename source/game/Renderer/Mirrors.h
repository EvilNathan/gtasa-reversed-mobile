#pragma once

#include "../../core/Types.h"
#include "../Core/Vector.h"
#include "../Maths/Maths.h" // CMatrix, CrossProduct, RwV3d

// CMirrors + CScreenDefinition — originals in
// Renderer/specialfx.cpp (DWARF decl Renderer/specialfx.h:504,
// CMirrors size 1, all members static; CScreenDefinition
// specialfx.h:548, size 0x30). All 10 ledger CMirrors symbols
// reimplemented in Mirrors.cpp from the arm64 disassembly of the
// locked target at 0x6E4484..0x6E9D9C (Init/ShutDown live apart
// from the 0x6E8B80.. block). Status: reversed, NOT yet verified
// on device. Claims are TERAMATI (DWARF/disassembly/relocations
// of the locked build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - RwRaster/RwCamera/RwOpenGLVertex below are also defined in
//   Renderer/PostEffects.h, Sprite2d.h and CarFXRenderer.h with
//   the same DWARF layout; only one copy can be included.
// - Vehicle.cpp defines a partial CMirrors (TypeOfMirror only)
//   and Core/Renderer.cpp, Renderer/CustomBuildingDNPipeline.cpp,
//   Renderer/CustomCarEnvMapPipeline.cpp and Peds/Ped.cpp reach
//   the statics through asm-label externals; this header is the
//   canonical definition. Note reflBuffer is RwRaster*[2], not
//   the single void* those TUs declare (same address).
// - TempVertexBuffer is declared here as RxObjSpace3DVertex[]
//   (0x24 stride, TERAMATI); Sprite2d.cpp/Shadows.h declare the
//   same global with other vertex types.
//
// Quirks preserved (TERAMATI, see Mirrors.cpp per function):
// - Init only zeroes TypeOfMirror/MirrorFlags; buffers, normal
//   and bRenderingReflection are untouched. ShutDown destroys
//   only pBuffer/pZBuffer, never reflBuffer.
// - BeforeConstructRenderList with no mirror still calls
//   DealWithMirrorBeforeConstructRenderList(false, ...) with the
//   stale MirrorNormal/MirrorV, unless bFudgeNow is set; the
//   screens path (MirrorFlags bit 1) ignores bFudgeNow.
// - CreateBuffer's small-buffer fallback and reflBuffer resize
//   overwrite pointers without destroying/null-checking in
//   several paths (details in the .cpp).
// - BeforeMainRender/RenderReflections leave camera buffers
//   (and, for RenderReflections, TypeOfMirror == 3) unrestored
//   when RsCameraBeginUpdate fails.
// - RenderMirrorBuffer's early returns leave the render states
//   it already set unrestored; RenderReflBuffer(true) draws a
//   degenerate quad (both corners equal).

// RwRaster (baraster.h, DWARF size 0x48); only width/height/
// depth are touched by this TU (0x18/0x1C/0x20, TERAMATI).
struct RwRaster {
    RwRaster* parent;  // 0x00
    uint8* cpPixels;   // 0x08
    uint8* palette;    // 0x10
    int32 width;       // 0x18
    int32 height;      // 0x1C
    int32 depth;       // 0x20
    int32 stride;      // 0x24
    uint8 pad28[0x48 - 0x28];
};
VALIDATE_SIZE(RwRaster, 0x48);
VALIDATE_OFFSET(RwRaster, width, 0x18);
VALIDATE_OFFSET(RwRaster, height, 0x1C);
VALIDATE_OFFSET(RwRaster, depth, 0x20);

// RwCamera (bacamera.h, DWARF size 0x1B0); only the fields this
// TU touches are named. viewWindow.y (+0x94) is negated in
// BeforeMainRender; farPlane/fogPlane (+0xAC/+0xB0) are saved
// and overwritten in RenderReflections (TERAMATI).
struct RwCamera {
    uint8 pad00[0x80];
    RwRaster* frameBuffer; // 0x80
    RwRaster* zBuffer;     // 0x88
    float viewWindowX;     // 0x90
    float viewWindowY;     // 0x94
    float recipViewWindowX; // 0x98
    float recipViewWindowY; // 0x9C
    float viewOffsetX;     // 0xA0
    float viewOffsetY;     // 0xA4
    float nearPlane;       // 0xA8
    float farPlane;        // 0xAC
    float fogPlane;        // 0xB0
    uint8 padB4[0x1B0 - 0xB4];
};
VALIDATE_SIZE(RwCamera, 0x1B0);
VALIDATE_OFFSET(RwCamera, frameBuffer, 0x80);
VALIDATE_OFFSET(RwCamera, zBuffer, 0x88);
VALIDATE_OFFSET(RwCamera, viewWindowY, 0x94);
VALIDATE_OFFSET(RwCamera, nearPlane, 0xA8);
VALIDATE_OFFSET(RwCamera, farPlane, 0xAC);
VALIDATE_OFFSET(RwCamera, fogPlane, 0xB0);

// RwRGBA (bacolor.h, size 0x04); RwCameraClear takes RwRGBA*
// while the clear colour is built as a CRGBA (same layout,
// TERAMATI from the call sites).
struct RwRGBA {
    uint8 red;   // 0x00
    uint8 green; // 0x01
    uint8 blue;  // 0x02
    uint8 alpha; // 0x03
};
VALIDATE_SIZE(RwRGBA, 0x4);
VALIDATE_OFFSET(RwRGBA, alpha, 0x3);

// RwOpenGLVertex (DWARF size 0x1C); RwIm2DVertex is a typedef
// of it. Colour is one uint32 store in this TU (0xFFFFDCDC for
// the fullscreen mirror quad, TERAMATI).
struct RwOpenGLVertex {
    float x;       // 0x00
    float y;       // 0x04
    float z;       // 0x08
    float rhw;     // 0x0C
    uint32 colour; // 0x10
    float s;       // 0x14
    float t;       // 0x18
};
using RwIm2DVertex = RwOpenGLVertex;
VALIDATE_SIZE(RwOpenGLVertex, 0x1C);
VALIDATE_OFFSET(RwOpenGLVertex, rhw, 0xC);
VALIDATE_OFFSET(RwOpenGLVertex, colour, 0x10);
VALIDATE_OFFSET(RwOpenGLVertex, s, 0x14);
VALIDATE_OFFSET(RwOpenGLVertex, t, 0x18);

// RxObjSpace3DVertex (DWARF size 0x24). Field names INFERENSI
// from the RenderWare type; offsets TERAMATI. This TU never
// writes the normal (+0x0C..0x17), so TempVertexBuffer keeps
// whatever a previous user left there (quirk).
struct RxObjSpace3DVertex {
    CVector pos;    // 0x00
    CVector normal; // 0x0C, never written here
    uint32 colour;  // 0x18
    float u;        // 0x1C
    float v;        // 0x20
};
VALIDATE_SIZE(RxObjSpace3DVertex, 0x24);
VALIDATE_OFFSET(RxObjSpace3DVertex, normal, 0xC);
VALIDATE_OFFSET(RxObjSpace3DVertex, colour, 0x18);
VALIDATE_OFFSET(RxObjSpace3DVertex, u, 0x1C);
VALIDATE_OFFSET(RxObjSpace3DVertex, v, 0x20);

// CScreenDefinition (specialfx.h:548, size 0x30): four corners
// as x1..z4 floats (DWARF names TERAMATI), overlaid with
// CVector corners for the quad code.
struct CScreenDefinition {
    union {
        struct {
            float x1, y1, z1; // 0x00
            float x2, y2, z2; // 0x0C
            float x3, y3, z3; // 0x18
            float x4, y4, z4; // 0x24
        };
        CVector corner[4];
    };
};
VALIDATE_SIZE(CScreenDefinition, 0x30);
VALIDATE_OFFSET(CScreenDefinition, x1, 0x0);
VALIDATE_OFFSET(CScreenDefinition, z2, 0x14);
VALIDATE_OFFSET(CScreenDefinition, x4, 0x24);
VALIDATE_OFFSET(CScreenDefinition, z4, 0x2C);

class CMirrors {
public:
    // Unnamed enum (specialfx.h:522, values TERAMATI).
    enum {
        MIRTYPE_NONE = 0,
        MIRTYPE_WALL = 1,
        MIRTYPE_FLOOR = 2,
        MIRTYPE_SPHEREMAP = 3,
    };

    // Statics (addresses TERAMATI via nm/GOT).
    static RwRaster* pBuffer;        // 0xCFE640
    static RwRaster* pZBuffer;       // 0xCFE648
    static RwRaster* reflBuffer[2];  // 0xCFE650
    static float MirrorV;            // 0xCFE660
    static CVector MirrorNormal;     // 0xCFE664
    static int32 TypeOfMirror;       // 0xCFE670
    static uint32 MirrorFlags;       // 0xCFE674
    static bool bRenderingReflection; // 0xCFE678
    static bool d3dRestored;         // 0xCFE679

    static void Init();     // 0x6E4484
    static void ShutDown(); // 0x6E46B0
    static void BeforeConstructRenderList(); // 0x6E8B80
    static void CreateBuffer();              // 0x6E8E6C
    static void BuildCameraMatrixForScreens(CMatrix* matrix); // 0x6E9010
    static void BeforeMainRender();   // 0x6E9244
    static void RenderReflections();  // 0x6E9380
    // Argument name BELUM TERBUKTI; true draws the degenerate
    // quad, false the 0.68..0.98 / 0.02..0.32 sub-rectangle.
    static void RenderReflBuffer(bool arg);   // 0x6E95F4
    // Argument name BELUM TERBUKTI; selects fullscreen quad
    // (false, plain mirror) vs screens quads (true).
    static void RenderMirrorBuffer(bool arg); // 0x6E974C
    // Parameter names INFERENSI: translation = pos, up column =
    // normalised (target - pos).
    static void BuildCamMatrix(CMatrix* matrix, CVector pos,
                               CVector target); // 0x6E9CE8
};
VALIDATE_SIZE(CMirrors, 0x1);

// Globals from Renderer/specialfx.cpp (defined in Mirrors.cpp).
extern CScreenDefinition Screens8Track[2]; // 0x88ED48, .data init
extern bool bFudgeNow;                     // 0xCFE67A

// Shared temp buffers (Sprite.cpp TU; addresses TERAMATI).
extern RxObjSpace3DVertex TempVertexBuffer[];    // 0xCFE6F8
extern uint16 TempBufferRenderIndexList[];       // 0xD1E6F8
extern int32 TempBufferIndicesStored;            // 0xD206F8
extern int32 TempBufferVerticesStored;           // 0xD206FC
