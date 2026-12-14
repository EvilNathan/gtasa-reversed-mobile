#pragma once

#include "Event.h" // canonical CEvent

// CEventScriptCommand — original Event/Events.h:1752 (DWARF,
// byte_size 0x28), bodies in Event/Events.cpp plus inline
// virtuals at 0x44E1C8/0x44E1D0. All 13 ledger
// CEventScriptCommand symbols are reimplemented in
// EventScriptCommand.cpp from the arm64 disassembly of the
// locked target build (libGTASA.so SHA-256 12527bfd...c6af11).
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// Member names are INFERENSI (DWARF carries no member DIEs for
// this class in the locked build); offsets/types are TERAMATI
// from ctor/dtor/accesses. The bool at 0x20 raises priority to
// 75, affects even a dead ped and beats event types 9/10, hence
// m_bForcePriority (name BELUM TERBUKTI).
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here):
// - Local CEventScriptCommand stand-ins in Core/World.cpp,
//   Core/Cheat.cpp (which wrongly claims size 0x38; DWARF says
//   0x28), Core/GangWars.cpp, Core/PlayerInfo.cpp,
//   Vehicles/CarAI.cpp and asm aliases in Objects/Pickups.cpp,
//   Peds/PlayerPed.cpp, Peds/PedIntelligence.cpp must be dropped
//   in favour of this header.
// - The CTask declaration below duplicates the one in
//   Task/TaskAttack.h (same layout/vtable); dedupe into a
//   canonical Task header when integrating.
// - Events/EventGroup.cpp reads the task pointer at +0x18 and
//   calls vtable slot 5 by hand; it can use m_pTask/GetTaskType.

// CTask (DWARF Task.h, size 0x10). Virtual order TERAMATI:
// ~CTask 0/1, Clone 2, GetSubTask 3, IsSimpleTask 4,
// GetTaskType 5, StopTimer 6, MakeAbortable 7, Serialize 8.
// Declared only so the vtable/ABI match; bodies are external.
class CTask {
public:
    CTask* m_pParent; // 0x08

    CTask();
    virtual ~CTask();
    static void* operator new(std::size_t size);
    static void operator delete(void* ptr);
    virtual CTask* Clone() const;
    virtual CTask* GetSubTask() const;
    virtual bool IsSimpleTask() const;
    virtual int32 GetTaskType() const;
    virtual void StopTimer(const CEvent* event);
    virtual bool MakeAbortable(CPed* ped, int32 priority,
                               const CEvent* event);
    virtual void Serialize();
};
VALIDATE_SIZE(CTask, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CTask, m_pParent, 0x8);
#pragma GCC diagnostic pop

class CEventScriptCommand : public CEvent {
public:
    int32 m_iScriptCommand; // 0x10 (name INFERENSI)
    // 0x14..0x17 padding
    CTask* m_pTask;         // 0x18, owned (deleted by dtor)
    bool m_bForcePriority;  // 0x20 (name BELUM TERBUKTI)
    // 0x21..0x27 tail padding

    // 0x449974. Base inlined: accumulated time 0, not persistent.
    CEventScriptCommand(int32 scriptCommand, CTask* task,
                        bool forcePriority);
    ~CEventScriptCommand() override; // D1/D2 0x4499A0, D0 0x4499CC

    int32 GetEventType() const override;     // 0x44E1C8, 32
    int32 GetEventPriority() const override; // 0x449BD0
    int32 GetLifeTime() const override;      // 0x44E1D0, 0
    CEvent* Clone() const override;          // 0x449A58
    bool AffectsPed(CPed* ped) const override; // 0x449B94
    bool TakesPriorityOver(const CEvent& other) const override; // 0x449C94
    bool IsValid(CPed* ped) const override;  // 0x449B48

    // 0x449B30, vtable slot 17 (first slot past CEvent).
    // Null task clones to null.
    virtual CTask* CloneScriptTask() const;
};

VALIDATE_SIZE(CEventScriptCommand, 0x28);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventScriptCommand, m_iScriptCommand, 0x10);
VALIDATE_OFFSET(CEventScriptCommand, m_pTask, 0x18);
VALIDATE_OFFSET(CEventScriptCommand, m_bForcePriority, 0x20);
#pragma GCC diagnostic pop
