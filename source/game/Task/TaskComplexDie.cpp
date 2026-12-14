// CTaskComplexDie — see TaskComplexDie.h. Bodies reimplemented
// from the arm64 disassembly at 0x584C10, 0x5F0A24..0x5F0EF0
// and 0x5FAD3C..0x5FAF88 of the locked target build. Reversed,
// NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CPed: +0x18 matrix* (rows at +0x00/+0x10, 12 bytes each),
//     +0x198 ped audio entity (AddAudioEvent this), +0x538
//     intelligence*, +0x584 flag word (bit8 tested), +0x585
//     flag byte (bit0 = in-car death), +0x58C flag qword
//     (bit8 set in CreateNextSubTask, bit39 tested), +0x708
//     vehicle* (its +0x738 int tested against 3/4).
// Inline subtask layouts (ctors inlined here, TERAMATI):
//   CTaskSimpleDrownInCar 0x10: vtable only.
//   CTaskComplexDieInCar 0x28: weapon +0x18, bytes +0x1C..
//     +0x23 zero, uint16 +0x24 zero (bytes +0x26/+0x27
//     untouched).
//   CTaskSimpleDrown 0x40: +0x10=0, +0x14=140, +0x18=0,
//     +0x20=0.0f, +0x24=4.0f, +0x28=0, byte +0x2C &= 0xFC,
//     +0x30=nullptr, byte +0x38=1 (rest untouched).
//   CTaskSimpleDie 0x38: group +0x10, anim +0x14, +0x18=0,
//     +0x20=0, blend +0x24, speed +0x28, byte +0x2C &= 0xFC,
//     +0x30=nullptr.

#include "TaskComplexDie.h"

#include <cstdlib>

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtPedSay(void* ped, uint16 sample, uint32 arg, float volume,
               uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
bool ExtLocalisationBlood() asm("_ZN13CLocalisation5BloodEv");
void ExtAddAudioEvent(void* audio, int32 event, float a, float b,
                      void* physical, uint8 c, int32 d, uint32 e)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");
void ExtSetPedState(void* ped, int32 state)
    asm("_ZN4CPed11SetPedStateE9ePedState");
void ExtClearTasks(void* intelligence, bool a, bool b)
    asm("_ZN16CPedIntelligence10ClearTasksEbb");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 door,
                     int32 delay, bool sensible, bool force)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
void ExtFallToDeathCtor(void* self, int32 dir, const void* vec,
                        bool overRailing, bool arg)
    asm("_ZN23CTaskComplexFallToDeathC1EiRK7CVectorbb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing the vtables.
extern char vtDrownInCar[] asm("_ZTV21CTaskSimpleDrownInCar")
    __attribute__((weak));
extern char vtDieInCar[] asm("_ZTV20CTaskComplexDieInCar")
    __attribute__((weak));
extern char vtDrown[] asm("_ZTV16CTaskSimpleDrown")
    __attribute__((weak));
extern char vtSimpleDie[] asm("_ZTV14CTaskSimpleDie")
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

using Self = CTaskComplexDie;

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

Self::CTaskComplexDie(eWeaponType meansOfDeath,
                      AssocGroupId animGroup, AnimationId animID,
                      float blendDelta, float animSpeed,
                      bool beingKilledByStealth,
                      bool fallingToDeath, int32 fallToDeathDir,
                      bool fallToDeathOverRailing)
    : m_eMeansOfDeath(meansOfDeath), m_animGroup(animGroup),
      m_animID(animID), m_fBlendDelta(blendDelta),
      m_fAnimSpeed(animSpeed), m_iFallToDeathDir(fallToDeathDir) {
    // Only bits 0-2 of the 0x2C byte are written; its upper
    // bits (fresh allocation) survive (quirk, TERAMATI).
    uint8& flags = At<uint8>(this, 0x2C);
    flags = static_cast<uint8>(
        (flags & 0xF8) | (beingKilledByStealth ? 1 : 0) |
        (fallingToDeath ? 2 : 0) | (fallToDeathOverRailing ? 4 : 0));
}

Self::~CTaskComplexDie() {}

CTask* Self::Clone() const {
    return new Self(m_eMeansOfDeath, m_animGroup, m_animID,
                    m_fBlendDelta, m_fAnimSpeed,
                    m_bBeingKilledByStealth, m_bFallingToDeath,
                    m_iFallToDeathDir, m_bFallToDeathOverRailing);
}

int32 Self::GetTaskType() const { return 217; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    // Priorities 1 and 2 delegate (no subtask null check);
    // anything else refuses outright (TERAMATI).
    if (static_cast<uint32>(priority - 1) <= 1)
        return m_pSubTask->MakeAbortable(ped, priority, event);
    return false;
}

void Self::SayDeathSample(CPed* ped) const {
    // Jump table on weapon-49 (TERAMATI): 49/50 -> 0x156,
    // 51 -> silent, 52 -> 0x157, 53 -> 0x155, 54 -> 0x156
    // plus the blood audio event, default -> 0x157.
    switch (m_eMeansOfDeath) {
    case 51:
        return;
    case 53:
        ExtPedSay(ped, 0x155, 0, 1.0f, 0, 0, 0);
        return;
    case 49:
    case 50:
        ExtPedSay(ped, 0x156, 0, 1.0f, 0, 0, 0);
        return;
    case 54:
        ExtPedSay(ped, 0x156, 0, 1.0f, 0, 0, 0);
        if (ExtLocalisationBlood())
            ExtAddAudioEvent(static_cast<uint8*>(
                                 static_cast<void*>(ped)) +
                                 0x198,
                             0x77, 0.0f, 1.0f, ped, 0, 0, 0);
        return;
    default:
        ExtPedSay(ped, 0x157, 0, 1.0f, 0, 0, 0);
        return;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    const int32 type = m_pSubTask->GetTaskType();
    // Types 212/213/215/216 set the ped flag and end the task;
    // only 704 (leave car) continues, everything else (214
    // included) just ends it (TERAMATI).
    if (type == 212 || type == 213 || type == 215 || type == 216) {
        At<uint64>(ped, 0x58C) |= 0x100;
        return nullptr;
    }
    if (type != 704)
        return nullptr;
    if (At<uint8>(ped, 0x585) & 1) {
        void* task = ExtTaskNew(0x10);
        ExtTaskSimpleCtor(task);
        At<void*>(task, 0) = vtDrownInCar + 0x10;
        return static_cast<CTask*>(task);
    }
    return CreateFirstSubTask(ped);
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    SayDeathSample(ped);
    if (m_eMeansOfDeath == 53 &&
        (At<int32>(ped, 0x584) & 0x100) &&
        !(At<uint64>(ped, 0x58C) & (uint64(1) << 39))) {
        void* vehicle = At<void*>(ped, 0x708);
        if (!vehicle ||
            static_cast<uint32>(At<int32>(vehicle, 0x738) - 3) >= 2) {
            void* task = ExtTaskNew(0x50);
            ExtLeaveCarCtor(task, vehicle, 0, 0, false, true);
            return static_cast<CTask*>(task);
        }
    }
    ExtSetPedState(ped, 54);
    ExtClearTasks(At<void*>(ped, 0x538), false, true);
    if (At<uint8>(ped, 0x585) & 1) {
        void* task = ExtTaskNew(0x28);
ExtTaskComplexCtor(task);
        At<int32>(task, 0x18) = m_eMeansOfDeath;
        At<uint16>(task, 0x24) = 0;
        At<uint64>(task, 0x1C) = 0;
        At<void*>(task, 0) = vtDieInCar + 0x10;
        return static_cast<CTask*>(task);
    }
    if (m_eMeansOfDeath == 53) {
        void* task = ExtTaskNew(0x40);
        ExtTaskSimpleCtor(task);
        At<int32>(task, 0x28) = 0;
        At<void*>(task, 0x30) = nullptr;
        At<int32>(task, 0x10) = 0;
        At<int32>(task, 0x14) = 140;
        At<uint64>(task, 0x18) = 0;
        At<float>(task, 0x20) = 0.0f;
        At<float>(task, 0x24) = 4.0f;
        At<void*>(task, 0) = vtDrown + 0x10;
        At<uint8>(task, 0x2C) &= 0xFC;
        At<uint8>(task, 0x38) = 1;
        return static_cast<CTask*>(task);
    }
    if (m_bFallingToDeath) {
        // Direction from the ped matrix rows; dirs 1/2 negate.
        // Dir > 3 unsigned passes uninitialised stack (quirk).
        alignas(4) uint8 vecBuf[12];
        const void* matrix = At<void*>(ped, 0x18);
        const uint32 dir = static_cast<uint32>(m_iFallToDeathDir);
        if (dir <= 3) {
            const float* row = &At<float>(
                matrix, (dir == 0 || dir == 2) ? 0x10 : 0x00);
            float* vec = reinterpret_cast<float*>(vecBuf);
            const float sign = (dir == 1 || dir == 2) ? -1.0f : 1.0f;
            vec[0] = sign * row[0];
            vec[1] = sign * row[1];
            vec[2] = sign * row[2];
        }
        void* task = ExtTaskNew(0x30);
        ExtFallToDeathCtor(task, m_iFallToDeathDir, vecBuf,
                           m_bFallToDeathOverRailing, false);
        return static_cast<CTask*>(task);
    }
    void* task = ExtTaskNew(0x38);
    ExtTaskSimpleCtor(task);
    At<int32>(task, 0x10) = m_animGroup;
    At<int32>(task, 0x14) = m_animID;
    At<void*>(task, 0x18) = nullptr;
    At<void*>(task, 0) = vtSimpleDie + 0x10;
    At<uint8>(task, 0x2C) &= 0xFC;
    At<int32>(task, 0x20) = 0;
    At<float>(task, 0x24) = m_fBlendDelta;
    At<float>(task, 0x28) = m_fAnimSpeed;
    At<void*>(task, 0x30) = nullptr;
    return static_cast<CTask*>(task);
}

CTask* Self::ControlSubTask(CPed* /*ped*/) { return m_pSubTask; }

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 217) {
        ExtClassSerializeError(217, GetTaskType());
        return;
    }
    SaveValue<int32>(m_eMeansOfDeath);
    SaveValue<int32>(m_animGroup);
    SaveValue<int32>(m_animID);
    SaveValue<float>(m_fBlendDelta);
    SaveValue<float>(m_fAnimSpeed);
    SaveValue<int32>(m_iFallToDeathDir);
}

CTask* Self::CreateTask() {
    const int32 meansOfDeath = LoadValue<int32>();
    const int32 animGroup = LoadValue<int32>();
    const int32 animID = LoadValue<int32>();
    const float blendDelta = LoadValue<float>();
    const float animSpeed = LoadValue<float>();
    // Sixth saved value (m_iFallToDeathDir) is loaded and
    // dropped; flags/dir restart false/0 (quirk, TERAMATI).
    (void)LoadValue<int32>();
    return new Self(static_cast<eWeaponType>(meansOfDeath),
                    static_cast<AssocGroupId>(animGroup),
                    static_cast<AnimationId>(animID), blendDelta,
                    animSpeed, false, false, 0, false);
}
