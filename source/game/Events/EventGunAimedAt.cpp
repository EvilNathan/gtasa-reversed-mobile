#include "EventGunAimedAt.h"

// CEventGunAimedAt reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x449524..0x449974
// and 0x44E0D8..0x44E1C8. Status: reversed, NOT yet verified on
// device.
//
// Quirks preserved (TERAMATI):
//  - TakesPriorityOver: a player aggressor beats other events
//    whose type is in mask bits {9, 36, 39, 41}, but the type is
//    first bounded to <= 39 (unsigned), so bit 41 is dead.
//    Type names for 9/36/39 are BELUM TERBUKTI. Everything else
//    falls back to priority >= (equal priority wins).
//  - AffectsPed calls GetActiveTask twice (null check, then an
//    unchecked dereference for the virtual slot-5 task type,
//    compared against 601; the task name is BELUM TERBUKTI),
//    and only checks the aggressor for null after that. A cop
//    ped (type 6) that is affected reports crime 22
//    (CRIME_TARGET_COP, name from Core/Wanted.h DWARF) with the
//    player ped as the criminal, whoever the aggressor is.
//  - ReportCriminalEvent only calls
//    CPedType::PoliceDontCareAboutCrimesAgainstPedType and
//    discards its result; it reports no crime itself.
//  - CloneEditable and the vehicle-occupants helper go through
//    the plain constructor, so editable-response fields reset
//    (task 200, facial -1, witnessed-first-hand true,
//    accumulated time 0) instead of being copied; a full event
//    pool makes operator new return nullptr and the constructor
//    then writes through it.
//  - AddGunAimedAtEventToVehicleOccupants re-reads the
//    passenger count byte after each non-null passenger (not
//    after a null slot), then adds the event for the driver.
//
// Deviation (INFERENSI): the original inlines the
// CEvent/CEventEditableResponse field initialisation in the
// constructor (accumulated time 0, not persistent, witnessed
// first hand, task 200, facial -1) and the empty base
// destructor; here the still-unreversed base constructor /
// destructor are called instead and are assumed to set the
// same fields.
//
// CPed/CVehicle/etc. stay opaque; fields are reached by offset
// and functions called through asm-labelled externals, like the
// other reversed classes. Field-name comments are INFERENSI
// unless they are DWARF members of CEventGunAimedAt itself;
// receiver types named by the mangled externals are TERAMATI.

namespace ext {

struct Vec3 {
    float x, y, z;
};

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CPed__IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv"); // 0x595400
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv");   // 0x59AFC8
void* CTaskManager__GetActiveTask(void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv"); // 0x64E274
void* CPedIntelligence__IsInSeeingRange(void*, const Vec3&)
    asm("_ZNK16CPedIntelligence15IsInSeeingRangeERK7CVector"); // 0x5BC8F8
void* CPedGroups__AreInSameGroup(void*, void*)
    asm("_ZN10CPedGroups14AreInSameGroupEPK4CPedS2_"); // 0x5B2BD4
void* CVehicle__IsPassenger(void*, void*)
    asm("_ZNK8CVehicle11IsPassengerEPK4CPed"); // 0x6A8740
void* FindPlayerPed(int32) asm("_Z13FindPlayerPedi"); // 0x4EFAE0
void* CCrime__ReportCrime(int32, void*, void*)
    asm("_ZN6CCrime11ReportCrimeE10eCrimeTypeP7CEntityP4CPed"); // 0x4C9E00
void* CPedType__PoliceDontCareAboutCrimesAgainstPedType(int32)
    asm("_ZN8CPedType39PoliceDontCareAboutCrimesAgainstPedTypeEi"); // 0x5C0B90
void* CEventGroup__Add(void*, CEvent&, bool)
    asm("_ZN11CEventGroup3AddER6CEventb"); // 0x4409A4

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

char* at(void* base, int offset) {
    return static_cast<char*>(base) + offset;
}

// INFERENSI: ped+0x538 = m_pPedIntelligence (receiver type
// TERAMATI from the mangled names), with the CTaskManager at
// intelligence+0x08 and the CEventGroup at intelligence+0xC8.
void* PedIntelligence(const void* ped) {
    return field<void*>(ped, 0x538);
}

void AddEventToPed(CPed* ped, CPed* aggressorPed) {
    CEventGunAimedAt event(aggressorPed);
    ext::CEventGroup__Add(at(PedIntelligence(ped), 0xC8), event,
                          false);
    // Stack event destroyed here, as in the original.
}

} // namespace

// 0x449524
CEventGunAimedAt::CEventGunAimedAt(CPed* aggressorPed)
    : m_pAggressorPed(aggressorPed) {
    if (m_pAggressorPed)
        ext::CEntity__RegisterReference(
            m_pAggressorPed,
            reinterpret_cast<void**>(&m_pAggressorPed));
}

// D1/D2 0x449560; D0 0x449588 additionally runs the inlined
// CEvent::operator delete pool free, which the compiler-emitted
// deleting destructor does through the inherited operator delete.
CEventGunAimedAt::~CEventGunAimedAt() {
    if (m_pAggressorPed)
        ext::CEntity__CleanUpOldReference(
            m_pAggressorPed,
            reinterpret_cast<void**>(&m_pAggressorPed));
}

// 0x44E0D8
int32 CEventGunAimedAt::GetEventType() const { return 31; }

// 0x44E0E0
int32 CEventGunAimedAt::GetEventPriority() const { return 50; }

// 0x44E0E8
int32 CEventGunAimedAt::GetLifeTime() const { return 0; }

// 0x44E0F8 — plain re-construction, see quirk note above.
CEvent* CEventGunAimedAt::CloneEditable() const {
    return new CEventGunAimedAt(m_pAggressorPed);
}

// 0x4496C4
bool CEventGunAimedAt::AffectsPed(CPed* ped) const {
    if (ext::CPed__IsPlayer(ped))
        return false;
    // GetActiveTask twice, second result dereferenced unchecked
    // (quirk TERAMATI); virtual slot 5 = task type (INFERENSI).
    if (ext::CTaskManager__GetActiveTask(
            at(PedIntelligence(ped), 0x08))) {
        void* task = ext::CTaskManager__GetActiveTask(
            at(PedIntelligence(ped), 0x08));
        void** vtable = *reinterpret_cast<void***>(task);
        auto getTaskType =
            reinterpret_cast<int32 (*)(void*)>(vtable[5]);
        if (getTaskType(task) == 601)
            return false;
    }
    if (!m_pAggressorPed)
        return false;
    // Aggressor position: matrix translation at m_pMat+0x30
    // when a matrix is allocated, else the simple transform at
    // +0x08 (INFERENSI field names, offsets TERAMATI).
    const void* matrix = field<const void*>(m_pAggressorPed, 0x18);
    const ext::Vec3& aggressorPos =
        matrix ? field<ext::Vec3>(matrix, 0x30)
               : field<ext::Vec3>(m_pAggressorPed, 0x08);
    if (!ext::CPedIntelligence__IsInSeeingRange(
            PedIntelligence(ped), aggressorPos))
        return false;
    if (!ext::CPed__IsAlive(ped))
        return false;
    if (ext::CPedGroups__AreInSameGroup(ped, m_pAggressorPed))
        return false;
    // INFERENSI: +0x585 bit 0 = in vehicle, +0x708 = m_pVehicle,
    // vehicle+0x5A0 = m_pDriver.
    if ((field<uint8>(ped, 0x585) & 1) &&
        field<const void*>(ped, 0x708)) {
        const void* vehicle = field<const void*>(ped, 0x708);
        if (ext::CVehicle__IsPassenger(const_cast<void*>(vehicle),
                                       ped) &&
            field<const void*>(vehicle, 0x5A0))
            return false;
    }
    // INFERENSI: +0x720 = m_nPedType (6 = cop). Crime 22 is
    // reported against the player ped regardless of aggressor
    // (quirk TERAMATI).
    if (field<int32>(ped, 0x720) == 6)
        ext::CCrime__ReportCrime(22, ped, ext::FindPlayerPed(-1));
    return true;
}

// 0x44990C
bool CEventGunAimedAt::IsCriminalEvent() const {
    return m_pAggressorPed && ext::CPed__IsPlayer(m_pAggressorPed);
}

// 0x449938 — result of the call is discarded (quirk TERAMATI).
void CEventGunAimedAt::ReportCriminalEvent(CPed* ped) const {
    if (IsCriminalEvent())
        ext::CPedType__PoliceDontCareAboutCrimesAgainstPedType(
            field<int32>(ped, 0x720));
}

// 0x44E0F0
CEntity* CEventGunAimedAt::GetSourceEntity() const {
    return reinterpret_cast<CEntity*>(m_pAggressorPed);
}

// 0x449610
bool CEventGunAimedAt::TakesPriorityOver(const CEvent& other) const {
    if (m_pAggressorPed && ext::CPed__IsPlayer(m_pAggressorPed) &&
        other.GetSourceEntity() !=
            reinterpret_cast<CEntity*>(m_pAggressorPed)) {
        const int32 type = other.GetEventType();
        // Mask bits {9, 36, 39, 41}; the <= 39 bound makes bit
        // 41 unreachable (quirk TERAMATI).
        if (static_cast<uint32>(type) <= 39 &&
            ((uint64(1) << type) & uint64(0x29000000200ull)))
            return true;
    }
    return GetEventPriority() >= other.GetEventPriority();
}

// 0x4497BC
void CEventGunAimedAt::AddGunAimedAtEventToVehicleOccupants(
    const CVehicle& vehicle, CPed* aggressorPed) {
    // INFERENSI: vehicle+0x5A8 = passenger array, +0x5EC =
    // passenger count byte, +0x5A0 = m_pDriver.
    uint8 count = field<uint8>(&vehicle, 0x5EC);
    for (int64 i = 0; i < count; ++i) {
        CPed* passenger = field<CPed*>(
            &vehicle, 0x5A8 + static_cast<int>(i) * 8);
        if (!passenger)
            continue;
        AddEventToPed(passenger, aggressorPed);
        count = field<uint8>(&vehicle, 0x5EC); // re-read (quirk)
    }
    if (CPed* driver = field<CPed*>(&vehicle, 0x5A0))
        AddEventToPed(driver, aggressorPed);
}
