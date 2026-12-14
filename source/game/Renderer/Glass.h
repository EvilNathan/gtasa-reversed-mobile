#pragma once

#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
#include "../../core/Types.h"
#include "../Core/World.h"              // CEntity, CPtrList, sectors
#include "../ModelInfo/BaseModelInfo.h" // CAtomicModelInfo
#pragma GCC diagnostic pop

// CGlass + CFallingGlassPane — originals in Renderer/glass.cpp,
// DWARF decl Renderer/glass.h:56 (CFallingGlassPane, size 0x78)
// and :88 (CGlass, size 1, all members static). All 18 ledger
// CGlass symbols reimplemented in Glass.cpp from the arm64
// disassembly of the locked target at 0x6D0210..0x6D27B8.
// Status: reversed, NOT yet verified on device.
// Claims are TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// CFallingGlassPane::Update (0x6D036C) / Render (0x6D06F0) are a
// separate ledger class, still unmapped; only their layout and
// declarations are given here, bodies external.
//
// RenderEntityInGlass / IsObjectGlass / GlassObjectKeepsOwnModel
// are declared in the DWARF class but have NO symbol in the locked
// build (inlined or dead); declared here for completeness, not
// defined. The glass-object test the bodies actually use is
// inlined everywhere: entity type 4, AsAtomicModelInfoPtr()
// non-null, atomic type 4 (codeGlass) or 5 (artistGlass) — the
// mask (flags & 0x7000) | 0x800 == 0x2800 deliberately ignores
// bit 11 so both types pass (TERAMATI).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Objects/Object.h cannot be included with Core/World.h (both
//   define CPtrNodeDoubleLink differently), so the CObject flags
//   word at entity+0x1A4 (bGlassShattered bit 4,
//   bGlassBrokenAltogether bit 5, Object.h layout) is reached by
//   raw offset in Glass.cpp.
// - CentersWithTriangle / TempBuffer*Stored* below are glass.cpp
//   TU globals (DWARF glass.cpp:74..), defined in Glass.cpp.
//   TempVertexBuffer / TempBufferRenderIndexList belong to
//   another TU and are reached through asm-label externals.
// - TheCamera is reached by raw offset (+0x980, the camera
//   matrix up row) through an asm-label external; BaseModelInfo.h
//   carries a partial CCamera with only LODDistMultiplier.
//
// Quirks preserved (TERAMATI):
// - Init only clears Active on the 45 panes and rewrites
//   CentersWithTriangle; NumGlassEntities/apEntitiesToBeRendered
//   and the TempBuffer counters are untouched.
// - Render resets the Shattered/Reflection counters to their
//   segment bases (0x400/0x800, 0x600/0xC00) but the HiLight
//   counters to 0; the three Render*Polys passes then treat
//   "counter == base" as empty and restore the base afterwards.
//   HiLight has no base offset in the shared temp buffers,
//   Shattered starts at vertex 0x400 / index 0x800, Reflection
//   at vertex 0x600 / index 0xC00 (vertex stride 0x24).
// - AskForObjectToBeRenderedInGlass accepts while
//   NumGlassEntities <= 30, so up to 31 entries land in the
//   32-entry array.
// - GeneratePanesForWindow caps each dimension at 3 panes
//   (unsigned min of (uint)max(len + 0.75f, 1.0f) * multiplier),
//   the second bool collapses each count to at most 1, and a
//   zero count still walks the other loop. Five triangles per
//   cell; a full pane pool just burns the remaining triangles
//   without consuming rand(). Matrix pad floats, m_pRwMat and
//   m_owner are never written. Type 0 and 2 activate now, type 1
//   after distance-from-hitPos * 100 ms, any other type leaves
//   TimeOfActivation stale.
// - WindowRespondsToCollision sets bGlassShattered before any
//   check that can bail, and the bail path still sets
//   bGlassBrokenAltogether and clears bCollisionProcessed +
//   bIsVisible. It needs exactly 2 collision triangles and
//   picks the vertex farthest from vertex 0 in the XY plane
//   only (z ignored), ties keep the earlier vertex.
// - WasGlassHitByBullet: first hit only cracks
//   (bGlassShattered); a later hit shatters with probability
//   (rand() & 3) == 2.
// - CarWindscreenShatters ignores its bool argument, needs the
//   first TWO glass-surface triangles, and dereferences the
//   vehicle matrix unchecked.
// - HasGlassBeenShatteredAtCoors stamps the scan code only on
//   glass candidates, keeps the nearest within 20 units, and
//   its final type==5 test can never fire (candidates are
//   type 4).
// - BreakGlassPhysically is throttled to one entry per 1000 ms
//   (unsigned compare against a function-static), walks the
//   object pool backwards, dereferences each candidate's matrix
//   unchecked, and can break several objects in one call.

class CVehicle; // Vehicles/Vehicle.h, incomplete here

// CFallingGlassPane (glass.h:56, size 0x78, DWARF).
class CFallingGlassPane {
public:
    CMatrix Matrix;             // 0x00
    CVector MoveSpeed;          // 0x50
    CVector Spin;               // 0x5C
    uint32 TimeOfActivation;    // 0x68
    float GroundZ;              // 0x6C
    float ScaleShatteredTexture; // 0x70
    uint8 TriangleType;         // 0x74
    bool Active;                // 0x75
    bool bShattered;            // 0x76
    bool bWindScreen;           // 0x77

    void Update(); // 0x6D036C, external (separate ledger class)
    void Render(); // 0x6D06F0, external (separate ledger class)
};
VALIDATE_SIZE(CFallingGlassPane, 0x78);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CFallingGlassPane, Matrix, 0x0);
VALIDATE_OFFSET(CFallingGlassPane, MoveSpeed, 0x50);
VALIDATE_OFFSET(CFallingGlassPane, Spin, 0x5C);
VALIDATE_OFFSET(CFallingGlassPane, TimeOfActivation, 0x68);
VALIDATE_OFFSET(CFallingGlassPane, GroundZ, 0x6C);
VALIDATE_OFFSET(CFallingGlassPane, ScaleShatteredTexture, 0x70);
VALIDATE_OFFSET(CFallingGlassPane, TriangleType, 0x74);
VALIDATE_OFFSET(CFallingGlassPane, Active, 0x75);
VALIDATE_OFFSET(CFallingGlassPane, bShattered, 0x76);
VALIDATE_OFFSET(CFallingGlassPane, bWindScreen, 0x77);
#pragma GCC diagnostic pop

// glass.cpp TU globals (addresses TERAMATI, nm).
extern float CentersWithTriangle[10];        // 0xCE31A0
extern int32 TempBufferIndicesStoredHiLight;   // 0xCE31C8
extern int32 TempBufferVerticesStoredHiLight;  // 0xCE31CC
extern int32 TempBufferIndicesStoredShattered; // 0xCE31D0
extern int32 TempBufferVerticesStoredShattered; // 0xCE31D4
extern int32 TempBufferIndicesStoredReflection; // 0xCE31D8
extern int32 TempBufferVerticesStoredReflection; // 0xCE31DC

// CGlass (glass.h:88, size 1, all static, DWARF). Static
// addresses (TERAMATI, nm): NumGlassEntities 0xCE1B80,
// apEntitiesToBeRendered 0xCE1B88, aGlassPanes 0xCE1C88.
class CGlass {
public:
    static uint32 NumGlassEntities;
    static CEntity* apEntitiesToBeRendered[32];
    static CFallingGlassPane aGlassPanes[45];

    static void Init();   // 0x6D0210
    static void Update(); // 0x6D032C
    static CFallingGlassPane* FindFreePane(); // 0x6D0F0C
    static void Render(); // 0x6D05A0
    // Parameter names INFERENSI from use: pos is the window
    // corner, up/right span the window (up lands in the pane
    // matrix at-column, right in the right column), velocity is
    // the base MoveSpeed, hitPos the point panes fly away from
    // (and the type-1 activation-delay origin), speed scales
    // that fly-away direction (0 = keep velocity as-is),
    // shattered/windScreen land in the pane flags, singlePane
    // collapses the grid to 1x1, multiplier scales the pane
    // counts before the cap of 3.
    static void GeneratePanesForWindow(uint32 type, CVector pos,
                                       CVector up, CVector right,
                                       CVector velocity,
                                       CVector hitPos, float speed,
                                       bool shattered,
                                       bool singlePane,
                                       int32 multiplier,
                                       bool windScreen); // 0x6D0FB0
    static void AskForObjectToBeRenderedInGlass(
        CEntity* entity); // 0x6D14C8
    static void RenderEntityInGlass(CEntity* entity); // no symbol
    // Reflection alpha from the camera matrix up row and the
    // pane normal; result truncated to uint8 (DWARF UInt8).
    static uint8 CalcAlphaWithNormal(CVector* normal); // 0x6D0F38
    static void RenderHiLightPolys();    // 0x6D0CE0
    static void RenderShatteredPolys();  // 0x6D0D84
    static void RenderReflectionPolys(); // 0x6D0E44
    static bool IsObjectGlass(CEntity* entity); // no symbol
    static bool GlassObjectKeepsOwnModel(
        CEntity* entity); // no symbol
    // Names INFERENSI: force > 300 shatters immediately
    // (type 0), otherwise panes activate by distance (type 1).
    static void WindowRespondsToCollision(CEntity* entity,
                                          float force,
                                          CVector velocity,
                                          CVector hitPos,
                                          bool singlePane); // 0x6D14F4
    static void WindowRespondsToSoftCollision(
        CEntity* entity, float force); // 0x6D1820
    static void WasGlassHitByBullet(CEntity* entity,
                                    CVector hitPos); // 0x6D188C
    static void WindowRespondsToExplosion(
        CEntity* entity, CVector explosionPos); // 0x6D1970
    // The bool is never read in the locked build (TERAMATI).
    static void CarWindscreenShatters(CVehicle* vehicle,
                                      bool unused); // 0x6D1A00
    static bool HasGlassBeenShatteredAtCoors(float x, float y,
                                             float z); // 0x6D1EF4
    // Nearest glass object in the list to (x, y, z): updates
    // *distance/*entity when a candidate is closer. Does not
    // advance the scan code (the caller does).
    static void FindWindowSectorList(CPtrList& list,
                                     float* distance,
                                     CEntity** entity, float x,
                                     float y, float z); // 0x6D2214
    static void BreakGlassPhysically(CVector pos,
                                     float radius); // 0x6D2328
};
VALIDATE_SIZE(CGlass, 0x1);
