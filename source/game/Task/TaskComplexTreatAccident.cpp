#include "TaskComplexTreatAccident.h"

#include <cstddef>
#include <cstdlib>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// accident +0x00 injured ped; entity +0x08 position (when no
// matrix), +0x18 matrix ptr (position at matrix+0x30);
// injured ped +0x588 flags byte (bit3 set = no treatment,
// INFERENSI dead/dying), +0x92C int32 stamped with
// CTimer::m_snTimeInMilliseconds; ped +0x6C4/+0x6C8 heading
// floats (INFERENSI current/desired). The inline GiveCPR
// subtask (size 0x30): flags byte +0x10 (bits 0-1 replaced
// with 01, the rest left as allocated — quirk), accident
// +0x18, pointer +0x20 set null. TaskSimpleNone is 0x10.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtGetBonePosition(void* ped, float* pos, uint32 bone,
                        bool flag)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
void ExtPedSay(void* ped, uint16 phrase, uint32 delay,
               float volume, uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
float ExtGetRadianAngleBetweenPoints(float x1, float y1, float x2,
                                     float y2)
    asm("_ZN8CGeneral27GetRadianAngleBetweenPointsEffff");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void ExtAchieveHeadingCtor(void* self, float heading, float a,
                           float b)
    asm("_ZN25CTaskSimpleAchieveHeadingC1Efff");
void ExtLookAt(void* manager, char* name, void* ped, void* entity,
               int32 a, int32 b, void* pos, uint8 c, float d,
               int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3d"
        "hfiih");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
extern char ikChainMan[] asm("g_ikChainMan");
extern uint32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading"
        "25ms_fHeadingChangeRateFracE");
extern float headingTolerance
    asm("_ZN25CTaskSimpleAchieveHeading20ms_fHeadingToleranceE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtGiveCPR[] asm("_ZTV18CTaskSimpleGiveCPR")
    __attribute__((weak));
extern char vtNone[] asm("_ZTV15CTaskSimpleNone")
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

using Self = CTaskComplexTreatAccident;

CPed* InjuredPed(const Self* self) {
    return At<CPed*>(self->m_pAccident, 0x0);
}

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

CTask* MakeGiveCPR(Self* self) {
    void* task = ExtTaskNew(0x30);
    ExtTaskSimpleCtor(task);
    const uint8 flags = At<uint8>(task, 0x10);
    At<CAccident*>(task, 0x18) = self->m_pAccident;
    At<void*>(task, 0x20) = nullptr;
    SetVTable(task, vtGiveCPR);
    At<uint8>(task, 0x10) = (flags & 0xFC) | 1;
    return static_cast<CTask*>(task);
}
CTask* MakeNone() {
    void* task = ExtTaskNew(0x10);
    ExtTaskSimpleCtor(task);
    SetVTable(task, vtNone);
    return static_cast<CTask*>(task);
}

bool Treatable(CPed* injuredPed) {
    return injuredPed && !(At<uint8>(injuredPed, 0x588) & 8);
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

Self::CTaskComplexTreatAccident(CAccident* accident)
    : m_pAccident(accident) {}

Self::~CTaskComplexTreatAccident() {}

CTask* Self::Clone() const { return new Self(m_pAccident); }

int32 Self::GetTaskType() const { return 101; }

CTask* Self::CreateTask() {
    const int32 pedRef = LoadValue<int32>();
    CPed* injuredPed =
        pedRef == -1 ? nullptr
                     : static_cast<CPed*>(ExtGetPed(pedRef));
    void* task = ExtTaskNew(0x20);
    // Global operator new (TERAMATI); the accident's tail
    // bytes past +0x0A are left as allocated (quirk).
    void* accident = ::operator new(0x10);
    At<CPed*>(accident, 0x0) = injuredPed;
    At<uint16>(accident, 0x8) = 0;
    return ::new (task) Self(static_cast<CAccident*>(accident));
}

void Self::Serialize() {
    SaveValue(GetTaskType());
    if (GetTaskType() != 101) {
        ExtClassSerializeError(101, GetTaskType());
        return;
    }
    // m_pAccident dereferenced unchecked (quirk, TERAMATI).
    CPed* injuredPed = InjuredPed(this);
    SaveValue(injuredPed ? ExtGetPedRef(injuredPed) : -1);
}

float Self::ComputeHeading(const CPed& ped) const {
    float a[3], b[3];
    ExtGetBonePosition(InjuredPed(this), a, 5, false);
    ExtGetBonePosition(InjuredPed(this), b, 1, false);
    const void* matrix = At<void*>(&ped, 0x18);
    const uint8* pos = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : reinterpret_cast<const uint8*>(&ped) + 0x8;
    const float* xy = reinterpret_cast<const float*>(pos);
    return ExtLimitRadianAngle(ExtGetRadianAngleBetweenPoints(
        (a[0] + b[0]) * 0.5f, (a[1] + b[1]) * 0.5f, xy[0], xy[1]));
}

CTask* Self::CreateSubTask(int32 type, const CPed* ped) {
    switch (type) {
    case 102:
        return MakeGiveCPR(this);
    case 200:
        return MakeNone();
    case 902: {
        const float heading = ComputeHeading(*ped);
        void* task = ExtTaskNew(0x20);
        ExtAchieveHeadingCtor(task, heading, headingChangeRateFrac,
                              headingTolerance);
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // m_pAccident dereferenced unchecked (quirk, TERAMATI).
    CPed* injuredPed = InjuredPed(this);
    if (!Treatable(injuredPed))
        return CreateSubTask(200, ped);
    At<uint32>(injuredPed, 0x92C) = timeInMilliseconds;
    ExtPedSay(ped, 232, 0, 1.0f, 0, 0, 0);
    // String literal read at 0x76069C in the locked build.
    ExtLookAt(ikChainMan, const_cast<char*>("TaskTreatAccident"),
              ped, injuredPed, 5000, 5, nullptr, 1, 0.25f, 500, 3,
              0);
    return CreateSubTask(902, ped);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // m_pSubTask and m_pAccident dereferenced unchecked
    // (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() != 902)
        return nullptr;
    CPed* injuredPed = InjuredPed(this);
    if (!Treatable(injuredPed))
        return nullptr;
    At<uint32>(injuredPed, 0x92C) = timeInMilliseconds;
    CTask* subTask = MakeGiveCPR(this);
    const float heading = ComputeHeading(*ped);
    At<float>(ped, 0x6C4) = heading;
    At<float>(ped, 0x6C8) = heading;
    return subTask;
}

CTask* Self::ControlSubTask(CPed*) { return m_pSubTask; }
