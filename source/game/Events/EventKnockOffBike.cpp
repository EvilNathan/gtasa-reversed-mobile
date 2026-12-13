#include "EventKnockOffBike.h"

#include <cmath>
#include <cstdlib>

// CEventKnockOffBike reversed from the locked arm64 libGTASA.so
// (SHA-256 12527bfd...), disassembly 0x448600..0x449524 and
// 0x44DF74..0x44E0D8. Status: reversed, NOT yet verified on device.
//
// Quirks preserved (TERAMATI):
//  - Default ctor clears only m_bWasDriver; m_bForce and the upper
//    bits of byte 0x41 are left as-is. It also leaves both vectors
//    untouched in the original; here CVector's NSDMI zeroes them
//    (no defined field differs).
//  - Copy ctor/From/operator= copy m_bWasDriver but NOT m_bForce
//    (destination keeps its own), do not copy the CEvent base
//    fields, and overwrite m_pVehicle/m_pDraggingPed without
//    cleaning up the old references first.
//  - Clone goes through the parameter ctor, so it DOES copy
//    m_bForce but resets m_nExitDoor to 0.
//  - AffectsPed (const) sets m_bWasDriver when the ped is the
//    driver. IsCriminalEvent is unconditionally true, and
//    ReportCriminalEvent dispatches it virtually.
//  - CalcForcesAndAnims: weapon 50/51/52 and every other non-zero
//    weapon outside 49/53/54/55 share the direction path; dirn
//    1 and 2 are identical; the direction paths never write
//    ped+0x180, weapon 49 calls IsPlayer and discards the result,
//    weapon 54 sets the ped flag only when the bike flag byte is
//    clear. Vehicle/ped/matrix dereferences are unchecked.
//  - SetPedSafePosition reads vehicle matrix +0x28 before the
//    matrix null check (the inline-heading branch is dead), and
//    the +0.5/+0.6/-0.6 z raises dereference the ped matrix
//    unchecked. The false return skips the flag/reference tail
//    but still clears CWorld::pIgnoreEntity.
//
// CPed/CVehicle/etc. stay opaque; fields are reached by DWARF
// offset and functions called through asm-labelled externals, like
// the other reversed classes. Field-name comments are INFERENSI
// unless they are DWARF members of CEventKnockOffBike itself.

namespace ext {

struct Vec3 {
    float x, y, z;
};

// ---- External globals (original addresses in comments) ----
extern void* g_pIgnoreEntity asm("_ZN6CWorld13pIgnoreEntityE");

// ---- External functions (asm-labelled, original mangled names) ----
void* CEntity__RegisterReference(void*, void*)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void* CEntity__CleanUpOldReference(void*, void*)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* CPed__IsAlive(void*) asm("_ZNK4CPed7IsAliveEv");
void* CPed__IsPlayer(void*) asm("_ZNK4CPed8IsPlayerEv");
void* CTaskSimpleCarSetPedOut__Ctor(void*, void*, int32, bool)
    asm("_ZN23CTaskSimpleCarSetPedOutC1EP8CVehicleib");
void* CTaskSimpleCarSetPedOut__ProcessPed(void*, void*)
    asm("_ZN23CTaskSimpleCarSetPedOut10ProcessPedEP4CPed");
void CTaskSimpleCarSetPedOut__Dtor(void*)
    asm("_ZN23CTaskSimpleCarSetPedOutD1Ev");
void* CCarEnterExit__RemoveCarSitAnim(void*)
    asm("_ZN13CCarEnterExit16RemoveCarSitAnimERK4CPed");
void* CPhysical__ApplyMoveForce(void*, Vec3)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
void* CPed__SetPedPositionInCar(void*)
    asm("_ZN4CPed19SetPedPositionInCarEv");
float CGeneral__LimitRadianAngle(float)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void* CMatrix__SetRotateZOnly(void*, float)
    asm("_ZN7CMatrix14SetRotateZOnlyEf");
void* CWorld__GetIsLineOfSightClear(const Vec3*, const Vec3*, bool,
                                    bool, bool, bool, bool, bool,
                                    bool)
    asm("_ZN6CWorld21GetIsLineOfSightClearERK7CVectorS2_bbbbbbb");
void* CPed__PositionPedOutOfCollision(void*, int32, void*, bool)
    asm("_ZN4CPed25PositionPedOutOfCollisionEiP8CVehicleb");
void* FindPlayerWanted(int32) asm("_Z16FindPlayerWantedi");
void* CWanted__RegisterCrime(void*, int32, const Vec3*, void*, bool)
    asm("_ZN7CWanted13RegisterCrimeE10eCrimeTypeRK7CVectoryb");

} // namespace ext

namespace {

using ext::Vec3;

template <typename T>
T& field(void* base, int offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(base) + offset);
}
template <typename T>
const T& field(const void* base, int offset) {
    return *reinterpret_cast<const T*>(static_cast<const char*>(base) +
                                       offset);
}

bool truthy(void* p) {
    return reinterpret_cast<uintptr_t>(p) != 0;
}

// CPlaceable position: matrix translation at +0x30 when a matrix is
// present ([entity+0x18]), else the inline position at +0x08.
Vec3* entityPos(void* entity) {
    char* matrix = field<char*>(entity, 0x18);
    char* base = static_cast<char*>(entity);
    return reinterpret_cast<Vec3*>(matrix ? matrix + 0x30 : base + 0x8);
}
// Matrix row (0 = right, 1 = forward, 2 = up; INFERENSI names,
// offsets TERAMATI). Dereference is unchecked in the original.
Vec3 matrixRow(const void* entity, int row) {
    const float* m = reinterpret_cast<const float*>(
        field<const char*>(entity, 0x18) + row * 0x10);
    return Vec3{m[0], m[1], m[2]};
}

template <typename R, typename... Args>
R vcall(void* obj, int slot, Args... args) {
    using Fn = R (*)(void*, Args...);
    void** vtbl = field<void**>(obj, 0);
    return reinterpret_cast<Fn>(vtbl[slot])(obj, args...);
}

// Animation tables by m_nDirn 0..3 (TERAMATI rodata 0x744A5C for
// weapon 49, 0x744A4C for weapon 54).
constexpr int32 kAnimWeapon49[4] = {26, 23, 24, 22};
constexpr int32 kAnimWeapon54[4] = {26, 23, 106, 22};

float randScaled() {
    // TERAMATI constant 2^-31 at 0x70C0E0.
    return static_cast<float>(std::rand()) * (1.0f / 2147483648.0f);
}

} // namespace

CEventKnockOffBike::CEventKnockOffBike()
    : m_fCollisionImpulse(0.0f), m_fPedDamage(0.0f), m_nDownTime(0),
      m_pDraggingPed(nullptr), m_nDirn(0), m_bWasDriver(false),
      m_eWeaponUsed(0), m_nExitDoor(0), m_pVehicle(nullptr) {
    // m_bForce deliberately untouched (quirk); base fields are
    // zeroed by the CEvent ctor, as inlined in the original.
}

CEventKnockOffBike::CEventKnockOffBike(
    CVehicle* vehicle, const CVector& colSpeed,
    const CVector& colNormal, float collisionImpulse, float pedDamage,
    eWeaponType weaponUsed, int8 dirn, int32 downTime,
    CPed* draggingPed, bool wasDriver, bool force)
    : m_vecColSpeed(colSpeed), m_vecColNormal(colNormal),
      m_fCollisionImpulse(collisionImpulse), m_fPedDamage(pedDamage),
      m_nDownTime(downTime), m_pDraggingPed(draggingPed),
      m_nDirn(dirn), m_bWasDriver(wasDriver), m_bForce(force),
      m_eWeaponUsed(static_cast<int8>(weaponUsed)), m_nExitDoor(0),
      m_pVehicle(vehicle) {
    if (m_pVehicle)
        ext::CEntity__RegisterReference(m_pVehicle, &m_pVehicle);
    if (m_pDraggingPed)
        ext::CEntity__RegisterReference(m_pDraggingPed,
                                        &m_pDraggingPed);
}

CEventKnockOffBike::CEventKnockOffBike(const CEventKnockOffBike& other) {
    From(other);
}

CEventKnockOffBike::~CEventKnockOffBike() {
    if (m_pVehicle)
        ext::CEntity__CleanUpOldReference(m_pVehicle, &m_pVehicle);
    if (m_pDraggingPed)
        ext::CEntity__CleanUpOldReference(m_pDraggingPed,
                                          &m_pDraggingPed);
}

void CEventKnockOffBike::From(const CEventKnockOffBike& other) {
    // Quirks: old references are not cleaned up, m_bForce and the
    // CEvent base fields are not copied.
    m_pVehicle = other.m_pVehicle;
    m_vecColSpeed = other.m_vecColSpeed;
    m_vecColNormal = other.m_vecColNormal;
    m_fCollisionImpulse = other.m_fCollisionImpulse;
    m_fPedDamage = other.m_fPedDamage;
    m_eWeaponUsed = other.m_eWeaponUsed;
    m_nDirn = other.m_nDirn;
    m_nDownTime = other.m_nDownTime;
    m_pDraggingPed = other.m_pDraggingPed;
    m_bWasDriver = other.m_bWasDriver;
    m_nExitDoor = other.m_nExitDoor;
    if (m_pVehicle)
        ext::CEntity__RegisterReference(m_pVehicle, &m_pVehicle);
    if (m_pDraggingPed)
        ext::CEntity__RegisterReference(m_pDraggingPed,
                                        &m_pDraggingPed);
}

CEventKnockOffBike&
CEventKnockOffBike::operator=(const CEventKnockOffBike& other) {
    From(other);
    return *this;
}

int32 CEventKnockOffBike::GetEventType() const {
    return 8;
}

int32 CEventKnockOffBike::GetEventPriority() const {
    return 70;
}

int32 CEventKnockOffBike::GetLifeTime() const {
    return 0;
}

float CEventKnockOffBike::GetLocalSoundLevel() const {
    return 60.0f;
}

CEvent* CEventKnockOffBike::Clone() const {
    // Through the parameter ctor (quirk: m_nExitDoor resets to 0,
    // m_bForce is copied unlike the copy ctor).
    return new CEventKnockOffBike(
        m_pVehicle, m_vecColSpeed, m_vecColNormal,
        m_fCollisionImpulse, m_fPedDamage,
        static_cast<eWeaponType>(m_eWeaponUsed), m_nDirn, m_nDownTime,
        m_pDraggingPed, m_bWasDriver, m_bForce);
}

bool CEventKnockOffBike::AffectsPed(CPed* ped) const {
    if (!truthy(ext::CPed__IsAlive(ped)))
        return false;
    CVehicle* vehicle = m_pVehicle;
    // Status bits of the entity tag byte (INFERENSI name).
    if (vehicle && (field<uint8>(vehicle, 0x5A) & 0xF8) == 0x60)
        return false;
    uint64 pedFlags = field<uint64>(ped, 0x58C);
    bool pattern = (pedFlags & 0x18000000ULL) == 0x08000000ULL;
    if (pattern && !m_bForce)
        return false;
    if (!vehicle)
        return false;
    // Driver at +0x5A0, passengers at +0x5A8..+0x5B8 (INFERENSI).
    if (field<void*>(vehicle, 0x5A0) == ped) {
        const_cast<CEventKnockOffBike*>(this)->m_bWasDriver = true;
        return true;
    }
    return field<void*>(vehicle, 0x5A8) == ped ||
           field<void*>(vehicle, 0x5B0) == ped ||
           field<void*>(vehicle, 0x5B8) == ped;
}

bool CEventKnockOffBike::IsCriminalEvent() const {
    return true;
}

void CEventKnockOffBike::ReportCriminalEvent(CPed* ped) const {
    if (!IsCriminalEvent()) // virtual dispatch in the original
        return;
    if (field<int32>(ped, 0x720) != 6) // cop ped type (INFERENSI)
        return;
    if (!m_pDraggingPed ||
        !truthy(ext::CPed__IsPlayer(m_pDraggingPed)))
        return;
    ext::CWanted__RegisterCrime(ext::FindPlayerWanted(-1), 5,
                                entityPos(ped), ped, false);
}

void CEventKnockOffBike::SetPedOutCar(CPed* ped) {
    CVehicle* vehicle = m_pVehicle; // dereferenced unchecked below
    m_nExitDoor = 10;
    if (field<void*>(vehicle, 0x5A0) != ped) {
        if (field<int32>(vehicle, 0x734) == 9) {
            m_nExitDoor = 11;
        } else if (field<void*>(vehicle, 0x5A8) == ped) {
            m_nExitDoor = 8;
        } else if (field<void*>(vehicle, 0x5B0) == ped) {
            m_nExitDoor = 11;
        } else if (field<void*>(vehicle, 0x5B8) == ped) {
            m_nExitDoor = 9;
        }
    }
    // Stack task; exact size BELUM TERBUKTI (frame leaves 0x48).
    alignas(16) char task[0x40];
    ext::CTaskSimpleCarSetPedOut__Ctor(task, vehicle, m_nExitDoor,
                                       true);
    field<uint8>(task, 0x1F) = 1;
    field<uint8>(task, 0x1C) = 0;
    ext::CTaskSimpleCarSetPedOut__ProcessPed(task, ped);
    ext::CCarEnterExit__RemoveCarSitAnim(ped);
    ext::CTaskSimpleCarSetPedOut__Dtor(task);
}

AnimationId CEventKnockOffBike::CalcForcesAndAnims(CPed* ped) {
    CVehicle* vehicle = m_pVehicle; // dereferenced unchecked below
    float pedMass = field<float>(ped, 0xB0);     // INFERENSI name
    float vehicleMass = field<float>(vehicle, 0xB0);
    int32 vehicleType = field<int32>(vehicle, 0x734);
    uint8 bikeFlag = 0; // INFERENSI name
    if (vehicleType == 0)
        bikeFlag = field<uint8>(vehicle, 0xB94);
    else if (vehicleType == 9)
        bikeFlag = field<uint8>(vehicle, 0xA08);

    Vec3& pedVel = field<Vec3>(ped, 0x68);
    int32 weapon = m_eWeaponUsed;
    int32 anim;

    if (weapon == 49) {
        float massRatio = pedMass / vehicleMass;
        pedVel = Vec3{m_vecColSpeed.x, m_vecColSpeed.y,
                      m_vecColSpeed.z};
        bool subType10 = field<int32>(vehicle, 0x738) == 10;
        float scale = massRatio * (subType10 ? -0.2f : -0.3f) *
                      m_fCollisionImpulse;
        ext::CPhysical__ApplyMoveForce(
            ped, Vec3{m_vecColNormal.x * scale,
                      m_vecColNormal.y * scale, 0.0f});
        subType10 = field<int32>(vehicle, 0x738) == 10; // re-read
        pedVel.z += (3.0f + (subType10 ? 3.0f : 2.0f) * randScaled()) /
                    70.0f;
        field<void*>(ped, 0x180) = vehicle;
        anim = static_cast<uint32>(static_cast<int32>(m_nDirn)) <= 3
                   ? kAnimWeapon49[m_nDirn]
                   : 15;
        field<uint64>(ped, 0x584) |= 0x8000000000000000ULL;
        ext::CPed__IsPlayer(ped); // result discarded (quirk)
        return static_cast<AnimationId>(anim);
    }
    if (weapon == 0 || weapon == 55) {
        pedVel = Vec3{m_vecColSpeed.x, m_vecColSpeed.y,
                      m_vecColSpeed.z};
        field<void*>(ped, 0x180) = vehicle;
        return static_cast<AnimationId>(191);
    }
    if (weapon == 53) {
        const Vec3& vehicleVel = field<Vec3>(vehicle, 0x68);
        pedVel = Vec3{vehicleVel.x * 0.2f, vehicleVel.y * 0.2f, 0.0f};
        field<void*>(ped, 0x180) = vehicle;
        return static_cast<AnimationId>(120);
    }
    if (weapon == 54) {
        float massRatio = pedMass / vehicleMass;
        pedVel = Vec3{m_vecColSpeed.x, m_vecColSpeed.y,
                      m_vecColSpeed.z};
        float scale = massRatio * -0.3f * m_fCollisionImpulse;
        ext::CPhysical__ApplyMoveForce(
            ped, Vec3{m_vecColNormal.x * scale,
                      m_vecColNormal.y * scale,
                      3.0f + 2.0f * randScaled()});
        field<void*>(ped, 0x180) = vehicle;
        anim = static_cast<uint32>(static_cast<int32>(m_nDirn)) <= 3
                   ? kAnimWeapon54[m_nDirn]
                   : 15;
        if (!bikeFlag)
            field<uint64>(ped, 0x584) |= 0x8000000000000000ULL;
        return static_cast<AnimationId>(anim);
    }

    // Weapon 50/51/52 and every other non-zero weapon: direction
    // path. ped+0x180 is only written in the dirn 0 branch.
    const Vec3& vehicleVel = field<Vec3>(vehicle, 0x68);
    float speed2 = vehicleVel.x * vehicleVel.x +
                   vehicleVel.y * vehicleVel.y +
                   vehicleVel.z * vehicleVel.z;
    int32 dirn = m_nDirn;
    if (dirn == 0) {
        if (speed2 < 0.09f) {
            Vec3 fwd = matrixRow(vehicle, 1);
            Vec3 up = matrixRow(vehicle, 2);
            ext::CPhysical__ApplyMoveForce(
                ped, Vec3{up.x * 5.0f + fwd.x * -6.0f,
                          up.y * 5.0f + fwd.y * -6.0f,
                          up.z * 5.0f + fwd.z * -6.0f});
        }
        field<void*>(ped, 0x180) = vehicle;
        return static_cast<AnimationId>(106);
    }
    if (dirn == 1 || dirn == 2) {
        Vec3 right = matrixRow(vehicle, 0);
        Vec3 up = matrixRow(vehicle, 2);
        if (speed2 > 0.09f) {
            pedVel = Vec3{vehicleVel.x * 0.3f, vehicleVel.y * 0.3f,
                          vehicleVel.z * 0.3f};
            ext::CPhysical__ApplyMoveForce(
                ped, Vec3{right.x * 6.0f + up.x * 5.0f,
                          right.y * 6.0f + up.y * 5.0f,
                          right.z * 6.0f + up.z * 5.0f});
            return static_cast<AnimationId>(25);
        }
        pedVel = vehicleVel;
        ext::CPhysical__ApplyMoveForce(
            ped, Vec3{right.x * 8.0f + up.x * 4.0f,
                      right.y * 8.0f + up.y * 4.0f,
                      right.z * 8.0f + up.z * 4.0f});
        return static_cast<AnimationId>(22);
    }
    if (dirn == 3) {
        Vec3 right = matrixRow(vehicle, 0);
        Vec3 up = matrixRow(vehicle, 2);
        if (speed2 > 0.09f) {
            pedVel = Vec3{vehicleVel.x * 0.3f, vehicleVel.y * 0.3f,
                          vehicleVel.z * 0.3f};
            ext::CPhysical__ApplyMoveForce(
                ped, Vec3{right.x * -6.0f + up.x * 5.0f,
                          right.y * -6.0f + up.y * 5.0f,
                          right.z * -6.0f + up.z * 5.0f});
            return static_cast<AnimationId>(27);
        }
        pedVel = vehicleVel;
        ext::CPhysical__ApplyMoveForce(
            ped, Vec3{right.x * -8.0f + up.x * 4.0f,
                      right.y * -8.0f + up.y * 4.0f,
                      right.z * -8.0f + up.z * 4.0f});
        return static_cast<AnimationId>(23);
    }
    return static_cast<AnimationId>(15);
}

bool CEventKnockOffBike::SetPedSafePosition(CPed* ped) {
    CVehicle* vehicle = m_pVehicle; // dereferenced unchecked below
    if (field<int32>(vehicle, 0x734) == 9) {
        field<int32>(vehicle, 0x838) = 0;
        field<uint8>(vehicle, 0x7A8) = 0;
        ext::CPed__SetPedPositionInCar(ped);
    }

    // Heading from the vehicle matrix. Quirk: +0x28 is read before
    // the null check, so the inline-heading branch is dead.
    char* vehicleMatrix = field<char*>(vehicle, 0x18);
    float upZ = field<float>(vehicleMatrix, 0x28);
    float heading;
    if (vehicleMatrix) {
        Vec3 fwd = matrixRow(vehicle, 1);
        heading = std::atan2(-fwd.x, fwd.y);
    } else {
        heading = field<float>(vehicle, 0x14);
    }
    if (upZ < 0.0f)
        heading = ext::CGeneral__LimitRadianAngle(heading +
                                                  3.1415927410125732f);
    field<float>(ped, 0x6C8) = heading;
    field<float>(ped, 0x6C4) = heading;
    char* pedMatrix = field<char*>(ped, 0x18);
    if (pedMatrix)
        ext::CMatrix__SetRotateZOnly(pedMatrix, heading);
    else
        field<float>(ped, 0x14) = heading;

    if (field<int32>(vehicle, 0x734) == 9 && !m_bWasDriver) {
        // Both matrices dereferenced unchecked (quirk).
        Vec3 vehicleFwd = matrixRow(vehicle, 1);
        Vec3 pedFwd = matrixRow(ped, 1);
        float dot = vehicleFwd.x * pedFwd.x +
                    vehicleFwd.y * pedFwd.y +
                    vehicleFwd.z * pedFwd.z;
        float shift = 0.8f - std::fabs(dot) * 0.8f;
        Vec3* pos = entityPos(ped);
        pos->x -= pedFwd.x * shift;
        pos->y -= pedFwd.y * shift;
        pos->z -= pedFwd.z * shift;
    }

    bool outFlag = !(field<float>(ped, 0x6AC) > 0.0f &&
                     !m_pDraggingPed);
    ext::g_pIgnoreEntity = vehicle;
    field<void*>(ped, 0x180) = vehicle;
    Vec3 savedPos = *entityPos(ped);

    // Ped vtable slot 14 (name BELUM TERBUKTI), called with false.
    auto positionOk = [&]() {
        return vcall<bool>(ped, 14, false);
    };
    auto lineOfSightClear = [&]() {
        return truthy(ext::CWorld__GetIsLineOfSightClear(
            entityPos(vehicle), entityPos(ped), true, false, false,
            true, false, false, false));
    };
    auto restorePos = [&]() {
        char* matrix = field<char*>(ped, 0x18);
        if (matrix)
            *reinterpret_cast<Vec3*>(matrix + 0x30) = savedPos;
        else
            field<Vec3>(ped, 0x8) = savedPos;
    };

    bool result;
    if (!positionOk() && lineOfSightClear()) {
        if (static_cast<uint8>(m_eWeaponUsed) != 49) {
            result = true;
            goto tail;
        }
        field<float>(field<char*>(ped, 0x18), 0x38) += 0.5f;
        if (!positionOk() && lineOfSightClear()) {
            result = true;
            goto tail;
        }
        restorePos();
        result = true;
        goto tail;
    }
    // Raise +0.6, then restore and lower -0.6, then force out.
    field<float>(field<char*>(ped, 0x18), 0x38) += 0.6f;
    if (!positionOk() && lineOfSightClear()) {
        field<void*>(ped, 0x180) = vehicle;
        result = true;
        goto tail;
    }
    restorePos();
    field<float>(field<char*>(ped, 0x18), 0x38) += -0.6f;
    if (!positionOk() && lineOfSightClear()) {
        field<void*>(ped, 0x180) = vehicle;
        result = true;
        goto tail;
    }
    if (!truthy(ext::CPed__PositionPedOutOfCollision(
            ped, m_nExitDoor, vehicle, outFlag))) {
        ext::g_pIgnoreEntity = nullptr;
        return false; // flag/reference tail skipped (quirk)
    }
    field<void*>(ped, 0x180) = vehicle;
    result = true;
tail:
    field<uint64>(ped, 0x584) |= 0x8000000000000000ULL;
    if (void* ref = field<void*>(ped, 0x6D8)) {
        ext::CEntity__CleanUpOldReference(ref,
                                          &field<void*>(ped, 0x6D8));
        field<void*>(ped, 0x6D8) = nullptr;
    }
    field<uint64>(ped, 0x584) &= ~uint64(3);
    ext::g_pIgnoreEntity = nullptr;
    return result;
}
