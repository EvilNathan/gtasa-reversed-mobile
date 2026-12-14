#include "EventBuildingCollision.h"

#include <cmath>

// CEventBuildingCollision reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...), disassembly
// 0x4435F4..0x44397C, 0x44C308, 0x44C558..0x44C568 and
// 0x44CB8C..0x44CC98. Status: reversed, NOT yet verified on
// device.
//
// Quirks preserved (TERAMATI):
//  - Ctor truncates moveState to int16 and const-casts the
//    building pointer; byte 0x0D (base tail padding) is untouched.
//  - TakesPriorityOver is just "event types differ" (virtual
//    GetEventType on both sides, other evaluated first), so it
//    takes priority over almost everything, including events of
//    higher priority.
//  - AffectsPed reads m_iMoveState as uint16, dereferences
//    m_pBuilding and the ped matrix unchecked, zeroes the normal's
//    z before Normalise (so a purely vertical normal normalises
//    via CVector's zero-length quirk to (1,0,0)), and re-calls
//    GetCurrentEventType for every check (3 calls on the full
//    path). The current-event pointer is dereferenced unchecked
//    when the dot product is above -0.5.
//  - CanTreatBuildingAsObject does not fabs the height extent
//    (max.z - min.z), unlike the x/y extents, and a low building
//    needs only one small horizontal extent while a tall one
//    needs both. NaN height takes the low branch (b.ge not
//    taken), reproduced with !(dz >= height).
//  - Clone goes through the parameter ctor, resetting the CEvent
//    base fields; a full event pool makes the original construct
//    on nullptr (operator new is noexcept and unchecked).
//
// CPed/CBuilding/etc. stay opaque; fields are reached by DWARF
// offset and functions called through asm-labelled externals, like
// the other reversed classes. Field-name comments are INFERENSI
// unless they are DWARF members of CEventBuildingCollision itself.

namespace ext {

// ---- External globals (original addresses in comments) ----
// 0x75D780, value 0.707f TERAMATI. Owner class not reversed yet.
extern float g_fNormalZThreshold
    asm("_ZN34CBuildingPotentialCollisionScanner20ms_fNormalZThresholdE");
// 0xB666E0, CBaseModelInfo* array (defined in ModelInfo.cpp).
extern void* g_modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* CPed__IsPlayer(const void*) asm("_ZNK4CPed8IsPlayerEv");
void* CPed__IsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
void* CVector__Normalise(void*) asm("_ZN7CVector9NormaliseEv");
void* CEventHandler__GetCurrentEventType(const void*)
    asm("_ZNK13CEventHandler19GetCurrentEventTypeEv");
void* CEventHandlerHistory__GetCurrentEvent(const void*)
    asm("_ZNK20CEventHandlerHistory15GetCurrentEventEv");
void* CTaskManager__FindActiveTaskByType(const void*, int32)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");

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

// Dot of the ped matrix forward row (+0x10, INFERENSI name) with
// the event normal flattened to z=0 and normalised. Matrix
// dereference is unchecked in the original.
float flattenedNormalDot(const CVector& normal, const void* ped) {
    CVector flat(normal.x, normal.y, 0.0f);
    ext::CVector__Normalise(&flat);
    const float* fwd =
        reinterpret_cast<const float*>(field<const char*>(ped, 0x18) +
                                       0x10);
    return fwd[0] * flat.x + flat.y * fwd[1] + flat.z * fwd[2];
}

} // namespace

const float CEventBuildingCollision::ms_fMaxTreatBuildingAsObjectSize =
    6.0f;
const float
    CEventBuildingCollision::ms_fMaxTreatBuildingAsObjectHeight = 2.0f;
const float CEventBuildingCollision::ms_fStraightAheadDotProduct =
    0.866f;

CEventBuildingCollision::CEventBuildingCollision(
    uint16 pieceType, float impulseMagnitude,
    const CBuilding* building, const CVector& normal,
    const CVector& pos, int32 moveState)
    : m_iPieceType(pieceType),
      m_iMoveState(static_cast<int16>(moveState)),
      m_fImpulseMagnitude(impulseMagnitude),
      m_pBuilding(const_cast<CBuilding*>(building)), m_vNormal(normal),
      m_vPos(pos) {
    if (m_pBuilding)
        ext::CEntity__RegisterReference(m_pBuilding, &m_pBuilding);
}

CEventBuildingCollision::~CEventBuildingCollision() {
    if (m_pBuilding)
        ext::CEntity__CleanUpOldReference(m_pBuilding, &m_pBuilding);
}

int32 CEventBuildingCollision::GetEventType() const {
    return 6;
}

int32 CEventBuildingCollision::GetEventPriority() const {
    return 59;
}

int32 CEventBuildingCollision::GetLifeTime() const {
    return 0;
}

bool CEventBuildingCollision::CanBeInterruptedBySameEvent() const {
    return true;
}

CEvent* CEventBuildingCollision::Clone() const {
    return new CEventBuildingCollision(m_iPieceType,
                                       m_fImpulseMagnitude, m_pBuilding,
                                       m_vNormal, m_vPos, m_iMoveState);
}

bool CEventBuildingCollision::TakesPriorityOver(
    const CEvent& other) const {
    int32 otherType = other.GetEventType(); // evaluated first
    return otherType != GetEventType();
}

bool CEventBuildingCollision::AffectsPed(CPed* ped) const {
    if (truthy(ext::CPed__IsPlayer(ped)))
        return false;
    if (!truthy(ext::CPed__IsAlive(ped)))
        return false;
    if (static_cast<uint16>(m_iMoveState) == 1)
        return false;
    // Steep upward normal: only affects when the building flag
    // bit 6 at +0x2A is set (INFERENSI name). m_pBuilding is
    // dereferenced unchecked; NaN normal.z enters the check
    // (b.le not taken), hence !(<=).
    if (!(m_vNormal.z <= ext::g_fNormalZThreshold) &&
        !(field<uint8>(m_pBuilding, 0x2A) & 0x40))
        return false;
    if (field<void*>(ped, 0x150)) // ped in a vehicle (INFERENSI)
        return false;

    float dot = flattenedNormalDot(m_vNormal, ped);
    if (dot > -0.422f) // literal at 0x744834 TERAMATI
        return false;

    // Ped intelligence block at +0x538 (INFERENSI): task manager
    // at +0x08, event handler at +0x68, handler history at +0x70.
    const char* intelligence = field<const char*>(ped, 0x538);
    auto currentEventType = [&]() {
        return static_cast<int32>(reinterpret_cast<uintptr_t>(
            ext::CEventHandler__GetCurrentEventType(intelligence +
                                                    0x68)));
    };
    // Current event types 6 and 60 (this type and INFERENSI a
    // related collision type): if it is against the same building
    // (its +0x18) and the ped is not facing away, no new event.
    const int32 kCollisionTypes[] = {6, 60};
    for (int32 type : kCollisionTypes) {
        if (currentEventType() != type)
            continue;
        const void* current =
            ext::CEventHandlerHistory__GetCurrentEvent(intelligence +
                                                       0x70);
        if (!(dot <= -0.5f) &&
            field<const void*>(current, 0x18) == m_pBuilding)
            return false;
    }
    if (ext::CTaskManager__FindActiveTaskByType(intelligence + 0x08,
                                                267))
        return false;
    return currentEventType() != 31;
}

bool CEventBuildingCollision::CanTreatBuildingAsObject(
    const CBuilding& building) {
    if (field<uint8>(&building, 0x2A) & 0x40) // INFERENSI name
        return true;
    // Model index (int16) at +0x32, col model ptr at modelInfo
    // +0x30, bounding box min/max floats at colModel +0x00
    // (INFERENSI names, offsets TERAMATI). All unchecked.
    int16 modelIndex = field<int16>(&building, 0x32);
    const void* modelInfo = ext::g_modelInfoPtrs[modelIndex];
    const float* bounds = reinterpret_cast<const float*>(
        field<const char*>(modelInfo, 0x30));
    float dx = std::fabs(bounds[3] - bounds[0]);
    float dy = std::fabs(bounds[4] - bounds[1]);
    float dz = bounds[5] - bounds[2]; // no fabs (quirk)
    if (!(dz >= ms_fMaxTreatBuildingAsObjectHeight))
        return dx < ms_fMaxTreatBuildingAsObjectSize ||
               dy < ms_fMaxTreatBuildingAsObjectSize;
    return dx < ms_fMaxTreatBuildingAsObjectSize &&
           dy < ms_fMaxTreatBuildingAsObjectSize;
}

bool CEventBuildingCollision::IsHeadOnCollision(const CPed& ped) const {
    float dot = flattenedNormalDot(m_vNormal, &ped);
    return dot < -ms_fStraightAheadDotProduct;
}
