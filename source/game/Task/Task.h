#pragma once

#include <cstddef>

#include "../../core/Types.h"

// CTask — original in Task/Task.h (DWARF decl Task.h, size 0x10),
// bodies in Task/Task.cpp plus SaveLoad/savegame_overlay.cpp
// (Serialize/CreateTask). All 11 ledger CTask symbols are
// reimplemented in Task.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256
// 12527bfdb63889c02d24366629e808cb446d354a2b380348bd661da4edc6af11).
// Status: reversed, NOT yet verified on device. Claims are
// TERAMATI (read from the binary/DWARF) unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Vtable _ZTV5CTask @ 0x8333D8 (address point +0x10), 9 slots
// TERAMATI from relocations: 0 ~D1/D2 (0x5D7348), 1 ~D0
// (0x5D734C, a bare `brk #1` trap), 2 Clone, 3 GetSubTask,
// 4 IsSimpleTask, 5 GetTaskType, 6 StopTimer (0x3CCF34),
// 7 MakeAbortable, 8 Serialize (0x582960). Slots 2..5 and 7 are
// __cxa_pure_virtual in the locked build, and the deleting
// destructor trap is what clang emits for a pure-virtual
// destructor, so Clone/GetSubTask/IsSimpleTask/GetTaskType/
// MakeAbortable and the destructor are declared pure virtual
// here (pure-ness of the destructor INFERENSI from the trap,
// same pattern as CEvent). Declaration order below reproduces
// the slot order; layout is vptr at 0x00, m_pParent at 0x08.
//
// Integration conflicts (do not edit those files from here;
// dedupe when integrating):
// - Task/TaskAttack.h carries the minimal canonical CTask/
//   CTaskSimple used by ~123 TUs. Its CTask layout and vtable
//   slot order match this header exactly, but it declares
//   ~CTask, Clone, GetSubTask, IsSimpleTask, GetTaskType and
//   MakeAbortable non-pure and lacks CreateTask/IsTaskPtr/
//   IsGoToTask. Including both headers is a class redefinition.
//   Dedupe: replace the CTask block in TaskAttack.h with an
//   include of this header; CTaskSimple's GetSubTask/
//   IsSimpleTask/~CTaskSimple `override` declarations stay
//   valid against the pure-virtual base. Until then Task.cpp
//   defines the CTask bodies against this header, not the
//   TaskAttack.h copy, because only the pure-virtual form
//   reproduces the locked vtable (pure slots + D0 trap).
// - Other TUs forward-declare CTask or carry local stand-ins;
//   replace those with this header at dedupe.

class CPed;
class CEvent;

class CTask {
public:
    CTask* m_pParent; // 0x08

    CTask();                  // C2 0x5D7334 (no C1 in locked build)
    virtual ~CTask() = 0;     // D1/D2 0x5D7348, D0 trap 0x5D734C

    // Pool allocation from CPools::ms_pTaskPool, slot stride
    // 0xA8 (Pools.h CTaskPool = CPool<CTask, char[168]>). The
    // size argument is ignored (quirk TERAMATI); a full pool
    // returns nullptr instead of throwing, so the declaration
    // is noexcept (INFERENSI; mangling unchanged).
    static void* operator new(std::size_t size) noexcept; // 0x5D7414
    static void operator delete(void* ptr);               // 0x5D7498

    virtual CTask* Clone() const = 0;        // slot 2, pure
    virtual CTask* GetSubTask() const = 0;   // slot 3, pure
    virtual bool IsSimpleTask() const = 0;   // slot 4, pure
    virtual int32 GetTaskType() const = 0;   // slot 5, pure
    // Empty body (weak symbol in the locked build, TERAMATI).
    virtual void StopTimer(const CEvent* event); // slot 6, 0x3CCF34
    virtual bool MakeAbortable(CPed* ped, int32 priority,
                               const CEvent* event) = 0; // slot 7, pure
    // Writes the data fence (when UseDataFence) then the task
    // type id to the save work buffer. See Task.cpp.
    virtual void Serialize(); // slot 8, 0x582960

    // SaveLoad factory: reads a type id from the work buffer
    // and constructs the matching task (nullptr for unknown
    // ids). Static (no this use, TERAMATI).
    static CTask* CreateTask(); // 0x577A3C
    // True when ptr is the start of an occupied task-pool slot.
    static bool IsTaskPtr(void* ptr); // 0x5D7350
    // True when the task type is 900 or 926 (GetTaskType is
    // called twice when the first answer is not 900, quirk
    // TERAMATI; no null check). DWARF return type is bool8
    // (Task.h:258); bool has the same ABI here.
    static bool IsGoToTask(const CTask* task); // 0x5D73C4
};
VALIDATE_SIZE(CTask, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTask, m_pParent, 0x8);
#pragma GCC diagnostic pop
