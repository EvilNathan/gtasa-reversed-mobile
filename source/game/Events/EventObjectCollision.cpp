#include "EventObjectCollision.h"

// CEventObjectCollision reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...), disassembly
// 0x443424..0x4435F4 and 0x44CA78..0x44CB8C. Status: reversed,
// NOT yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - Ctor truncates moveState to int16 and const-casts the
//    object pointer; byte 0x0D (base tail padding) is untouched.
//  - TakesPriorityOver always returns true and never looks at
//    the other event (unlike CEventBuildingCollision's type
//    comparison), so it takes priority over everything.
//  - AffectsPed checks neither m_iMoveState nor the normal
//    (unlike the building variant): a ped in a vehicle, a null
//    object, the object flag bit 5 at +0x64 (bDoorPhysics,
//    INFERENSI name from CPhysicalFlags), or a player ped all
//    return false, and the result is then exactly IsAlive(ped).
//    The ped pointer is dereferenced unchecked first.
//  - IsHeadOnCollision zeroes the normal's z before Normalise
//    (so a purely vertical normal normalises via CVector's
//    zero-length quirk to (1,0,0)) and compares the dot with
//    the ped matrix forward row against -0.9397f, the negated
//    ms_fStraightAheadDotProduct folded as a literal at
//    0x744830. NaN dot returns false (fcmp/cset lt).
//  - Clone goes through the parameter ctor, resetting the CEvent
//    base fields; a full event pool makes the original construct
//    on nullptr (operator new is noexcept and unchecked).
//
// CPed/CObject stay opaque; fields are reached by DWARF offset
// and functions called through asm-labelled externals, like the
// other reversed classes. Field-name comments are INFERENSI
// unless they are DWARF members of CEventObjectCollision itself.

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* CPed__IsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");
void* CPed__IsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
void* CVector__Normalise(void*) asm("_ZN7CVector9NormaliseEv");

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

bool truthy(void* p) {
    return reinterpret_cast<uintptr_t>(p) != 0;
}

} // namespace

const float CEventObjectCollision::ms_fStraightAheadDotProduct =
    0.9397f;

CEventObjectCollision::CEventObjectCollision(
    uint16 pieceType, float impulseMagnitude, const CObject* object,
    const CVector& normal, const CVector& pos, int32 moveState)
    : m_iPieceType(pieceType),
      m_iMoveState(static_cast<int16>(moveState)),
      m_fImpulseMagnitude(impulseMagnitude),
      m_pObject(const_cast<CObject*>(object)), m_vNormal(normal),
      m_vPos(pos) {
    if (m_pObject)
        ext::CEntity__RegisterReference(m_pObject, &m_pObject);
}

CEventObjectCollision::~CEventObjectCollision() {
    if (m_pObject)
        ext::CEntity__CleanUpOldReference(m_pObject, &m_pObject);
}

int32 CEventObjectCollision::GetEventType() const {
    return 5;
}

int32 CEventObjectCollision::GetEventPriority() const {
    return 57;
}

int32 CEventObjectCollision::GetLifeTime() const {
    return 0;
}

CEvent* CEventObjectCollision::Clone() const {
    return new CEventObjectCollision(m_iPieceType, m_fImpulseMagnitude,
                                     m_pObject, m_vNormal, m_vPos,
                                     m_iMoveState);
}

bool CEventObjectCollision::TakesPriorityOver(const CEvent&) const {
    return true; // other never consulted (quirk)
}

bool CEventObjectCollision::AffectsPed(CPed* ped) const {
    if (field<void*>(ped, 0x150)) // ped in a vehicle (INFERENSI)
        return false;
    if (!m_pObject)
        return false;
    // Object flag bit 5 at +0x64 (bDoorPhysics, INFERENSI name).
    if (field<uint8>(m_pObject, 0x64) & 0x20)
        return false;
    if (truthy(ext::CPed__IsPlayer(ped)))
        return false;
    return truthy(ext::CPed__IsAlive(ped));
}

bool CEventObjectCollision::IsHeadOnCollision(const CPed& ped) const {
    CVector flat(m_vNormal.x, m_vNormal.y, 0.0f);
    ext::CVector__Normalise(&flat);
    // Ped matrix pointer at +0x18, forward row at +0x10
    // (INFERENSI names); both dereferences unchecked.
    const float* fwd =
        reinterpret_cast<const float*>(field<const char*>(&ped, 0x18) +
                                       0x10);
    float dot = fwd[0] * flat.x + flat.y * fwd[1] + flat.z * fwd[2];
    return dot < -ms_fStraightAheadDotProduct;
}
