#include "EventVehicleCollision.h"

// CEventVehicleCollision reversed from the locked arm64
// libGTASA.so (SHA-256 12527bfd...), disassembly
// 0x442CA0..0x4430B8 and 0x44C838..0x44C95C. Status: reversed,
// NOT yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - Ctor truncates moveState to int8, const-casts the vehicle
//    pointer, zeroes m_iDirectionToWalkRoundCar; byte 0x0D (base
//    tail padding) is untouched.
//  - TakesPriorityOver ignores its argument and always returns
//    true, even against itself / higher-priority events.
//  - Clone goes through the parameter ctor with forceReaction 0
//    (so m_nForceReaction and m_iDirectionToWalkRoundCar reset,
//    as do the CEvent base fields); a full event pool makes the
//    original construct on nullptr (operator new is noexcept and
//    unchecked).
//  - AffectsPed tests only bit 0 of CPed::IsAlive's return, and
//    a nonzero m_nForceReaction short-circuits to true before the
//    vehicle is even checked for null (but after IsAlive).
//  - The normal/forward dot must be <= -0.35f (literal at
//    0x73AC20); NaN fails the check (b.le not taken).
//  - The ped matrix, intelligence block (+0x538) and vehicle are
//    dereferenced unchecked. When the simplest active task is a
//    go-to task hitting the same side of the vehicle as the ped,
//    a vehicle with neither towing nor towed vehicle rejects the
//    event; otherwise the ped position or the go-to target must
//    lie strictly inside all four bounding-box planes
//    (dot + d < 0 for every plane; NaN counts as outside).
//  - The active task's type is fetched through vtable slot 5
//    (+0x28); if it is not 508 the slot is called a second time
//    and compared against 505. Type 508 with a different vehicle
//    that is this vehicle's towing/towed vehicle retargets the
//    task via SetNewVehicle with a signed 4-bit direction taken
//    from bits 2..5 of the task byte at +0x19, and still returns
//    true. Task type names are INFERENSI (508 walk-round-car,
//    505 walk-round-vehicle-ish); only the numbers are TERAMATI.
//
// CPed/CVehicle/etc. stay opaque; fields are reached by DWARF
// offset and functions called through asm-labelled externals, like
// the other reversed classes. Field-name comments are INFERENSI
// unless they are DWARF members of CEventVehicleCollision itself
// or of the already-reversed CVehicle (m_pTowingVehicle +0x638,
// m_pVehicleBeingTowed +0x640, m_baseVehicleType +0x734).

namespace ext {

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* CPed__IsAlive(const void*) asm("_ZNK4CPed7IsAliveEv");
void* CTaskManager__GetSimplestActiveTask(const void*)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
void* CTaskManager__GetActiveTask(const void*)
    asm("_ZNK12CTaskManager13GetActiveTaskEv");
void* CTask__IsGoToTask(const void*) asm("_ZN5CTask10IsGoToTaskEPKS_");
void* CPedGeometryAnalyser__ComputeEntityHitSidePed(const void*, void*)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPedR7CEntity");
void* CPedGeometryAnalyser__ComputeEntityHitSideVec(const void*, void*)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK7CVectorR7CEntity");
void* CPedGeometryAnalyser__ComputeEntityBoundingBoxPlanes(float, void*,
                                                            void*, void*)
    asm("_ZN20CPedGeometryAnalyser30ComputeEntityBoundingBoxPlanesEfR7CEntityP7CVectorPf");
void* CTaskComplexWalkRoundCar__SetNewVehicle(void*, void*, int32)
    asm("_ZN24CTaskComplexWalkRoundCar13SetNewVehicleEP8CVehiclei");

} // namespace ext

namespace {

template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(base) + offset);
}

int32 asInt(void* p) {
    return static_cast<int32>(reinterpret_cast<uintptr_t>(p));
}

// Plane value in the original's evaluation order (TERAMATI):
// ((p.y*n.y) + (p.x*n.x)) + (p.z*n.z) + d, fused where the
// compiler contracts.
float planeValue(const CVector& p, const CVector& n, float d) {
    return p.y * n.y + p.x * n.x + p.z * n.z + d;
}

} // namespace

const float CEventVehicleCollision::ms_fDamageThresholdSpeed = 0.05f;
const float CEventVehicleCollision::ms_fMaxPlayerImpulse = 20.0f;
const float CEventVehicleCollision::ms_fHighDamageImpulseThreshold =
    13.0f;
const float CEventVehicleCollision::ms_fLowDamageImpulseThreshold = 5.0f;

CEventVehicleCollision::CEventVehicleCollision(
    uint16 pieceType, float impulseMagnitude, const CVehicle* vehicle,
    const CVector& normal, const CVector& pos, int32 moveState,
    uint16 forceReaction)
    : m_iPieceType(pieceType), m_nForceReaction(forceReaction),
      m_fImpulseMagnitude(impulseMagnitude),
      m_pVehicle(const_cast<CVehicle*>(vehicle)), m_vNormal(normal),
      m_vPos(pos), m_iMoveState(static_cast<int8>(moveState)),
      m_iDirectionToWalkRoundCar(0) {
    if (m_pVehicle)
        ext::CEntity__RegisterReference(m_pVehicle, &m_pVehicle);
}

CEventVehicleCollision::~CEventVehicleCollision() {
    if (m_pVehicle)
        ext::CEntity__CleanUpOldReference(m_pVehicle, &m_pVehicle);
}

int32 CEventVehicleCollision::GetEventType() const {
    return 1;
}

int32 CEventVehicleCollision::GetEventPriority() const {
    return 58;
}

int32 CEventVehicleCollision::GetLifeTime() const {
    return 0;
}

bool CEventVehicleCollision::TakesPriorityOver(const CEvent&) const {
    return true;
}

CEvent* CEventVehicleCollision::Clone() const {
    // forceReaction resets to 0 (quirk TERAMATI).
    return new CEventVehicleCollision(m_iPieceType, m_fImpulseMagnitude,
                                      m_pVehicle, m_vNormal, m_vPos,
                                      m_iMoveState, 0);
}

bool CEventVehicleCollision::AffectsPed(CPed* ped) const {
    // Only bit 0 of the return value is tested (tbz, quirk).
    if (!(reinterpret_cast<uintptr_t>(ext::CPed__IsAlive(ped)) & 1))
        return false;
    if (m_nForceReaction != 0)
        return true;
    if (!m_pVehicle)
        return false;
    if (field<uint8>(ped, 0x585) & 1) // INFERENSI name unknown
        return false;
    if (field<int32>(m_pVehicle, 0x734) == 5) // m_baseVehicleType
        return false;

    // Dot of the event normal with the ped matrix row at +0x10
    // (forward, INFERENSI name). Matrix dereference unchecked.
    const float* fwd =
        reinterpret_cast<const float*>(field<const char*>(ped, 0x18) +
                                       0x10);
    float dot = m_vNormal.x * fwd[0] + m_vNormal.y * fwd[1] +
                m_vNormal.z * fwd[2];
    if (!(dot <= -0.35f)) // literal at 0x73AC20 TERAMATI; NaN fails
        return false;

    // Ped intelligence block at +0x538 (INFERENSI): task manager
    // at +0x08.
    const char* intelligence = field<const char*>(ped, 0x538);
    void* simplest =
        ext::CTaskManager__GetSimplestActiveTask(intelligence + 0x08);
    // IsGoToTask's return is masked to a byte (and #0xff, quirk).
    if (simplest &&
        (reinterpret_cast<uintptr_t>(ext::CTask__IsGoToTask(simplest)) &
         0xFF)) {
        int32 sidePed = asInt(
            ext::CPedGeometryAnalyser__ComputeEntityHitSidePed(
                ped, m_pVehicle));
        const CVector& target =
            field<CVector>(simplest, 0x14); // go-to target, INFERENSI
        int32 sideTarget = asInt(
            ext::CPedGeometryAnalyser__ComputeEntityHitSideVec(
                &target, m_pVehicle));
        if (sidePed == sideTarget) {
            void* towing = field<void*>(m_pVehicle, 0x638);
            void* towed = field<void*>(m_pVehicle, 0x640);
            if (!towing && !towed)
                return false;
            // Ped position: matrix +0x30, else ped +0x08
            // (INFERENSI names, offsets TERAMATI).
            auto pedPosPtr = [&]() {
                const char* matrix = field<const char*>(ped, 0x18);
                return reinterpret_cast<const CVector*>(
                    matrix ? matrix + 0x30
                           : static_cast<const char*>(
                                 static_cast<const void*>(ped)) +
                                 0x08);
            };
            CVector normals[4];
            float ds[4];
            ext::CPedGeometryAnalyser__ComputeEntityBoundingBoxPlanes(
                pedPosPtr()->z, m_pVehicle, normals, ds);
            // Matrix pointer is re-read after the call (TERAMATI).
            const CVector& pedPos = *pedPosPtr();
            int32 insidePed = 0, insideTarget = 0;
            for (int i = 0; i < 4; ++i) {
                if (planeValue(pedPos, normals[i], ds[i]) < 0.0f)
                    ++insidePed;
                if (planeValue(target, normals[i], ds[i]) < 0.0f)
                    ++insideTarget;
            }
            if (insidePed != 4 && insideTarget != 4)
                return false;
        }
    }

    // Intelligence pointer is re-read here (TERAMATI).
    intelligence = field<const char*>(ped, 0x538);
    void* active =
        ext::CTaskManager__GetActiveTask(intelligence + 0x08);
    if (!active)
        return true;
    // Task type through vtable slot 5 (+0x28, INFERENSI name).
    auto taskType = [&]() {
        void** vtable = field<void**>(active, 0);
        auto fn = reinterpret_cast<int32 (*)(void*)>(vtable[5]);
        return fn(active);
    };
    if (taskType() == 508) {
        void* taskVehicle = field<void*>(active, 0x28);
        if (taskVehicle == m_pVehicle)
            return false;
        void* towed = field<void*>(m_pVehicle, 0x640);
        if (!(towed && towed == taskVehicle)) {
            void* towing = field<void*>(m_pVehicle, 0x638);
            if (!towing || towing != taskVehicle)
                return true;
        }
        // Signed 4-bit direction from bits 2..5 of byte +0x19
        // (lsl #2 + sbfx #4,#4, quirk TERAMATI).
        int32 dir = (field<uint8>(active, 0x19) >> 2) & 0xF;
        if (dir & 8)
            dir -= 16;
        ext::CTaskComplexWalkRoundCar__SetNewVehicle(active, m_pVehicle,
                                                     dir);
        return true;
    }
    // Slot 5 is called again (quirk TERAMATI).
    if (taskType() != 505)
        return true;
    if (field<void*>(active, 0x18) != m_pVehicle)
        return true;
    return false;
}
