#pragma once

#include "EventEditableResponse.h" // canonical base (size 0x18)
#include "../Core/Vector.h"

// CEventSoundQuiet — original Event/Events.h:3131 (DWARF,
// byte_size 0x38, inherits CEventEditableResponse), AffectsPed
// body in Event/Events.cpp (0x44B754) plus inline virtuals at
// 0x59F6B8..0x59F770. All 10 ledger CEventSoundQuiet symbols
// are reimplemented in EventSoundQuiet.cpp from the arm64
// disassembly of the locked target build (libGTASA.so SHA-256
// 12527bfd...c6af11, verified). Status: reversed, NOT yet
// verified on device. Claims TERAMATI unless marked INFERENSI
// / BELUM TERBUKTI.
//
// Vtable _ZTV16CEventSoundQuiet @ 0x832218 (address point
// +0x10), 18 slots TERAMATI from relocations: 0 ~D1/D2
// (0x59F6C0), 1 ~D0 (0x59F700), 2 GetEventType (62),
// 3 GetEventPriority (8), 4 GetLifeTime (0),
// 5 CEventEditableResponse::Clone, 6 AffectsPed,
// 7 CEvent::AffectsPedGroup, 8/9 CEvent::IsCriminalEvent /
// ReportCriminalEvent, 10 CEventEditableResponse::
// HasEditableResponse, 11 GetSourceEntity,
// 12 CEvent::TakesPriorityOver, 13 GetLocalSoundLevel,
// 14 CEvent::DoInformVehicleOccupants, 15 CEvent::IsValid,
// 16 CanBeInterruptedBySameEvent (true), 17 CloneEditable.
// Declaration order below (via the bases) reproduces that
// slot order. Type 62 is EVENT_SOUND_QUIET (INFERENSI name).
//
// The constructor (Events.h:3135, DWARF: CEntity*, float,
// const int, const CVector&) has no ledger symbol: it is
// inlined at every call site in the locked build (TERAMATI
// inline instance inside CloneEditable at 0x59F79C, DWARF
// call line Events.h:3160). It is therefore defined inline
// here too, so no C1/C2 symbol is emitted. The inline
// getters GetVolume/GetTimeHeard/GetTargetPosAtHeardTime
// (Events.h:3173/3175/3176, DWARF) likewise have no ledger
// symbols; their bodies are INFERENSI plain member returns.
//
// Integration conflicts (dedupe when integrating, do not edit
// those files from here): hand-constructed stack copies of
// this event plus asm-labelled _ZTV16CEventSoundQuiet
// externals in Peds/Ped.cpp, Task/TaskAttack.cpp,
// Task/TaskComplexInAirAndLand.cpp, Task/TaskSimpleClimb.cpp,
// Task/TaskSimpleHoldEntity.cpp, Task/TaskSimpleJump.cpp,
// Vehicles/Automobile.cpp and Vehicles/Train.cpp must give
// way to this header and the real vtable once this TU is
// linked in; likewise the weak vtable stubs in
// tests/collision_stubs.cpp, tests/test_automobile.cpp,
// tests/test_bike.cpp, tests/test_ped.cpp,
// tests/test_task_complex_in_air_and_land.cpp,
// tests/test_task_simple_fight.cpp,
// tests/test_task_simple_hold_entity.cpp,
// tests/test_task_simple_jump.cpp and tests/test_train.cpp.

namespace event_sound_quiet_detail {
// Asm-labelled externals for the inline constructor below,
// original mangled names. CEntity stays opaque in this header.
void* RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
extern uint32 timerMs
    asm("_ZN6CTimer22m_snTimeInMillisecondsE"); // 0xBDC558
} // namespace event_sound_quiet_detail

class CEventSoundQuiet : public CEventEditableResponse {
public:
    // DWARF Events.h:3180-3183; public here so
    // VALIDATE_OFFSET and host tests can name them. Access
    // does not affect ABI.
    CEntity* m_pEntityMakingSound;   // 0x18
    float m_Volume;                  // 0x20
    int32 m_iTimeHeard;              // 0x24 (-1 = fill in)
    CVector m_vTargetPosAtHeardTime; // 0x28
    // 0x34..0x37 tail padding

    // Inline in the original (see header note). Registers a
    // reference on a non-null entity; then, if the time is
    // still -1, stamps CTimer::m_snTimeInMilliseconds and
    // overwrites the position with the entity's position
    // (matrix translation at m_pMat+0x30, else the simple
    // transform at +0x08). The entity is dereferenced with
    // no null check on that path, so a null entity with
    // time -1 crashes (quirk TERAMATI). Param names
    // INFERENSI (DWARF leaves them unnamed).
    __attribute__((always_inline))
    CEventSoundQuiet(CEntity* entityMakingSound, float volume,
                     const int32 timeHeard,
                     const CVector& targetPosAtHeardTime)
        : m_pEntityMakingSound(entityMakingSound),
          m_Volume(volume), m_iTimeHeard(timeHeard),
          m_vTargetPosAtHeardTime(targetPosAtHeardTime) {
        if (m_pEntityMakingSound)
            event_sound_quiet_detail::RegisterReference(
                m_pEntityMakingSound, &m_pEntityMakingSound);
        if (m_iTimeHeard == -1) {
            m_iTimeHeard = static_cast<int32>(
                event_sound_quiet_detail::timerMs);
            const char* entity = reinterpret_cast<const char*>(
                m_pEntityMakingSound);
            const char* matrix =
                *reinterpret_cast<const char* const*>(entity +
                                                      0x18);
            m_vTargetPosAtHeardTime =
                *reinterpret_cast<const CVector*>(
                    matrix ? matrix + 0x30 : entity + 0x08);
        }
    }
    ~CEventSoundQuiet() override; // D1/D2 0x59F6C0, D0 0x59F700

    int32 GetEventType() const override;     // 0x59F748, 62
    int32 GetEventPriority() const override; // 0x59F6B8, 8
    int32 GetLifeTime() const override;      // 0x59F750, 0
    // 0x59F770. Through the plain ctor, so the editable
    // fields reset instead of being copied (quirk TERAMATI);
    // a stored time of -1 is re-stamped and the position
    // re-read from the entity. A full event pool makes
    // CEvent::operator new return nullptr and the inlined
    // ctor then writes through it (quirk TERAMATI).
    CEvent* CloneEditable() const override;
    // 0x44B754. See EventSoundQuiet.cpp for the exact gate
    // order and quirks (null source affects any live
    // non-player ped; a same-source current sound-quiet
    // event suppresses this one unless it is at least 3.0
    // louder, subject to the 2000 ms / 1.0 distance escape).
    bool AffectsPed(CPed* ped) const override;
    CEntity* GetSourceEntity() const override;   // 0x59F758
    float GetLocalSoundLevel() const override;   // 0x59F760
    bool CanBeInterruptedBySameEvent() const override; // 0x59F768

    // Events.h:3173/3175/3176, inline in the original (no
    // ledger symbols); bodies INFERENSI.
    float GetVolume() const { return m_Volume; }
    int32 GetTimeHeard() const { return m_iTimeHeard; }
    const CVector& GetTargetPosAtHeardTime() const {
        return m_vTargetPosAtHeardTime;
    }
};

VALIDATE_SIZE(CEventSoundQuiet, 0x38);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEventSoundQuiet, m_pEntityMakingSound, 0x18);
VALIDATE_OFFSET(CEventSoundQuiet, m_Volume, 0x20);
VALIDATE_OFFSET(CEventSoundQuiet, m_iTimeHeard, 0x24);
VALIDATE_OFFSET(CEventSoundQuiet, m_vTargetPosAtHeardTime, 0x28);
#pragma GCC diagnostic pop
