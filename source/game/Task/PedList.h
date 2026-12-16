#pragma once

// CPedList method bodies — originals in
// Task/TaskAllocator/formation.cpp, 0x6672DC..0x66790C
// (9 ledger symbols). Status: reversed, NOT verified.
//
// The class layout is NOT redefined here: Task/Formation.h
// already defines CPedList (formation.h:23, DWARF byte_size
// 0xF8, m_nMembers +0x00, m_aMembers[30] +0x08) with
// VALIDATE_SIZE/OFFSET pins, and declares all 9 methods.
// This header only reuses/pins that definition so
// PedList.cpp and tests include one canonical layout.
// Dedupe note for integration: Formation.h's comment says
// the CPedList bodies are "separate ledger class (still
// unmapped)"; they are implemented in PedList.cpp now —
// update that comment when integrating (not edited here,
// Formation.h belongs to another worker). Likewise
// Peds/PedGroup.cpp reaches Empty/BuildListFromGroup_
// NotInCar_NoLeader via asm labels and tests/
// collision_stubs.cpp carries weak stubs for those two;
// the strong definitions in PedList.cpp win over the weak
// stubs, and the asm-label declarations can be replaced by
// including this header at integration time.

#include "Formation.h"

VALIDATE_SIZE(CPedList, 0xF8);
VALIDATE_OFFSET(CPedList, m_nMembers, 0x0);
VALIDATE_OFFSET(CPedList, m_aMembers, 0x8);
