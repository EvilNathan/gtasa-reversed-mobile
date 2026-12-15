#include "TaskSimpleHurtPedWithCar.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// entity+0x08 simple-transform translate, +0x18 matrix ptr
// (translation at matrix+0x30); physical+0x68 move speed,
// +0xB0 mass (INFERENSI name, repo CPhysical layout);
// ped+0x538 intelligence (event group at +0xC8), +0x584 flag
// qword (bit8 passed to CEventDamage, bits 0/36 cleared;
// names BELUM TERBUKTI). Event buffers are the original
// stack sizes: CEventDamage 0x50 (damage response +0x40,
// response m_bKilled byte +0x48, m_bDamageCalculated byte
// +0x4A), damage calculator 0x18.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
int32 ExtComputePedHitSide(const void* ped, const void* physical)
    asm("_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPed"
        "RK9CPhysical");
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
void ExtEventGroupAdd(void* group, void* event, bool persistent)
    asm("_ZN11CEventGroup3AddER6CEventb");
void ExtNormalise(CVector* self) asm("_ZN7CVector9NormaliseEv");
void ExtApplyMoveForce(void* physical, CVector force)
    asm("_ZN9CPhysical14ApplyMoveForceE7CVector");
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

CTaskSimpleHurtPedWithCar::CTaskSimpleHurtPedWithCar(
    CVehicle* vehicle, float impulse)
    : m_pVehicle(vehicle), m_fImpulseMagnitude(impulse),
      m_bWillKillPed(false) {
    if (m_pVehicle)
        ExtRegisterReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
}

CTaskSimpleHurtPedWithCar::~CTaskSimpleHurtPedWithCar() {
    if (m_pVehicle)
        ExtCleanUpOldReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
}

CTask* CTaskSimpleHurtPedWithCar::Clone() const {
    // m_bWillKillPed is not copied (quirk, TERAMATI).
    return new CTaskSimpleHurtPedWithCar(m_pVehicle,
                                         m_fImpulseMagnitude);
}

int32 CTaskSimpleHurtPedWithCar::GetTaskType() const {
    return 507;
}

bool CTaskSimpleHurtPedWithCar::MakeAbortable(
    CPed* /*ped*/, int32 /*priority*/, const CEvent* /*event*/) {
    return false;
}

bool CTaskSimpleHurtPedWithCar::ProcessPed(CPed* ped) {
    // m_pVehicle dereferenced unchecked below and
    // m_fImpulseMagnitude is never read (quirks, TERAMATI).
    CVehicle* vehicle = m_pVehicle;
    const int32 hitSide = ExtComputePedHitSide(ped, vehicle);

    alignas(8) char calc[0x18];
    ExtDamageCalcCtor(calc, vehicle, ms_fDamage, 49, 3, false);
    alignas(8) char event[0x50];
    ExtEventDamageCtor(
        event, vehicle, timeInMilliseconds, 49, 3,
        static_cast<uint8>(hitSide), false,
        (At<uint64>(ped, 0x584) >> 8) & 1);
    if (ExtEventDamageAffectsPed(event, ped))
        ExtComputeDamageResponse(calc, ped, event + 0x40, true);
    // No else: m_bDamageCalculated (+0x4A) is left as the
    // event ctor made it when the ped is not affected
    // (quirk, TERAMATI; KillPedWithCar sets it).
    m_bWillKillPed = At<uint8>(event, 0x48) != 0;
    if (m_bWillKillPed)
        ExtEventGroupAdd(
            static_cast<uint8*>(At<void*>(ped, 0x538)) + 0xC8,
            event, false);

    At<uint64>(ped, 0x584) &=
        ~((uint64(1) << 0) | (uint64(1) << 36));

    const CVector& vehicleVel = At<CVector>(vehicle, 0x68);
    At<CVector>(ped, 0x68) =
        CVector(vehicleVel.x * 0.75f, vehicleVel.y * 0.75f,
                0.0f);

    const CVector pedPos = EntityPos(ped);
    const CVector vehiclePos = EntityPos(vehicle);
    CVector force(pedPos.x - vehiclePos.x,
                  pedPos.y - vehiclePos.y,
                  pedPos.z - vehiclePos.z);
    ExtNormalise(&force);
    // 1400.0f at 0x75292C, -60.0f at 0x73E760 (TERAMATI).
    const float massRatio = At<float>(vehicle, 0xB0) / 1400.0f;
    const float forceScale =
        massRatio > 1.0f ? -60.0f : massRatio * -60.0f;
    ExtApplyMoveForce(vehicle,
                      CVector(force.x * forceScale,
                              force.y * forceScale,
                              force.z * forceScale));

    ExtEventDamageDtor(event);
    ExtDamageCalcDtor(calc);
    return true;
}

void CTaskSimpleHurtPedWithCar::Serialize() {
    // m_bWillKillPed is not serialized (quirk, TERAMATI).
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 507) {
        ExtClassSerializeError(507, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pVehicle ? ExtGetVehicleRef(m_pVehicle)
                                 : -1);
    SaveValue<float>(m_fImpulseMagnitude);
}

CTask* CTaskSimpleHurtPedWithCar::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CVehicle* vehicle = ref == -1
        ? nullptr
        : static_cast<CVehicle*>(ExtGetVehicle(ref));
    const float impulse = LoadValue<float>();
    return new CTaskSimpleHurtPedWithCar(vehicle, impulse);
}
