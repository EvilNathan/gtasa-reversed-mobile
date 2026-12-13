// CPedGroupIntelligence reimplementation from the arm64
// disassembly of the locked target build. Status: reversed,
// NOT verified on device. Claims TERAMATI unless marked
// INFERENSI / BELUM TERBUKTI. Externals not yet reversed are
// asm-label free functions/variables carrying the original
// mangled name. Virtuals of not-yet-reversed classes are
// called by vtable slot (TERAMATI offsets):
//   CTask: +0x8 deleting dtor, +0x10 Clone() const,
//          +0x28 GetTaskType() const
//   CEvent: +0x8 deleting dtor, +0x10 GetEventType() const,
//          +0x28 Clone() const, +0x38 AffectsPedGroup(CPedGroup*)
//          const, +0x50 HasEditableResponse() const,
//          +0x58 GetSourceEntity() const,
//          +0x80 CanBeInterruptedBySameEvent() const
//          (names from the CEvent vtable relocations)
//   CTaskAllocator: +0x8 deleting dtor,
//          +0x10 AllocateTasks(CPedGroupIntelligence*),
//          +0x18 ProcessGroup(CPedGroupIntelligence*) -> bool
//          (return use TERAMATI, name from derived symbols)
//   CPedGroupDefaultTaskAllocator: +0x0 AllocateDefaultTasks(
//          CPedGroup*, CPed*) const (name from derived symbols)
// Raw field offsets (TERAMATI): CPedGroup members
// m_membership.m_pMembers[8] at +0x18; CEventGroupEvent
// m_pEvent at +0x18 (DWARF Events.h:860); CEntity type bits
// (byte +0x5A & 7) == 3 means ped (name INFERENSI); CWanted
// ignore-player-group bit (byte +0x1E & 4) (name BELUM
// TERBUKTI).

#include "PedGroupIntelligence.h"

#define EXT(ret, name, mangled, args) \
    extern ret name args __asm__(mangled)
#define EXTV(type, name, mangled) extern type name __asm__(mangled)

// ---- external functions (none reversed yet) ----
EXT(void, ext_PedTaskPairFlush, "_ZN12CPedTaskPair5FlushEv", (void*));
EXT(void*, ext_FindPlayerPed, "_Z13FindPlayerPedi", (int32));
EXT(void*, ext_FindPlayerWanted, "_Z16FindPlayerWantedi", (int32));
EXT(void*, ext_GetPedsGroup, "_ZN10CPedGroups12GetPedsGroupEPK4CPed",
    (const void*));
EXT(void*, ext_ComputeEventResponseTasks,
    "_ZN18CGroupEventHandler25ComputeEventResponseTasksERK16CEventGroupEventP9CPedGroup",
    (const void*, void*));
EXT(bool, ext_BaseEventTakesPriority,
    "_ZNK16CEventGroupEvent35BaseEventTakesPriorityOverBaseEventERKS_",
    (const void*, const void*));
EXT(void, ext_ComputeResponseTaskType,
    "_ZN22CEventEditableResponse23ComputeResponseTaskTypeEP9CPedGroup",
    (void*, void*));
EXT(bool, ext_WillRespond, "_ZNK22CEventEditableResponse11WillRespondEv",
    (const void*));

// ---- external allocator singletons (CPedGroupDefaultTaskAllocators) ----
EXTV(char, ext_followAnyMeansAllocator,
     "_ZN30CPedGroupDefaultTaskAllocators26ms_followAnyMeansAllocatorE");
EXTV(char, ext_followLimitedAllocator,
     "_ZN30CPedGroupDefaultTaskAllocators25ms_followLimitedAllocatorE");
EXTV(char, ext_standStillAllocator,
     "_ZN30CPedGroupDefaultTaskAllocators22ms_standStillAllocatorE");
EXTV(char, ext_chatAllocator,
     "_ZN30CPedGroupDefaultTaskAllocators16ms_chatAllocatorE");
EXTV(char, ext_sitInLeaderCarAllocator,
     "_ZN30CPedGroupDefaultTaskAllocators26ms_sitInLeaderCarAllocatorE");
EXTV(char, ext_randomAllocator,
     "_ZN30CPedGroupDefaultTaskAllocators18ms_randomAllocatorE");

namespace {

template <typename T>
T& at(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& at(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// Call vtable slot `slot` (byte offset) of obj.
template <typename Ret, typename... Args>
Ret vcall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = at<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot / sizeof(void*)])(obj, args...);
}

void deleteObj(const void* obj) { // deleting dtor, slot +0x8
    if (obj)
        vcall<void>(obj, 0x8);
}

CPed** members(CPedGroup* group) { return &at<CPed*>(group, 0x18); }
const void* innerEvent(const CEventGroupEvent* e) {
    return at<const void*>(e, 0x18);
}
bool isPedEntity(const void* entity) {
    return (at<uint8>(entity, 0x5A) & 7) == 3;
}
bool isMember(CPedGroup* group, const void* ped) {
    for (int32 i = 0; i < 8; i++)
        if (members(group)[i] == ped)
            return true;
    return false;
}

CPedTaskPair* findPair(CPedTaskPair* pairs, const CPed* ped) {
    for (int32 i = 0; i < 8; i++)
        if (pairs[i].m_pPed == ped)
            return &pairs[i];
    return nullptr;
}
const CPedTaskPair* findPair(const CPedTaskPair* pairs, const CPed* ped) {
    for (int32 i = 0; i < 8; i++)
        if (pairs[i].m_pPed == ped)
            return &pairs[i];
    return nullptr;
}

void allocateDefault(const CPedGroupDefaultTaskAllocator* alloc,
                     CPedGroup* group, CPed* ped) {
    if (alloc)
        vcall<void>(alloc, 0x0, group, ped);
}

void setTaskInPair(CPedTaskPair& pair, const CTask& task, int32 slot,
                   bool force) {
    CTask* old = pair.m_pTask;
    if (old && !force &&
        vcall<int32>(old, 0x28) == vcall<int32>(&task, 0x28) &&
        pair.m_pTask) // re-read: original keeps task if still set
        return;
    pair.m_pTask = vcall<CTask*>(&task, 0x10); // Clone
    pair.m_iSlot = slot;
    deleteObj(old);
}

// One ReportFinishedTask scan over a pair array. Returns true
// on a type match (task deleted and cleared).
bool reportInPairs(CPedTaskPair* pairs, const CPed* ped,
                   const CTask& task) {
    for (int32 i = 0; i < 8; i++) {
        if (pairs[i].m_pPed != ped || !pairs[i].m_pTask)
            continue;
        if (vcall<int32>(&task, 0x28) !=
            vcall<int32>(pairs[i].m_pTask, 0x28))
            continue;
        deleteObj(pairs[i].m_pTask);
        pairs[i].m_pTask = nullptr;
        return true;
    }
    return false;
}

} // namespace

CPedGroupIntelligence::CPedGroupIntelligence() {
    // Quirk (TERAMATI): m_pPedGroup, m_pCurrentEvent and
    // m_pHighestPriorityEvent are NOT initialised here; the
    // pair ped/task fields are zeroed a second time.
    CPedTaskPair* arrays[4] = {m_pedTaskPairs, m_secondaryPedTaskPairs,
                               m_scriptCommandPedTaskPairs,
                               m_defaultPedTaskPairs};
    for (auto* pairs : arrays)
        for (int32 i = 0; i < 8; i++) {
            pairs[i].m_pPed = nullptr;
            pairs[i].m_pTask = nullptr;
        }
    m_pDefaultTaskAllocator = reinterpret_cast<
        const CPedGroupDefaultTaskAllocator*>(&ext_standStillAllocator);
    m_pPrimaryTaskAllocator = nullptr;
    m_pEventResponseTaskAllocator = nullptr;
    m_iDecisionMaker = -1;
    m_iSequenceTaskID = -1;
}

CPedGroupIntelligence::~CPedGroupIntelligence() { Flush(); }

void CPedGroupIntelligence::Flush() {
    // Original interleaves the four arrays per index.
    for (int32 i = 0; i < 8; i++) {
        ext_PedTaskPairFlush(&m_pedTaskPairs[i]);
        ext_PedTaskPairFlush(&m_secondaryPedTaskPairs[i]);
        ext_PedTaskPairFlush(&m_defaultPedTaskPairs[i]);
        ext_PedTaskPairFlush(&m_scriptCommandPedTaskPairs[i]);
    }
    if (m_pCurrentEvent == m_pHighestPriorityEvent) {
        deleteObj(m_pHighestPriorityEvent);
    } else {
        deleteObj(m_pCurrentEvent);
        deleteObj(m_pHighestPriorityEvent);
    }
    m_pCurrentEvent = nullptr;
    m_pHighestPriorityEvent = nullptr;
    deleteObj(m_pPrimaryTaskAllocator);
    m_pPrimaryTaskAllocator = nullptr;
    deleteObj(m_pEventResponseTaskAllocator);
    m_pEventResponseTaskAllocator = nullptr;
    // Quirk: m_pDefaultTaskAllocator and m_pPedGroup kept.
    m_iDecisionMaker = -1;
    m_iSequenceTaskID = -1;
}

void CPedGroupIntelligence::SetGroupDecisionMakerType(int32 type) {
    m_iDecisionMaker = type;
}

void CPedGroupIntelligence::SetDefaultTaskAllocatorType(int32 type) {
    // Table at 0x8327F0 (TERAMATI order); out of range -> null.
    static const char* const table[6] = {
        &ext_followAnyMeansAllocator, &ext_followLimitedAllocator,
        &ext_standStillAllocator,     &ext_chatAllocator,
        &ext_sitInLeaderCarAllocator, &ext_randomAllocator,
    };
    m_pDefaultTaskAllocator =
        (uint32)type <= 5
            ? reinterpret_cast<const CPedGroupDefaultTaskAllocator*>(
                  table[type])
            : nullptr;
    FlushTasks(m_defaultPedTaskPairs, nullptr);
    allocateDefault(m_pDefaultTaskAllocator, m_pPedGroup, nullptr);
}

void CPedGroupIntelligence::SetDefaultTaskAllocator(
    const CPedGroupDefaultTaskAllocator* alloc) {
    m_pDefaultTaskAllocator = alloc;
    FlushTasks(m_defaultPedTaskPairs, nullptr);
    allocateDefault(m_pDefaultTaskAllocator, m_pPedGroup, nullptr);
}

void CPedGroupIntelligence::ComputeDefaultTasks(CPed* ped) {
    FlushTasks(m_defaultPedTaskPairs, ped);
    allocateDefault(m_pDefaultTaskAllocator, m_pPedGroup, ped);
}

void CPedGroupIntelligence::SetPrimaryTaskAllocator(
    CTaskAllocator* alloc) {
    deleteObj(m_pPrimaryTaskAllocator);
    m_pPrimaryTaskAllocator = alloc;
}

void CPedGroupIntelligence::SetEventResponseTaskAllocator(
    CTaskAllocator* alloc) {
    deleteObj(m_pEventResponseTaskAllocator);
    m_pEventResponseTaskAllocator = alloc;
}

bool CPedGroupIntelligence::AddEvent(CEvent& event) {
    if (vcall<int32>(&event, 0x10) != 47) // EVENT_GROUP_EVENT
        return false;
    if (!vcall<bool>(&event, 0x38, m_pPedGroup))
        return false;
    const void* inner = innerEvent(
        reinterpret_cast<const CEventGroupEvent*>(&event));
    if (!vcall<bool>(inner, 0x38, m_pPedGroup))
        return false;
    const void* source = vcall<const void*>(inner, 0x58);
    if (source && isPedEntity(source) && isMember(m_pPedGroup, source))
        return false;
    if (vcall<bool>(inner, 0x50)) { // HasEditableResponse
        ext_ComputeResponseTaskType(const_cast<void*>(inner), m_pPedGroup);
        if (!ext_WillRespond(inner))
            return false;
    }
    if (m_pHighestPriorityEvent &&
        !ext_BaseEventTakesPriority(&event, m_pHighestPriorityEvent))
        return false;
    deleteObj(m_pHighestPriorityEvent);
    m_pHighestPriorityEvent =
        vcall<CEventGroupEvent*>(&event, 0x28); // Clone
    return true;
}

void CPedGroupIntelligence::SetEventResponseTask(
    CPed* ped, bool primary, const CTask& primaryTask, bool secondary,
    const CTask& secondaryTask, int32 secondarySlot) {
    if (primary)
        SetTask(ped, primaryTask, m_pedTaskPairs, -1, false);
    if (secondary)
        SetTask(ped, secondaryTask, m_secondaryPedTaskPairs,
                secondarySlot, false);
}

void CPedGroupIntelligence::SetTask(CPed* ped, const CTask& task,
                                    CPedTaskPair* pairs, int32 slot,
                                    bool force) {
    if (CPedTaskPair* pair = findPair(pairs, ped))
        setTaskInPair(*pair, task, slot, force);
}

void CPedGroupIntelligence::SetScriptCommandTask(CPed* ped,
                                                 const CTask& task) {
    CPedTaskPair* pair = findPair(m_scriptCommandPedTaskPairs, ped);
    if (!pair)
        return;
    CTask* old = pair->m_pTask;
    pair->m_pTask = vcall<CTask*>(&task, 0x10); // Clone
    pair->m_iSlot = -1;
    deleteObj(old);
}

void CPedGroupIntelligence::SetDefaultTask(CPed* ped, const CTask& task) {
    SetTask(ped, task, m_defaultPedTaskPairs, -1, false);
}

void CPedGroupIntelligence::SetTask(int32 index, const CTask& task,
                                    CPedTaskPair* pairs, int32 slot,
                                    bool force) {
    setTaskInPair(pairs[index], task, slot, force);
}

CTask* CPedGroupIntelligence::GetTaskMain(CPed* ped) const {
    if (CTask* task = GetTaskScriptCommand(ped))
        return task;
    if (const CPedTaskPair* pair = findPair(m_pedTaskPairs, ped))
        if (pair->m_pTask)
            return pair->m_pTask;
    return GetTaskDefault(ped);
}

CTask* CPedGroupIntelligence::GetTask(CPed* ped,
                                      const CPedTaskPair* pairs) const {
    const CPedTaskPair* pair = findPair(pairs, ped);
    return pair ? pair->m_pTask : nullptr;
}

CTask* CPedGroupIntelligence::GetTaskSecondary(CPed* ped) const {
    return GetTask(ped, m_secondaryPedTaskPairs);
}

int32 CPedGroupIntelligence::GetTaskSecondarySlot(CPed* ped) const {
    return GetTaskSlot(ped, m_secondaryPedTaskPairs);
}

int32 CPedGroupIntelligence::GetTaskSlot(CPed* ped,
                                         const CPedTaskPair* pairs) const {
    const CPedTaskPair* pair = findPair(pairs, ped);
    return pair ? pair->m_iSlot : -1;
}

CTask* CPedGroupIntelligence::GetTaskScriptCommand(CPed* ped) const {
    return GetTask(ped, m_scriptCommandPedTaskPairs);
}

CTask* CPedGroupIntelligence::GetTaskDefault(CPed* ped) const {
    return GetTask(ped, m_defaultPedTaskPairs);
}

bool CPedGroupIntelligence::ReportFinishedTask(const CPed* ped,
                                               const CTask& task) {
    if (reportInPairs(m_scriptCommandPedTaskPairs, ped, task))
        return true;
    if (reportInPairs(m_pedTaskPairs, ped, task))
        return true;
    // Quirk (TERAMATI): a secondary/default match still
    // deletes the task but the result is false.
    reportInPairs(m_secondaryPedTaskPairs, ped, task);
    reportInPairs(m_defaultPedTaskPairs, ped, task);
    return false;
}

bool CPedGroupIntelligence::ReportFinishedTask(const CPed* ped,
                                               const CTask& task,
                                               CPedTaskPair* pairs) {
    return reportInPairs(pairs, ped, task);
}

void CPedGroupIntelligence::ReportAllTasksFinished() {
    ReportAllTasksFinished(m_pedTaskPairs);
    ReportAllTasksFinished(m_scriptCommandPedTaskPairs);
    ReportAllTasksFinished(m_secondaryPedTaskPairs);
}

void CPedGroupIntelligence::ReportAllTasksFinished(CPedTaskPair* pairs) {
    for (int32 i = 0; i < 8; i++) {
        deleteObj(pairs[i].m_pTask);
        pairs[i].m_pTask = nullptr;
    }
}

void CPedGroupIntelligence::ReportAllBarScriptTasksFinished() {
    ReportAllTasksFinished(m_pedTaskPairs);
    ReportAllTasksFinished(m_secondaryPedTaskPairs);
}

bool CPedGroupIntelligence::IsGroupResponding() const {
    for (int32 i = 0; i < 8; i++) {
        if (m_pedTaskPairs[i].m_pPed && m_pedTaskPairs[i].m_pTask)
            return true;
        if (m_secondaryPedTaskPairs[i].m_pPed &&
            m_secondaryPedTaskPairs[i].m_pTask)
            return true;
    }
    return false;
}

bool CPedGroupIntelligence::IsCurrentEventValid() const {
    // Quirk (TERAMATI): returns false only for a current
    // event of inner type 71 whose source ped is a member;
    // GetSourceEntity is called three times.
    if (!m_pCurrentEvent)
        return true;
    const void* inner = innerEvent(m_pCurrentEvent);
    if (vcall<int32>(inner, 0x10) != 71)
        return true;
    if (!vcall<const void*>(inner, 0x58))
        return true;
    if (!isPedEntity(vcall<const void*>(inner, 0x58)))
        return true;
    const void* source = vcall<const void*>(inner, 0x58);
    if (!source)
        return true;
    return !isMember(m_pPedGroup, source);
}

void CPedGroupIntelligence::ComputeScriptCommandTasks() {
    CPedTaskPair newPairs[8];
    for (int32 i = 0; i < 8; i++) {
        newPairs[i].m_pPed = m_scriptCommandPedTaskPairs[i].m_pPed;
        newPairs[i].m_pTask = m_scriptCommandPedTaskPairs[i].m_pTask;
        CPed* member = members(m_pPedGroup)[i];
        if (member != newPairs[i].m_pPed) {
            newPairs[i].m_pPed = member;
            newPairs[i].m_pTask = GetTaskScriptCommand(member);
        }
    }
    for (int32 i = 0; i < 8; i++) {
        CPedTaskPair& old = m_scriptCommandPedTaskPairs[i];
        if (!old.m_pTask)
            continue;
        if (GetTask(old.m_pPed, newPairs))
            continue;
        deleteObj(old.m_pTask);
        old.m_pPed = nullptr;
        old.m_pTask = nullptr;
    }
    // Only ped/task are copied back; slot/matchID/used kept.
    for (int32 i = 0; i < 8; i++) {
        m_scriptCommandPedTaskPairs[i].m_pPed = newPairs[i].m_pPed;
        m_scriptCommandPedTaskPairs[i].m_pTask = newPairs[i].m_pTask;
    }
}

void CPedGroupIntelligence::ProcessIgnorePlayerGroup() {
    void* wanted = ext_FindPlayerWanted(-1);
    if (!(at<uint8>(wanted, 0x1E) & 4))
        return;
    if (m_pHighestPriorityEvent &&
        vcall<int32>(innerEvent(m_pHighestPriorityEvent), 0x10) == 0x4D)
        return;
    if (m_pCurrentEvent &&
        vcall<int32>(innerEvent(m_pCurrentEvent), 0x10) == 0x36)
        return;
    void* player = ext_FindPlayerPed(-1);
    bool flush = members(m_pPedGroup)[7] == player;
    if (!flush) {
        if (!m_pCurrentEvent)
            return;
        const void* source =
            vcall<const void*>(innerEvent(m_pCurrentEvent), 0x58);
        if (!source || !isPedEntity(source))
            return;
        // CPedGroups::GetPedsGroup inlined in the original.
        CPedGroup* group =
            static_cast<CPedGroup*>(ext_GetPedsGroup(source));
        if (!group || members(group)[7] != player)
            return;
    }
    deleteObj(m_pCurrentEvent);
    m_pCurrentEvent = nullptr;
    deleteObj(m_pEventResponseTaskAllocator);
    m_pEventResponseTaskAllocator = nullptr;
    FlushTasks(m_pedTaskPairs, nullptr);
    FlushTasks(m_secondaryPedTaskPairs, nullptr);
}

void CPedGroupIntelligence::FlushTasks(CPedTaskPair* pairs, CPed* ped) {
    for (int32 i = 0; i < 8; i++) {
        if (ped && pairs[i].m_pPed != ped)
            continue;
        deleteObj(pairs[i].m_pTask);
        pairs[i].m_pTask = nullptr;
    }
}

void CPedGroupIntelligence::Process() {
    ProcessIgnorePlayerGroup();

    if (m_pCurrentEvent && !m_pPrimaryTaskAllocator &&
        (!IsGroupResponding() || !IsCurrentEventValid())) {
        deleteObj(m_pCurrentEvent);
        m_pCurrentEvent = nullptr;
        deleteObj(m_pEventResponseTaskAllocator);
        m_pEventResponseTaskAllocator = nullptr;
    }

    bool membershipChanged = false;
    for (int32 i = 0; i < 8; i++) {
        CPed* member = members(m_pPedGroup)[i];
        if (member == m_pedTaskPairs[i].m_pPed)
            continue;
        m_pedTaskPairs[i].m_pPed = member;
        m_secondaryPedTaskPairs[i].m_pPed = member;
        m_defaultPedTaskPairs[i].m_pPed = member;
        membershipChanged = true;
    }

    if (membershipChanged && m_pPrimaryTaskAllocator) {
        vcall<void>(m_pPrimaryTaskAllocator, 0x10, this);
    } else if (membershipChanged) {
        FlushTasks(m_defaultPedTaskPairs, nullptr);
        allocateDefault(m_pDefaultTaskAllocator, m_pPedGroup, nullptr);
        ComputeScriptCommandTasks();
        if (m_pCurrentEvent) {
            if (m_pEventResponseTaskAllocator) {
                FlushTasks(m_pedTaskPairs, nullptr);
                vcall<void>(m_pEventResponseTaskAllocator, 0x10, this);
            } else {
                FlushTasks(m_pedTaskPairs, nullptr);
                FlushTasks(m_secondaryPedTaskPairs, nullptr);
                m_pEventResponseTaskAllocator =
                    static_cast<CTaskAllocator*>(
                        ext_ComputeEventResponseTasks(m_pCurrentEvent,
                                                      m_pPedGroup));
            }
        }
    }

    CEventGroupEvent* reAddEvent = nullptr;
    if (m_pHighestPriorityEvent) {
        bool promote = false;
        if (!m_pCurrentEvent) {
            promote = true;
        } else if (vcall<int32>(innerEvent(m_pHighestPriorityEvent),
                                0x10) ==
                       vcall<int32>(innerEvent(m_pCurrentEvent), 0x10) &&
                   !vcall<bool>(innerEvent(m_pHighestPriorityEvent),
                                0x80)) {
            // Same type, cannot interrupt: fall through to the
            // re-add check below (which also fails).
        } else if (ext_BaseEventTakesPriority(m_pHighestPriorityEvent,
                                              m_pCurrentEvent)) {
            promote = true;
        }
        if (promote) {
            deleteObj(m_pCurrentEvent);
            m_pCurrentEvent = m_pHighestPriorityEvent;
            m_pHighestPriorityEvent = nullptr;
            deleteObj(m_pEventResponseTaskAllocator);
            m_pEventResponseTaskAllocator = nullptr;
            FlushTasks(m_pedTaskPairs, nullptr);
            FlushTasks(m_secondaryPedTaskPairs, nullptr);
            m_pEventResponseTaskAllocator =
                static_cast<CTaskAllocator*>(ext_ComputeEventResponseTasks(
                    m_pCurrentEvent, m_pPedGroup));
        } else if (m_pCurrentEvent &&
                   vcall<int32>(innerEvent(m_pHighestPriorityEvent),
                                0x10) ==
                       vcall<int32>(innerEvent(m_pCurrentEvent), 0x10) &&
                   vcall<bool>(innerEvent(m_pHighestPriorityEvent),
                               0x80)) {
            reAddEvent = vcall<CEventGroupEvent*>(
                m_pHighestPriorityEvent, 0x28); // Clone
        }
    }

    if (m_pPrimaryTaskAllocator) {
        if (!vcall<bool>(m_pPrimaryTaskAllocator, 0x18, this)) {
            deleteObj(m_pPrimaryTaskAllocator);
            m_pPrimaryTaskAllocator = nullptr;
        }
    }
    if (m_pHighestPriorityEvent &&
        m_pHighestPriorityEvent != m_pCurrentEvent) {
        deleteObj(m_pHighestPriorityEvent);
        m_pHighestPriorityEvent = nullptr;
    }
    if (!m_pPrimaryTaskAllocator && m_pCurrentEvent &&
        m_pEventResponseTaskAllocator)
        vcall<bool>(m_pEventResponseTaskAllocator, 0x18, this);
    if (reAddEvent) {
        AddEvent(*reinterpret_cast<CEvent*>(reAddEvent));
        deleteObj(reAddEvent);
    }
}

void CPedGroupIntelligence::ComputeEventResponseTasks() {
    FlushTasks(m_pedTaskPairs, nullptr);
    FlushTasks(m_secondaryPedTaskPairs, nullptr);
    // Original tail-calls the handler; its allocator result
    // is returned in x0 but the signature is void (TERAMATI).
    ext_ComputeEventResponseTasks(m_pCurrentEvent, m_pPedGroup);
}
