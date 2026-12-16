#include "EventVehicleToSteal.h"

#include <cstdint>

// CEventVehicleToSteal reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...c6af11), disassembly
// 0x447F60..0x448124 and 0x44DDAC..0x44DE8C. Status:
// reversed, NOT yet verified on device. TERAMATI unless
// marked INFERENSI / BELUM TERBUKTI.
//
// AffectsPed gate chain (TERAMATI, in order):
//  - ped not alive (CPed::IsAlive tested by bit 0 only) or
//    m_pVehicle null -> false; ped is never null-checked.
//  - The player's task manager (FindPlayerPed(-1) intelligence
//    +0x538, task manager at +0x08; INFERENSI names from the
//    reversed Ped.h) is searched for a type-701 task in slot 3
//    (CTaskManager::FindTaskByType(3, 701); 701 = enter car as
//    driver, INFERENSI). If found and its +0x18 field is
//    non-null -> false (field name BELUM TERBUKTI).
//  - FindPlayerPed(-1) is called a second time (quirk): if
//    m_pVehicle is the player's vehicle (player +0x708,
//    m_pMyVehicle INFERENSI), then being on a mission
//    (CTheScripts::IsPlayerOnAMission, low byte only) -> false,
//    and bit 5 of the low byte at CPad::GetPad(0)+0x110
//    (DisablePlayerControls, INFERENSI name from the reversed
//    Pad.h) -> false. Otherwise it falls through to the ped
//    type check below instead of returning true (quirk).
//  - Ped type (ped +0x720, m_nPedType INFERENSI) 6: affects
//    iff m_pVehicle == ped's vehicle (+0x708). Type 20: the
//    exact inverse, affects iff they differ. Any other type
//    -> false. (What types 6/20 mean is BELUM TERBUKTI here;
//    the literals are TERAMATI.)
//
// Clone goes through the plain ctor (accumulated time and
// persistent flag reset, reference re-registered); a full
// event pool makes CEvent::operator new return nullptr and
// the inlined ctor then writes through it (same pattern as
// the sibling events).

namespace ext {

// Asm-labelled externals, original mangled names. All already
// reversed elsewhere (ledger) except FindPlayerPed (unmapped);
// CPed/CVehicle stay opaque in this TU.
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
// Result tested by bit 0 only (tbz w0, #0, TERAMATI).
uintptr_t CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi");            // 0x4EFAE0
void* CTaskManager__FindTaskByType(const void*, int32, int32)
    asm("_ZNK12CTaskManager14FindTaskByTypeEii"); // 0x64E55C
// Result tested by low byte only (and w8, w0, #0xff, TERAMATI).
uintptr_t CTheScripts__IsPlayerOnAMission()
    asm("_ZN11CTheScripts18IsPlayerOnAMissionEv"); // 0x3F4158
void* CPad__GetPad(int32) asm("_ZN4CPad6GetPadEi"); // 0x4DB628

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

} // namespace

CEventVehicleToSteal::CEventVehicleToSteal(CVehicle* pVehicle)
    : m_pVehicle(pVehicle) {
    if (m_pVehicle)
        ext::CEntity__RegisterReference(m_pVehicle, &m_pVehicle);
}

CEventVehicleToSteal::~CEventVehicleToSteal() {
    if (m_pVehicle)
        ext::CEntity__CleanUpOldReference(m_pVehicle, &m_pVehicle);
}

int32 CEventVehicleToSteal::GetEventType() const { return 28; }

int32 CEventVehicleToSteal::GetEventPriority() const { return 7; }

int32 CEventVehicleToSteal::GetLifeTime() const { return 0; }

CEvent* CEventVehicleToSteal::Clone() const {
    return new CEventVehicleToSteal(m_pVehicle);
}

bool CEventVehicleToSteal::AffectsPed(CPed* ped) const {
    if ((ext::CPed__IsAlive(ped) & 1) == 0)
        return false;
    if (!m_pVehicle)
        return false;

    const void* player = ext::FindPlayerPed(-1);
    const void* taskManager =
        static_cast<const char*>(field<const void*>(player, 0x538)) +
        0x08;
    const void* task =
        ext::CTaskManager__FindTaskByType(taskManager, 3, 701);
    if (task && field<const void*>(task, 0x18))
        return false;

    // Second FindPlayerPed(-1) call (quirk TERAMATI).
    if (m_pVehicle ==
        field<const void*>(ext::FindPlayerPed(-1), 0x708)) {
        if ((ext::CTheScripts__IsPlayerOnAMission() & 0xFF) != 0)
            return false;
        const void* pad = ext::CPad__GetPad(0);
        if (field<uint8>(pad, 0x110) & 0x20)
            return false;
        // Falls through to the ped-type check (quirk TERAMATI).
    }

    const int32 pedType = field<int32>(ped, 0x720);
    if (pedType == 6)
        return m_pVehicle == field<const void*>(ped, 0x708);
    if (pedType != 20)
        return false;
    return field<const void*>(ped, 0x708) != m_pVehicle;
}
