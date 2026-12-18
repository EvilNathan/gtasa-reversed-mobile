#pragma once

#include "../../core/Types.h"
#include "Camera.h" // CCamera, TheCamera, CVector (canonical)

// CutsceneCameraFree2 — the 2 remaining unmapped ledger rows
// of the original Core/cutscenecamera.cpp (the other 3 are
// reversed in Camera.cpp / Cam.cpp), reimplemented in
// CutsceneCameraFree2.cpp from the arm64 disassembly of the
// locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the samptest merged_jni_libs copy; the jniLibs
// copy hashes differently). Status: reversed, NOT verified
// on device. Claims are TERAMATI (DWARF/disassembly/
// relocations of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
//   FindSplinePathPositionVector 0x54DDFC, 596 B, decl :109
//   FindSplinePathPositionFloat  0x54E050, 316 B, decl :238
// Parameter names pResult/pPath/Timer/ArrayMarker are DWARF
// (TERAMATI); both return void (no DWARF return type, no
// result register set — Cam.cpp's local `bool` declarations
// of these are wrong and should dedupe to this header).
//
// Path data (TERAMATI, incl. LoadPathSplines 0x54DC14 and
// the Process_FlyBy caller): pPath[0] is the node count as
// float. Vector nodes are 10 floats: [time, P0 xyz, unused
// xyz, P1 xyz] starting at index 1; Float nodes are 4:
// [time, P0, unused, P1]. ArrayMarker indexes the *next*
// node's time (initial 11 / 5, last node count*10-9 /
// count*4-3); the segment is [marker-stride, marker] and
// the result is the cubic Bezier P0(prev), P1(prev),
// P2 = next node's unused slot (Vector +4..+6, Float +2),
// P3 = next node's P0 — or plain lerp P0(prev)->P0(next)
// when P1(prev) == P0(prev) (all 3 components / the single
// value). What the unused slot means in the source data is
// BELUM TERBUKTI; only its Bezier role is TERAMATI. Times
// are seconds in the data, Timer is milliseconds.
//
// Marker advance (TERAMATI, both): only when
// lastTime*1000 > Timer. If (marker-1)/stride > count the
// marker is reset to the last node; else if the segment
// duration in ms <= MAX_CUTJUMP_TIME the marker jumps one
// node forward (clamped to the last node when
// (marker+stride-1)/stride > count); a longer segment
// keeps the marker (the "cut jump" guard). The stored
// marker is written back only on those two paths.
//
// Quirks kept (TERAMATI):
// - t = (Timer - prevTime*1000) / segmentMs, clamped to
//   [0,1], then forced to 1 when lastTime*1000 < Timer
//   (strictly; at exact equality the clamped value stands).
// - Vector: when lastTime*1000 <= Timer the divisor is
//   never set from the segment and stays 1000.0f, so t is
//   (Timer/1000 - prevTime) before clamping. Float always
//   divides by the real segment duration.
// - NaN t: Vector clamps to 0 (ordered compares), Float
//   clamps to 1 (fminnm/fmaxnm). NaN lastTime*1000 makes
//   both skip the marker advance and the t=1 forcing.
// - The count is fcvtzu-converted (saturating, NaN -> 0);
//   indices are unchecked, marker < stride reads before
//   pPath exactly as shipped.
// - Vector adds TheCamera.m_vecCutSceneOffset (+0x860)
//   after interpolation; Float adds nothing.

// 0x88B7A8, .data initial value 32.0f (TERAMATI). Defined
// in CutsceneCameraFree2.cpp (rev storage, batch14 audit);
// declared extern here.
extern "C" float MAX_CUTJUMP_TIME;

// 0x54DDFC, cutscenecamera.cpp:109. See header notes.
void FindSplinePathPositionVector(CVector* pResult, float* pPath,
                                  float Timer, uint32& ArrayMarker);

// 0x54E050, cutscenecamera.cpp:238. See header notes.
void FindSplinePathPositionFloat(float* pResult, float* pPath,
                                 float Timer, uint32& ArrayMarker);
