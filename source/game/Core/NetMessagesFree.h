#pragma once

#include "../Animation/AnimBlendAssociation.h" // canonical
// CAnimBlendAssocationCallback (DWARF spelling) + association
#include "../Vehicles/Automobile.h" // canonical CAutomobile,
// CDamageManager layout, ePanels, SetPanel/BumperDamage

// NetMessagesFree — the 3 free functions of the original
// Network/NetMessages.cpp (ledger source_file_dwarf=
// 'Network/NetMessages.cpp', scope=game, status != reversed),
// reimplemented in NetMessagesFree.cpp from the arm64
// disassembly + DWARF of the locked target (libGTASA.so
// SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified by hashing the copy read). Status: reversed, NOT
// verified on device. Claims are TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Parameter names are INFERENSI
// (DWARF carries no formal parameters for these); signatures,
// return types and decl lines are TERAMATI (DWARF).
//
// Integration notes (coordinator's call, not done here):
// - CBArray is only declared here; its 45-entry definition
//   (contents) is not part of these 3 functions and is not
//   reversed here (BELUM TERBUKTI contents). Whoever defines
//   it must use the plain symbol name below.
// - Automobile.h carries its own CDamageManager/ePanels
//   definitions (see its header note vs Vehicles/DamageMgr.h);
//   this header does not include DamageMgr.h, so no clash in
//   this TU, but the dedupe is still the coordinator's.

// 0x889CD8, size 0x168 = 45 pointers, decl NetMessages.cpp:2460
// (DWARF type CAnimBlendAssocationCallback[45], TERAMATI).
// Plain unmangled symbol `CBArray` in the binary (TERAMATI
// symtab/relocation), hence the asm label.
extern CAnimBlendAssocationCallback CBArray[45] asm("CBArray");

// 0x539168, size 48, decl NetMessages.cpp:2563, return UInt8
// (DWARF, TERAMATI). Linear scan of CBArray[0..44] for an
// exact pointer match, returns the index. Quirk kept: index 0
// and "not found" both return 0, so a match at CBArray[0] is
// indistinguishable from a miss (TERAMATI).
uint8 FindCBFunctionID(CAnimBlendAssocationCallback callback);

// 0x539198, size 20, decl NetMessages.cpp:2580, return
// CAnimBlendAssocationCallback (DWARF, TERAMATI). Returns
// CBArray[id] with NO bounds check (TERAMATI: id is only
// masked to 8 bits, the table has 45 entries) — ids >= 45
// read out of bounds in the original, quirk kept.
CAnimBlendAssocationCallback FindCBFunction(uint8 id);

// 0x5391AC, size 328, decl NetMessages.cpp:2588, return void
// (DWARF, TERAMATI). `panels` is a packed panel-status word
// (4 bits per ePanels entry, same layout as
// CDamageManager::m_Panels; INFERENSI name, layout TERAMATI):
// for each panel 0..6 whose nibble differs from the car's
// current m_Panels, the nibble is written first and then the
// car is notified — SetPanelDamage for panels 0, 1 and 4
// (FRONT_LEFT_PANEL, FRONT_RIGHT_PANEL, WINDSCREEN_PANEL),
// SetBumperDamage for 5 and 6 (FRONT_BUMPER, REAR_BUMPER),
// and no notification at all for the rear panels 2 and 3
// (TERAMATI call sites; quirk kept). Bits above panel 6 in
// `panels` are ignored and the car's high nibble is preserved
// (TERAMATI). No null check on `car` (TERAMATI).
void ApplyPanelDamageToCar(uint32 panels, CAutomobile* car,
                           bool flag);
