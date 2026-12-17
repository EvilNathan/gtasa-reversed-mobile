#pragma once

#include "Camera.h" // CCamera, CCam, TheCamera, CPed (fwd), CVector
#include "Pad.h"    // CPad

// CameraFree — the 11 free functions of the original
// Core/Camera.cpp not yet reversed (ledger
// source_file_dwarf='Core/Camera.cpp', status != reversed),
// reimplemented in CameraFree.cpp from the arm64 disassembly of
// the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims
// are TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. DWARF has no
// formal-parameter DIEs for these (optimised out), so parameter
// names are INFERENSI from use; types are from the mangled
// names + DWARF return types where present.
//
// Shared globals are NOT redefined here: TheCamera is defined
// in Camera.cpp, currentPad in Cam.cpp; CameraFree.cpp only
// externs them.

// 0x2348D0, size 4. Compiler-generated array destructor for a
// file-scope array in Camera.cpp; the body is a bare `ret`
// (TERAMATI), so the array's elements are trivially
// destructible. Which array it belongs to is BELUM TERBUKTI.
// Declared under an invented C++ name bound to the original
// symbol so the empty body exists with the exact name.
extern "C" void CameraFreeGlobalArrayDtor24()
    asm("__cxx_global_array_dtor.24.CameraFree");

// 0x49EEA0, size 24, decl Camera.cpp:286, return CPad*
// (DWARF). currentPad (0xBBA8C8) if set, else CPad::GetPad(0)
// — the tail call reuses the null x0 as the pad index
// (TERAMATI).
CPad* GetCurrentCameraPad();

// 0x49EEB8, size 4, decl Camera.cpp:477, return void (DWARF:
// no type). Bare `ret` in this build (TERAMATI): the debug
// validation is compiled out, callers still call it.
void CheckValidCam();

// 0x4B035C, size 388, decl Camera.cpp:1040, return bool
// (DWARF). True iff model equals one of 14 MI_* model-index
// globals (uint16, compared against the full int32 argument,
// so negative / >0xFFFF models never match). Order TERAMATI:
// SINGLESTREETLIGHTS1/2/3, BOLLARDLIGHT, MLAMPPOST,
// STREETLAMP1/2, TELPOLE02, TRAFFICLIGHTS_MIAMI,
// TRAFFICLIGHTS_TWOVERTICAL, TRAFFICLIGHTS_3/4/GAY/5.
bool bIsLampPost(int32 model);

// 0x4B04E0, size 208, decl Camera.cpp:1143, return void.
// Buffered approach of *value towards target: diff =
// target - *value (wrapped to [-pi, pi] when wrapAngle),
// diff *= diffScale; *speed moves towards diff by
// CTimer::ms_fTimeStep * |diff - *speed| * accelScale in the
// direction of (diff - *speed), is clamped so it does not
// overshoot diff, then *value += *speed * min(ms_fTimeStep,
// 10). All TERAMATI, including the store-then-clamp order.
void WellBufferMe(float target, float* value, float* speed,
                  float diffScale, float accelScale,
                  bool wrapAngle);

// 0x4B05B0, size 88, decl Camera.cpp:1185, return void.
// Wraps angle into [-pi, pi] by repeated +-2pi (TERAMATI
// constants are the float pi / 2pi bit patterns). Exactly pi
// becomes -pi; NaN is left untouched (no store); an infinite
// angle loops forever, as in the original.
void MakeAngleLessThan180(float& angle);

// 0x4B13C8, size 112, decl Camera.cpp:1749, return float
// (DWARF). Rounds value to `digits` decimal places via
// modff((powf(10, digits+1) * value +- 5) / 10) / powf(10,
// digits), sign of the 5 following value (TERAMATI). It is
// rounding, not truncation, despite the name.
float FTrunc(float value, int32 digits);

// 0x4B1438, size 232, decl Camera.cpp:1779, return void.
// FTrunc per component, with the two powf results computed
// once and shared (TERAMATI).
void VecTrunc(CVector* vec, int32 digits);

// 0x4BF020, size 104, decl Camera.cpp:13736, return bool
// (DWARF). True iff CWaterLevel::GetWaterLevel at the active
// cam's Source (touchingWater=true, no normal) succeeds and
// the level is >= Source.z (re-read after the call, TERAMATI).
bool CameraObscuredByWaterLevel();

// 0x4C0218, size 204, decl Camera.cpp:17137, return float
// (DWARF). Animates the ped model's hit col model in world
// space (return value discarded, TERAMATI), then returns the
// minimum over its 12 hit spheres (fixed count, TERAMATI) of
// dot(Front, centre) - dot(Front, Source) - radius -
// Scene.camera nearPlane, starting from 999999.0f and using
// fmin, so NaN candidates are ignored.
float GetNearestDistanceOfPedSphereToCameraNearClip(CPed* ped);

// 0x4C0CB4, size 56, decl Camera.cpp:18447, return float
// (DWARF). sinf(((value - start) / (end - start) * cycles *
// 360 * pi) / 180), operations in exactly that order
// (TERAMATI constants 360.0f / pi / 180.0f).
float WaveFunc(float value, float start, float end,
               float cycles);
