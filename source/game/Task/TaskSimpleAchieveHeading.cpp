#include "TaskSimpleAchieveHeading.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped fields (names
// INFERENSI from Peds/Ped.h): +0x08 placement position, +0x18
// matrix pointer (position at matrix+0x30), +0x538 ped
// intelligence (task manager at +0x08), +0x585 flag byte bit 0
// (name BELUM TERBUKTI), +0x6C4 current heading, +0x6C8
// desired heading, +0x6CC heading change rate. Ped vtable
// slot 24 is SetMoveAnim (INFERENSI from Peds/Ped.h).

namespace {

extern "C" {
extern char gIkChainMan[] asm("g_ikChainMan");
bool ExtIsLooking(void* self, CPed* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtAbortLookAt(void* self, CPed* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void* ExtGetLookAtEntity(void* self, CPed* ped)
    asm("_ZN16IKChainManager_c15GetLookAtEntityEP4CPed");
void ExtLookAt(void* self, const char* name, CPed* ped,
               void* entity, int32 a, int32 b, float* pos,
               uint8 c, float d, int32 e, int32 f, uint8 g)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3d"
        "hfiih");
void ExtRestoreHeadingRate(CPed* ped)
    asm("_ZN4CPed18RestoreHeadingRateEv");
void ExtSetMoveState(CPed* ped, int32 moveState)
    asm("_ZN4CPed12SetMoveStateE10eMoveState");
void* ExtGetPad(int32 pad) asm("_ZN4CPad6GetPadEi");
void* ExtFindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
bool ExtGetIsOnScreen(void* entity)
    asm("_ZN7CEntity13GetIsOnScreenEv");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
float ExtLimitRadianAngle(float angle)
    asm("_ZN8CGeneral16LimitRadianAngleEf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
extern uint8 useDataFence asm("UseDataFence");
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

using Self = CTaskSimpleAchieveHeading;

// Inlined in QuitIK/MakeAbortable/ProcessPed in the original.
void QuitIKBody(Self* self, CPed* ped) {
    // m_bDoingIK is not cleared (quirk, TERAMATI).
    if (self->m_bDoingIK && ExtIsLooking(gIkChainMan, ped))
        ExtAbortLookAt(gIkChainMan, ped, 250);
}

} // namespace

Self::CTaskSimpleAchieveHeading(float desiredHeading,
                               float headingChangeRateFrac,
                               float headingTolerance)
    : m_fDesiredHeading(desiredHeading),
      m_fHeadingChangeRateFrac(headingChangeRateFrac),
      m_fHeadingTolerance(headingTolerance), m_bDoingIK(0) {}

Self::~CTaskSimpleAchieveHeading() = default;

CTask* Self::Clone() const {
    // m_bDoingIK is not copied; the ctor clears it (TERAMATI).
    return new Self(m_fDesiredHeading, m_fHeadingChangeRateFrac,
                    m_fHeadingTolerance);
}

int32 Self::GetTaskType() const { return 902; }

void Self::QuitIK(CPed* ped) { QuitIKBody(this, ped); }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent*) {
    QuitIKBody(this, ped);
    if (priority == 2) {
        At<float>(ped, 0x6C8) = At<float>(ped, 0x6C4);
        ExtRestoreHeadingRate(ped);
        return true;
    }
    m_fHeadingTolerance = 6.2831855f; // 2*pi, TERAMATI bits
    At<float>(ped, 0x6C8) = At<float>(ped, 0x6C4);
    return false;
}

void Self::SetUpIK(CPed* ped) {
    void* pad = ExtGetPad(0);
    if (ExtFindPlayerPed(-1) == ped &&
        At<uint16>(pad, 0x110) == 0)
        return;
    if (!ExtGetIsOnScreen(ped))
        return;
    if (m_bDoingIK)
        return;
    if (ExtGetLookAtEntity(gIkChainMan, ped))
        return;
    void* intelligence = At<void*>(ped, 0x538);
    if (ExtGetTaskSecondary(static_cast<uint8*>(intelligence) + 8,
                            5))
        return;
    if (m_pParent) {
        // GetTaskType is called twice in the original
        // (TERAMATI); kept.
        if (m_pParent->GetTaskType() == 917)
            return;
        if (m_pParent->GetTaskType() == 939)
            return;
    }
    void* matrix = At<void*>(ped, 0x18);
    float* pos = matrix ? reinterpret_cast<float*>(
                              static_cast<uint8*>(matrix) + 0x30)
                        : reinterpret_cast<float*>(
                              reinterpret_cast<uint8*>(ped) + 8);
    float target[3] = {pos[0] + std::sin(m_fDesiredHeading) * 2.0f,
                       pos[1] + std::cos(m_fDesiredHeading) * 2.0f,
                       pos[2] + 0.61f};
    ExtLookAt(gIkChainMan, "TaskAchvHeading", ped, nullptr, 5000,
              -1, target, 0, 0.25f, 500, 3, 0);
    m_bDoingIK = 1;
}

bool Self::ProcessPed(CPed* ped) {
    if (At<uint8>(ped, 0x585) & 1)
        return true;
    ExtRestoreHeadingRate(ped);
    At<float>(ped, 0x6CC) *= m_fHeadingChangeRateFrac;
    ExtSetMoveState(ped, 1);
    void** vtable = At<void**>(ped, 0);
    reinterpret_cast<void (*)(CPed*)>(vtable[24])(ped);
    At<float>(ped, 0x6C8) = m_fDesiredHeading;
    float diff = std::fabs(ExtLimitRadianAngle(
        std::fabs(m_fDesiredHeading - At<float>(ped, 0x6C4))));
    if (diff < m_fHeadingTolerance) {
        At<float>(ped, 0x6C8) = At<float>(ped, 0x6C4);
        ExtRestoreHeadingRate(ped);
        QuitIKBody(this, ped);
        return true;
    }
    SetUpIK(ped);
    return false;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 902) {
        ExtClassSerializeError(902, GetTaskType());
        return;
    }
    SaveValue<float>(m_fDesiredHeading);
    SaveValue<float>(m_fHeadingChangeRateFrac);
    SaveValue<float>(m_fHeadingTolerance);
}

CTask* Self::CreateTask() {
    float desiredHeading = LoadValue<float>();
    float headingChangeRateFrac = LoadValue<float>();
    float headingTolerance = LoadValue<float>();
    return new Self(desiredHeading, headingChangeRateFrac,
                    headingTolerance);
}
