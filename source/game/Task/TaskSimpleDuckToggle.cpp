// CTaskSimpleDuckToggle — see TaskSimpleDuckToggle.h.
// Bodies reimplemented from the arm64 disassembly at
// 0x5EFA24..0x5EFC58 and 0x5FA680..0x5FA7AC of the locked
// target build. Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below):
//   CPed: +0x538 intelligence* (task manager at +0x08
//     inside it, passed to CTaskManager methods).
//   CTaskSimpleDuck: +0x34 m_nDuckControlType (uint8,
//     matches TaskSimpleDuck.h).

#include "TaskSimpleDuckToggle.h"

#include <cstddef>
#include <cstdlib>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void* ExtGetTaskDuck(const void* intelligence, bool secondaryOnly)
    asm("_ZNK16CPedIntelligence11GetTaskDuckEb");
void* ExtGetTaskUseGun(const void* intelligence)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
void ExtClearAnim(void* taskUseGun, void* ped)
    asm("_ZN17CTaskSimpleUseGun9ClearAnimEP4CPed");
void* ExtGetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
void ExtSetTaskSecondary(void* taskManager, void* task, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void* ExtDuckCtor(void* self, uint8 controlType, uint16 lengthOfDuck,
                  int16 shotWhizzingCounter)
    asm("_ZN15CTaskSimpleDuckC1Ehts");
bool ExtAbortBecauseOfOtherDuck(void* duck, void* ped)
    asm("_ZN15CTaskSimpleDuck23AbortBecauseOfOtherDuckEP4CPed");
bool ExtSetControlType(void* duck, uint8 controlType)
    asm("_ZN15CTaskSimpleDuck14SetControlTypeEh");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
} // extern "C"

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(
        const_cast<void*>(obj), 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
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

// The ON path's new secondary duck: control type 4,
// length 0, shot-whizzing counter -1 (TERAMATI register
// order w1=4, w2=0, w3=0xFFFF), installed in slot 1.
void InstallDuck(void* intelligence) {
    void* mem = CTask::operator new(0x38);
    ExtDuckCtor(mem, 4, 0, -1);
    ExtSetTaskSecondary(static_cast<char*>(intelligence) + 8,
                        mem, 1);
}

} // namespace

CTaskSimpleDuckToggle::CTaskSimpleDuckToggle(int32 toggleType)
    : m_nToggleType(toggleType) {}

CTaskSimpleDuckToggle::~CTaskSimpleDuckToggle() {}

CTask* CTaskSimpleDuckToggle::Clone() const {
    return new CTaskSimpleDuckToggle(m_nToggleType);
}

int32 CTaskSimpleDuckToggle::GetTaskType() const { return 1306; }

bool CTaskSimpleDuckToggle::MakeAbortable(CPed* /*ped*/,
                                          int32 /*priority*/,
                                          const CEvent* /*event*/) {
    return true;
}

void CTaskSimpleDuckToggle::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1306) {
        ExtClassSerializeError(1306, GetTaskType());
        return;
    }
    SaveValue<int32>(m_nToggleType);
}

bool CTaskSimpleDuckToggle::ProcessPed(CPed* ped) {
    void* intelligence = At<void*>(ped, 0x538);
    if (m_nToggleType == TOGGLE_DUCK_AUTO ||
        m_nToggleType == TOGGLE_DUCK_OFF) {
        if (ExtGetTaskDuck(intelligence, false)) {
            // Re-fetched, not reused (quirk). Vtable slot 7
            // is MakeAbortable(ped, 0, nullptr).
            void* duck = ExtGetTaskDuck(intelligence, false);
            VCall<bool>(duck, 7, ped, 0,
                        static_cast<const CEvent*>(nullptr));
            goto clearUseGun;
        }
        if (m_nToggleType == TOGGLE_DUCK_OFF)
            return true;
        // AUTO with no primary duck falls into the ON path.
    } else if (m_nToggleType != TOGGLE_DUCK_ON) {
        return true;
    }

    {
        void* taskManager =
            static_cast<char*>(intelligence) + 8;
        // Kept only when the simplest active task is a
        // CTaskSimpleDuck (type 415); re-fetched up to
        // three times instead of reused (quirk).
        void* duckTask = nullptr;
        if (ExtGetSimplestActiveTask(taskManager) &&
            VCall<int32>(ExtGetSimplestActiveTask(taskManager),
                         5) == 415)
            duckTask = ExtGetSimplestActiveTask(taskManager);

        if (!ExtGetTaskDuck(intelligence, true)) {
            if (duckTask)
                VCall<bool>(duckTask, 7, ped, 1,
                            static_cast<const CEvent*>(nullptr));
            InstallDuck(intelligence);
            return true;
        }
        void* secondary = ExtGetTaskDuck(intelligence, true);
        if (At<uint8>(secondary, 0x34) == 4)
            return true;
        if (duckTask)
            ExtAbortBecauseOfOtherDuck(duckTask, ped);
        if (ExtSetControlType(
                ExtGetTaskDuck(intelligence, true), 4))
            return true;
        ExtAbortBecauseOfOtherDuck(
            ExtGetTaskDuck(intelligence, true), ped);
        InstallDuck(intelligence);
        return true;
    }

clearUseGun:
    if (ExtGetTaskUseGun(intelligence))
        ExtClearAnim(ExtGetTaskUseGun(intelligence), ped);
    return true;
}
