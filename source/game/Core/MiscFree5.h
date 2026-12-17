#pragma once

#include "GenericGameStorage.h" // CGenericGameStorage, GxtChar
#include "../Peds/PedAttractorManager.h" // CPedAttractorManager
#include "../Peds/PlayerPed.h"           // CPlayerPed, CPed

// MiscFree5 — 6 sisa ledger (scope=game, status != reversed)
// dari TU asli yang berbeda-beda, reimplemented in
// MiscFree5.cpp from the arm64 disassembly/DWARF of the
// locked target (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// verified on the merged_jni_libs copy read). Status:
// reversed, NOT verified on device. Claims are TERAMATI
// (DWARF/disassembly/relocations) unless marked INFERENSI /
// BELUM TERBUKTI. Parameter names are INFERENSI (no
// formal-parameter DIEs survive).
//
// Integration conflicts (coordinator's call, not done here):
// - FileLoaderOverlay.h/.cpp declare/define
//   MatchModelStringUint16(char*, uint16*) — that mangles to
//   ...PcPt, NOT the ledger symbol ...Pct; the DWARF/mangled
//   signature is (char*, uint16) by value (TERAMATI). Drop
//   that declaration/definition and its test call.
// - Weapons/WeaponInfo.h and Peds/PedIntelligence.h cannot
//   be included with Peds/Ped.h (duplicate eWeaponType/CWeapon
//   and CPedIntelligence stand-in), and Peds/PedGroups.h
//   cannot be included with PedAttractorManager.h (duplicate
//   CPedTaskPair); MiscFree5.cpp reaches
//   CWeaponInfo::GetWeaponInfo, CPedIntelligence::
//   IsInSeeingRange, CPedGroups::{GetPedsGroup,
//   AreInSameGroup} and CPedGroupIntelligence::AddEvent via
//   asm labels with the original mangled names instead.
// - DoingCheckpointLoad (0xC885D8, byte) is declared extern
//   in the .cpp, as in Scripts/TheScripts.cpp; no canonical
//   header owns it yet.

// 0x5572F4, size 4, decl Core/FileLoader_overlay.cpp:3860:
// bare ret. Both arguments ignored, nothing written
// (TERAMATI). Note the second argument is uint16 BY VALUE.
void MatchModelStringUint16(char* name, uint16 id);

// 0x574A20, size 32, decl
// SaveLoad/GenericGameStorage_overlap.cpp:401, DWARF return
// bool. Returns the previous DoingCheckpointLoad byte != 0;
// if `clear` is true the byte is zeroed first (after the old
// value is read), so the return still reports the old state
// (TERAMATI). Any nonzero old byte (not just 1) is true.
bool IsGameResuming(bool clear);

// 0x5A0D64, size 68, decl Peds/PedAttractor.cpp:647, DWARF
// return CPedAttractorManager*. Lazy singleton in a
// function-static pointer `p` (0xC89BF0): first call does
// ::operator new(0xA0) + memset(0) and stores it; later
// calls return the same pointer. Quirks (TERAMATI): NO
// constructor is ever called (the ten SArrays are merely
// zeroed), no guard variable / thread safety, no atexit
// destructor, and the pointer is stored only after memset.
CPedAttractorManager* GetPedAttractorManager();

// 0x5A6F18, size 4, decl Peds/PedGeometryAnalyser.cpp:133:
// bare ret, resets nothing (TERAMATI).
void ResetDebugPedAICounters();

// 0x5D3EA8, size 20, decl SaveLoad/GenericGameStorage.cpp:105
// (DWARF return GxtChar*; inlined
// CGenericGameStorage::GetSlotSaveDatePC,
// GenericGameStorage.h:204). Returns
// ms_SlotSaveDate[slot] (0xC9A900, stride 0x8C = 70
// GxtChars). Quirk: slot is never bounds-checked; negative
// or >= 9 slots return pointers outside the array
// (TERAMATI smaddl, no cmp).
GxtChar* GetSavedGameDateAndTime(int32 slot);

// 0x653140, size 348, decl Task/TaskPlayer.cpp:149. If the
// player is aiming an instant-hit weapon at a target ped
// who can see the player, makes the target put its hands
// up via a CEventGunAimedAt (group event when the target
// has a ped group, plain event-group add otherwise).
// Order/quirks (TERAMATI, see .cpp): GetWeaponInfo is
// called before the null-target check; the current weapon
// type is re-read for the silenced-pistol (23) Say gate,
// so mutations by the callees in between are observed;
// only the first non-null task in m_tasks[0..2] is asked
// its type (601 aborts); Say(176, ...) happens before the
// same-group abort. Player/target intelligence pointers
// are dereferenced unchecked (only target itself may be
// null, and only after GetWeaponInfo).
void CheckForTargetToPutHandsUp(CPlayerPed* player, CPed* target);
