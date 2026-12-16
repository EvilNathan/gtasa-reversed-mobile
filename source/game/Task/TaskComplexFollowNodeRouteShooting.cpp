#include "TaskComplexFollowNodeRouteShooting.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x538 intelligence (task manager at +0x08), +0x8DC
// int8 current weapon slot into 0x20-byte slots whose weapon
// type int32 sits at ped + 0x730 + slot * 0x20; weapon info
// +0x18 flags byte (bit 1 tested, name INFERENSI); secondary
// gun task +0x18 int8 last command (CTaskSimpleUseGun
// m_nLastCommand, DWARF via its reversed header).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task,
                         int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void ExtUseGunCtor(void* self, void* target, CVector coords,
                   int8 command, int16 burstLength,
                   uint8 aimImmediate)
    asm("_ZN17CTaskSimpleUseGunC1EP7CEntity7CVectorash");
bool ExtControlGun(void* self, void* ped, void* target,
                   int8 command)
    asm("_ZN17CTaskSimpleUseGun10ControlGunEP4CPedP7CEntitya");
int32 ExtGetWeaponSkill(void* ped)
    asm("_ZN4CPed14GetWeaponSkillEv");
void* ExtGetWeaponInfo(int32 weaponType, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

void* TaskManager(CPed* ped) {
    return static_cast<uint8*>(At<void*>(ped, 0x538)) + 8;
}

// CTaskTimer::IsOutOfTime inlined (TERAMATI): a stopped timer
// is restarted from now and unstopped first, then the
// comparison is unsigned. Callers only reach this with the
// timer active.
bool GunTimerOutOfTime(CTaskTimer& timer) {
    if (timer.m_bIsStopped) {
        timer.m_bIsStopped = 0;
        timer.m_iStartTime = timeInMilliseconds;
    }
    return static_cast<uint32>(timer.m_iStartTime) +
               static_cast<uint32>(timer.m_iDuration) <=
           static_cast<uint32>(timeInMilliseconds);
}

using Self = CTaskComplexFollowNodeRouteShooting;

} // namespace

int32 Self::ms_iShootTime = 6000;
int32 Self::ms_iShootRecoverTime = 1500;

CTask* Self::CreateNextSubTask(CPed* ped) {
    CTask* task =
        CTaskComplexFollowNodeRoute::CreateNextSubTask(ped);
    if (task)
        return task;
    CTask* secondary =
        static_cast<CTask*>(ExtGetTaskSecondary(TaskManager(ped), 0));
    if (secondary && secondary->GetTaskType() == 1017)
        // Result discarded; null is returned either way
        // (quirk, TERAMATI).
        (void)secondary->MakeAbortable(ped, 1, nullptr);
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    // Gun timer armed with duration -1; m_bIsStopped is NOT
    // cleared (quirk, TERAMATI).
    m_gunTimer.m_bIsActive = 1;
    m_gunTimer.m_iStartTime = timeInMilliseconds;
    m_gunTimer.m_iDuration = -1;
    return CTaskComplexFollowNodeRoute::CreateFirstSubTask(ped);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_pTargetPed) {
        CTask* secondary = static_cast<CTask*>(
            ExtGetTaskSecondary(TaskManager(ped), 0));
        if (secondary) {
            if (secondary->GetTaskType() == 1017) {
                if (!m_gunTimer.m_bIsActive) {
                    ExtControlGun(secondary, ped, m_pTargetPed, 3);
                } else if (GunTimerOutOfTime(m_gunTimer)) {
                    // Shoot period over: only a gun task whose
                    // last command was 3 (burst) is switched
                    // to command 6 for the recover period;
                    // anything else is left alone with the
                    // timer expired (TERAMATI).
                    if (At<int8>(secondary, 0x18) == 3) {
                        m_gunTimer.m_bIsActive = 1;
                        m_gunTimer.m_iStartTime =
                            timeInMilliseconds;
                        m_gunTimer.m_iDuration =
                            ms_iShootRecoverTime;
                        ExtControlGun(secondary, ped, m_pTargetPed,
                                      6);
                    }
                } else {
                    ExtControlGun(secondary, ped, m_pTargetPed, 3);
                }
            }
        } else if (m_gunTimer.m_bIsActive &&
                   GunTimerOutOfTime(m_gunTimer)) {
            const int8 slot = At<int8>(ped, 0x8DC);
            const int32 weaponType =
                At<int32>(static_cast<uint8*>(
                              static_cast<void*>(ped)) +
                              slot * 0x20,
                          0x730);
            // Weapon info dereferenced unchecked (quirk).
            void* info = ExtGetWeaponInfo(
                weaponType,
                static_cast<int8>(ExtGetWeaponSkill(ped)));
            if (At<uint8>(info, 0x18) & 2) {
                m_gunTimer.m_bIsActive = 1;
                m_gunTimer.m_iStartTime = timeInMilliseconds;
                m_gunTimer.m_iDuration = ms_iShootTime;
                void* gun = ExtTaskNew(0x58);
                ExtUseGunCtor(gun, m_pTargetPed,
                              CVector(0.0f, 0.0f, 0.0f), int8(3),
                              int16(3), uint8(0));
                // Intelligence pointer is reloaded (TERAMATI).
                ExtSetTaskSecondary(TaskManager(ped), gun, 0);
            }
        }
    }
    return CTaskComplexFollowNodeRoute::ControlSubTask(ped);
}
