#pragma once

#include "Mirrors.h"           // RxObjSpace3DVertex (canonical,
                               // 0x24, VALIDATE_* there)
#include "MotionBlurStreaks.h" // CRegisteredMotionBlurStreak
                               // (canonical, 0x58, VALIDATE_*
                               // there; Update/Render declared
                               // there, defined in
                               // SpecialFxFree.cpp)

// SpecialFxFree -- the 5 remaining game symbols of original
// Renderer/specialfx.cpp still unmapped in the ledger (the
// 2 other unmapped rows of that file are CRT
// __cxx_global_array_dtor / _GLOBAL__sub_I_specialfx.cpp,
// not game code): CRegisteredMotionBlurStreak::Update
// 0x6E6724 (108), ::Render 0x6E6790 (432), MarkerAtomicCB
// 0x6E72D8 (8, DWARF decl specialfx.cpp:2567), RemoveRefsCB
// 0x6E7930 (40, :2979) and RemoveRefsForAtomic 0x6E7958
// (16, :2985). Reimplemented in SpecialFxFree.cpp from the
// arm64 disassembly/DWARF of the locked target (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b380348
// bd661da4edc6af11). Status: reversed, NOT verified on
// device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// DWARF: CRegisteredMotionBlurStreak is specialfx.h:64,
// byte_size 0x58, with no member DIEs (member names/types
// INFERENSI in MotionBlurStreaks.h, offsets TERAMATI).
// MarkerAtomicCB/RemoveRefsCB return RpAtomic* (DWARF
// type); RemoveRefsForAtomic has no DWARF return type
// (void). Parameter names are INFERENSI.
//
// File-local streak geometry (specialfx.cpp:147-148 per
// SpecialFX.h, symtab TERAMATI): StreakVertices
// _ZL14StreakVertices at 0xCFE38C, 144 bytes = 4 x 0x24
// RxObjSpace3DVertex, and StreakIndexList
// _ZL15StreakIndexList at 0xCFE5B0, 24 bytes = 12 uint16.
// CSpecialFX::Init writes the index list and some UVs;
// CRegisteredMotionBlurStreak::Render reads both. They are
// declared extern here with the original local asm labels
// so there is exactly one storage at integration.
//
// Quirks kept (TERAMATI, see .cpp):
// - Update has NO id check (unlike the copy inlined in
//   CMotionBlurStreaks::Update): a free streak still shifts
//   its history, ages bUpdated and gets its id cleared
//   (already 0) when both younger bytes were 0. bUpdated is
//   copied/tested as raw bytes, so values > 1 age verbatim.
// - Render draws segment i (0, then 1) only while
//   bUpdated[i] and bUpdated[i+1] are both nonzero (raw
//   bytes). Vertex normal/UV are never written here, so
//   they keep whatever Init/a previous user left. The fade
//   factor still steps down on a skipped segment.
// - Render calls LittleTest once per drawn segment, before
//   RwIm3DTransform; if the transform returns null,
//   RwIm3DEnd is NOT called (and no primitive is drawn).
// - MarkerAtomicCB stores through data with no null check
//   and returns the atomic, so RpClumpForAllAtomics keeps
//   walking and the LAST atomic wins.
// - RemoveRefsCB ignores data and dereferences the
//   CVisibilityPlugins::GetModelInfo result with no null
//   check (a null model info crashes in RemoveRef).
// - RemoveRefsForAtomic tail-calls RpClumpForAllAtomics
//   with RemoveRefsCB and a null data pointer; its return
//   value is discarded (void).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/SpecialFX.cpp defines its own StreakVertices /
//   StreakIndexList in an anonymous namespace (a competing
//   storage with a different symbol); it must drop that
//   definition and include this header so Init and Render
//   share the one _ZL storage. Its header note calling the
//   streak renderer "not yet reversed" is then stale.
// - Renderer/MotionBlurStreaks.h says Update/Render are
//   "declared only"; they are defined here now.
// - Renderer/Marker3d.cpp and Renderer/3dMarkers.cpp reach
//   MarkerAtomicCB / RemoveRefsCB through asm-labelled
//   externals (compatible); tests/test_marker_3d.cpp,
//   tests/test_3d_markers.cpp and tests/collision_stubs.cpp
//   weak-stub them, so the strong definitions here win.
// - tests/test_motion_blur_streaks.cpp weak-stubs
//   CRegisteredMotionBlurStreak::Render; the strong
//   definition here wins when linked together (its stub
//   expectations then need this TU's externals stubbed).

struct RpAtomic; // pointer only here
struct RpClump;  // pointer only here

// File-local streak geometry, see header note. Storage is
// defined by the integrator/test with these asm labels
// until SpecialFX.cpp drops its anonymous-namespace copy.
extern RxObjSpace3DVertex StreakVertices[4]
    asm("_ZL14StreakVertices"); // 0xCFE38C, 144 bytes
extern uint16 StreakIndexList[12]
    asm("_ZL15StreakIndexList"); // 0xCFE5B0, 24 bytes

// 0x6E72D8, size 8. *(RpAtomic**)data = atomic; returns
// atomic unchanged (last atomic wins, quirk above).
RpAtomic* MarkerAtomicCB(RpAtomic* atomic, void* data);

// 0x6E7930, size 40.
// CVisibilityPlugins::GetModelInfo(atomic)->RemoveRef();
// data ignored; returns atomic unchanged.
RpAtomic* RemoveRefsCB(RpAtomic* atomic, void* data);

// 0x6E7958, size 16. RpClumpForAllAtomics(clump,
// RemoveRefsCB, nullptr), result discarded.
void RemoveRefsForAtomic(RpClump* clump);
