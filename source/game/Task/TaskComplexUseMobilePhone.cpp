#include "TaskComplexUseMobilePhone.h"

#include <cstddef>
#include <cstdint>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly unless marked otherwise. Raw field
// offsets used here:
// - CPed +0x20 clump ptr (name INFERENSI), +0x538 intelligence
//   ptr, +0x540 player-data ptr (null for non-players,
//   INFERENSI), +0x584 flag qword (rewritten with itself on
//   the clear paths, quirk), +0x58C flag qword (bits 22 and 33
//   set while phoning; names BELUM TERBUKTI), +0x730 weapon
//   slots (0x20 stride, type int at +0x00), +0x8D0 stored
//   weapon int (55 = phone out, name BELUM TERBUKTI), +0x8DC
//   int8 current weapon slot.
// - player data +0x24 float (clamped to >= 0 in ControlSubTask,
//   name BELUM TERBUKTI), +0xA0/+0xA1 bytes (names BELUM
//   TERBUKTI; +0xA1 set while the phone model is out).
// - anim association +0x38 float (current time, INFERENSI),
//   +0x40 float (blend delta, INFERENSI).
// - CEvent vtable slot 2 = event type; CTask slot 5 =
//   GetTaskType, slot 7 = MakeAbortable. Subtask/event are
//   dereferenced without null checks, as in the original.

namespace {

extern "C" {
void ExtRemoveWeaponModel(void* ped, int32 model)
    asm("_ZN4CPed17RemoveWeaponModelEi");
void ExtSetCurrentWeapon(void* ped, int32 weapon)
    asm("_ZN4CPed16SetCurrentWeaponE11eWeaponType");
void ExtAddWeaponModel(void* ped, int32 model)
    asm("_ZN4CPed14AddWeaponModelEi");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtClearWeaponTarget(void* ped)
    asm("_ZN10CPlayerPed17ClearWeaponTargetEv");
void ExtClearPlayerWeaponMode(void* camera)
    asm("_ZN7CCamera21ClearPlayerWeaponModeEv");
void* ExtGetAssociation(void* clump, uint32 animId)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void ExtPlayerControlZelda(void* task, void* ped, bool flag)
    asm("_ZN23CTaskSimplePlayerOnFoot18PlayerControlZelda"
        "EP10CPlayerPedb");
bool ExtStandStillProcessPed(void* task, void* ped)
    asm("_ZN21CTaskSimpleStandStill10ProcessPedEP4CPed");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtTaskSimpleDtor(void* self) asm("_ZN11CTaskSimpleD2Ev");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, int32 taskType, const char* name,
                    bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationId"
        "fiPKcb");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char theCamera[] asm("TheCamera");
extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing the vtables.
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
    __attribute__((weak));
extern char vtStandStill[] asm("_ZTV21CTaskSimpleStandStill")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}
template <typename T>
T At(const void* base, std::size_t off) {
    return *reinterpret_cast<const T*>(
        static_cast<const uint8*>(base) + off);
}

using Self = CTaskComplexUseMobilePhone;

constexpr int32 kPhoneModel = 330;
constexpr int32 kPhoneWeapon = 55;
constexpr uint64 kPhoneFlags = (uint64(1) << 22) |
                               (uint64(1) << 33);

int32 SubTaskType(const CTask* task) {
    using Fn = int32 (*)(const CTask*);
    return reinterpret_cast<Fn*>(At<void*>(task, 0))[5](task);
}

bool SubTaskMakeAbortable(CTask* task, CPed* ped, int32 priority,
                          const CEvent* event) {
    using Fn = bool (*)(CTask*, CPed*, int32, const CEvent*);
    return reinterpret_cast<Fn*>(At<void*>(task, 0))[7](
        task, ped, priority, event);
}

// The +0x584 qword is loaded, ANDed with -1 and stored back
// (compiler artifact of the original flag write, kept; a host
// compiler may elide the identity rewrite).
void ClearPhoneFlags(CPed* ped) {
    At<uint64>(ped, 0x584) = At<uint64>(ped, 0x584);
    At<uint64>(ped, 0x58C) &= ~kPhoneFlags;
}

CTask* MakeRunAnim(int32 anim, int32 taskType, const char* name) {
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, 0, anim, 4.0f, taskType, name, false);
    return static_cast<CTask*>(task);
}

// Inline CTaskSimplePause(1000) (TERAMATI stores: qword
// +0x10 = 0, u16 +0x18 = 0, int +0x1C = 1000; bytes
// +0x1A..0x1B untouched).
CTask* MakePause() {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x18) = 0;
    At<void*>(task, 0x10) = nullptr;
    At<int32>(task, 0x1C) = 1000;
    At<void*>(task, 0) = vtPause + 0x10;
    return static_cast<CTask*>(task);
}

void StartTimer(Self* self) {
    self->m_timer.m_iStartTime = timeInMilliseconds;
    self->m_timer.m_iDuration = self->m_iDuration;
    self->m_timer.m_bIsActive = 1;
    // m_bIsStopped deliberately not cleared (quirk, TERAMATI).
}

// ControlSubTask tail (0x5F8A68/0x5F8A70): player-data byte
// +0xA0 brackets a FindTaskByType(0) PlayerControlZelda call;
// the final +0xA0 clear reloads the player-data ptr without a
// null check (quirk, TERAMATI).
CTask* FinishControl(CPed* ped, CTask* result) {
    void* playerData = At<void*>(ped, 0x540);
    if (!playerData)
        return result;
    At<uint8>(playerData, 0xA0) = 1;
    void* reloaded = At<void*>(ped, 0x540);
    if (At<float>(reloaded, 0x24) < 0.0f)
        At<float>(reloaded, 0x24) = 0.0f;
    void* task = ExtFindTaskByType(At<void*>(ped, 0x538), 0);
    if (task)
        ExtPlayerControlZelda(task, ped, true);
    At<uint8>(At<void*>(ped, 0x540), 0xA0) = 0;
    return result;
}

void SaveInt(int32 value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buffer = std::malloc(4);
    *static_cast<int32*>(buffer) = value;
    ExtSaveData(buffer, 4);
    std::free(buffer);
}

} // namespace

Self::CTaskComplexUseMobilePhone(int32 duration) {
    m_iDuration = duration;
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    m_bIsAborting = false;
    m_bQuit = false;
}

Self::~CTaskComplexUseMobilePhone() = default;

CTask* Self::Clone() const {
    return new Self(m_iDuration);
}

int32 Self::GetTaskType() const {
    return 1600;
}

void Self::RemovePhoneModel(CPed* ped) {
    ExtRemoveWeaponModel(ped, kPhoneModel);
    ExtSetCurrentWeapon(ped, At<int32>(ped, 0x8D0));
    void* playerData = At<void*>(ped, 0x540);
    At<int32>(ped, 0x8D0) = kPhoneWeapon;
    if (playerData)
        At<uint8>(playerData, 0xA1) = 0;
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority == 2) {
        if (!SubTaskMakeAbortable(m_pSubTask, ped, priority,
                                  event))
            return false;
        ClearPhoneFlags(ped);
        if (At<int32>(ped, 0x8D0) != kPhoneWeapon)
            RemovePhoneModel(ped);
        return true;
    }
    if (SubTaskType(m_pSubTask) == 202) {
        ClearPhoneFlags(ped);
        return true;
    }
    if (event) {
        using Fn = int32 (*)(const CEvent*);
        auto type = reinterpret_cast<Fn*>(At<void*>(event, 0))[2];
        // Event type 58 for a player ped aborts immediately,
        // without clearing the phone flags (TERAMATI; the
        // event name is BELUM TERBUKTI).
        if (type(event) == 58 && ExtIsPlayer(ped))
            return true;
        m_bIsAborting = true;
    }
    StartTimer(this);
    if (SubTaskType(m_pSubTask) != 1603)
        return false;
    return SubTaskMakeAbortable(m_pSubTask, ped, priority, event);
}

void Self::Stop(CPed* ped) {
    if (m_bQuit)
        return;
    m_bQuit = true;
    MakeAbortable(ped, 0, nullptr); // virtual dispatch
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    switch (SubTaskType(m_pSubTask)) {
    case 1602: // PhoneIn done: start the chat timer, chat.
        if (m_iDuration >= 0)
            StartTimer(this);
        return MakeRunAnim(147, 1601, "PhoneChat");
    case 1601: // PhoneChat done: put the phone away.
        return MakeRunAnim(146, 1603, "PhoneOut");
    case 202: { // abort pause done
        bool quit = m_bQuit;
        m_bIsAborting = false;
        m_timer.m_bIsActive = 0;
        if (!quit)
            return CreateFirstSubTask(ped); // virtual dispatch
        break;
    }
    case 1603: // PhoneOut done
        if (!m_bQuit && m_bIsAborting)
            return MakePause();
        break;
    default:
        return nullptr;
    }
    ClearPhoneFlags(ped);
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    At<uint64>(ped, 0x58C) |= kPhoneFlags;
    if (ExtIsPlayer(ped))
        ExtClearWeaponTarget(ped);
    if (At<int32>(ped, 0x8D0) == kPhoneWeapon) {
        const int32 slot = At<int8>(ped, 0x8DC);
        At<int32>(ped, 0x8D0) = At<int32>(
            ped, static_cast<std::size_t>(0x730 + slot * 0x20));
        ExtSetCurrentWeapon(ped, 0);
    }
    void* playerData = At<void*>(ped, 0x540);
    if (playerData)
        At<uint8>(playerData, 0xA1) = 1;
    if (ExtIsPlayer(ped))
        ExtClearPlayerWeaponMode(theCamera);
    // Stack CTaskSimpleStandStill(0, false, false, 8.0f), ctor
    // inlined (TERAMATI stores: qword +0x10 = 0, zero
    // +0x16..0x1D, u16 +0x20 = 0, float +0x24 = 8.0f; bytes
    // +0x1E..0x1F and +0x22..0x23 untouched; the parameter
    // reading is INFERENSI). ProcessPed result ignored.
    alignas(8) char standStill[0x28];
    ExtTaskSimpleCtor(standStill);
    At<void*>(standStill, 0) = vtStandStill + 0x10;
    At<uint16>(standStill, 0x20) = 0;
    At<void*>(standStill, 0x10) = nullptr;
    std::memset(standStill + 0x16, 0, 8);
    At<float>(standStill, 0x24) = 8.0f;
    ExtStandStillProcessPed(standStill, ped);
    CTask* result = MakeRunAnim(145, 1602, "PhoneIn");
    ExtTaskSimpleDtor(standStill);
    return result;
}

CTask* Self::ControlSubTask(CPed* ped) {
    CTask* result = m_pSubTask;
    void* playerData = At<void*>(ped, 0x540);
    if (playerData)
        At<uint8>(playerData, 0xA1) = 1;
    if (SubTaskType(m_pSubTask) == 202)
        return FinishControl(ped, result);
    void* phoneIn = ExtGetAssociation(At<void*>(ped, 0x20), 145);
    void* phoneOut = ExtGetAssociation(At<void*>(ped, 0x20), 146);
    if (phoneIn) {
        if (At<float>(phoneIn, 0x38) < 0.85f)
            return FinishControl(ped, result);
        ExtAddWeaponModel(ped, kPhoneModel);
        return FinishControl(ped, result);
    }
    if (phoneOut) {
        const float time = At<float>(phoneOut, 0x38);
        if (static_cast<double>(time) < 1.566)
            return FinishControl(ped, result);
        if (static_cast<double>(time - At<float>(phoneOut, 0x40)) >=
            1.566)
            return FinishControl(ped, result);
        RemovePhoneModel(ped);
        return FinishControl(ped, result);
    }
    if (!m_timer.m_bIsActive)
        return FinishControl(ped, result);
    int32 start = m_timer.m_iStartTime;
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        start = timeInMilliseconds;
        m_timer.m_iStartTime = start;
    }
    // Unsigned expiry compare (TERAMATI).
    if (static_cast<uint32>(m_timer.m_iDuration + start) >
        static_cast<uint32>(timeInMilliseconds))
        return FinishControl(ped, result);
    result = MakeRunAnim(146, 1603, "PhoneOut");
    return FinishControl(ped, result);
}

void Self::Serialize() {
    SaveInt(GetTaskType());
    if (GetTaskType() != 1600) {
        ExtClassSerializeError(1600, GetTaskType());
        return;
    }
    SaveInt(m_iDuration);
}
