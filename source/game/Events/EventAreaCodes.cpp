#include "EventAreaCodes.h"

#include <cstddef>
#include <cstdint>

// CEventAreaCodes reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x44BAFC..0x44BD18,
// 0x44C330..0x44C354, 0x44C5F8 and 0x44EE7C..0x44EF50.
// Status: reversed, NOT yet verified on device. TERAMATI
// unless marked INFERENSI / BELUM TERBUKTI.
//
// AffectsPed gate order (TERAMATI):
//   1. m_pTargetPed null -> false. ped itself is never
//      null-checked; its intelligence (+0x538) is dereferenced
//      unchecked for the task manager at intelligence+0x08.
//   2. FindActiveTaskByType(1000) on ped's task manager. No
//      such task -> false; the 1101 lookup is NOT tried then
//      (quirk). Task target is the pointer at task+0x20
//      (m_pTargetPed of CTaskComplexKillPedOnFoot, type 1000,
//      and of CTaskComplexArrestPed, type 1101; both TERAMATI
//      in their TUs).
//   3. If the 1000 task's target is not m_pTargetPed, try
//      FindActiveTaskByType(1101): a found task replaces the
//      candidate target, a missing one leaves the wrong 1000
//      target in place (quirk, same false result either way).
//      Candidate != m_pTargetPed -> false.
//   4. m_pTargetPed's intelligence FindTaskByType(932)
//      (CTaskComplexGotoDoorAndOpen, TERAMATI in its TU)
//      found -> true at once, before any area/alive check.
//   5. Area pointers at ped+0x6F8 / m_pTargetPed+0x6F8 with
//      the area code byte at +0x4B (names INFERENSI, as in
//      TaskComplexKillPedOnFoot; Ped.h calls +0x6F8
//      m_pEntityStandingOn): both present and codes equal
//      -> false.
//   6. IsAlive(m_pTargetPed) then IsAlive(ped), bit 0 only
//      (tbz w0, #0); either dead -> false.
//   7. ped area present with code 13 -> false; then target
//      area absent or code != 13 -> true, code 13 -> false.
//      What area 13 is: BELUM TERBUKTI.
// Clone goes through the plain ctor (base fields reset); a
// full event pool makes CEvent::operator new return nullptr
// and the inlined ctor then writes through it (same pattern
// as CEventSexyPed).

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger); CPed stays opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CTaskManager__FindActiveTaskByType(const void*, int32)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi"); // 0x64E348
void* CPedIntelligence__FindTaskByType(const void*, int32)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi"); // 0x5BC444
// Result tested by bit 0 only (tbz w0, #0, TERAMATI).
void* CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
// Static; result tested by bit 0 only (TERAMATI).
void* CEventHandler__IsTemporaryEvent(const CEvent&)
    asm("_ZN13CEventHandler16IsTemporaryEventERK6CEvent"); // 0x450428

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

// Area code byte, or -1 when the ped has no area pointer.
int32 AreaCodeOf(const CPed* ped) {
    const void* area = field<const void*>(ped, 0x6F8);
    if (!area)
        return -1;
    return field<uint8>(area, 0x4B);
}

} // namespace

CEventAreaCodes::CEventAreaCodes(CPed* pTargetPed)
    : m_pTargetPed(pTargetPed) {
    if (m_pTargetPed)
        ext::CEntity__RegisterReference(m_pTargetPed, &m_pTargetPed);
}

CEventAreaCodes::~CEventAreaCodes() {
    if (m_pTargetPed)
        ext::CEntity__CleanUpOldReference(m_pTargetPed, &m_pTargetPed);
}

int32 CEventAreaCodes::GetEventType() const { return 67; }

int32 CEventAreaCodes::GetEventPriority() const { return 55; }

int32 CEventAreaCodes::GetLifeTime() const { return 0; }

CEvent* CEventAreaCodes::Clone() const {
    return new CEventAreaCodes(m_pTargetPed);
}

bool CEventAreaCodes::AffectsPed(CPed* ped) const {
    if (!m_pTargetPed)
        return false;

    const void* taskManager = field<const char*>(ped, 0x538) + 0x08;
    void* candidate = nullptr;
    if (void* task =
            ext::CTaskManager__FindActiveTaskByType(taskManager, 1000)) {
        candidate = field<void*>(task, 0x20);
        if (candidate != m_pTargetPed) {
            if (void* arrest = ext::CTaskManager__FindActiveTaskByType(
                    taskManager, 1101))
                candidate = field<void*>(arrest, 0x20);
        }
    }
    if (candidate != m_pTargetPed)
        return false;

    if (ext::CPedIntelligence__FindTaskByType(
            field<const void*>(m_pTargetPed, 0x538), 932))
        return true;

    const int32 pedCode = AreaCodeOf(ped);
    const int32 targetCode = AreaCodeOf(m_pTargetPed);
    if (pedCode >= 0 && targetCode >= 0 && pedCode == targetCode)
        return false;
    if (!bit0(ext::CPed__IsAlive(m_pTargetPed)))
        return false;
    if (!bit0(ext::CPed__IsAlive(ped)))
        return false;
    // Area pointers are reloaded here in the original.
    if (AreaCodeOf(ped) == 13)
        return false;
    return AreaCodeOf(m_pTargetPed) != 13;
}

bool CEventAreaCodes::TakesPriorityOver(const CEvent& other) const {
    if (bit0(ext::CEventHandler__IsTemporaryEvent(other)))
        return true;
    return GetEventPriority() >= other.GetEventPriority();
}
