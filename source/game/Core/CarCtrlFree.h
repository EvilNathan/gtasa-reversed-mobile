#pragma once

#include "../Vehicles/CarCtrl.h" // CVector, CPlane (fwd), CCarCtrl

// CarCtrlFree — the 3 free functions of the original
// Control/carctrl.cpp not yet reversed (ledger
// source_file_dwarf='Control/carctrl.cpp', status != reversed,
// excluding the CRT _GLOBAL__sub_I_carctrl.cpp), reimplemented
// in CarCtrlFree.cpp from the arm64 disassembly of the locked
// target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified). Status: reversed, NOT verified on device. Claims
// are TERAMATI (ledger/DWARF/disassembly/relocations of the
// locked build) unless marked INFERENSI / BELUM TERBUKTI. DWARF
// has no formal-parameter DIEs for these, so parameter names
// are INFERENSI from use; types/return types are from the
// mangled names + DWARF.
//
// Mangling note: these are the exact original symbols, so they
// dedupe against the asm-labelled FindFlightHeight alias in
// Vehicles/CarCtrl.cpp at link time; that alias declaration
// can later be replaced by including this header
// (coordinator's call, not done here).

// 0x3B36D4, size 904, decl carctrl.cpp:4223, return bool
// (DWARF). 2D swept-quad test (TERAMATI): with
// d = ((f1 - cos(angle)*f3) * 100, (f2 - sin(angle)*f3) * 100),
// negated when `swap` is true, the two quads
//   A=p4, B=p4+p5, C=A+d, D=B+d   and   A=p6, B=p6+p7, ...
// (p0..p3 instead of p4..p7 when `swap`) have their four edges
// A->B, B->C, C->D, D->A tested against the two segments
// p0->p0+p1 and p2->p2+p3 (p4..p7 when `swap`) via
// CCollision::Test2DLineAgainst2DLine, whose 2nd/4th point
// arguments are deltas, not absolute points (TERAMATI from
// its disassembly at 0x39E2BC). Only x/y of the vectors are
// read. True on the first intersecting pair (short-circuit,
// at most 16 tests); the last test's result is tail-returned.
bool TestForThisAngle(float angle, CVector* p0, CVector* p1,
                      CVector* p2, CVector* p3, CVector* p4,
                      CVector* p5, CVector* p6, CVector* p7,
                      float f1, float f2, float f3, bool swap);

// 0x3BD1A4, size 332, decl carctrl.cpp:10388, return bool
// (DWARF). Casts a 200-unit line from
// pos + m_vecMoveSpeed*50 (pos = m_pMat->t, else the simple
// transform at +0x08) in direction
// (cos(vertical)*cos(dir), cos(vertical)*sin(dir),
//  sin(vertical)) — built via a normalised (cos(dir),
// sin(dir), 0) vector, TERAMATI — through
// CWorld::ProcessLineOfSight with bools
// (buildings=1, vehicles=0, peds=0, objects=0, dummies=0,
// seeThrough=0, shootThrough=0, extra=1). On a hit stores
// the col point's z into *pHeight and returns true; on a
// miss returns false and leaves *pHeight untouched.
bool FindHeightForVerticalAngle(CPlane* pPlane, float vertical,
                                float dir, float* pHeight);

// 0x3BD2F0, size 264, decl carctrl.cpp:10416, return float
// (DWARF). Probes FindHeightForVerticalAngle at vertical
// angles +0x1.aceeap-4f (~6 deg), +0x1.aceeap-5f (~3 deg),
// 0, -0x1.657186p-2f (~-20 deg), -0x1.657186p-1f (~-40 deg),
// -0x1.0c1524p+0f (~-60 deg), all at direction `dir`
// (TERAMATI constants). Quirk kept: a hit on the first probe
// returns 100000.0f immediately; otherwise returns the
// maximum hit height clamped below by 0 (fmaxnm order
// TERAMATI), or 0 when every probe misses.
float FindFlightHeight(CPlane* pPlane, float dir);
