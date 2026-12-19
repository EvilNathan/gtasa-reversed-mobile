// ScriptFree — see ScriptFree.h for scope/status. Bodies follow
// the arm64 disassembly of the locked target build (SHA-256
// 12527bfd...c6af11) function by function; addresses in comments
// are the original entry points. Status: reversed, NOT verified
// on device. Claims are TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI. Canonical headers are used for every external
// class.
#include "ScriptFree.h"

#include "../Renderer/Sprite2d.h" // CSprite2d (canonical, size 0x8)
#include "../Scripts/TheScripts.h" // CTheScripts statics

// ScriptSprites is CSprite2d[128] in DWARF (script.h:1068);
// TheScripts.h spells the storage as uint8[1024].
static_assert(sizeof(CTheScripts::ScriptSprites) ==
                  128 * sizeof(CSprite2d),
              "ScriptSprites must hold 128 CSprite2d");

// 0x233650 / 0x233654: bare ret (TERAMATI, see header).
extern "C" void ScriptFreeGlobalArrayDtor() {}
extern "C" void ScriptFreeGlobalArrayDtor10() {}

// 0x233658: ~CSprite2d on ScriptSprites[127] down to [0].
extern "C" void ScriptFreeGlobalArrayDtor12() {
    CSprite2d* sprites =
        reinterpret_cast<CSprite2d*>(CTheScripts::ScriptSprites);
    for (int32 i = 127; i >= 0; i--)
        sprites[i].~CSprite2d();
}

// 0x3F891C CorrectAspect: sole definition lives in
// Script10Free.cpp (ledger attribution, batch32 dedupe; the
// copy that used to be here was byte-identical). Declaration
// stays in ScriptFree.h.

// 0x409DD8 IsVecIn2dAngledArea: sole definition lives in
// Script12Free.cpp (ledger attribution, batch30 dedupe). The
// copy that used to be here spelled t2 as fmaf(vx, ex, vy*ey),
// but the original fmadd at 0x409F0C-0x409F10 is
// fmaf(vy, ey, vx*ex); its t1 spelling fmaf(vx, dx, vy*dy)
// (fmadd 0x409EB4-0x409EB8) was the correct one and was folded
// into the Script12Free body. Declaration stays in ScriptFree.h
// for IsVecIn3dAngledArea below.

// 0x409F74 IsVecIn3dAngledArea: sole definition lives in
// Script12Free.cpp (ledger attribution, batch32 dedupe; the
// copy that used to be here was identical modulo signature
// line wrapping). Declaration stays in ScriptFree.h.
//
// 0x41A5BC LoadMissionScript: sole definition lives in
// Script6Free.cpp (ledger attribution, batch32 dedupe). The
// copy that used to be here spelled the same accesses via
// canonical statics + field offsets (0x18/0x116/0x12C, int16
// cast on the uint16 NumberOfExclusiveMissionScripts) and
// wrote bAlreadyRunningAMissionScript after ClearSkip; the
// original writes the flag first (strb 0x41A6A8, bl ClearSkip
// 0x41A6AC, TERAMATI) as Script6Free does, and ClearSkip does
// not touch the flag, so the copies were equivalent and the
// kept one matches the original order. Declaration stays in
// ScriptFree.h.

// Anchor: pulls this TU into its host test despite weak
// ProcessCommands stubs in collision_stubs.cpp.
extern "C" { int wave_br_scriptfree_anchor = 1; }
