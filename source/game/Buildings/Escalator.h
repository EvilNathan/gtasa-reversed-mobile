#pragma once

// CEscalator (Renderer/fluff.h:349, size 0x208) — the 3 ledger
// functions are defined in Escalator.cpp from the arm64
// disassembly of the locked target: SwitchOff 0x6CA8DC,
// Update 0x6CAAB4, AddThisOne 0x6CB2D0. Status: reversed, NOT
// yet verified on device. Claims are TERAMATI (DWARF/
// disassembly/relocations of the locked build) unless marked
// INFERENSI / BELUM TERBUKTI.
//
// The class layout is canonical in Renderer/MovingThings.h
// (CEscalator 0x208 with VALIDATE_SIZE/OFFSET for every member,
// CEscalators::aArray[32], deletingEscalator) and is reused
// here, not redeclared; the three member declarations there
// (AddThisOne/Update/SwitchOff) are the ones defined in
// Escalator.cpp. CEscalators::{Init,Shutdown,Update,AddOne}
// are already reversed in Escalators.cpp and call these.
//
// Quirks preserved (TERAMATI, details in Escalator.cpp):
// - AddThisOne does not touch bActive, FractionPoint2/3,
//   StepShift or pSteps, and writes only part of StepMatrix
//   (pads, m_pRwMat, m_owner stay stale); it dereferences the
//   owner for RegisterReference unchecked.
// - Update activation hysteresis: create steps when the
//   camera is < SpriteSize + 20 away and the object pool has
//   > totalSteps + 10 free slots; delete them when > SpriteSize
//   + 23 away (checked in the same call, after moving steps).
// - FractionPoint2/3 are never read or written by any of the
//   three bodies. StepShift wraps by truncating toward zero,
//   with a +1 pre-add on the going-down path only.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/MovingThings.h comments still say these three
//   bodies are "not defined here / not yet reversed" and
//   Escalators.h/.cpp say the same; update those comments.
// - tests/collision_stubs.cpp weak-stubs all three symbols;
//   the strong definitions here win. tests/test_escalators.cpp
//   and tests/test_moving_things.cpp weak-stub
//   CEscalator::{Update,SwitchOff,AddThisOne} likewise.
// - Escalator.cpp reaches CWorld::{Add,Remove},
//   CPhysical::RemoveAndAdd, CTimer::ms_fTimeStep,
//   CPools::ms_pObjectPool, CModelInfo::ms_modelInfoPtrs and
//   MI_ESCALATORSTEP{,8} through asm-label externals because
//   Objects/Object.h (needed for CObject) cannot be included
//   with Core/World.h, Core/Pools.h, Core/Camera.h or
//   ModelInfo/ModelInfo.h (redefinitions, TERAMATI by
//   compiling). TheCamera comes from the partial CCamera in
//   ModelInfo/BaseModelInfo.h and is read by raw offset
//   (CPlaceable base: m_transform +0x08, m_pMat +0x18).

#include "../Renderer/MovingThings.h" // CEscalator (canonical)
