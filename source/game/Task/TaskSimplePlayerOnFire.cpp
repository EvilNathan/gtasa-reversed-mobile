// CTaskSimplePlayerOnFire — see TaskSimplePlayerOnFire.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x5F67E0..0x5F6A80 and 0x5FC8EC..0x5FC9EC of the locked
// target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names from the reversed
// headers noted, INFERENSI where the owning class is not
// reversed yet):
//   CPed: +0x66 physical-flags byte (bit 3 of the byte =
//     bNotDamagedByFlames, bit 19; Peds/Ped.h), +0x538
//     m_pPedIntelligence (its +0xC8 is the CEventGroup),
//     +0x584 ped-flags qword (bit 8 = bInVehicle, read for
//     the damage event's witnessedInVehicle), +0x900 m_pFire,
//     +0x908 FireDamageMultiplier.
//   CFire: +0x18 m_pEntityStartedFire (Core/FireManager.h).
//   CWorld::Players[0]: +0x00 pPed, +0x18A FireProof
//     (Core/PlayerInfo.h); only element 0 is ever read.

#include "TaskSimplePlayerOnFire.h"

#include "../Core/Timer.h"         // CTimer statics
#include "../Events/EventDamage.h" // CEventDamage (0x50),
                                   // CPedDamageResponse (0xC)

#include <cstddef>
#include <cstdlib>
#include <cstring>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void* ExtGetTaskSwim(const void* intelligence)
    asm("_ZNK16CPedIntelligence11GetTaskSwimEv");
void ExtExtinguish(void* fire) asm("_ZN5CFire10ExtinguishEv");
void ExtDamageCalcCtor(void* self, const void* inflictor,
                       float damage, int32 weapon, int32 piece,
                       bool jumpedOutOfMovingCar)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf"
        "11eWeaponType14ePedPieceTypesb");
void ExtComputeDamageResponse(void* self, void* ped,
                              void* response, bool speak)
    asm("_ZN28CPedDamageResponseCalculator"
        "21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void ExtDamageCalcDtor(void* self)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
uint8 ExtPedsOnFire() asm("_ZN13CLocalisation10PedsOnFireEv");
int16 ExtSay(void* ped, uint16 event, uint32 arg, float volume,
             uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtEventDamageCtor(void* self, void* inflictor,
                        uint32 damageTime, int32 weapon,
                        int32 piece, uint8 hitDir, bool jumped,
                        bool witnessed)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType"
        "14ePedPieceTypeshbb");
void ExtEventDamageDtor(void* self)
    asm("_ZN12CEventDamageD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern char worldPlayers[] asm("_ZN6CWorld7PlayersE");
} // extern "C"

// Scream (event 346, volume 0.1) only when the localisation
// allows peds on fire (TERAMATI; both call sites identical).
void ScreamIfAllowed(CPed* ped) {
    if (ExtPedsOnFire())
        ExtSay(ped, 346, 0, 0.1f, 0, 0, 0);
}

} // namespace

const int32 CTaskSimplePlayerOnFire::ms_iOnFireTime = 5000;

// 0x5F67E0. Timer zeroed (start/duration one str, active/
// stopped one strh), m_bAddedDamageEvent false; padding
// 0x1D..0x1F untouched (quirk, TERAMATI).
CTaskSimplePlayerOnFire::CTaskSimplePlayerOnFire() {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    m_bAddedDamageEvent = false;
}

// 0x5F681C. Tail-calls CTaskSimple::~CTaskSimple (TERAMATI);
// the implicit base dtor call is that call.
CTaskSimplePlayerOnFire::~CTaskSimplePlayerOnFire() = default;

// 0x5FC8EC. Fresh ctor; nothing copied (quirk, TERAMATI).
CTask* CTaskSimplePlayerOnFire::Clone() const {
    return new CTaskSimplePlayerOnFire();
}

// 0x5FC934.
int32 CTaskSimplePlayerOnFire::GetTaskType() const { return 255; }

// 0x5FC93C. Always false, arguments ignored (TERAMATI).
bool CTaskSimplePlayerOnFire::MakeAbortable(CPed* /*ped*/,
                                            int32 /*priority*/,
                                            const CEvent* /*event*/) {
    return false;
}

// 0x5F6844.
bool CTaskSimplePlayerOnFire::ProcessPed(CPed* ped) {
    if (!m_timer.m_bIsActive) {
        // Arm the timer (duration is the immediate 5000 in the
        // original, not a load of ms_iOnFireTime; TERAMATI),
        // then fall through to the same checks below.
        m_timer.m_iStartTime =
            static_cast<int32>(CTimer::m_snTimeInMilliseconds);
        m_timer.m_iDuration = ms_iOnFireTime;
        m_timer.m_bIsActive = 1;
    }
    if (!At<void*>(ped, 0x900)) // m_pFire
        return true;

    // CTaskTimer out-of-time, inlined: a stopped timer restarts
    // from now (stopped cleared); expiry is the unsigned
    // compare start+duration <= now (TERAMATI).
    uint32 start;
    uint32 now;
    if (m_timer.m_bIsStopped) {
        now = CTimer::m_snTimeInMilliseconds;
        m_timer.m_bIsStopped = 0;
        start = now;
        m_timer.m_iStartTime = static_cast<int32>(now);
    } else {
        start = static_cast<uint32>(m_timer.m_iStartTime);
        now = CTimer::m_snTimeInMilliseconds;
    }
    if (start + static_cast<uint32>(m_timer.m_iDuration) <= now ||
        ExtGetTaskSwim(At<void*>(ped, 0x538))) {
        // Expired, or swimming: put the fire out and finish.
        // The fire pointer is re-read from the ped here
        // (TERAMATI).
        ExtExtinguish(At<void*>(ped, 0x900));
        return true;
    }

    // Fireproof player: no damage, but the task does not
    // finish and the fire is left burning (quirk, TERAMATI).
    // Only Players[0] is checked.
    if (At<void*>(worldPlayers, 0) == ped &&
        At<uint8>(worldPlayers, 0x18A)) // FireProof
        return false;

    CPedDamageResponse response{};
    // bNotDamagedByFlames skips the calculation entirely; the
    // zeroed response then reads as not killed (TERAMATI).
    if (!(At<uint8>(ped, 0x66) & 0x8)) {
        void* fire = At<void*>(ped, 0x900);
        void* inflictor =
            fire ? At<void*>(fire, 0x18) : nullptr;
        // ((FireDamageMultiplier * 500) * timeStep) / 1000,
        // op order TERAMATI. Weapon 37 (flamethrower, name
        // INFERENSI from Weapons/Weapon.h), hit zone 3.
        const float damage = At<float>(ped, 0x908) * 500.0f *
                             CTimer::ms_fTimeStep / 1000.0f;
        alignas(8) char calculator[0x18]; // DWARF size 0x18
        ExtDamageCalcCtor(calculator, inflictor, damage, 37, 3,
                          false);
        ExtComputeDamageResponse(calculator, ped, &response,
                                 false);
        ExtDamageCalcDtor(calculator);
        if (response.m_bKilled) {
            // Already added once: finish silently (quirk,
            // TERAMATI).
            if (m_bAddedDamageEvent)
                return true;
            ScreamIfAllowed(ped);
            alignas(8) char event[sizeof(CEventDamage)];
            const bool witnessed =
                (At<uint64>(ped, 0x584) >> 8) & 0x1;
            // Inflictor is nullptr here even though the
            // calculator got the fire's starter (quirk,
            // TERAMATI).
            ExtEventDamageCtor(
                event, nullptr, CTimer::m_snTimeInMilliseconds,
                37, 3, 0, false, witnessed);
            // Response copied into event+0x40
            // (m_pedDamageResponse, TERAMATI).
            std::memcpy(event + 0x40, &response, sizeof(response));
            ExtEventGroupAdd(
                static_cast<char*>(At<void*>(ped, 0x538)) + 0xC8,
                event, false);
            m_bAddedDamageEvent = true;
            ExtEventDamageDtor(event);
            return false;
        }
    }
    ScreamIfAllowed(ped);
    return false;
}

// 0x5FC944. Saves only the task type (virtual GetTaskType,
// called twice on success and three times on the error path;
// TERAMATI).
void CTaskSimplePlayerOnFire::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(int32));
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, static_cast<int32>(sizeof(int32)));
    std::free(buf);
    if (GetTaskType() != 255)
        ExtClassSerializeError(255, GetTaskType());
}
