#pragma once

#include "Vector.h" // CVector (canonical)

// ScriptFree — free functions of the original Control/script.cpp
// family not yet reversed, reimplemented in ScriptFree.cpp from
// the arm64 disassembly/DWARF of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims
// are TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Scope note (ledger, at writing): Control/script.cpp itself has
// exactly three class='' symbols besides the compiler-generated
// _GLOBAL__sub_I_script.cpp (0x233690, see below) — the three
// __cxx_global_array_dtor bodies. Its other unmapped symbols are
// the CRunningScript::ProcessCommands0To99/100To199/200To299
// opcode ranges, which are member functions, not free functions,
// and are NOT reversed here. The four remaining unmapped free
// functions of the script*.cpp family (CorrectAspect in
// script10.cpp, IsVecIn{2,3}dAngledArea in script12.cpp,
// LoadMissionScript in script6.cpp) are declared below; since
// the batch32 dedupe their sole definitions live in the ledger-
// attributed files (Script10Free.cpp / Script12Free.cpp /
// Script6Free.cpp), not in ScriptFree.cpp.
//
// _GLOBAL__sub_I_script.cpp (0x233690, size 288) is not defined
// here: it is the compiler-generated static initializer for
// script.cpp's globals, reproduced by defining those globals
// (owned by Scripts/TheScripts.cpp in this repo). For the
// record, TERAMATI from its disassembly, it: constructs the
// file-local const CRGBA COLMISSIONMARKER/ARROW/TUBE/TORUS
// (0x99AE0C..0x99AE1B, ctor args (255,0,0,255), (255,255,0,255),
// (255,0,0,100), (255,0,0,255); channel order INFERENSI),
// zeroes CTheScripts::MissionCleanUp's 75 {uint8, int32@+4}
// entries plus the trailing byte at +600 (inlined
// CMissionCleanup ctor), calls CScriptsForBrains::CScriptsForBrains
// on CTheScripts::ScriptsForBrains, registers the two empty
// array dtors below with __cxa_atexit, constructs
// CTheScripts::ScriptSprites[128] element by element, and
// registers __cxx_global_array_dtor.12 for it.

// 0x233650, size 4, Control/script.cpp. Bare `ret` (TERAMATI):
// array of trivially destructible elements; which array is
// BELUM TERBUKTI. Invented name bound to the original symbol.
extern "C" void ScriptFreeGlobalArrayDtor()
    asm("__cxx_global_array_dtor.ScriptFree");

// 0x233654, size 4, Control/script.cpp. Bare `ret` (TERAMATI),
// same note as above.
extern "C" void ScriptFreeGlobalArrayDtor10()
    asm("__cxx_global_array_dtor.10.ScriptFree");

// 0x233658, size 56, Control/script.cpp. Destroys
// CTheScripts::ScriptSprites (DWARF script.h:1068,
// CSprite2d[128] at 0x9FE848) in reverse order, element 127
// down to 0, calling CSprite2d::~CSprite2d (0x6ECC8C) on each
// (TERAMATI offsets 0x3F8..0 step -8).
extern "C" void ScriptFreeGlobalArrayDtor12()
    asm("__cxx_global_array_dtor.12.ScriptFree");

// 0x3F891C, size 288, Control/script10.cpp:52 (DWARF decl).
// Scales a script-drawn rectangle from the 640x448 script space
// to the screen, correcting x/sx for aspect. Parameter names
// INFERENSI (x, y, sizeX, sizeY as in HUD/Widget.cpp's local
// declaration). Quirks kept (TERAMATI): OS_ScreenGetWidth/Height
// are called three times and the first pair's results are
// discarded; the aspect/centering use the OS screen size while
// the scale factors use RsGlobal.maximumWidth/Height; the
// centering offset (width - 4*height/3) / 2 is computed in
// unsigned arithmetic, so a screen narrower than 4:3 wraps to a
// huge positive offset instead of going negative.
void CorrectAspect(float& x, float& y, float& sizeX, float& sizeY);

// 0x409DD8, size 412, Control/script12.cpp:6126 (DWARF decl,
// return bool). Tests whether vec's xy lies in the rectangle
// spanned by (x1,y1)->(x2,y2) extruded by `depth` along the
// direction perpendicular to that segment (angle =
// GetRadianAngleBetweenPoints(x1,y1,x2,y2) + pi/2, normalised
// to [0, 2pi]; extrusion vector (sin*depth, -cos*depth)).
// Parameter names INFERENSI. Quirks kept (TERAMATI): a
// zero-length segment/depth axis is replaced by (1, unchanged)
// instead of (1, 0); boundaries are inclusive; when
// CTheScripts::DbgFlag is set the area is drawn with
// DrawDebugAngledSquare whether or not vec is inside.
bool IsVecIn2dAngledArea(CVector& vec, float x1, float y1,
                         float x2, float y2, float depth);

// 0x409F74, size 52, Control/script12.cpp. IsVecIn2dAngledArea
// plus an inclusive z range check between z1 and z2 (order
// does not matter, TERAMATI fminnm/fmaxnm); tail-calls the 2d
// test. A NaN vec.z passes the z check (quirk, TERAMATI
// fcmp lt/gt both false).
bool IsVecIn3dAngledArea(CVector& vec, float x1, float y1,
                         float z1, float x2, float y2, float z2,
                         float depth);

// 0x41A5BC, size 268, Control/script6.cpp:95 (DWARF decl).
// Loads mission script `index` from data\script\mainV1.scm at
// the offset in CTheScripts::MultiScriptArray[index] into
// ScriptSpace+0x41EB0 (270000) and starts it as the mission
// script. Quirks kept (TERAMATI): with at least one exclusive
// mission script, index < -3 returns before anything (not even
// CTimer::Suspend) and any other index is remapped to
// 65535-index with no bounds check on MultiScriptArray; the
// read is a fixed 7560 bytes; CFileMgr::SetDir("") is called
// with an empty string; a mission-pack game skips the load but
// still suspends/resumes the timer and changes directory; the
// StartNewScript result is dereferenced unchecked.
void LoadMissionScript(int32 index);
