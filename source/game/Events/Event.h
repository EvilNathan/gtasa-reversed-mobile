#pragma once

#include "../../core/Types.h"

#include <cstddef>

// CEvent — original Event/Events.h:63 (DWARF), bodies in
// Event/Events.cpp plus inline virtuals scattered at
// 0x3C119C..0x3C11C4, 0x424794, 0x441304..0x441608,
// 0x44C380..0x44C3C4, 0x44C540..0x44C554, 0x44C700. All 19
// ledger CEvent symbols are reimplemented in Event.cpp from the
// arm64 disassembly of the locked target build (libGTASA.so
// SHA-256 12527bfd...c6af11). Status: reversed, NOT yet verified
// on device. Claims TERAMATI unless marked INFERENSI / BELUM
// TERBUKTI.
//
// This header is the canonical owner of CEvent. Integration
// conflicts (dedupe when integrating, do not edit those files
// from here):
// - Events/EventDamage.h carries its own external CEvent (and
//   CEventEditableResponse) declaration; replace it with an
//   include of this header. Note the canonical destructor is
//   pure virtual (see below), which that copy does not say;
//   derived destructors declared `override` stay valid.
// - Local CEvent stand-ins in Core/World.cpp, Core/Cheat.cpp,
//   Core/GangWars.cpp, Core/PlayerInfo.cpp, Vehicles/CarCtrl.cpp,
//   Vehicles/Vehicle.cpp, Vehicles/CarAI.cpp, Peds/Population.cpp,
//   Scripts/RunningScript.cpp and tests/test_running_script.cpp
//   must be dropped in favour of this header.
//
// Vtable _ZTV6CEvent @ 0x82CB98 (address point +0x10), 17 slots
// TERAMATI from relocations: 0 ~D1/D2, 1 ~D0, 2 GetEventType,
// 3 GetEventPriority, 4 GetLifeTime, 5 Clone (slots 2..5 are
// __cxa_pure_virtual), 6 AffectsPed, 7 AffectsPedGroup,
// 8 IsCriminalEvent, 9 ReportCriminalEvent, 10 HasEditableResponse,
// 11 GetSourceEntity, 12 TakesPriorityOver, 13 GetLocalSoundLevel,
// 14 DoInformVehicleOccupants, 15 IsValid,
// 16 CanBeInterruptedBySameEvent. Declaration order below
// reproduces that slot order.
//
// The destructor is pure virtual: D1/D2 @ 0x44C380 are an empty
// ret while D0 @ 0x441320 is a bare `brk #1` trap, which is what
// clang emits for the deleting destructor of a pure-virtual
// destructor (TERAMATI pattern; the pure-ness itself is
// INFERENSI from that trap).

class CPed;
class CPedGroup;
class CEntity;
class CVector;

class CEvent {
public:
    int32 m_iAccumulatedTime; // 0x08
    bool m_bIsPersistent;     // 0x0C
    // 0x0D..0x0F tail padding (derived classes reuse 0x0D on)

    CEvent();                    // 0x441304
    virtual ~CEvent() = 0;       // D1/D2 0x44C380, D0 trap 0x441320

    // Pool allocation from CPools::ms_pEventPool, slot stride
    // 0x58 (Pools.h CEventPool = CPool<CEvent, char[88]>). The
    // size argument is ignored (quirk TERAMATI); a full pool
    // returns nullptr instead of throwing, so the declaration
    // is noexcept (INFERENSI; mangling unchanged, and without
    // it host compilers optimise the nullptr path away).
    static void* operator new(std::size_t size) noexcept; // 0x441324
    static void operator delete(void* ptr);      // 0x4413A8

    virtual int32 GetEventType() const = 0;     // slot 2
    virtual int32 GetEventPriority() const = 0; // slot 3
    virtual int32 GetLifeTime() const = 0;      // slot 4
    virtual CEvent* Clone() const = 0;          // slot 5

    virtual bool AffectsPed(CPed* ped) const;            // 0x44C700
    virtual bool AffectsPedGroup(CPedGroup* group) const; // 0x44C540
    virtual bool IsCriminalEvent() const;                // 0x3C119C
    virtual void ReportCriminalEvent(CPed* ped) const;   // 0x3C11A4
    virtual bool HasEditableResponse() const;            // 0x44C550
    virtual CEntity* GetSourceEntity() const;            // 0x424794
    virtual bool TakesPriorityOver(const CEvent& other) const; // 0x44C384
    virtual float GetLocalSoundLevel() const;            // 0x3C11B8
    virtual bool DoInformVehicleOccupants(CPed* ped) const; // 0x3C11C0
    virtual bool IsValid(CPed* ped) const;               // 0x4413F8
    virtual bool CanBeInterruptedBySameEvent() const;    // 0x44C548

    // 0x441438. Non-virtual. Event type 62 reads a position at
    // this+0x28, past the base size (quirk TERAMATI; that layout
    // belongs to the derived gun-shot event, INFERENSI).
    float GetSoundLevel(const CEntity* entity,
                        const CVector& pos) const;
    // 0x44158C. Static (no this in DWARF decl, Events.h:89).
    static float CalcSoundLevelIncrement(float soundLevel,
                                         float increment);
};

VALIDATE_SIZE(CEvent, 0x10);
#pragma GCC diagnostic push
#pragma GCC diagnostic ignored "-Winvalid-offsetof"
VALIDATE_OFFSET(CEvent, m_iAccumulatedTime, 0x8);
VALIDATE_OFFSET(CEvent, m_bIsPersistent, 0xC);
#pragma GCC diagnostic pop
