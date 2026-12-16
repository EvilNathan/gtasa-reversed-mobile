#include "EventRevived.h"

#include <cstddef>

// CEventRevived reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x447414..0x4474B8
// and 0x44D788..0x44D838. Status: reversed, NOT yet verified on
// device. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed dereferences ped unchecked (byte ped+0x548,
//    CharCreatedBy per Peds/Ped.h); == 2 (mission-created,
//    INFERENSI name) returns false without calling IsAlive,
//    otherwise the result is !CPed::IsAlive(), masked to bit 0.
//  - Clone goes through the plain ctor: accumulated time and
//    persistence reset. A full event pool makes
//    CEvent::operator new return nullptr and the inlined ctor
//    then writes through it.
//  - D0 (0x447430) is the inlined CEvent::operator delete pool
//    free with no null/bounds check; here the compiler emits
//    the call to that same operator delete.

namespace ext {

// Asm-labelled external, original mangled name. Already
// reversed elsewhere (Peds/Ped.cpp); CPed stays opaque here.
bool CPed__IsAlive(const CPed*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8

} // namespace ext

namespace {

template <typename T>
T& At(const void* base, std::size_t offset) {
    return *reinterpret_cast<T*>(
        const_cast<char*>(static_cast<const char*>(base)) + offset);
}

} // namespace

CEventRevived::CEventRevived() = default;

CEventRevived::~CEventRevived() = default;

int32 CEventRevived::GetEventType() const {
    return 18;
}

int32 CEventRevived::GetEventPriority() const {
    return 74;
}

int32 CEventRevived::GetLifeTime() const {
    return 0;
}

CEvent* CEventRevived::Clone() const {
    return new CEventRevived();
}

bool CEventRevived::AffectsPed(CPed* ped) const {
    if (At<uint8>(ped, 0x548) == 2) // CharCreatedBy
        return false;
    return !ext::CPed__IsAlive(ped);
}
