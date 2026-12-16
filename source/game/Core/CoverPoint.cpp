#include "CoverPoint.h"

// Reimplemented from arm64 disassembly of the locked target
// build (see CoverPoint.h). Layout TERAMATI: m_Type is a
// signed byte at +0x00 (ldrsb), the two ped slots are at
// +0x18/+0x20; no other field is touched by these functions.
//
// Externals (TERAMATI via PLT/GOT relocations, both already
// reversed in Core/Entity.cpp):
// - CEntity::RegisterReference(CEntity**) 0x4F3B58, tail-call
//   via PLT 0x225AA0 (GOT 0x843E00), called on the ped with
//   the address of the slot just stored into.
// - CEntity::CleanUpOldReference(CEntity**) 0x4F3E0C via PLT
//   0x22E120 (GOT 0x848140), called on the ped with the slot
//   address before the slot is cleared.
//
// Quirks kept (all TERAMATI):
// - CanAccomodateAnotherPed: type 0 never accommodates;
//   non-2 types (negative ones included, ldrsb) accommodate
//   iff slot 0 is empty, slot 1 is not even read. Type 2
//   accommodates when slot 0 is empty, but with slot 0
//   occupied the slot-1 test is inverted: full (both slots
//   taken) reports true, slot 1 free reports false.
// - ReserveCoverPointForPed scans slot 0 then slot 1, and
//   per slot tests "already this ped" before "empty". So a
//   ped already in slot 0 returns at once, but a ped only
//   in slot 1 is stored into an empty slot 0 as well
//   (duplicate, second RegisterReference). Both slots taken
//   by other peds is a silent no-op, and a null ped is
//   never stored: it equals the first empty slot and
//   returns there, so RegisterReference is never called
//   with a null ped. The store happens before
//   RegisterReference, which receives &slot.
// - ReleaseCoverPointForPed checks both slots independently
//   (no early exit): every slot equal to the ped is cleaned
//   up (CleanUpOldReference first, while the slot still
//   holds the ped) and then cleared, so a duplicated ped
//   gets two cleanups. A null ped matches empty slots but
//   skips the cleanup call, leaving them null. Slots held
//   by other peds are untouched.

// Already reversed elsewhere (ledger status reversed).
void ExtRegisterReference(void* entity, void** slot)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** slot)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");

// 0x5D676C.
bool CCoverPoint::CanAccomodateAnotherPed() {
    if (m_Type == 0)
        return false;
    if (m_Type != 2)
        return m_pPedsUsingThisCover[0] == nullptr;
    if (m_pPedsUsingThisCover[0] == nullptr)
        return true;
    // Inverted quirk: occupied slot 1 (full) reports room.
    return m_pPedsUsingThisCover[1] != nullptr;
}

// 0x5D6800.
void CCoverPoint::ReserveCoverPointForPed(CPed* ped) {
    for (CPed*& slot : m_pPedsUsingThisCover) {
        if (slot == ped)
            return;
        if (slot == nullptr) {
            slot = ped;
            ExtRegisterReference(
                ped, reinterpret_cast<void**>(&slot));
            return;
        }
    }
}

// 0x5D6B48.
void CCoverPoint::ReleaseCoverPointForPed(CPed* ped) {
    for (CPed*& slot : m_pPedsUsingThisCover) {
        if (slot == ped) {
            if (ped)
                ExtCleanUpOldReference(
                    ped, reinterpret_cast<void**>(&slot));
            slot = nullptr;
        }
    }
}
