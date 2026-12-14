// CTaskComplexOnFire — see TaskComplexOnFire.h. Bodies
// reimplemented from the arm64 disassembly at
// 0x5F63C8..0x5F67E0 and 0x5FC800..0x5FC8EC of the locked
// target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI from
// Core/Physical.h and Peds/Ped.h):
//   CPed: +0x65 flag byte (bit0 = bIsInWater), +0x66 flag
//     byte (bit3 = bNotDamagedByFlames), +0x900 m_pFire,
//     +0x908 FireDamageMultiplier.
//   CFire: +0x18 inflictor entity*.
//   CPedDamageResponse (0x0C): m_bKilled byte at +0x08.
// Inline subtask layout (ctor inlined here, TERAMATI):
//   CTaskComplexDie 0x38: +0x18=0, +0x1C=0, +0x20=15,
//     +0x24=4.0f, +0x28=0, byte +0x2C &= 0xF8, +0x30=0
//     (bytes +0x34..+0x37 untouched).

#include "TaskComplexOnFire.h"

#include <cstdlib>
#include <cstring>

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* ExtFindPlayerPed(int32 player) asm("_Z13FindPlayerPedi");
void ExtSmartFleeCtor(void* self, void* entity, bool scream,
                      float safeDistance, int32 fleeTime,
                      int32 entityPosCheckPeriod,
                      float entityPosChangeThreshold)
    asm("_ZN27CTaskComplexSmartFleeEntityC1EP7CEntitybfiif");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtFireExtinguish(void* fire) asm("_ZN5CFire10ExtinguishEv");
bool ExtPedsOnFire() asm("_ZN13CLocalisation10PedsOnFireEv");
void ExtPedSay(void* ped, uint16 sample, uint32 arg, float volume,
               uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtDamageCalcCtor(void* self, const void* entity, float damage,
                       int32 weapon, int32 piece, bool arg)
    asm("_ZN28CPedDamageResponseCalculatorC1EPK7CEntityf11eWeaponType14ePedPieceTypesb");
void ExtComputeDamageResponse(void* self, void* ped, void* response,
                              bool arg)
    asm("_ZN28CPedDamageResponseCalculator21ComputeDamageResponseEP4CPedR18CPedDamageResponseb");
void ExtDamageCalcDtor(void* self)
    asm("_ZN28CPedDamageResponseCalculatorD1Ev");
void ExtRegisterKill(const void* ped, const void* inflictor,
                     int32 weapon, bool arg)
    asm("_ZN13CEventHandler12RegisterKillEPK4CPedPK7CEntity11eWeaponTypeb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern const int32 smartFleeCheckPeriod
    asm("_ZN27CTaskComplexSmartFleeEntity24ms_iEntityPosCheckPeriodE");
extern const float smartFleeChangeThreshold
    asm("_ZN27CTaskComplexSmartFleeEntity28ms_fEntityPosChangeThresholdE");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtDie[] asm("_ZTV15CTaskComplexDie")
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

using Self = CTaskComplexOnFire;

// The 911 subtask, built identically by CreateFirstSubTask
// and CreateSubTask(911) in the original (TERAMATI).
CTask* CreateFleeSubTask() {
    void* task = ExtTaskNew(0x50);
    ExtSmartFleeCtor(task, ExtFindPlayerPed(-1), false, 1000.0f,
                     100000, smartFleeCheckPeriod,
                     smartFleeChangeThreshold);
    return static_cast<CTask*>(task);
}

// The 217 subtask: CTaskComplexDie ctor inlined in the
// original (TERAMATI), including the 0x2C byte keeping its
// upper 5 bits from the fresh allocation.
CTask* CreateDieSubTask() {
    void* task = ExtTaskNew(0x38);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtDie + 0x10;
    At<int32>(task, 0x18) = 0;    // m_eMeansOfDeath
    At<int32>(task, 0x1C) = 0;    // m_animGroup
    At<int32>(task, 0x20) = 15;   // m_animID
    At<float>(task, 0x24) = 4.0f; // m_fBlendDelta
    At<float>(task, 0x28) = 0.0f; // m_fAnimSpeed
    At<uint8>(task, 0x2C) &= 0xF8;
    At<int32>(task, 0x30) = 0; // m_iFallToDeathDir
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexOnFire() {}

Self::~CTaskComplexOnFire() {}

CTask* Self::Clone() const { return new Self(); }

int32 Self::GetTaskType() const { return 250; }

CTask* Self::CreateNextSubTask(CPed* /*ped*/) {
    // Result discarded, always nullptr; no subtask null check
    // (quirk, TERAMATI).
    m_pSubTask->GetTaskType();
    return nullptr;
}

CTask* Self::CreateSubTask(int32 type) const {
    if (type == 217)
        return CreateDieSubTask();
    if (type == 911)
        return CreateFleeSubTask();
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* /*ped*/) {
    // ped unused (quirk, TERAMATI).
    return CreateFleeSubTask();
}

void Self::ComputeFireDamage(CPed* ped,
                             CPedDamageResponse& response) {
    if (At<uint8>(ped, 0x66) & 0x08) // bNotDamagedByFlames
        return;
    void* fire = At<void*>(ped, 0x900); // m_pFire
    const void* inflictor =
        fire ? At<void*>(fire, 0x18) : nullptr;
    const float damage = At<float>(ped, 0x908) * 500.0f *
                         timerTimeStep / 1000.0f;
    alignas(8) char calculator[0x18]; // DWARF size 0x18
    ExtDamageCalcCtor(calculator, inflictor, damage, 37, 3,
                      false);
    ExtComputeDamageResponse(calculator, ped, &response, false);
    ExtDamageCalcDtor(calculator);
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    if (At<uint8>(ped, 0x65) & 0x01) { // bIsInWater
        if (void* fire = At<void*>(ped, 0x900))
            ExtFireExtinguish(fire);
        subTask = m_pSubTask;
    }
    if (subTask->GetTaskType() != 911)
        return m_pSubTask;
    if (!At<void*>(ped, 0x900)) { // m_pFire gone
        // Ends (nullptr) iff the flee subtask aborted.
        return subTask->MakeAbortable(ped, 1, nullptr)
                   ? nullptr
                   : m_pSubTask;
    }
    if (ExtPedsOnFire())
        ExtPedSay(ped, 346, 0, 0.1f, 0, 0, 0);
    alignas(8) char response[0x0C] = {}; // CPedDamageResponse
    ComputeFireDamage(
        ped, *reinterpret_cast<CPedDamageResponse*>(response));
    if (!response[0x08]) // !m_bKilled
        return m_pSubTask;
    if (!m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return m_pSubTask;
    CTask* die = CreateDieSubTask();
    // m_pFire dereferenced unchecked here (quirk, TERAMATI).
    ExtRegisterKill(ped, At<void*>(At<void*>(ped, 0x900), 0x18),
                    18, false);
    return die;
}

void Self::Serialize() {
    const int32 type = GetTaskType();
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(4);
    *static_cast<int32*>(buf) = type;
    ExtSaveData(buf, 4);
    std::free(buf);
    if (GetTaskType() != 250)
        ExtClassSerializeError(250, GetTaskType());
}
