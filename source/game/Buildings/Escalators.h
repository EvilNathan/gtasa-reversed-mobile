#pragma once

// CEscalators (Renderer/fluff.h:387, size 0x01, all-static) —
// the 4 ledger functions are defined in Escalators.cpp from
// the arm64 disassembly of the locked target:
// Init 0x6C9D6C, Shutdown 0x6CA028, Update 0x6CA494,
// AddOne 0x6CB278. Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (DWARF/disassembly/relocations
// of the locked build) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// The class layout is canonical in Renderer/MovingThings.h
// (CEscalator 0x208 with VALIDATE_SIZE/OFFSET, CEscalators
// aArray[32] @0xCC7F18, deletingEscalator @0xCCC31C) and is
// reused here, not redeclared. CEscalator::{Update,
// SwitchOff,AddThisOne} are declared there but not yet
// reversed (their own batch); this TU calls them as
// externals, exactly as the original does (Update/AddOne
// tail/branch to them, TERAMATI).
//
// Quirks preserved (TERAMATI):
// - Init is TWO passes: a Shutdown pass (active entries
//   delete their steps, bActive cleared where set, bUsed
//   cleared on every entry), then a second pass that again
//   deletes steps of active entries and clears bActive but
//   does NOT clear bUsed. Source form Shutdown() + loop of
//   CEscalator::SwitchOff() is INFERENSI (SwitchOff's
//   standalone body at 0x6CA8DC matches the second pass in
//   effect; the first pass matches Shutdown at 0x6CA028
//   instruction for instruction in effect). Why the
//   original does both is BELUM TERBUKTI.
// - Shutdown/Init step loop bound is NumNormalStepsNeeded +
//   NumBiggerStepsNeeded1 + NumBiggerStepsNeeded2, re-read
//   only after a step is actually removed/deleted (a null
//   slot keeps the stale bound); pSteps[j] is reloaded
//   after CWorld::Remove, and deletingEscalator is set
//   true around the deleting-destructor call even if
//   Remove nulled the slot (dtor then suppressed).
// - Update gates on bUsed (0x80), not bActive (0x81).
// - AddOne scans for the first entry with bUsed == false
//   (all 32 checked, TERAMATI) and tail-calls its
//   AddThisOne; if every entry is used it silently does
//   nothing. The bool argument's polarity (goingDown) is
//   INFERENSI from CEscalator::bGoingDown; Core/Entity.cpp
//   passes the inverse of its bGoingUp flag (TERAMATI
//   there).
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Renderer/MovingThings.cpp also defines CEscalators::
//   aArray and deletingEscalator (strong) so that TU was
//   self-contained; Escalators.cpp now defines both —
//   remove the MovingThings.cpp definitions, and update
//   MovingThings.h comments that say the CEscalators
//   bodies are not defined yet. Its CMovingThings::Shutdown
//   duplicates the Shutdown logic inline (as the original
//   inlines it); that duplication is faithful, keep or
//   dedupe deliberately.
// - Core/Entity.cpp carries a minimal local CEscalators
//   declaration (AddOne + char aArray[]) and its own
//   deletingEscalator declaration; mangling matches, so it
//   links against the definitions here.
// - tests/collision_stubs.cpp weak-stubs CEscalators::
//   {AddOne,aArray} and deletingEscalator; the strong
//   definitions here win. tests/test_moving_things.cpp
//   weak-stubs CEscalators::Init likewise.

#include "../Renderer/MovingThings.h" // CEscalator/CEscalators (canonical)
