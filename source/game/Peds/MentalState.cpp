// CMentalState::Process — reversed from the arm64
// disassembly at 0x5BB054 (416 bytes) of the locked target
// build (libGTASA.so SHA-256 12527bfd...c6af11, verified).
// Status: reversed, NOT yet verified on device.
//
// Externals (all already reversed elsewhere, TERAMATI via
// PLT/GOT relocations): CEventEditableResponse ctor C2
// 0x442208 / dtor D2 0x44C380 (the four events' inlined
// constructors are exactly base-ctor + vptr store),
// CEventGroup::Add(CEvent&, bool) 0x4409A4, and the
// vtables of CEventHealthLow / CEventHealthReallyLow /
// CEventLowAngerAtPlayer / CEventHighAngerAtPlayer, all
// reached here through their canonical headers.
//
// CPed/CVehicle fields are reached by raw offset (each
// noted) because Ped.h carries a stand-in CPedIntelligence
// that conflicts with the canonical PedIntelligence.h
// included via MentalState.h; offsets are TERAMATI from
// the disassembly and match Ped.h/Vehicle.h.

#include "MentalState.h"

#include "../Events/EventGroup.h"
#include "../Events/EventHealthLow.h"
#include "../Events/EventHealthReallyLow.h"
#include "../Events/EventHighAngerAtPlayer.h"
#include "../Events/EventLowAngerAtPlayer.h"

#include <cstddef>
#include <cstdint>

namespace {

template <typename T>
T fieldAt(const void* base, std::size_t offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + offset);
}

// Stack-construct the event and add it to the ped's event
// group with bPersistent=false, exactly as the original
// (base ctor call, vptr store, Add, base dtor call).
template <typename TEvent>
void addEvent(const CPed& ped) {
    TEvent event;
    // CPed::m_pPedIntelligence +0x538 (TERAMATI); the
    // event group is CPedIntelligence::m_eventGroup +0xC8.
    auto* intelligence = fieldAt<CPedIntelligence*>(&ped, 0x538);
    auto* group =
        reinterpret_cast<CEventGroup*>(intelligence->m_eventGroup);
    group->Add(event, false);
}

} // namespace

// 0x5BB054
void CMentalState::Process(const CPed& ped) {
    // m_iHealth = (uint16)(int32)ped.m_nHealth (+0x6AC);
    // fcvtzs truncates toward zero, strh truncates to 16
    // bits. The threshold comparisons below use the full
    // int32 value as unsigned (quirk TERAMATI).
    const int32 health = static_cast<int32>(fieldAt<float>(&ped, 0x6AC));
    m_iHealth = static_cast<uint16>(health);

    // CPed::m_nPedFlags +0x584, bit 8 = bInVehicle
    // (TERAMATI; loaded as one 64-bit word).
    bool inVehicle =
        (fieldAt<uint64>(&ped, 0x584) >> 8) & 1u;
    if (inVehicle) {
        // CPed::m_pMyVehicle +0x708; CVehicle::m_nHealth
        // +0x634. Only with a vehicle present is the flag
        // word re-read afterwards (quirk TERAMATI): with a
        // null vehicle the stale true value still selects
        // the in-car branch below.
        if (const void* vehicle = fieldAt<const void*>(&ped, 0x708)) {
            m_iCarHealth = static_cast<uint16>(
                static_cast<int32>(fieldAt<float>(vehicle, 0x634)));
            inVehicle = (fieldAt<uint64>(&ped, 0x584) >> 8) & 1u;
        }
    }

    if (inVehicle) {
        // Car-health crossings (all comparisons unsigned,
        // TERAMATI): ReallyLow when the car drops to <=299
        // from >=300, Low when it drops to 300..599 from
        // >=600. carHealth here is the stored uint16
        // reloaded, unlike the on-foot path.
        const uint32 lastCarHealth = m_iLastCarHealth;
        const uint32 carHealth = m_iCarHealth;
        if (lastCarHealth >= 600) {
            if (carHealth <= 299)
                addEvent<CEventHealthReallyLow>(ped);
            else if (carHealth <= 599)
                addEvent<CEventHealthLow>(ped);
        } else if (lastCarHealth >= 300 && carHealth <= 299) {
            addEvent<CEventHealthReallyLow>(ped);
        }
    } else {
        // On-foot crossings (unsigned, TERAMATI): ReallyLow
        // when health drops to <=9 from >=10, Low when it
        // drops to 10..49 from >=50. No Low event if last
        // health was already below 50.
        const uint32 lastHealth = m_iLastHealth;
        const uint32 currentHealth = static_cast<uint32>(health);
        if (lastHealth >= 50) {
            if (currentHealth <= 9)
                addEvent<CEventHealthReallyLow>(ped);
            else if (currentHealth <= 49)
                addEvent<CEventHealthLow>(ped);
        } else if (lastHealth >= 10 && currentHealth <= 9) {
            addEvent<CEventHealthReallyLow>(ped);
        }
    }

    // Anger crossings (unsigned, TERAMATI): High when anger
    // reaches >=7 from <=6, Low when it reaches 4..6 from
    // <=3. Once last anger is >=7 neither fires.
    const uint32 lastAnger = m_iLastAngerAtPlayer;
    const uint32 anger = m_iAngerAtPlayer;
    if (lastAnger <= 3) {
        if (anger >= 7)
            addEvent<CEventHighAngerAtPlayer>(ped);
        else if (anger >= 4)
            addEvent<CEventLowAngerAtPlayer>(ped);
    } else if (lastAnger <= 6 && anger >= 7) {
        addEvent<CEventHighAngerAtPlayer>(ped);
    }

    // m_angerTimer and m_bInCarLastTime are never touched
    // by this function (quirk TERAMATI).
    m_iLastHealth = m_iHealth;
    m_iLastCarHealth = m_iCarHealth;
    m_iLastAngerAtPlayer = m_iAngerAtPlayer;
}
