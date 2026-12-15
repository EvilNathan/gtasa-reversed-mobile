// CEventFireNearby reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x44B464..0x44B534,
// 0x44C380 and 0x44EBA0..0x44EC6C. Status: reversed, NOT yet
// verified on device. TERAMATI unless marked INFERENSI /
// BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed never looks at m_vFirePos or at any distance:
//    a ped anywhere on the map is affected as long as it is
//    alive and not already running task type 604
//    (CTaskComplexExtinguishFires, INFERENSI name). A dead ped
//    already extinguishing fires and a live one doing so are
//    both rejected by the task check, which runs first, so
//    IsAlive is not even called for them.
//  - TakesPriorityOver returns true unconditionally, even
//    against itself or a higher-priority event.
//  - CloneEditable goes through the plain constructor, so the
//    editable-response fields reset (task 200, facial -1,
//    witnessed-first-hand true, accumulated time 0) instead of
//    being copied; a full event pool makes operator new return
//    nullptr and the constructor then writes through it.
//
// CPed stays opaque; the intelligence pointer is reached by
// offset and functions are called through asm-labelled
// externals, like the other reversed classes. The +0x538 /
// +0x08 field names are INFERENSI (m_pPedIntelligence, then
// the CTaskManager subobject inside it; cf. Peds/Ped.h).

#include "EventFireNearby.h"

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CTaskManager__FindActiveTaskByType(const void*, int32)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi"); // 0x64E348
bool CPed__IsAlive(const CPed*)
    asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8, tail-called as-is

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

} // namespace

// 0x44B464 — base fields as inlined there: accumulated time 0,
// not persistent, witnessed first hand, task 200, facial -1
// (all from the CEvent/CEventEditableResponse constructors).
// m_vFirePos is stored at +0x14, in the base's tail padding.
CEventFireNearby::CEventFireNearby(const CVector& firePos)
    : m_vFirePos(firePos) {}

// D1/D2 0x44C380 is the shared empty body; D0 0x44B498
// additionally runs the inlined CEvent::operator delete pool
// free, which the compiler-emitted deleting destructor does
// through the inherited operator delete.
CEventFireNearby::~CEventFireNearby() = default;

// 0x44EBA0
int32 CEventFireNearby::GetEventType() const { return 59; }

// 0x44EBA8
int32 CEventFireNearby::GetEventPriority() const { return 17; }

// 0x44EBB0
int32 CEventFireNearby::GetLifeTime() const { return 0; }

// 0x44EBB8 — plain re-construction, see quirk note above.
CEvent* CEventFireNearby::CloneEditable() const {
    return new CEventFireNearby(m_vFirePos);
}

// 0x44B4E8
bool CEventFireNearby::AffectsPed(CPed* ped) const {
    // INFERENSI: ped +0x538 = m_pPedIntelligence, task manager
    // at intelligence +0x08. Neither pointer is null-checked
    // (TERAMATI). Already extinguishing fires: unaffected,
    // and IsAlive is not reached.
    const void* taskManager = field<const char*>(ped, 0x538) + 0x08;
    if (ext::CTaskManager__FindActiveTaskByType(taskManager, 604))
        return false;
    return ext::CPed__IsAlive(ped);
}

// 0x44B52C — unconditional, the other event is not read.
bool CEventFireNearby::TakesPriorityOver(const CEvent&) const {
    return true;
}
