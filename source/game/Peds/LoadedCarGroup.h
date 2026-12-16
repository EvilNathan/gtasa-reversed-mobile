#pragma once

#include "../Core/Streaming.h" // CLoadedCarGroup (canonical)

// CLoadedCarGroup -- original decl Peds/population.h:71,
// bodies in Peds/Population.cpp. All 8 ledger rows
// reimplemented in LoadedCarGroup.cpp from the arm64
// disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11): PickRandomCar 0x5D0F6C,
// GetMember 0x5D1344, Clear 0x5D1370, AddMember 0x5D1388,
// RemoveMember 0x5D14A4, CountMembers 0x5D16DC,
// SortBasedOnUsage 0x5D1850, PickLeastUsedModel 0x5D18F0.
// Status: reversed, NOT verified on device. Claims are
// TERAMATI (DWARF/disassembly of the locked build) unless
// marked INFERENSI / BELUM TERBUKTI.
//
// Layout (TERAMATI, DWARF): size 0x2E, no vtable, sole
// member int16 aMembers[23] at 0x00 (population.h:74).
// The class definition itself lives in Core/Streaming.h
// (canonical, reused here -- not redefined); its
// declaration order matches DWARF (Clear, AddMember,
// RemoveMember, GetMember, CountMembers, PickRandomCar,
// SortBasedOnUsage, PickLeastUsedModel). PickRandomCar's
// second parameter is `const bool` in DWARF; the mangled
// name is Ebb either way (bool, not uint8).
//
// Semantics (TERAMATI; detail + quirks in the .cpp):
// aMembers is a prefix list terminated by the first
// negative slot (Clear fills -1); CountMembers returns
// that prefix length. Model-info fields read through
// CModelInfo::ms_modelInfoPtrs with no null/bounds check:
// CVehicleModelInfo::m_inList +0x7D, m_NumTimesUsed +0x80,
// m_freq +0x82, CBaseModelInfo::m_numRefs +0x22.
//
// Integration conflicts (do not edit those files here):
// - tests/collision_stubs.cpp weak-stubs all 8 methods;
//   the strong definitions in LoadedCarGroup.cpp win.
// - tests/test_streaming.cpp, test_car_ctrl.cpp and
//   test_population.cpp likewise stub subsets weak.

VALIDATE_SIZE(CLoadedCarGroup, 0x2E);
VALIDATE_OFFSET(CLoadedCarGroup, aMembers, 0x0);
