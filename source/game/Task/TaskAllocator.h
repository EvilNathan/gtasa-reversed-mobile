#pragma once

#include "TaskAllocatorAttack.h" // CTaskAllocator base definition

// CTaskAllocator — original in
// Task/TaskAllocator/taskallocator.cpp, decl
// Task/TaskAllocator/taskallocator.h:39 (DWARF, byte_size
// 0x08). All 7 ledger CTaskAllocator symbols are
// reimplemented in TaskAllocator.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfdb63889c02d24366629e808cb446d354a2b38034
// 8bd661da4edc6af11). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// The class definition itself is NOT repeated here: it
// already exists in TaskAllocatorAttack.h (size 0x08, vptr
// only, no data members, so there are no member offsets to
// validate) and is reused as-is. A second, non-pure-dtor
// copy lives in TaskAllocatorKillThreatsBasic.h and a
// forward declaration in Core/Pools.h,
// Peds/PedGroupIntelligence.h and Peds/GroupEventHandler.h;
// dedupe those into this header at integration (do not edit
// those files from here).
//
// Vtable _ZTV14CTaskAllocator @ 0x83BA20 (address point
// +0x10), 7 slots TERAMATI from relocations: 0 ~D2
// (0x66AE14, empty; no D1 symbol exists in the locked
// build), 1 ~D0 (0x66AD1C, a bare `brk #1` trap), 2
// AllocateTasks (__cxa_pure_virtual), 3 ProcessGroup
// (0x66AD20, returns nullptr), 4 IsFinished (0x6696F0), 5
// Abort (0x66AD28, empty), 6 GetType
// (__cxa_pure_virtual). The pure slots plus the deleting-
// destructor trap are what clang emits for pure virtuals,
// matching the reused definition (pure ~dtor/AllocateTasks/
// GetType; pure-ness INFERENSI from the trap/pure slots).
// ProcessGroup/Abort/D0/D2 are weak (W) symbols in the
// locked build, IsFinished/operator new/operator delete
// strong (T), and the vtable is strong (D) — all TERAMATI
// via nm. The ctor has no out-of-line symbol (inlined
// everywhere, TERAMATI via nm).
//
// Behaviour summary (details in the .cpp): operator
// new/delete are the inlined CPool New/Delete on
// CPools::ms_pTaskAllocatorPool with slot stride 0x30
// (sizeof the pool's storage type
// CTaskAllocatorPlayerCommandAttack, INFERENSI from
// Pools.h's typedef; the 0x30 stride itself is TERAMATI).
// IsFinished is true exactly when all 8 primary
// CPedTaskPair task pointers of the group intelligence are
// null; `this` is unused and intel is not null-checked
// (quirks TERAMATI). The base ProcessGroup always returns
// nullptr (not `this`) and Abort does nothing.

VALIDATE_SIZE(CTaskAllocator, 0x8);
