#pragma once

// CCam — the per-mode camera worker inside CCamera (layout and
// method declarations live in Camera.h, DWARF Camera.h:96,
// size 0x228; bodies in Cam.cpp). All 56 ledger CCam symbols
// (0x49EEBC..0x4C0D10 plus Process_FlyBy 0x54E18C in
// cutscenecamera.cpp) are reimplemented in Cam.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI.
//
// Integration notes:
// - Camera.h was edited minimally by this batch (forced: C++
//   member declarations must live in the class definition):
//   the 56 method declarations were added, placeholder
//   LookRight() gained its bool parameter, and placeholder
//   RemoveEntRefs() was dropped (no such symbol in the binary).
// - File-local statics of the original Camera.cpp that CCam
//   uses (gIdleCam, DirectionIsLooking, gLastCamMode, ...) are
//   defined in Cam.cpp with their original mangled names;
//   Camera.cpp must not define them again.
// - CCam::CAM_BUMPED_* statics are defined in Cam.cpp.
#include "Camera.h"
