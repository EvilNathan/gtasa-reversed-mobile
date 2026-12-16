#pragma once

// CPointList method bodies — originals in
// Task/TaskAllocator/formation.cpp, 0x667910..0x667A00
// (3 ledger symbols). Status: reversed, NOT verified.
//
// The class layout is NOT redefined here: Task/Formation.h
// already defines CPointList (formation.h:49, DWARF
// byte_size 0x13C, m_nPoints +0x000, m_aPoints[24] +0x004,
// m_aPointHasBeenClaimed[24] +0x124) with
// VALIDATE_SIZE/OFFSET pins, and declares all 3 methods.
// This header only reuses/pins that definition so
// PointList.cpp and tests include one canonical layout.
// DWARF also shows an inlined ctor (formation.h:58) with no
// out-of-line symbol (TERAMATI, nm); the implicit one in
// Formation.h stands.
//
// Dedupe note for integration (not edited here, those files
// belong to other workers): Formation.h's comment says the
// CPointList bodies are a "separate ledger class (still
// unmapped)"; they are implemented in PointList.cpp now.
// Formation.cpp keeps local inlined copies of Empty/
// AddPoint, Task/Cover.cpp carries a local PointListLayout
// copy plus an asm-label declaration of Empty, and
// tests/collision_stubs.cpp carries a weak stub for Empty;
// the strong definitions in PointList.cpp win over the weak
// stub, and the copies/asm labels can be replaced by
// including this header at integration time.

#include "Formation.h"

VALIDATE_SIZE(CPointList, 0x13C);
VALIDATE_OFFSET(CPointList, m_nPoints, 0x0);
VALIDATE_OFFSET(CPointList, m_aPoints, 0x4);
VALIDATE_OFFSET(CPointList, m_aPointHasBeenClaimed, 0x124);
