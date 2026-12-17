#pragma once

#include "../../core/Types.h"
#include "../Maths/Quaternion.h" // RwV3d (canonical, 0x0C)
#include "Vector.h"             // CVector (canonical, 0x0C)

class CCamera;   // Core/Camera.h (canonical layout, 0xDB0)
struct RpAtomic; // Renderer/CarFXRenderer.h (canonical, 0xA8)

// MiscFree3 — the last 6 unmapped ledger rows, one free
// function each from Pipes/CarFXRenderer.cpp,
// Control/entryexits.cpp, Control/pickups.cpp,
// Control/trafficlights.cpp, Effects/fxInfo.cpp and
// Core/Timer.h (ledger source_file_dwarf; DWARF decl for
// CamShakeNoPos is Core/Camera.cpp:10903, inlined copy),
// reimplemented in MiscFree3.cpp from the arm64 disassembly
// of the locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy in samptest).
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (DWARF/disassembly/relocations of the locked
// build) unless marked INFERENSI / BELUM TERBUKTI. DWARF
// carries no parameter names for these six, so every
// parameter name below is INFERENSI from use; return types
// are DWARF (no DW_AT_type = void).
//
// Integration note (do not edit that file from here):
// Renderer/CarFXRenderer.cpp already carries an
// anonymous-namespace copy of customCarPipelineSetupAtomicCB
// with identical behaviour; the coordinator drops that copy
// and uses the definition here (the ledger row was still
// unmapped, so the standalone body closes it).

// 0x38B210, size 12, decl CarFXRenderer.cpp:111, return
// RpAtomic* (DWARF). File-static in the original (local
// symbol _ZL30...); the asm label keeps that exact mangling
// with global binding so the host test can link it (repo
// convention). Bare tail-call (TERAMATI, PLT 0x22A080 / GOT
// 0x8460F0): returns
// CCustomCarEnvMapPipeline::CustomPipeAtomicSetup(atomic),
// data ignored.
RpAtomic* customCarPipelineSetupAtomicCB(RpAtomic* atomic,
                                         void* data)
    asm("_ZL30customCarPipelineSetupAtomicCBP8RpAtomicPv");

// 0x3CCD20, size 144, decl entryexits.cpp:1598, return bool
// (DWARF). TERAMATI: if CWorld::TestSphereAgainstWorld(end,
// 0.35f, nullptr, buildings/vehicles/peds/objects/dummies
// all true, checkCamera false) hits anything, return false
// without a line-of-sight test; otherwise return
// CWorld::GetIsLineOfSightClear(start, end, buildings,
// vehicles, objects, dummies true; peds, seeThrough,
// shootThrough false). The 0.35f radius is the .rodata
// constant at 0x73ABA4 (bits 0x3EB33333). Bool meanings are
// the canonical Core/World.h parameter order; which end is
// "start" is INFERENSI from the LOS argument order.
bool IsTeleportPointValid(const CVector& start,
                          const CVector& end);

// 0x3E6E94, size 88, decl pickups.cpp:1011, return void.
// TERAMATI: len = (int32)strlen(label) (PLT 0x222D40 / GOT
// 0x842750, strlen@LIBC; the 64-bit length is truncated to
// int32 and compared signed); if len < 3, return; if
// label[len-2] == '_', label[len-1] = 'L'. Nothing else is
// touched, so a trailing "_x" suffix becomes "_L" and any
// other ending is left alone.
void ModifyStringLabelForControlSetting(char* label);

// 0x432370, size 116, decl trafficlights.cpp:107, return
// bool (DWARF). 2D segment/segment intersection of
// (x1,y1)-(x2,y2) with (x3,y3)-(x4,y4) (pairing INFERENSI
// from the register use) via the two cross-product sign
// tests, each product compared <= 0 (TERAMATI, fnmsub
// form). Quirks kept: touching/collinear counts as
// intersecting, collinear-but-disjoint segments also return
// true (both products are 0), and any NaN coordinate
// returns false (the unordered fcmp falls through to the
// false path).
bool DoesLineSegmentIntersect(float x1, float y1, float x2,
                              float y2, float x3, float y3,
                              float x4, float y4);

// 0x439B10, size 144, decl fxInfo.cpp:41, return void.
// TERAMATI: t = clamp(dot(end-start, point-start) /
// dot(end-start, end-start), 0, 1) with fmaxnm/fminnm, so a
// zero-length segment (0/0 = NaN) yields t = 0 and
// out = start; then out[i] = start[i] + (end[i]-start[i])*t
// per component, re-reading start/end after each store, so
// aliasing out with start or end behaves as in the
// original. Argument roles are INFERENSI from the math.
void FindClosestPtOnLine(RwV3d* out, RwV3d* start,
                         RwV3d* end, RwV3d* point);

// 0x4B4818, size 76, decl Camera.cpp:10903 (ledger
// Timer.h), return void. TERAMATI: decayed =
// clamp(camera->m_fCamShakeForce (+0x130) +
// (float)(CTimer::m_snTimeInMilliseconds -
// camera->m_uiCamShakeStart (+0x60)) * -0.001f, 0, 2)
// (.rodata 0x74B3A8, bits 0xBA83126F; unsigned subtraction,
// ucvtf; fminnm 2 then fmaxnm 0, so a NaN stored force
// decays to 2). Only if decayed < force (the original
// skips on decayed >= force, so a NaN force is stored)
// does it store force into m_fCamShakeForce and the
// current time into m_uiCamShakeStart; on a weaker/equal
// shake neither field is refreshed (quirk).
void CamShakeNoPos(CCamera* camera, float force);
