#include "TaskComplexHitPedWithCar.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// vehicle+0x18 matrix ptr (basis vecs at matrix+0x00/+0x10),
// ped+0x138 float compared against -0.8f in HitHurtsPed (name
// BELUM TERBUKTI), hurt subtask byte at +0x1C (cleared here,
// read by CreateNextSubTask; name BELUM TERBUKTI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtFallAndGetUpCtor(void* self, int32 anim, int32 group,
                         int32 downTime)
    asm("_ZN24CTaskComplexFallAndGetUpC1E11AnimationId"
        "12AssocGroupIdi");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float speed, int32 type, const char* name,
                    bool flag)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId11AnimationId"
        "fiPKcb");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
int32 ExtComputePedHitSide(const void* ped, const void* physical)
    asm("_ZN20CPedGeometryAnalyser17ComputePedHitSideERK4CPed"
        "RK9CPhysical");
int32 ExtComputeEntityHitSide(const void* ped, void* entity)
    asm("_ZN20CPedGeometryAnalyser20ComputeEntityHitSideERK4CPed"
        "R7CEntity");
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
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables, so
// the inline subtasks' vtable pointers read as 0x10 there.
extern char vtNone[] asm("_ZTV15CTaskSimpleNone")
    __attribute__((weak));
extern char vtHitFromBehind[]
    asm("_ZTV24CTaskSimpleHitFromBehind")
    __attribute__((weak));
extern char vtEvasiveStep[]
    asm("_ZTV23CTaskComplexEvasiveStep") __attribute__((weak));
extern char vtKillPedWithCar[]
    asm("_ZTV25CTaskSimpleKillPedWithCar")
    __attribute__((weak));
extern char vtHurtPedWithCar[]
    asm("_ZTV25CTaskSimpleHurtPedWithCar")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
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

// Anim table at 0x760618 indexed by m_iPedHitSide-1 unsigned;
// any other side (including 0) falls back to 26 (TERAMATI).
int32 FallAnim(int32 hitSide) {
    static const int32 kAnims[3] = {25, 24, 27};
    const uint32 index = static_cast<uint32>(hitSide - 1);
    return index <= 2 ? kAnims[index] : 26;
}

} // namespace

const float CTaskComplexHitPedWithCar::ms_iDownTime = 1000.0f;
const float CTaskComplexHitPedWithCar::ms_fMinDamageImpulse =
    6.0f;
const float CTaskComplexHitPedWithCar::ms_fMinDieImpulse = 12.0f;
const float CTaskComplexHitPedWithCar::ms_fMinPlayerDamageImpulse =
    10.0f;
const float CTaskComplexHitPedWithCar::ms_fMinPlayerDieImpulse =
    20.0f;
const float CTaskComplexHitPedWithCar::ms_fMinVertDamageImpulse =
    3.0f;

CTaskComplexHitPedWithCar::CTaskComplexHitPedWithCar(
    CVehicle* vehicle, float impulse)
    : m_pVehicle(vehicle),
      m_fImpulseMagnitude(impulse),
      // (int)ms_iDownTime in the original, folded to 1000.
      m_iDownTime(1000) {
    // m_iPedHitSide/m_vMoveDir untouched (quirk, TERAMATI).
    if (m_pVehicle)
        ExtRegisterReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
}

CTaskComplexHitPedWithCar::~CTaskComplexHitPedWithCar() {
    if (m_pVehicle)
        ExtCleanUpOldReference(
            m_pVehicle, reinterpret_cast<void**>(&m_pVehicle));
}

CTask* CTaskComplexHitPedWithCar::Clone() const {
    return new CTaskComplexHitPedWithCar(m_pVehicle,
                                         m_fImpulseMagnitude);
}

int32 CTaskComplexHitPedWithCar::GetTaskType() const {
    return 505;
}

CTask* CTaskComplexHitPedWithCar::ControlSubTask(CPed* /*ped*/) {
    return m_pSubTask;
}

CTask* CTaskComplexHitPedWithCar::CreateNextSubTask(
    CPed* /*ped*/) {
    // No null check on m_pSubTask in the original (TERAMATI).
    if (m_pSubTask->GetTaskType() == 507 &&
        At<uint8>(m_pSubTask, 0x1C) == 0)
        return CreateSubTask(208);
    return nullptr;
}

CTask* CTaskComplexHitPedWithCar::CreateFirstSubTask(CPed* ped) {
    m_iPedHitSide = ExtComputePedHitSide(ped, m_pVehicle);
    if (HitKillsPed(ped))
        return CreateSubTask(506);
    if (HitHurtsPed(ped))
        return CreateSubTask(507);
    m_vMoveDir = ComputeEvasiveStepMoveDir(*ped, m_pVehicle);
    return CreateSubTask(502);
}

bool CTaskComplexHitPedWithCar::HitKillsPed(CPed* ped) const {
    const float limit = ExtIsPlayer(ped)
        ? ms_fMinPlayerDieImpulse
        : ms_fMinDieImpulse;
    return m_fImpulseMagnitude > limit;
}

bool CTaskComplexHitPedWithCar::HitHurtsPed(CPed* ped) const {
    const float limit = ExtIsPlayer(ped)
        ? ms_fMinPlayerDamageImpulse
        : ms_fMinDamageImpulse;
    if (m_fImpulseMagnitude > limit)
        return true;
    // ped+0x138 name BELUM TERBUKTI (vertical speed
    // INFERENSI); -0.8f is the float at 0x73E938.
    return m_fImpulseMagnitude > ms_fMinVertDamageImpulse &&
           At<float>(ped, 0x138) < -0.8f;
}

CVector CTaskComplexHitPedWithCar::ComputeEvasiveStepMoveDir(
    const CPed& ped, CVehicle* vehicle) {
    const int32 side = ExtComputeEntityHitSide(&ped, vehicle);
    void* matrix = At<void*>(vehicle, 0x18);
    const CVector& vec0 = At<CVector>(matrix, 0x00);
    const CVector& vec1 = At<CVector>(matrix, 0x10);
    switch (side) {
    case 0:
        return vec1;
    case 1:
        return CVector(-vec0.x, -vec0.y, -vec0.z);
    case 2:
        return CVector(-vec1.x, -vec1.y, -vec1.z);
    case 3:
        return vec0;
    default:
        // Original returns whatever s0-s2 held (quirk,
        // TERAMATI); deviation: zero instead of garbage.
        return CVector(0.0f, 0.0f, 0.0f);
    }
}

CTask* CTaskComplexHitPedWithCar::CreateSubTask(int32 type) {
    switch (type) {
    case 200: { // CTaskSimpleNone, inline
        void* task = ExtTaskNew(0x10);
        ExtTaskSimpleCtor(task);
        At<void*>(task, 0) = vtNone + 0x10;
        return static_cast<CTask*>(task);
    }
    case 208: { // CTaskComplexFallAndGetUp
        void* task = ExtTaskNew(0x28);
        ExtFallAndGetUpCtor(task, FallAnim(m_iPedHitSide), 0,
                            m_iDownTime);
        return static_cast<CTask*>(task);
    }
    case 414: { // CTaskSimpleHitFromBehind over RunAnim base
        void* task = ExtTaskNew(0x30);
        ExtRunAnimCtor(task, 0, 40, 4.0f, 414, "HitFromBehind",
                       false);
        At<void*>(task, 0) = vtHitFromBehind + 0x10;
        return static_cast<CTask*>(task);
    }
    case 502: { // CTaskComplexEvasiveStep, inline
        void* task = ExtTaskNew(0x30);
        ExtTaskComplexCtor(task);
        At<void*>(task, 0) = vtEvasiveStep + 0x10;
        At<CVector>(task, 0x18) = m_vMoveDir;
        At<void*>(task, 0x28) = m_pVehicle;
        if (m_pVehicle)
            ExtRegisterReference(
                m_pVehicle,
                &At<void*>(task, 0x28));
        return static_cast<CTask*>(task);
    }
    case 506: // CTaskSimpleKillPedWithCar, inline
    case 507: { // CTaskSimpleHurtPedWithCar, inline
        void* task = ExtTaskNew(0x20);
        ExtTaskSimpleCtor(task);
        At<void*>(task, 0) =
            (type == 506 ? vtKillPedWithCar : vtHurtPedWithCar) +
            0x10;
        At<void*>(task, 0x10) = m_pVehicle;
        At<float>(task, 0x18) = m_fImpulseMagnitude;
        if (type == 507)
            At<uint8>(task, 0x1C) = 0;
        if (m_pVehicle)
            ExtRegisterReference(m_pVehicle,
                                 &At<void*>(task, 0x10));
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

void CTaskComplexHitPedWithCar::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 505) {
        ExtClassSerializeError(505, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pVehicle ? ExtGetVehicleRef(m_pVehicle)
                                 : -1);
    SaveValue<float>(m_fImpulseMagnitude);
}

CTask* CTaskComplexHitPedWithCar::CreateTask() {
    const int32 ref = LoadValue<int32>();
    CVehicle* vehicle = ref == -1
        ? nullptr
        : static_cast<CVehicle*>(ExtGetVehicle(ref));
    const float impulse = LoadValue<float>();
    return new CTaskComplexHitPedWithCar(vehicle, impulse);
}
