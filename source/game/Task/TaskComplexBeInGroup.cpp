#include "TaskComplexBeInGroup.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. CPedGroups::ms_groups
// stride 0x4A0, group intelligence at +0x60 (INFERENSI). Ped
// field +0x538 is the ped intelligence ptr, its task manager
// at +0x08 (INFERENSI, same offsets as the other group tasks).

namespace {

extern "C" {
bool ExtIsTaskPtr(void* ptr) asm("_ZN5CTask9IsTaskPtrEPv");
void ExtReportFinishedTask(void* intelligence, const void* ped,
                           const void* task)
    asm("_ZN21CPedGroupIntelligence18ReportFinishedTaskEPK4CPedRK5CTask");
const CTask* ExtGetTaskMain(const void* intelligence, void* ped)
    asm("_ZNK21CPedGroupIntelligence11GetTaskMainEP4CPed");
const CTask* ExtGetTaskSecondary(const void* intelligence,
                                 void* ped)
    asm("_ZNK21CPedGroupIntelligence16GetTaskSecondaryEP4CPed");
int32 ExtGetTaskSecondarySlot(const void* intelligence, void* ped)
    asm("_ZNK21CPedGroupIntelligence20GetTaskSecondarySlotEP4CPed");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
CTask* ExtGetTaskSecondaryMgr(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondaryMgr(void* taskManager, void* task,
                            int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");

extern uint8 useDataFence asm("UseDataFence");
extern char pedGroups[] asm("_ZN10CPedGroups9ms_groupsE");
} // extern "C"

using Self = CTaskComplexBeInGroup;

void* GroupIntelligence(int32 groupID) {
    return pedGroups + static_cast<int64>(groupID) * 0x4A0 + 0x60;
}

void* PedTaskManager(CPed* ped) {
    void* intelligence =
        *reinterpret_cast<void**>(reinterpret_cast<uint8*>(ped) +
                                  0x538);
    return static_cast<uint8*>(intelligence) + 0x8;
}

// Adopt the group's main task, or clear to type 200 (shared
// tail of CreateFirst/CreateNextSubTask, TERAMATI).
CTask* AdoptMainGroupTask(Self* self, CPed* ped) {
    const CTask* task =
        ExtGetTaskMain(GroupIntelligence(self->m_iGroupID), ped);
    if (!task) {
        self->m_pTaskMainGroup = nullptr;
        self->m_iTaskMainGroupType = 200;
        return nullptr;
    }
    self->m_pTaskMainGroup = task;
    self->m_iTaskMainGroupType = task->GetTaskType();
    return task->Clone();
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

} // namespace

Self::CTaskComplexBeInGroup(int32 groupID, bool isLeader)
    : m_iGroupID(groupID),
      m_bIsLeader(isLeader),
      m_pPed(nullptr),
      m_pTaskMainGroup(nullptr),
      m_iTaskMainGroupType(200),
      m_pTaskSecondaryGroup(nullptr),
      m_iTaskSecondaryGroupSlot(-1) {}

Self::~CTaskComplexBeInGroup() {}

CTask* Self::Clone() const {
    return new Self(m_iGroupID, m_bIsLeader);
}

int32 Self::GetTaskType() const { return 243; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 2) {
        void* intelligence = GroupIntelligence(m_iGroupID);
        if (m_pTaskMainGroup) {
            if (ExtIsTaskPtr(
                    const_cast<CTask*>(m_pTaskMainGroup)))
                ExtReportFinishedTask(intelligence, ped,
                                      m_pTaskMainGroup);
            m_pTaskMainGroup = nullptr;
        }
        if (m_pTaskSecondaryGroup) {
            if (ExtIsTaskPtr(
                    const_cast<CTask*>(m_pTaskSecondaryGroup)))
                ExtReportFinishedTask(intelligence, ped,
                                      m_pTaskSecondaryGroup);
            m_pTaskSecondaryGroup = nullptr;
        }
    }
    return m_pSubTask->MakeAbortable(ped, priority, event);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // m_pSubTask reported finished even when nullptr (quirk).
    ExtReportFinishedTask(GroupIntelligence(m_iGroupID), ped,
                          m_pSubTask);
    return AdoptMainGroupTask(this, ped);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    m_pPed = ped;
    ExtRegisterReference(ped,
                         reinterpret_cast<void**>(&m_pPed));
    return AdoptMainGroupTask(this, ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    MonitorSecondaryGroupTask(ped);
    return MonitorMainGroupTask(ped);
}

void Self::MonitorSecondaryGroupTask(CPed* ped) {
    void* intelligence = GroupIntelligence(m_iGroupID);
    const CTask* task = ExtGetTaskSecondary(intelligence, ped);
    const int32 slot = ExtGetTaskSecondarySlot(intelligence, ped);
    CTask* current = nullptr;
    if (slot >= 0)
        current = ExtGetTaskSecondaryMgr(PedTaskManager(ped), slot);
    if (m_pTaskSecondaryGroup && !current &&
        m_pTaskSecondaryGroup == task) {
        ExtReportFinishedTask(intelligence, ped, task);
        m_pTaskSecondaryGroup = nullptr;
        m_iTaskSecondaryGroupSlot = -1;
        return;
    }
    if (task == m_pTaskSecondaryGroup)
        return;
    if (ExtGetTaskSecondaryMgr(PedTaskManager(ped),
                               m_iTaskSecondaryGroupSlot)) {
        // Queried a second time to abort it; result discarded
        // (quirk, TERAMATI).
        ExtGetTaskSecondaryMgr(PedTaskManager(ped),
                               m_iTaskSecondaryGroupSlot)
            ->MakeAbortable(ped, 0, nullptr);
    }
    if (current && !current->MakeAbortable(ped, 1, nullptr))
        return;
    m_pTaskSecondaryGroup = task;
    m_iTaskSecondaryGroupSlot = slot;
    if (!task)
        return;
    ExtSetTaskSecondaryMgr(PedTaskManager(ped), task->Clone(),
                           slot);
}

CTask* Self::MonitorMainGroupTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    const CTask* task =
        ExtGetTaskMain(GroupIntelligence(m_iGroupID), ped);
    if (task && task == m_pTaskMainGroup &&
        task->GetTaskType() == m_iTaskMainGroupType)
        return subTask;
    // No null check on m_pSubTask (quirk, TERAMATI).
    if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return subTask;
    if (!task) {
        m_pTaskMainGroup = nullptr;
        m_iTaskMainGroupType = 200;
        return nullptr;
    }
    m_pTaskMainGroup = task;
    m_iTaskMainGroupType = task->GetTaskType();
    return task->Clone();
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 243) {
        ExtClassSerializeError(243, GetTaskType());
        return;
    }
    SaveValue<int32>(ExtGettPoolPedRef(m_pPed));
    SaveValue<int32>(m_iGroupID);
    if (useDataFence)
        ExtAddDataFence();
    // Saved in place, no malloc copy (TERAMATI).
    ExtSaveData(&m_bIsLeader, 1);
}

CTask* Self::CreateTask() {
    LoadValue<int32>(); // ped ref, discarded (quirk, TERAMATI)
    const int32 groupID = LoadValue<int32>();
    const bool isLeader = LoadValue<bool>();
    return new Self(groupID, isLeader);
}
