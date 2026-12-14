#include "EventScriptCommand.h"

// Reversed from arm64 disassembly of the locked target build.
// Status: reversed, NOT yet verified on device. Claims TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.

namespace ext {
// CPed::IsAlive() const, 0x59AFC8 (PLT in the original).
bool CPed__IsAlive(const CPed* ped) asm("_ZNK4CPed7IsAliveEv");
} // namespace ext

// 0x449974
CEventScriptCommand::CEventScriptCommand(int32 scriptCommand,
                                         CTask* task,
                                         bool forcePriority)
    : m_iScriptCommand(scriptCommand),
      m_pTask(task),
      m_bForcePriority(forcePriority) {}

// 0x4499A0 (D1/D2), 0x4499CC (D0: same, then event-pool free via
// CEvent::operator delete). The task is owned: deleted through
// its virtual deleting destructor (slot 1), null-checked.
CEventScriptCommand::~CEventScriptCommand() { delete m_pTask; }

// 0x44E1C8
int32 CEventScriptCommand::GetEventType() const { return 32; }

// 0x44E1D0
int32 CEventScriptCommand::GetLifeTime() const { return 0; }

// 0x449B30
CTask* CEventScriptCommand::CloneScriptTask() const {
    return m_pTask ? m_pTask->Clone() : nullptr;
}

// 0x449A58. CloneScriptTask (vtable slot 17) runs before the
// pool allocation, as in the original. Quirk TERAMATI: a full
// event pool makes the inlined ctor write through nullptr in
// the original; `new` here returns nullptr instead (the pool
// operator new is noexcept) — deliberate deviation, same as the
// other reversed Clone()s.
CEvent* CEventScriptCommand::Clone() const {
    CTask* task = CloneScriptTask();
    return new CEventScriptCommand(m_iScriptCommand, task,
                                   m_bForcePriority);
}

// 0x449B48. Quirk TERAMATI: with a ped, validity is exactly
// ped->IsAlive() — persistent/lifetime are ignored. Without a
// ped it falls back to the base rule (persistent, else
// accumulated time <= life time, life time being 0 here).
bool CEventScriptCommand::IsValid(CPed* ped) const {
    if (ped)
        return ext::CPed__IsAlive(ped);
    if (m_bIsPersistent)
        return true;
    return m_iAccumulatedTime <= GetLifeTime();
}

// 0x449B94. No null check on ped (quirk TERAMATI: crashes on
// nullptr, unlike IsValid). A live ped is always affected; a
// dead one only when the priority flag is set.
bool CEventScriptCommand::AffectsPed(CPed* ped) const {
    if (ext::CPed__IsAlive(ped))
        return true;
    return m_bForcePriority;
}

// 0x449BD0. Priority 75 with the flag, 71 for certain task
// types, else 53 (also for a null task). Quirk TERAMATI:
// GetTaskType() is re-called for every comparison, and type
// 401 only counts when byte task+0x18 has bit 1 set (that byte
// is past CTask's own size, so it belongs to the derived task;
// which member it is is BELUM TERBUKTI). Task-type names for
// 212/217/401/1304/1600 are BELUM TERBUKTI.
int32 CEventScriptCommand::GetEventPriority() const {
    if (m_bForcePriority)
        return 75;
    if (!m_pTask)
        return 53;
    if (m_pTask->GetTaskType() == 401) {
        const uint8 flags =
            reinterpret_cast<const uint8*>(m_pTask)[0x18];
        if (flags & 0x2)
            return 71;
    }
    if (m_pTask->GetTaskType() == 212)
        return 71;
    if (m_pTask->GetTaskType() == 1304)
        return 71;
    if (m_pTask->GetTaskType() == 1600)
        return 71;
    if (m_pTask->GetTaskType() == 217)
        return 71;
    return 53;
}

// 0x449C94. With the flag set, event types 10 and 9 are always
// beaten (the flag is re-tested between the two checks in the
// original; kept for fidelity). Otherwise plain priority >=,
// so ties are won (quirk TERAMATI).
bool CEventScriptCommand::TakesPriorityOver(
    const CEvent& other) const {
    if (m_bForcePriority && other.GetEventType() == 10)
        return true;
    if (m_bForcePriority && other.GetEventType() == 9)
        return true;
    return GetEventPriority() >= other.GetEventPriority();
}
