#include "TaskComplexEvasiveDiveAndGetUp.h"

#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x20 clump pointer passed to RpAnimBlendClumpGetAssociation
// (field name BELUM TERBUKTI), +0x6C4/+0x6C8 heading floats
// (names BELUM TERBUKTI; both written in CreateNextSubTask).
// Inline subtask layouts (ctors inlined here):
// Pause 0x20: ptr +0x10 = 0, int16 +0x18 = 0 (bytes
// +0x1A..0x1B untouched), int +0x1C = m_iUnconsciousTime.
// EvasiveDive 0x28: ptr +0x10 = m_pTargetVehicle, byte
// +0x18 = 0 (bytes +0x19..0x1F untouched), ptr +0x20 = 0.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtGetUpCtor(void* self) asm("_ZN16CTaskSimpleGetUpC1Ev");
void ExtAchieveHeadingCtor(void* self, float heading,
                           float arg2, float arg3)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
float ExtGetRadianAngleBetweenPoints(float x1, float y1,
                                     float x2, float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
int32 ExtGettPoolVehicleRef(void* vehicle)
    asm("_Z18GettPoolVehicleRefP8CVehicle");
void* ExtGetVehicle(int32 ref) asm("_ZN6CPools10GetVehicleEi");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtEvasiveDive[] asm("_ZTV22CTaskSimpleEvasiveDive")
    __attribute__((weak));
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

using Self = CTaskComplexEvasiveDiveAndGetUp;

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

Self::CTaskComplexEvasiveDiveAndGetUp(CVehicle* targetVehicle,
                                      int32 unconsciousTime,
                                      const CVector& diveDir,
                                      bool achieveHeadingFirst)
    : m_pTargetVehicle(targetVehicle),
      m_iUnconsciousTime(unconsciousTime), m_vDiveDir(diveDir),
      m_bAchieveHeadingFirst(achieveHeadingFirst) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexEvasiveDiveAndGetUp() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, m_iUnconsciousTime,
                    m_vDiveDir, m_bAchieveHeadingFirst);
}

int32 Self::GetTaskType() const { return 504; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // No null check on the subtask (quirk, TERAMATI); it is
    // asked first whatever the priority.
    const bool aborted =
        m_pSubTask->MakeAbortable(ped, priority, event);
    if (priority == 2 && aborted) {
        // Anim 127 (name BELUM TERBUKTI) on the ped clump gets
        // its +0x34 float forced to -1000.0f (field name
        // BELUM TERBUKTI).
        void* assoc =
            ExtGetAssociation(At<void*>(ped, 0x20), 127);
        if (assoc)
            At<float>(assoc, 0x34) = -1000.0f;
    }
    return aborted;
}

float Self::ComputeTargetHeading() const {
    return ExtGetRadianAngleBetweenPoints(m_vDiveDir.x,
                                          m_vDiveDir.y, 0.0f,
                                          0.0f);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // No null check on the subtask (quirk, TERAMATI).
    switch (m_pSubTask->GetTaskType()) {
    case 202: { // Pause -> GetUp, heading turned by -pi/2
        const float heading =
            ExtLimitRadianAngle(At<float>(ped, 0x6C4)) +
            (-1.5707963705062866f); // const at 0x73AB58
        At<float>(ped, 0x6C4) = heading;
        At<float>(ped, 0x6C8) = heading;
        return CreateSubTask(205);
    }
    case 205: // GetUp -> finished
        return CreateSubTask(1302);
    case 503: // EvasiveDive -> Pause
        return CreateSubTask(202);
    case 902: // AchieveHeading -> EvasiveDive
        return CreateSubTask(503);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    return CreateSubTask(m_bAchieveHeadingFirst ? 902 : 503);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

CTask* Self::CreateSubTask(int32 type) const {
    switch (type) {
    case 202: { // inline CTaskSimplePause(m_iUnconsciousTime)
        void* task = ExtTaskNew(0x20);
        ExtTaskSimpleCtor(task);
        At<uint16>(task, 0x18) = 0;
        At<void*>(task, 0x10) = nullptr;
        At<int32>(task, 0x1C) = m_iUnconsciousTime;
        At<void*>(task, 0) = vtPause + 0x10;
        return static_cast<CTask*>(task);
    }
    case 205: { // CTaskSimpleGetUp(), real ctor
        void* task = ExtTaskNew(0x20);
        ExtGetUpCtor(task);
        return static_cast<CTask*>(task);
    }
    case 503: { // inline CTaskSimpleEvasiveDive(vehicle)
        void* task = ExtTaskNew(0x28);
        ExtTaskSimpleCtor(task);
        At<void*>(task, 0) = vtEvasiveDive + 0x10;
        At<void*>(task, 0x10) = m_pTargetVehicle;
        At<uint8>(task, 0x18) = 0;
        At<void*>(task, 0x20) = nullptr;
        if (m_pTargetVehicle)
            ExtRegisterReference(
                m_pTargetVehicle,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x10));
        return static_cast<CTask*>(task);
    }
    case 902: { // CTaskSimpleAchieveHeading(heading, 2, tol)
        void* task = ExtTaskNew(0x20);
        const float heading = ComputeTargetHeading();
        ExtAchieveHeadingCtor(task, heading, 2.0f,
                              headingTolerance);
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 504) {
        ExtClassSerializeError(504, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pTargetVehicle
                         ? ExtGettPoolVehicleRef(m_pTargetVehicle)
                         : -1);
    SaveValue<int32>(m_iUnconsciousTime);
    SaveValue<CVector>(m_vDiveDir);
    // The bool is saved in place, no malloc/free copy (quirk,
    // TERAMATI).
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bAchieveHeadingFirst, 1);
}

CTask* Self::CreateTask() {
    const int32 vehicleRef = LoadValue<int32>();
    CVehicle* vehicle =
        vehicleRef == -1
            ? nullptr
            : static_cast<CVehicle*>(ExtGetVehicle(vehicleRef));
    const int32 unconsciousTime = LoadValue<int32>();
    const CVector diveDir = LoadValue<CVector>();
    const uint8 achieveHeadingFirst = LoadValue<uint8>();
    return new Self(vehicle, unconsciousTime, diveDir,
                    achieveHeadingFirst != 0);
}
