#pragma once

#include "../../core/Types.h"
#include "Task.h" // CTask (canonical)

// CTaskCategories — original in Task/TaskTypes.cpp (DWARF decl
// Task/TaskTypes.h:476, size 0x01, empty class). All 4 ledger
// symbols reimplemented in TaskCategories.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11,
// 0x667194..0x6672DC). Status: reversed, NOT yet verified on
// device. Claims are TERAMATI (read from the binary/DWARF)
// unless marked INFERENSI / BELUM TERBUKTI.
//
// All four methods are static (no this parameter in DWARF or
// disassembly, TERAMATI). Ctor/dtor are declared in DWARF
// (TaskTypes.h:495/496) but have no symbol in the locked
// build, so they are declared only, never defined here.
//
// Quirks TERAMATI, preserved as-is:
// - ComputeTaskCategory calls IsKillPedTask three times
//   (DWARF inline origins at TaskTypes.cpp:20/33/45, all
//   IsKillPedTask); IsFollowPedTask/IsFleePedTask are never
//   called from it, so GetTaskType is asked three times and
//   categories 0/3/6/7 are unreachable. With a stable task
//   type the result is only AMBIENT (1) or PED_KILLER (4);
//   PLAYER_KILLER (5) / PED_FOLLOWER (2) surface only if
//   GetTaskType changes its answer between the calls.
// - IsKillPedTask only ever sets the first bool (task types
//   1019..1021); the player bool is always cleared, never
//   set. What 1019..1021 are named is BELUM TERBUKTI here
//   (1019 fighting control / 1020 gun control per sibling
//   task headers, INFERENSI).
// - IsFollowPedTask is a stub: it clears both bools and
//   never touches the task (nullptr-safe).
// - IsFleePedTask handles task types 909 (FleeEntity) and
//   911 (SmartFleeEntity), reading the flee entity pointer
//   at task+0x18 (m_pFleeEntity in both sibling headers);
//   a null flee entity, or an entity whose CEntity type
//   (byte +0x5A & 7) is not 3, leaves both bools cleared.
//   Type 3 = ped is INFERENSI (Core/Entity.h).
// - ComputeTaskCategory/IsKillPedTask/IsFleePedTask
//   dereference the task (vptr slot 5, GetTaskType) with no
//   null check.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Events/EventHandler.cpp reaches ComputeTaskCategory via
//   an asm label; Task/PlayerRelationshipRecorder.cpp does
//   the same for IsKillPedTask/IsFollowPedTask. The mangled
//   names match the definitions here; replace the labels
//   with this header at dedupe.
// - tests/test_player_relationship_recorder.cpp carries
//   strong stubs for IsKillPedTask/IsFollowPedTask and
//   tests/collision_stubs.cpp weak-inert ones; the strong
//   definitions here win over the weak ones, and the test
//   file's strong stubs must go when this .cpp joins that
//   link.

class CTaskCategories {
public:
    // Anonymous enum, TaskTypes.h:482 (DWARF, byte size 4).
    enum {
        TASK_CATEGORY_NONE = 0,
        TASK_CATEGORY_AMBIENT = 1,
        TASK_CATEGORY_PED_FOLLOWER = 2,
        TASK_CATEGORY_PLAYER_FOLLOWER = 3,
        TASK_CATEGORY_PED_KILLER = 4,
        TASK_CATEGORY_PLAYER_KILLER = 5,
        TASK_CATEGORY_PED_FLEEER = 6,
        TASK_CATEGORY_PLAYER_FLEEER = 7,
    };

    CTaskCategories();  // TaskTypes.h:495, no symbol
    ~CTaskCategories(); // TaskTypes.h:496, no symbol

    // See quirks above: three IsKillPedTask calls, category
    // transitions 1 -> 5 -> 2 -> 4 on successive hits.
    static uint8 ComputeTaskCategory(const CTask* pTask); // 0x667194
    // Clears both bools first; sets bIsKillPedTask when the
    // task type is 1019..1021. bIsKillPlayerTask never set.
    static void IsKillPedTask(const CTask* pTask,
                              bool& bIsKillPedTask,
                              bool& bIsKillPlayerTask); // 0x667210
    // Clears both bools; task untouched.
    static void IsFollowPedTask(const CTask* pTask,
                                bool& bIsFollowPedTask,
                                bool& bIsFollowPlayerTask); // 0x667254
    // Clears both bools first; for task types 909/911 with a
    // type-3 flee entity sets bIsFleePedTask, then
    // bIsFleePlayerTask when that entity IsPlayer().
    static void IsFleePedTask(const CTask* pTask,
                              bool& bIsFleePedTask,
                              bool& bIsFleePlayerTask); // 0x667260
};
VALIDATE_SIZE(CTaskCategories, 0x1);
// No members, so no VALIDATE_OFFSET applies.
