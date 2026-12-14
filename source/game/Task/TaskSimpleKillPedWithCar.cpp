#include "TaskSimpleKillPedWithCar.h"

#include <cmath>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity+0x08 simple-transform translate, +0x18 matrix ptr
// (basis vecs at matrix+0x00/+0x10/+0x20 named right/forward/
// up INFERENSI, translation at matrix+0x30), +0x32 model
// index (int16); physical+0x68 move speed, +0xB0 mass
// (INFERENSI name, repo CPhysical layout); vehicle+0x198
// audio entity, +0x738 vehicle type; ped+0x538 intelligence
// (event group at +0xC8), +0x584 flag qword (bit8 passed to
// CEventDamage, bits 4/36/48 rewritten at the end; names
// BELUM TERBUKTI). Model info ptr table indexed by model
// index, collision model ptr at modelInfo+0x30, box min at
// colModel+0x00 and max at colModel+0x0C (repo CColModel
// layout). Event buffers are the original stack sizes:
// CEventDamage 0x50 (hit zone +0x28, damage response +0x40,
// m_bDamageCalculated byte +0x4A), damage calculator 0x18,
// CEventVehicleHitAndRun 0x20.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtFindPlayerVehicle(int32 id, bool includeRemote)
    asm("_Z17FindPlayerVehicleib");
void* ExtGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
void ExtStartShake(void* pad, int16 duration, uint8 freq,
                   uint32 delay)
    asm("_ZN4CPad10StartShakeEshj");
void* ExtRemoveBonnet(void* vehicle)
    asm("_ZN11CAutomobile26RemoveBonnetInPedCollisionEv");
void ExtApplyTurnForce(void* physical, CVector force,
                       CVector point)
    asm("_ZN9CPhysical14ApplyTurnForceE7CVectorS0_");
void ExtApplyMoveForce(void* physical, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
int32 ExtComputePedHitSide(const void* ped, const void* physical)
    asm("_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPed"
        "RK9CPhysical");
bool ExtKnockDownPeds() asm("_ZN13CLocalisation13KnockDownPedsEv");
void ExtAddAudioEvent(void* audio, int32 event, float value)
    asm("_ZN21CAEVehicleAudioEntity13AddAudioEventEif");
void ExtHitAndRunCtor(void* self, void* ped, void* vehicle)
    asm("_ZN22CEventVehicleHitAndRunC1EP4CPedP8CVehicle");
void ExtHitAndRunDtor(void* self)
    asm("_ZN22CEventVehicleHitAndRunD1Ev");
void* ExtGetEventGlobalGroup() asm("_Z19GetEventGlobalGroupv");
void ExtEventGroupAdd(void* group, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtDamageCalcCtor(void* self, const void* entity,
                       float damage, int32 weapon, int32 piece,
                       bool flag)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf"
        "11eWeaponType14ePedPieceTypesb");
void ExtDamageCalcDtor(void* self)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void ExtComputeDamageResponse(void* self, void* ped,
                              void* response, bool flag)
    asm("_ZN28CPedDamageResponseCalculator"
        "21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void ExtEventDamageCtor(void* self, void* entity, uint32 time,
                        int32 weapon, int32 piece, uint8 hitDir,
                        bool jumpedOut, bool witnessed)
    asm("_ZN12CEventDamageC1EP7CEntityj11eWeaponType"
        "14ePedPieceTypeshbb");
void ExtEventDamageDtor(void* self)
    asm("_ZN12CEventDamageD1Ev");
bool ExtEventDamageAffectsPed(const void* self, void* ped)
    asm("_ZNK12CEventDamage10AffectsPedEP4CPed");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
int32 ExtGetVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern void* modelInfoPtrs[] asm("_ZN10CModelInfo16ms_modelInfoPtrsE");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
const T& At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

// Entity position: matrix translation, else the simple
// transform translate at +0x08 (inlined in the original).
CVector EntityPos(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    return matrix ? At<CVector>(matrix, 0x30)
                  : At<CVector>(entity, 0x08);
}

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
template <typename T>
T LoadValue() {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    T value;
    ExtLoadData(&value, static_cast<int32>(sizeof(T)));
    return value;
}

} // namespace

CTaskSimpleKillPedWithCar::CTaskSimpleKillPedWithCar(
    CVehicle* vehicle, float impulse)
    : m_pVehicle(vehicle), m_fImpulseMagnitude(impulse) {
    if (m_pVehicle)
        ExtRegisterReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
}

CTaskSimpleKillPedWithCar::~CTaskSimpleKillPedWithCar() {
    if (m_pVehicle)
        ExtCleanUpOldReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
}

CTask* CTaskSimpleKillPedWithCar::Clone() const {
    return new CTaskSimpleKillPedWithCar(m_pVehicle,
                                         m_fImpulseMagnitude);
}

int32 CTaskSimpleKillPedWithCar::GetTaskType() const {
    return 506;
}

bool CTaskSimpleKillPedWithCar::MakeAbortable(
    CPed* /*ped*/, int32 /*priority*/, const CEvent* /*event*/) {
    return false;
}

void CTaskSimpleKillPedWithCar::SetPlayerPadJolt() const {
    void* playerVehicle = ExtFindPlayerVehicle(-1, false);
    if (playerVehicle != m_pVehicle)
        return;
    // No null check: a null m_pVehicle matching a null player
    // vehicle dereferences null here (quirk, TERAMATI). The
    // original computes the speed from the player vehicle,
    // then recomputes it from m_pVehicle (same pointer) on
    // the unclamped path.
    const float mass = At<float>(m_pVehicle, 0xB0);
    auto joltValue = [mass](const void* vehicle) {
        const CVector& vel = At<CVector>(vehicle, 0x68);
        const float speed = std::sqrt(vel.y * vel.y + vel.x * vel.x +
                                      vel.z * vel.z);
        return speed * 100.0f * 2000.0f / mass + 80.0f;
    };
    int32 freq;
    if (joltValue(playerVehicle) > 250.0f)
        freq = 250;
    else
        freq = static_cast<int32>(joltValue(m_pVehicle));
    // Unsigned division in the original; arm64 udiv by zero
    // yields 0, guarded here against host UB (same result).
    const uint32 duration =
        freq == 0 ? 0u : 40000u / static_cast<uint32>(freq);
    ExtStartShake(ExtGetPad(0), static_cast<int16>(duration),
                  static_cast<uint8>(freq), 0);
}

void CTaskSimpleKillPedWithCar::DamageCarBonnet(
    const CPed* ped) const {
    // m_pVehicle dereferenced unchecked (quirk, TERAMATI).
    if (At<int32>(m_pVehicle, 0x738) != 0)
        return;
    void* bonnet = ExtRemoveBonnet(m_pVehicle);
    if (!bonnet)
        return;
    // rand() scaled by 2^-31 (float at 0x70C0E0) into [0, 1).
    const float random =
        static_cast<float>(std::rand()) * (1.0f / 2147483648.0f);
    const void* matrix = At<void*>(m_pVehicle, 0x18);
    const CVector& right = At<CVector>(matrix, 0x00);
    const CVector& forward = At<CVector>(matrix, 0x10);
    const CVector& up = At<CVector>(matrix, 0x20);
    const CVector& pedVel = At<CVector>(ped, 0x68);
    const float sign = random > 0.5f ? 0.1f : -0.1f;
    At<CVector>(bonnet, 0x68) =
        CVector(pedVel.x + right.x * sign + up.x * 0.5f,
                pedVel.y + right.y * sign + up.y * 0.5f,
                pedVel.z + right.z * sign + up.z * 0.5f);
    ExtApplyTurnForce(bonnet,
                      CVector(up.x * 10.0f, up.y * 10.0f,
                              up.z * 10.0f),
                      forward);
}

bool CTaskSimpleKillPedWithCar::ProcessPed(CPed* ped) {
    // m_pVehicle dereferenced unchecked throughout (quirk,
    // TERAMATI); m_fImpulseMagnitude is never read.
    CVehicle* vehicle = m_pVehicle;
    const CVector pedPos = EntityPos(ped);
    const CVector vehiclePos = EntityPos(vehicle);
    const void* matrix = At<void*>(vehicle, 0x18);
    const CVector& right = At<CVector>(matrix, 0x00);
    const CVector& forward = At<CVector>(matrix, 0x10);
    const CVector& up = At<CVector>(matrix, 0x20);
    const CVector& vehicleVel = At<CVector>(vehicle, 0x68);
    const void* modelInfo =
        modelInfoPtrs[At<int16>(vehicle, 0x32)];
    const void* colModel = At<void*>(modelInfo, 0x30);
    const float minY = At<float>(colModel, 0x04);
    const float maxX = At<float>(colModel, 0x0C);
    const float maxY = At<float>(colModel, 0x10);

    const CVector diff(pedPos.x - vehiclePos.x,
                       pedPos.y - vehiclePos.y,
                       pedPos.z - vehiclePos.z);
    const float lateral = diff.x * right.x + diff.y * right.y +
                          diff.z * right.z;
    const float forwardSpeed = forward.x * vehicleVel.x +
                               forward.y * vehicleVel.y +
                               forward.z * vehicleVel.z;
    int32 hitSide = ExtComputePedHitSide(ped, vehicle);

    int32 weapon;  // 49 rammed / 50 run over (TERAMATI values)
    int32 zoneKey; // 3/4/5, mapped to a hit zone below
    auto runOver = [&]() {
        At<CVector>(ped, 0x68) =
            CVector(vehicleVel.x * 0.9f, vehicleVel.y * 0.9f,
                    0.0f);
        if (ExtKnockDownPeds())
            ExtAddAudioEvent(
                static_cast<uint8*>(static_cast<void*>(vehicle)) +
                    0x198,
                119, 0.0f);
        if ((hitSide | 2) == 3)
            hitSide = 0;
    };

    if (std::fabs(lateral) > maxX * 0.99f) {
        zoneKey = lateral > 0.0f ? 4 : 3;
        const float dotForward = diff.x * forward.x +
                                 diff.y * forward.y +
                                 diff.z * forward.z;
        const float boundY = forwardSpeed > 0.0f ? maxY : minY;
        if (std::fabs(dotForward) < std::fabs(boundY * 0.85f)) {
            runOver();
            weapon = 50;
        } else {
            weapon = 49;
        }
    } else {
        const float dotUp =
            diff.x * up.x + diff.y * up.y + diff.z * up.z;
        if (dotUp <= 0.1f) {
            runOver();
            zoneKey = 5;
            weapon = 50;
        } else {
            // Names of a/b BELUM TERBUKTI; formulas TERAMATI.
            // -0.0f is the float at 0x7134D8.
            float a, b;
            if (forward.z < -0.2f) {
                a = vehiclePos.z +
                    (minY * forward.z + up.x * up.z);
                b = (forwardSpeed > 0.0f ? maxY : -0.0f) - minY;
            } else if (forward.z > 0.1f) {
                a = vehiclePos.z +
                    (maxY * forward.z + up.x * up.z);
                b = forwardSpeed > 0.0f ? maxY : maxY - minY;
            } else {
                a = vehiclePos.z + up.x * up.z;
                b = forwardSpeed > 0.0f ? maxY : -minY;
            }
            const float speed =
                std::sqrt(vehicleVel.y * vehicleVel.y +
                          vehicleVel.x * vehicleVel.x +
                          vehicleVel.z * vehicleVel.z);
            const float scale = (a - pedPos.z) / (b / speed);
            CVector vel = vehicleVel;
            vel.Normalise();
            At<CVector>(ped, 0x68) =
                CVector(vel.x * scale, vel.y * scale,
                        vel.z * scale);
            DamageCarBonnet(ped);
            zoneKey = 4;
            weapon = 49;
        }
    }

    alignas(8) char hitAndRun[0x20];
    ExtHitAndRunCtor(hitAndRun, ped, vehicle);
    ExtEventGroupAdd(ExtGetEventGlobalGroup(), hitAndRun, false);

    alignas(8) char calc[0x18];
    // Piece 9 here is a placeholder the event patch below
    // does not propagate to the calculator (quirk, TERAMATI).
    ExtDamageCalcCtor(calc, vehicle, ms_fDamage, weapon, 9,
                      false);
    alignas(8) char event[0x50];
    ExtEventDamageCtor(
        event, vehicle, timeInMilliseconds, weapon, 9,
        static_cast<uint8>(hitSide), false,
        (At<uint64>(ped, 0x584) >> 8) & 1);
    // Hit-zone table at 0x760630 indexed by (zoneKey ^ 4) & 7,
    // applied only when bit ((zoneKey ^ 4) & 7) of 0xA3 is set
    // (compiler switch shape, TERAMATI; reachable zoneKeys
    // 3/4/5 map to zones 6/4/9).
    const int32 kHitZones[8] = {4, 9, 9, 9, 9, 5, 9, 6};
    const uint32 zoneIndex =
        static_cast<uint32>(zoneKey ^ 4) & 7;
    if ((0xA3u >> zoneIndex) & 1)
        At<int32>(event, 0x28) = kHitZones[zoneIndex];
    if (ExtEventDamageAffectsPed(event, ped))
        ExtComputeDamageResponse(calc, ped, event + 0x40, true);
    else
        At<uint8>(event, 0x4A) = 1;
    ExtEventGroupAdd(
        static_cast<uint8*>(At<void*>(ped, 0x538)) + 0xC8, event,
        false);

    SetPlayerPadJolt();

    uint64& pedFlags = At<uint64>(ped, 0x584);
    pedFlags &= ~((uint64(1) << 4) | (uint64(1) << 36) |
                  (uint64(1) << 48));
    if (zoneKey == 4)
        pedFlags |= uint64(1) << 36;

    CVector force = diff;
    force.Normalise();
    const float massRatio = At<float>(vehicle, 0xB0) / 1400.0f;
    const float forceScale =
        massRatio > 1.0f ? -100.0f : massRatio * -100.0f;
    ExtApplyMoveForce(vehicle,
                      CVector(force.x * forceScale,
                              force.y * forceScale,
                              force.z * forceScale));

    ExtEventDamageDtor(event);
    ExtDamageCalcDtor(calc);
    ExtHitAndRunDtor(hitAndRun);
    return true;
}

void CTaskSimpleKillPedWithCar::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 506) {
        ExtClassSerializeError(506, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pVehicle ? ExtGetVehicleRef(m_pVehicle)
                                 : -1);
    SaveValue<float>(m_fImpulseMagnitude);
}

CTask* CTaskSimpleKillPedWithCar::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CVehicle* vehicle = ref == -1
        ? nullptr
        : static_cast<CVehicle*>(ExtGetVehicle(ref));
    const float impulse = LoadValue<float>();
    return new CTaskSimpleKillPedWithCar(vehicle, impulse);
}
