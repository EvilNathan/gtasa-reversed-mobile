#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript
#include "Vector.h"                   // canonical CVector

// Script6Free — the 3 unmapped game functions of the original
// Control/script6.cpp (ledger source_file_dwarf=
// 'Control/script6.cpp', status != reversed, scope=game),
// reimplemented in Script6Free.cpp from the arm64
// disassembly/DWARF line info of the locked target
// (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy; the jniLibs copy in
// samptest hashes differently and was NOT used). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 3 functions:
//   LoadMissionScript                          0x41A5BC, 268 B,
//     script6.cpp:95 (DWARF decl)
//   CRunningScript::ProcessCommands1000To1099  0x41A780, 4016 B,
//     script6.cpp:279 (DWARF decl)
//   CRunningScript::ProcessCommands1100To1199  0x41B730, 5536 B,
//     script6.cpp:2851 (DWARF decl)
//
// Coordinator notes:
//  - ThisIsAValidRandomCop/Ped (0x41A6C8/0x41A720) are already
//    reversed in Scripts/RunningScript.cpp, not repeated here.
//  - LoadMissionScript also exists in Core/ScriptFree.cpp (the
//    script*.cpp free-function sweep); dedupe on integration —
//    the body here was re-derived from the disassembly and
//    agrees with ScriptFree's.
//  - _GLOBAL__sub_I_script6.cpp (0x2339A0, 124 B, ledger
//    scope=library) is not defined: it is the compiler-generated
//    initializer constructing this TU's file-local const CRGBA
//    COLMISSIONMARKER/ARROW/TUBE/TORUS at 0xA00810..0xA0081F
//    with ctor args (255,0,0,255), (255,255,0,255),
//    (255,0,0,100), (255,0,0,255) (TERAMATI; channel order
//    INFERENSI). Nothing in the 3 functions reads them.
//  - CRunningScript layout/VALIDATE_* are the canonical
//    RunningScript.h ones (size 0x130); no new struct mirroring
//    an original is introduced except the pool header view in
//    the .cpp (objects +0x00, flags +0x08, TERAMATI at every
//    pool walk; the size field at +0x10 is not read here).
//
// Handler contract (TERAMATI, both): commandId outside the
// range returns 0xFF (-1 as int8) — for 1100To1199 that
// includes 1100 itself (dispatch subtracts 1101). In-range
// opcodes with no case split two ways (jump tables at
// 0x742FF0 / 0x743180): most return 0xFF untouched, a few
// return 0 untouched (listed per handler in the .cpp).
// Implemented cases return 0. ScriptParams is the global
// int32 array; float parameters are its bit patterns unless a
// case converts an int parameter with scvtf (noted per case).
// Pool lookups come in two flavours and both are kept: checked
// (handle < 0 or generation-byte mismatch -> nullptr, which
// several cases then dereference anyway — quirk kept) and
// unchecked (objects + (handle >> 8) * stride, no validation).

// 0x41A5BC. Loads mission script `index` from
// data\script\mainV1.scm at the offset in
// CTheScripts::MultiScriptArray[index] into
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
