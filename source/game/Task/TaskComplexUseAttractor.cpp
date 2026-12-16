#include "TaskComplexUseAttractor.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the
// arm64 disassembly unless marked otherwise. Raw fields:
// attractor m_pEntity +0x10, m_scriptName +0x90 (names from
// Peds/PedAttractor.h); entity m_info byte +0x5A (low 3
// bits type, 4 = object), object flags +0x1A4 (bit10 at
// byte +0x1A5 bit2, bit24 at byte +0x1A7 bit0); ped flags
// word +0x58C (bit21 bUseAttractorInstantly, bit23
// bWaitingForScriptBrainToLoad), m_MoneyCarried +0x932.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, int32 time, const char* name,
                    bool hold)
    asm("_ZN18CTaskSimpleRunAnimC2E12AssocGroupId"
        "11AnimationIdfiPKcb");
void* ExtGetPedAttractorManager()
    asm("_Z22GetPedAttractorManagerv");
bool ExtBroadcastDeparture(void* manager, void* ped,
                           void* attractor)
    asm("_ZN20CPedAttractorManager18BroadcastDepartureEP4CPed"
        "P13CPedAttractor");
void ExtInterestingAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
bool ExtHasBrainLoaded(void* self, const char* name)
    asm("_ZN17CScriptsForBrains"
        "41HasAttractorScriptBrainWithThisNameLoadedEPKc");
void ExtStartBrain(void* self, const char* name, void* entity,
                   uint8 instantly)
    asm("_ZN17CScriptsForBrains"
        "37StartAttractorScriptBrainWithThisNameEPKcP7CEntityh");
void* ExtGetAnimBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
int32 ExtGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");

extern char interestingEvents[] asm("g_InterestingEvents");
extern char scriptsForBrains[]
    asm("_ZN11CTheScripts16ScriptsForBrainsE");
extern char brainTaskEntries[]
    asm("_ZN23CScriptedBrainTaskStore10ms_entriesE");
// Weak: resolved from the original binary at integration;
// host tests link with these null instead of stubbing the
// vtables, so the subtask vtable pointer reads as 0x10.
extern char vtUseAtm[] asm("_ZTV17CTaskSimpleUseAtm")
    __attribute__((weak));
extern char vtWaitForBus[] asm("_ZTV22CTaskComplexWaitForBus")
    __attribute__((weak));
extern char vtWaitForDryWeather[]
    asm("_ZTV29CTaskComplexWaitForDryWeather")
    __attribute__((weak));
extern char vtStandStill[] asm("_ZTV21CTaskSimpleStandStill")
    __attribute__((weak));
extern char vtUseScriptedAttractor[]
    asm("_ZTV32CTaskComplexUseScriptedAttractor")
    __attribute__((weak));
extern char vtSunbathe[] asm("_ZTV20CTaskComplexSunbathe")
    __attribute__((weak));
extern char vtSitDownThenIdleThenStandUp[]
    asm("_ZTV38CTaskComplexSitDownThenIdleThenStandUp")
    __attribute__((weak));
extern char vtUseScriptedBrain[]
    asm("_ZTV28CTaskComplexUseScriptedBrain")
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

// Attractor virtual GetType, vtable slot 0 (TERAMATI).
int32 AttractorType(const CPedAttractor* attractor) {
    using Fn = int32 (*)(const void*);
    const void* vtable = At<const void*>(attractor, 0);
    return At<Fn>(const_cast<void*>(vtable), 0)(attractor);
}

// trunc((rand() & 0xFFFF) * (1/65536) * scale); the float
// constant is 0x71354C = 1.52587890625e-05 (TERAMATI).
int32 RandScaled(float scale) {
    const float frac =
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f;
    return static_cast<int32>(frac * scale);
}

void BroadcastDeparture(CPed* ped, CPedAttractor* attractor) {
    ExtBroadcastDeparture(ExtGetPedAttractorManager(), ped,
                         attractor);
}

// Inline CTaskSimpleStandStill (0x28): duration +0x10,
// timer +0x14..+0x1D zeroed (pad +0x1E..0x1F untouched),
// forever/tillStopped +0x20/+0x21 false, idle blend 8.0.
CTask* MakeStandStill(int32 duration) {
    void* task = ExtTaskNew(0x28);
    ExtSimpleCtor(task);
    At<int32>(task, 0x10) = duration;
    At<uint16>(task, 0x1C) = 0;
    At<uint64>(task, 0x14) = 0;
    At<uint16>(task, 0x20) = 0;
    At<void*>(task, 0) = vtStandStill + 0x10;
    At<float>(task, 0x24) = 8.0f;
    return static_cast<CTask*>(task);
}

// Inlined CScriptedBrainTaskStore::Clear: 48 entries of
// 0x18 (ped +0x00, task +0x10); first match only. The
// stored task is deleted through vtable slot 1 (D0).
void ClearBrainTaskEntry(CPed* ped) {
    for (int32 i = 0; i < 48; ++i) {
        uint8* entry =
            reinterpret_cast<uint8*>(brainTaskEntries) + i * 0x18;
        if (At<void*>(entry, 0) != ped)
            continue;
        void* task = At<void*>(entry, 0x10);
        void* owner = ped;
        if (task) {
            using Fn = void (*)(void*);
            At<Fn>(At<void*>(task, 0), 0x8)(task);
            owner = At<void*>(entry, 0);
        }
        At<void*>(entry, 0x10) = nullptr;
        if (owner) {
            ExtCleanUpOldReference(
                owner, reinterpret_cast<void**>(entry));
            At<void*>(entry, 0) = nullptr;
        }
        break;
    }
}

} // namespace

CTaskComplexUseAttractor::CTaskComplexUseAttractor(
    CPedAttractor* attractor)
    : m_pPedAttractor(attractor) {}

CTaskComplexUseAttractor::~CTaskComplexUseAttractor() = default;

CTask* CTaskComplexUseAttractor::Clone() const {
    return new CTaskComplexUseAttractor(m_pPedAttractor);
}

int32 CTaskComplexUseAttractor::GetTaskType() const {
    return 235;
}

CTask* CTaskComplexUseAttractor::CreateNextSubTask(CPed* ped) {
    const int32 type = AttractorType(m_pPedAttractor);
    if (type == 3) {
        const uint16 money = At<uint16>(ped, 0x932);
        At<uint16>(ped, 0x932) =
            money > 10 ? static_cast<uint16>(money - 10) : 0;
    } else if (type == 0) {
        const int32 gain = RandScaled(50.0f) * 20 + 20;
        At<uint16>(ped, 0x932) = static_cast<uint16>(
            At<uint16>(ped, 0x932) + gain);
    }
    BroadcastDeparture(ped, m_pPedAttractor);
    return nullptr;
}

CTask* CTaskComplexUseAttractor::CreateFirstSubTask(CPed* ped) {
    ExtInterestingAdd(interestingEvents, 3, ped);
    CTask* task = nullptr;
    switch (AttractorType(m_pPedAttractor)) {
    case 0: { // CTaskSimpleUseAtm over a RunAnim base
        void* atm = ExtTaskNew(0x30);
        ExtRunAnimCtor(atm, 0, 151, 4.0f, 420, "UseAtm", false);
        At<void*>(atm, 0) = vtUseAtm + 0x10;
        task = static_cast<CTask*>(atm);
        break;
    }
    case 1:
    case 9: { // CTaskComplexSitDownThenIdleThenStandUp
        int32 duration;
        if (RandScaled(100.0f) > 40) {
            duration = 9999999;
        } else {
            duration = RandScaled(45000.0f) + 15000;
        }
        void* sit = ExtTaskNew(0x20);
        // GetType is called again for sitOnStep (quirk).
        const uint8 sitOnStep =
            AttractorType(m_pPedAttractor) == 9 ? 1 : 0;
        const uint8 doInstantly =
            (At<uint32>(ped, 0x58C) >> 21) & 1;
        ExtComplexCtor(sit);
        At<int32>(sit, 0x18) = duration;
        At<uint8>(sit, 0x1C) = sitOnStep;
        At<uint8>(sit, 0x1D) = doInstantly;
        At<void*>(sit, 0) = vtSitDownThenIdleThenStandUp + 0x10;
        At<uint8>(sit, 0x1E) = 0;
        task = static_cast<CTask*>(sit);
        break;
    }
    case 2: { // CTaskComplexWaitForBus, m_pBus null
        void* wait = ExtTaskNew(0x20);
        ExtComplexCtor(wait);
        At<void*>(wait, 0x18) = nullptr;
        At<void*>(wait, 0) = vtWaitForBus + 0x10;
        task = static_cast<CTask*>(wait);
        break;
    }
    case 3:
        task = MakeStandStill(RandScaled(6000.0f) + 6000);
        break;
    case 4: { // CTaskComplexWaitForDryWeather, no fields
        void* wait = ExtTaskNew(0x18);
        ExtComplexCtor(wait);
        At<void*>(wait, 0) = vtWaitForDryWeather + 0x10;
        task = static_cast<CTask*>(wait);
        break;
    }
    case 5: { // CTaskComplexUseScriptedBrain
        const char* scriptName =
            reinterpret_cast<const char*>(m_pPedAttractor) + 0x90;
        void* entity = At<void*>(m_pPedAttractor, 0x10);
        if ((At<uint8>(ped, 0x58E) & 0x80) ||
            !ExtHasBrainLoaded(scriptsForBrains, scriptName) ||
            !entity) {
            break;
        }
        const bool objectWithDisabledAttractorsEnabled =
            (At<uint8>(entity, 0x5A) & 7) == 4 &&
            (At<uint8>(entity, 0x1A7) & 1);
        if (!objectWithDisabledAttractorsEnabled) {
            ExtStartBrain(scriptsForBrains, scriptName, ped,
                          (At<uint32>(ped, 0x58C) >> 21) & 1);
        }
        ClearBrainTaskEntry(ped);
        void* brain = ExtTaskNew(0x30);
        ExtComplexCtor(brain);
        At<uint8>(brain, 0x18) = 0;
        At<void*>(brain, 0x28) = nullptr;
        At<void*>(brain, 0) = vtUseScriptedBrain + 0x10;
        // strcpy into the 8-byte m_name, no length check.
        std::strcpy(static_cast<char*>(brain) + 0x19, scriptName);
        task = static_cast<CTask*>(brain);
        break;
    }
    case 6:
        task = MakeStandStill(RandScaled(3000.0f) + 3000);
        break;
    case 7: { // CTaskComplexUseScriptedAttractor
        void* use = ExtTaskNew(0x20);
        ExtComplexCtor(use);
        At<void*>(use, 0) = vtUseScriptedAttractor + 0x10;
        At<CPedAttractor*>(use, 0x18) = m_pPedAttractor;
        task = static_cast<CTask*>(use);
        break;
    }
    case 8: { // CTaskComplexSunbathe, null towel
        void* sun = ExtTaskNew(0x50);
        ExtComplexCtor(sun);
        At<uint16>(sun, 0x28) = 0;
        At<uint64>(sun, 0x20) = 0;
        At<uint32>(sun, 0x19) = 0;
        At<uint8>(sun, 0x18) = 1;
        At<void*>(sun, 0) = vtSunbathe + 0x10;
        At<void*>(sun, 0x48) = nullptr;
        At<void*>(sun, 0x30) = ExtGetAnimBlock("beach");
        At<int32>(sun, 0x40) = ExtGetAnimBlockIndex("beach");
        At<void*>(sun, 0x38) = ExtGetAnimBlock("sunbathe");
        At<int32>(sun, 0x44) = ExtGetAnimBlockIndex("sunbathe");
        task = static_cast<CTask*>(sun);
        break;
    }
    default:
        break;
    }
    if (!task)
        BroadcastDeparture(ped, m_pPedAttractor);
    At<uint64>(ped, 0x58C) &= ~(uint64(1) << 21);
    return task;
}

CTask* CTaskComplexUseAttractor::ControlSubTask(CPed* ped) {
    if (m_pPedAttractor) {
        void* entity = At<void*>(m_pPedAttractor, 0x10);
        if (entity && (At<uint8>(entity, 0x5A) & 7) == 4 &&
            (At<uint8>(entity, 0x1A5) & 4)) {
            // Result discarded; m_pSubTask unchecked.
            m_pSubTask->MakeAbortable(ped, 0, nullptr);
        }
    }
    return m_pSubTask;
}
