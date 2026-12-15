#include "EventSexyPed.h"

#include <cstddef>
#include <cstdint>

// CEventSexyPed reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x4475E0..0x447818
// and 0x44D924..0x44DA14. Status: reversed, NOT yet verified
// on device. TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// AffectsPed gate order (TERAMATI):
//   1. ped not alive (IsAlive bit 0 clear) -> false. ped
//      itself is never null-checked.
//   2. m_pSexyPed null -> true (the ped IsAlive result is
//      returned as-is, quirk); sexy ped not alive -> false.
//   3. If g_ikChainMan.IsLooking(ped) (low byte only) and
//      GetLookAtEntity(ped) == m_pSexyPed -> false.
//   4. Both peds must have an active task of type 1202, 1215
//      or 1203 (searched in that order on the task manager at
//      ped-intelligence+0x08, intelligence at ped+0x538, both
//      dereferenced unchecked); if either has none -> true
//      (quirk: no partner task on either side still affects).
//   5. Return GetTaskType() (vtable slot 5, +0x28) of the two
//      found tasks differing; equal types -> false (quirk).
// 1215 is CTaskComplexBeInCouple (TERAMATI in its TU); the
// names of 1202/1203 are BELUM TERBUKTI here, only the ids
// and search order are. ped == m_pSexyPed is not special-cased
// beyond gates 3/5.
//
// CloneEditable goes through the plain ctor (editable fields
// reset); a full event pool makes CEvent::operator new return
// nullptr and the inlined ctor then writes through it (same
// pattern as CEventDeadPed).

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger); CPed stays opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
// Result tested by bit 0 only (tbz w0, #0, TERAMATI).
void* CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
extern char g_ikChainMan[] asm("g_ikChainMan"); // 0xC98340
// Return masked to the low byte by the caller (TERAMATI).
uint8 IKChainManager__IsLooking(void*, CPed*)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed"); // 0x5D3808
CEntity* IKChainManager__GetLookAtEntity(void*, CPed*)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed"); // 0x5D3B04
void* CTaskManager__FindActiveTaskByType(const void*, int32)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi"); // 0x64E348

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

bool bit0(void* p) {
    return (reinterpret_cast<uintptr_t>(p) & 1) != 0;
}

// Task manager at ped-intelligence (+0x538) + 0x08.
const void* TaskManagerOf(const CPed* ped) {
    return field<const char*>(ped, 0x538) + 0x08;
}

void* FindPartnerTask(const CPed* ped) {
    const void* tm = TaskManagerOf(ped);
    void* task = ext::CTaskManager__FindActiveTaskByType(tm, 1202);
    if (!task)
        task = ext::CTaskManager__FindActiveTaskByType(tm, 1215);
    if (!task)
        task = ext::CTaskManager__FindActiveTaskByType(tm, 1203);
    return task;
}

// CTask::GetTaskType, vtable slot 5 (+0x28).
int32 TaskTypeOf(void* task) {
    using Fn = int32 (*)(void*);
    const void* const* vtable = field<const void* const*>(task, 0);
    return reinterpret_cast<Fn>(
        reinterpret_cast<uintptr_t>(vtable[5]))(task);
}

} // namespace

CEventSexyPed::CEventSexyPed(CPed* pSexyPed)
    : m_pSexyPed(pSexyPed) {
    if (m_pSexyPed)
        ext::CEntity__RegisterReference(m_pSexyPed, &m_pSexyPed);
}

CEventSexyPed::~CEventSexyPed() {
    if (m_pSexyPed)
        ext::CEntity__CleanUpOldReference(m_pSexyPed, &m_pSexyPed);
}

int32 CEventSexyPed::GetEventType() const { return 20; }

int32 CEventSexyPed::GetEventPriority() const { return 4; }

int32 CEventSexyPed::GetLifeTime() const { return 0; }

CEvent* CEventSexyPed::CloneEditable() const {
    return new CEventSexyPed(m_pSexyPed);
}

CEntity* CEventSexyPed::GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pSexyPed);
}

bool CEventSexyPed::AffectsPed(CPed* ped) const {
    if (!bit0(ext::CPed__IsAlive(ped)))
        return false;
    if (!m_pSexyPed)
        return true; // raw IsAlive result there (quirk)
    if (!bit0(ext::CPed__IsAlive(m_pSexyPed)))
        return false;
    if (ext::IKChainManager__IsLooking(ext::g_ikChainMan, ped) &&
        ext::IKChainManager__GetLookAtEntity(ext::g_ikChainMan,
                                             ped) ==
            reinterpret_cast<CEntity*>(m_pSexyPed))
        return false;

    void* pedTask = FindPartnerTask(ped);
    if (!pedTask)
        return true;
    void* sexyTask = FindPartnerTask(m_pSexyPed);
    if (!sexyTask)
        return true;
    return TaskTypeOf(pedTask) != TaskTypeOf(sexyTask);
}
