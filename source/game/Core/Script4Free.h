#pragma once

#include "../Scripts/RunningScript.h" // canonical CRunningScript layout
#include "Vector.h"                   // canonical CVector
#include "../Maths/Matrix.h"          // canonical CMatrix (0x50)

// Script4Free — the 2 unmapped game functions of the original
// Control/script4.cpp (ledger source_file_dwarf=
// 'Control/script4.cpp', status != reversed, scope=game),
// reimplemented in Script4Free.cpp from the arm64
// disassembly/DWARF of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy; the jniLibs copy in
// samptest hashes differently and was NOT used). Status:
// reversed, NOT verified on device. Claims are TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// The 2 functions (both CRunningScript members, already
// declared in the canonical RunningScript.h; the other
// script4.cpp ledger functions are already reversed in
// Scripts/TheScripts.cpp):
//   ProcessCommands800To899  0x411F20, 8012 B, script4.cpp:100
//     decl, switch at line 225; handles opcodes 801..899
//     (800 itself is out of range)
//   ProcessCommands900To999  0x413EF8, 7912 B, script4.cpp:3313
//     decl, switch at line 3471; handles opcodes 900..999
// Jump tables at 0x742B68 / 0x742CF4 (TERAMATI).
//
// Handler contract (TERAMATI, both): an out-of-range id or an
// in-range opcode with no case returns 0xFF (-1 as int8),
// except the explicit no-op cases 809/812/894/899 and
// 937/980/986/991/993, which return 0 without touching the
// PC/parameters. Implemented cases return 0; several set the
// compare flag via UpdateCompareFlag. ScriptParams is the
// global int32 array at 0xA001AC; float parameters are its bit
// patterns unless a case converts an int parameter with scvtf
// (noted per case). Pool lookups come in two flavours and both
// are kept: checked (handle < 0 or generation-byte mismatch ->
// nullptr, which several cases then dereference anyway — quirk
// kept) and unchecked (objects + (handle >> 8) * stride, no
// validation). Strides TERAMATI: ped 0x9C8, vehicle 0xC68,
// object 0x220, CWorld::Players element 0x1D8,
// UsedObjectArray element 0x1C (model index at +0x18),
// IntroTextLines element 0x44, IntroRectangles element 0x3C,
// CGarages::aGarages element 0xF4, ScriptSphereArray element
// 0x18, BuildingSwapArray element 0x10.
//
// CRunningScript layout/VALIDATE_* are the canonical
// RunningScript.h ones (size 0x130); no new struct mirroring
// an original is introduced except the pool header view in the
// .cpp (objects +0x00, flags +0x08, size +0x10, TERAMATI at
// every pool walk). Entity fields are reached by raw offset;
// meanings are noted where known and left as offsets where not
// (BELUM TERBUKTI).
//
// _GLOBAL__sub_I_script4.cpp (0x233924, 124 B, ledger
// scope=library) is not defined as a symbol: it constructs the
// file-local const CRGBA COLMISSIONMARKER/ARROW/TUBE/TORUS at
// 0xA00274..0xA00283 with ctor args (255,0,0,255),
// (255,255,0,255), (255,0,0,100), (255,0,0,255) (TERAMATI).
// Only COLMISSIONMARKER is read by the 2 functions (case 929),
// so only it is defined in the .cpp.
