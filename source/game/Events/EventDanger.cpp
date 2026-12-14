// CEventDanger reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...c6af11), disassembly 0x44C070..0x44C2E0
// and 0x44EF54..0x44F048. Status: reversed, NOT yet verified on
// device. TERAMATI unless marked INFERENSI / BELUM TERBUKTI.
//
// Quirks preserved (TERAMATI):
//  - AffectsPed/AffectsPedGroup measure 2D (x/y) distance only;
//    the z difference is ignored (the original adds a literal
//    0.0f for it). The comparison is distSq <= radius^2, so a
//    NaN distance or radius yields false.
//  - AffectsPedGroup calls the virtual GetSourceEntity() twice
//    and then measures the leader's distance to
//    m_pDangerousEntity, not to that source entity (they differ
//    when the dangerous entity is a vehicle with a driver); it
//    also has no IsAlive check, unlike AffectsPed.
//  - CloneEditable goes through the plain constructor, so the
//    editable-response fields reset (task 200, facial -1,
//    witnessed-first-hand true, accumulated time 0) instead of
//    being copied; a full event pool makes operator new return
//    nullptr and the constructor then writes through it.
//
// CPed/CEntity/CPedGroup stay opaque; fields are reached by
// offset and functions called through asm-labelled externals,
// like the other reversed classes. Field-name comments are
// INFERENSI unless they are DWARF members of CEventDanger.

#include "EventDanger.h"

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_"); // 0x4F3B58
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_"); // 0x4F3E0C
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv"); // 0x59AFC8
void* CPedGroupMembership__GetLeader(const void*)
    asm("_ZNK19CPedGroupMembership9GetLeaderEv"); // 0x5AB860

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

// Entity type is the low 3 bits of the byte at +0x5A; 2 =
// vehicle, 3 = ped (INFERENSI names).
int32 EntityType(const void* entity) {
    return field<uint8>(entity, 0x5A) & 7;
}

// CPlaceable position: matrix translation at m_pMat+0x30 when a
// matrix is allocated, else the simple transform at +0x08.
const float* EntityPosXY(const void* entity) {
    const void* matrix = field<const void*>(entity, 0x18);
    if (!matrix)
        return &field<float>(entity, 0x08);
    return &field<float>(matrix, 0x30);
}

bool WithinRadius2D(const void* entity, const void* dangerous,
                    float radius) {
    const float* pos = EntityPosXY(entity);
    const float* dangerPos = EntityPosXY(dangerous);
    const float dx = pos[0] - dangerPos[0];
    const float dy = pos[1] - dangerPos[1];
    // <= (not !(>)) so NaN yields false, as the original
    // fcmp/b.le and fcmp/cset le do (TERAMATI).
    return dx * dx + dy * dy <= radius * radius;
}

} // namespace

// 0x44C070 — base fields as inlined there: accumulated time 0,
// not persistent, witnessed first hand, task 200, facial -1
// (all from the CEvent/CEventEditableResponse constructors).
CEventDanger::CEventDanger(CEntity* dangerousEntity,
                           float dangerRadius)
    : m_pDangerousEntity(dangerousEntity),
      m_dangerRadius(dangerRadius) {
    if (m_pDangerousEntity)
        ext::CEntity__RegisterReference(m_pDangerousEntity,
                                       &m_pDangerousEntity);
}

// D1/D2 0x44C0D4; D0 0x44C0FC additionally runs the inlined
// CEvent::operator delete pool free, which the compiler-emitted
// deleting destructor does through the inherited operator delete.
CEventDanger::~CEventDanger() {
    if (m_pDangerousEntity)
        ext::CEntity__CleanUpOldReference(m_pDangerousEntity,
                                          &m_pDangerousEntity);
}

// 0x44EF54
int32 CEventDanger::GetEventType() const { return 75; }

// 0x44EF5C
int32 CEventDanger::GetEventPriority() const { return 20; }

// 0x44EF64
int32 CEventDanger::GetLifeTime() const { return 0; }

// 0x44EF6C — plain re-construction, see quirk note above.
CEvent* CEventDanger::CloneEditable() const {
    return new CEventDanger(m_pDangerousEntity, m_dangerRadius);
}

// 0x44C184
bool CEventDanger::AffectsPed(CPed* ped) const {
    if (!m_pDangerousEntity)
        return false;
    // INFERENSI: ped +0x708 = m_pMyVehicle. A ped inside the
    // dangerous vehicle itself is not affected.
    if (field<const void*>(ped, 0x708) == m_pDangerousEntity)
        return false;
    if (!WithinRadius2D(ped, m_pDangerousEntity, m_dangerRadius))
        return false;
    return ext::CPed__IsAlive(ped) != nullptr;
}

// 0x44C1FC
bool CEventDanger::AffectsPedGroup(CPedGroup* group) const {
    // Virtual slot 11, called twice as in the original (quirk
    // TERAMATI): first only for the null check.
    if (!GetSourceEntity())
        return false;
    const CEntity* source = GetSourceEntity();
    if (EntityType(source) != 3) // not a ped (INFERENSI)
        return false;
    // INFERENSI: group +0x10 = membership.
    const void* leader = ext::CPedGroupMembership__GetLeader(
        static_cast<const char*>(static_cast<const void*>(group)) +
        0x10);
    if (!leader)
        return false;
    // Distance to m_pDangerousEntity, not to source (quirk
    // TERAMATI); no IsAlive check here.
    return WithinRadius2D(leader, m_pDangerousEntity,
                          m_dangerRadius);
}

// 0x44C2B8
CEntity* CEventDanger::GetSourceEntity() const {
    CEntity* entity = m_pDangerousEntity;
    if (entity && EntityType(entity) == 2) { // vehicle
        // INFERENSI: vehicle +0x5A0 = pDriver.
        CEntity* driver = field<CEntity*>(entity, 0x5A0);
        if (driver)
            return driver;
    }
    return entity;
}
