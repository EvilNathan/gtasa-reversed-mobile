#include "TaskComplexCarSlowBeDraggedOutAndStandUp.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x198 audio entity (INFERENSI), +0x538 event-group
// owner ptr (group at +0xC8 of the pointee), +0x6AC health
// float (INFERENSI), +0x708 vehicle ptr; vehicle +0x198
// audio entity (INFERENSI), +0x4A8 model-info ptr (byte at
// +0xDE of the pointee; meaning BELUM TERBUKTI, only the
// compared values are TERAMATI), +0x5A0 driver ptr. Virtual
// slots called raw on the subtask: GetTaskType 5 (0x28),
// MakeAbortable 7 (0x38).
// Inline subtask layouts (size / fields written; the rest
// stays uninitialised, quirk TERAMATI):
// - 816 CTaskSimpleCarSetPedOut 0x28: vehicle (ped's, not
//   m_pTargetVehicle) +0x10, door +0x18, byte +0x1C = 1,
//   bytes +0x1D..0x21 = 0.
// - 823 CTaskComplexCarSlowBeDraggedOut 0x30: vehicle
//   +0x18, door +0x20, byte +0x24 = 0 (draggedBySelf),
//   line-up utility +0x28 = nullptr.
// The 206 (0x18) and 704 (0x50) subtasks are constructed by
// their real ctors, not inline.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtGetUpAndStandStillCtor(void* self)
    asm("_ZN30CTaskComplexGetUpAndStandStillC1Ev");
void ExtLeaveCarCtor(void* self, void* vehicle, int32 targetDoor,
                     int32 delayTime, bool sensibleLeaveCar,
                     bool forceGetOut)
    asm("_ZN20CTaskComplexLeaveCarC1EP8CVehicleiibb");
bool ExtIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtEventDeathCtor(void* self, bool hasDrowned)
    asm("_ZN11CEventDeathC1Eb");
void ExtEventDeathDtor(void* self) asm("_ZN11CEventDeathD1Ev");
void ExtEventGroupAdd(void* group, void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
void* ExtFindPlayerPed(int32 id) asm("_Z13FindPlayerPedi");
void ExtSetRadioStation(void* ped)
    asm("_ZN4CPed15SetRadioStationEv");
void ExtPlayerAboutToExitVehicleAsDriver(void* audioEntity)
    asm("_ZN21CAEVehicleAudioEntity32PlayerAboutToExitVehicleAsDriverEv");
void ExtPedAddAudioEvent(void* audioEntity, int32 event, float a,
                         float b, void* physical, int16 c, int32 d,
                         uint32 e)
    asm("_ZN17CAEPedAudioEntity13AddAudioEventEiffP9CPhysicalhij");

// Weak vtable references for the inline-constructed subtasks,
// so host tests link with these null instead of stubbing
// vtables (pattern from TaskComplexCarSlowBeDraggedOut.cpp).
extern char vtSetPedOut[] asm("_ZTV23CTaskSimpleCarSetPedOut")
    __attribute__((weak));
extern char vtCarSlowBeDraggedOut[]
    asm("_ZTV31CTaskComplexCarSlowBeDraggedOut")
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

void SetVTable(void* obj, char* vtable) {
    At<void*>(obj, 0) =
        vtable ? static_cast<void*>(vtable + 0x10) : nullptr;
}

using Self = CTaskComplexCarSlowBeDraggedOutAndStandUp;

// Vehicle model byte via vehicle+0x4A8 -> +0xDE; neither
// pointer is null-checked (quirk, TERAMATI).
uint8 VehicleModelByte(const void* vehicle) {
    return At<uint8>(At<void*>(vehicle, 0x4A8), 0xDE);
}

CTask* MakeGetUpAndStandStill() { // type 206
    void* task = ExtTaskNew(0x18);
    ExtGetUpAndStandStillCtor(task);
    return static_cast<CTask*>(task);
}

} // namespace

Self::CTaskComplexCarSlowBeDraggedOutAndStandUp(CVehicle* vehicle,
                                                int32 targetDoor)
    : m_pTargetVehicle(vehicle), m_iTargetDoor(targetDoor) {
    if (m_pTargetVehicle)
        ExtRegisterReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

Self::~CTaskComplexCarSlowBeDraggedOutAndStandUp() {
    if (m_pTargetVehicle)
        ExtCleanUpOldReference(
            m_pTargetVehicle,
            reinterpret_cast<void**>(&m_pTargetVehicle));
}

CTask* Self::Clone() const {
    return new Self(m_pTargetVehicle, m_iTargetDoor);
}

int32 Self::GetTaskType() const { return 824; }

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (priority != 2)
        return false;
    // Forward to the subtask (slot 7); the subtask is
    // dereferenced without a null check (quirk).
    using AbortFn = bool (*)(void*, CPed*, int32, const CEvent*);
    void* const* vtable = At<void* const*>(m_pSubTask, 0);
    return reinterpret_cast<AbortFn>(vtable[7])(m_pSubTask, ped,
                                                priority, event);
}

CTask* Self::CreateSubTask(int32 type, CPed* ped) {
    switch (type) {
    case 206:
        return MakeGetUpAndStandStill();
    case 704: {
        // Door depends on m_pTargetVehicle's model byte; the
        // leave-car task itself gets the ped's vehicle.
        const uint8 modelByte = VehicleModelByte(m_pTargetVehicle);
        int32 door;
        if (modelByte == 24)
            door = 10;
        else if (modelByte == 15 ||
                 (modelByte == 16 && m_iTargetDoor == 8))
            door = 8;
        else
            return nullptr;
        void* task = ExtTaskNew(0x50);
        ExtLeaveCarCtor(task, At<void*>(ped, 0x708), door, 0, false,
                        true);
        return static_cast<CTask*>(task);
    }
    case 816: { // inline CTaskSimpleCarSetPedOut
        void* task = ExtTaskNew(0x28);
        void* vehicle = At<void*>(ped, 0x708);
        ExtTaskSimpleCtor(task);
        SetVTable(task, vtSetPedOut);
        At<void*>(task, 0x10) = vehicle;
        At<int32>(task, 0x18) = m_iTargetDoor;
        At<uint8>(task, 0x1C) = 1;
        At<uint8>(task, 0x21) = 0;
        At<uint32>(task, 0x1D) = 0;
        if (vehicle)
            ExtRegisterReference(
                vehicle, reinterpret_cast<void**>(
                             static_cast<uint8*>(task) + 0x10));
        return static_cast<CTask*>(task);
    }
    case 823: { // inline CTaskComplexCarSlowBeDraggedOut
        void* task = ExtTaskNew(0x30);
        ExtTaskComplexCtor(task);
        SetVTable(task, vtCarSlowBeDraggedOut);
        At<void*>(task, 0x18) = m_pTargetVehicle;
        At<int32>(task, 0x20) = m_iTargetDoor;
        At<uint8>(task, 0x24) = 0;
        At<void*>(task, 0x28) = nullptr;
        if (m_pTargetVehicle)
            ExtRegisterReference(
                m_pTargetVehicle,
                reinterpret_cast<void**>(
                    static_cast<uint8*>(task) + 0x18));
        return static_cast<CTask*>(task);
    }
    default:
        return nullptr;
    }
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    // Subtask type via slot 5, no null check (quirk).
    using TypeFn = int32 (*)(const void*);
    void* const* vtable = At<void* const*>(m_pSubTask, 0);
    const int32 subType =
        reinterpret_cast<TypeFn>(vtable[5])(m_pSubTask);
    if (subType == 206) {
        ExtIsPlayer(ped); // result discarded (quirk, TERAMATI)
        return nullptr;
    }
    if (subType != 823)
        return nullptr;
    if (ExtIsAlive(ped) && At<float>(ped, 0x6AC) > 0.0f)
        return MakeGetUpAndStandStill();
    // Dead (or health <= 0 / NaN): queue a death event on
    // the ped's event group and finish (TERAMATI).
    alignas(8) char event[0x18];
    ExtEventDeathCtor(event, false);
    ExtEventGroupAdd(
        static_cast<uint8*>(At<void*>(ped, 0x538)) + 0xC8, event,
        false);
    ExtEventDeathDtor(event);
    return nullptr;
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    void* player = ExtFindPlayerPed(0);
    void* vehicle = At<void*>(ped, 0x708);
    if (player == ped) {
        // vehicle is not null-checked (quirk).
        ExtPlayerAboutToExitVehicleAsDriver(
            static_cast<uint8*>(vehicle) + 0x198);
    } else if (At<void*>(vehicle, 0x5A0) == ped) {
        ExtSetRadioStation(ped);
    }
    // Vehicle ptr is reloaded; model byte decides the first
    // subtask (TERAMATI). Neither pointer is null-checked.
    vehicle = At<void*>(ped, 0x708);
    const uint8 modelByte = VehicleModelByte(vehicle);
    int32 type;
    if (modelByte == 15 || modelByte == 24 ||
        (m_iTargetDoor == 8 && modelByte == 16)) {
        type = 704;
    } else {
        type = 823;
        // Audio event by model byte / door (TERAMATI values;
        // meaning BELUM TERBUKTI). Mask bits {0,13,14,18,19,
        // 22,23,28} pick door-dependent events 70 (door 8) /
        // 69 (door 10), other doors stay silent; bytes 1 and
        // 17 play 71 / 73 regardless of door.
        int32 audioEvent = -1;
        if (modelByte <= 28 &&
            ((0x10CC6001u >> modelByte) & 1u)) {
            if (m_iTargetDoor == 8)
                audioEvent = 70;
            else if (m_iTargetDoor == 10)
                audioEvent = 69;
        } else if (modelByte == 1) {
            audioEvent = 71;
        } else if (modelByte == 17) {
            audioEvent = 73;
        }
        if (audioEvent >= 0)
            ExtPedAddAudioEvent(
                static_cast<uint8*>(static_cast<void*>(ped)) +
                    0x198,
                audioEvent, 0.0f,
                1.0f, nullptr, 0, 0, 0);
    }
    return CreateSubTask(type, ped);
}

CTask* Self::ControlSubTask(CPed*) { return m_pSubTask; }
