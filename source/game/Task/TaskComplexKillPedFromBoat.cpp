#include "TaskComplexKillPedFromBoat.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// ped +0x65 flag byte (bit0 in water, INFERENSI name),
// +0x584 flags qword (bit21 set by CreateFirstSubTask, name
// BELUM TERBUKTI), +0x585 byte bit0 (in vehicle, INFERENSI),
// +0x708 vehicle ptr, +0x720 ped type int32 (6 = cop,
// INFERENSI); vehicle +0x22C byte (3 = boat, INFERENSI);
// FindPlayerWanted(-1) +0x2C int32 wanted level (INFERENSI
// name). Inline-built CTaskComplexKillPedOnFoot fields:
// +0x18 flags byte, +0x20 target, +0x28/+0x2C/+0x30 ducking
// ints, +0x34 competence byte, +0x38 start time, +0x3C
// duration, +0x40 timer (start/duration qword, active/stopped
// short at +0x48).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtStandStillCtor(void* self, int32 duration, bool forever,
                       bool tillStopped, float idleBlendDelta)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void* ExtFindPlayerWanted(int32 index)
    asm("_Z16FindPlayerWantedi");
void ExtSayPedless(void* engine, int32 event, int16 line,
                   void* entity, uint32 a, float volume,
                   uint8 b, uint8 c, uint8 d)
    asm("_ZN12CAudioEngine10SayPedlessEisP7CEntityjfhhh");
extern char audioEngine[] asm("AudioEngine");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtKillPedOnFoot[]
    asm("_ZTV25CTaskComplexKillPedOnFoot")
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

// CTaskSimpleStandStill(0, true, false, 8.0f), alloc 0x28
// (TERAMATI at all three call sites).
CTask* MakeStandStill() {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 0, true, false, 8.0f);
    return static_cast<CTask*>(task);
}

// CTaskComplexKillPedOnFoot(target, -1, 0, 0, 0, 1) built
// field by field, exactly as the original inlined the ctor:
// flag bits 0/1/7 keep the allocation contents, bit2 is set
// then bit3 cleared, and only the competence byte at +0x34 is
// written (0x35..0x37 keep the allocation contents).
CTask* MakeKillPedOnFoot(CPed* target) {
    void* task = ExtTaskNew(0x50);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtKillPedOnFoot + 0x10;
    At<uint8>(task, 0x18) = static_cast<uint8>(
        (At<uint8>(task, 0x18) & 0x8B) | 0x04);
    At<CPed*>(task, 0x20) = target;
    At<uint8>(task, 0x34) = 1;
    At<void*>(task, 0x28) = nullptr;
    At<int32>(task, 0x30) = 0;
    At<int32>(task, 0x3C) = -1;
    At<uint16>(task, 0x48) = 0;
    At<void*>(task, 0x40) = nullptr;
    if (target)
        ExtRegisterReference(
            target,
            reinterpret_cast<void**>(
                static_cast<uint8*>(task) + 0x20));
    At<uint8>(task, 0x18) =
        static_cast<uint8>(At<uint8>(task, 0x18) & 0xF7);
    At<uint32>(task, 0x38) = timerMs;
    return static_cast<CTask*>(task);
}

bool IsCopWithPlayerTarget(CPed* ped, CPed* target) {
    return At<int32>(ped, 0x720) == 6 && target &&
           ExtIsPlayer(target);
}

int32 WantedLevel() {
    return At<int32>(ExtFindPlayerWanted(-1), 0x2C);
}

} // namespace

CTaskComplexKillPedFromBoat::CTaskComplexKillPedFromBoat(
    CPed* target)
    : m_pTargetPed(target) {
    if (m_pTargetPed)
        ExtRegisterReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

CTaskComplexKillPedFromBoat::~CTaskComplexKillPedFromBoat() {
    if (m_pTargetPed)
        ExtCleanUpOldReference(
            m_pTargetPed,
            reinterpret_cast<void**>(&m_pTargetPed));
}

CTask* CTaskComplexKillPedFromBoat::Clone() const {
    return new CTaskComplexKillPedFromBoat(m_pTargetPed);
}

int32 CTaskComplexKillPedFromBoat::GetTaskType() const {
    return 1032;
}

CTask* CTaskComplexKillPedFromBoat::CreateNextSubTask(CPed*) {
    return MakeStandStill();
}

CTask* CTaskComplexKillPedFromBoat::CreateFirstSubTask(
    CPed* ped) {
    At<uint64>(ped, 0x584) |= 0x200000;
    return MakeStandStill();
}

CTask* CTaskComplexKillPedFromBoat::ControlSubTask(CPed* ped) {
    CTask* subTask = m_pSubTask;
    const int32 subType = subTask->GetTaskType();
    if (subType == 1000) { // kill ped on foot
        if (IsCopWithPlayerTarget(ped, m_pTargetPed)) {
            if (At<uint8>(m_pTargetPed, 0x585) & 1) {
                void* vehicle = At<void*>(m_pTargetPed, 0x708);
                if (vehicle) {
                    if (At<uint8>(vehicle, 0x22C) == 3)
                        ExtSayPedless(audioEngine, 52, 173, ped,
                                      0, 1.0f, 0, 0, 0);
                } else if (At<uint8>(m_pTargetPed, 0x65) & 1) {
                    ExtSayPedless(audioEngine, 52, 175, ped, 0,
                                  1.0f, 0, 0, 0);
                }
            } else if (At<uint8>(m_pTargetPed, 0x65) & 1) {
                ExtSayPedless(audioEngine, 52, 175, ped, 0, 1.0f,
                              0, 0, 0);
            }
        }
        if (IsCopWithPlayerTarget(ped, m_pTargetPed) &&
            WantedLevel() == 0 &&
            subTask->MakeAbortable(ped, 1, nullptr))
            return MakeStandStill();
        return subTask;
    }
    if (subType == 203) { // stand still
        if (IsCopWithPlayerTarget(ped, m_pTargetPed) &&
            WantedLevel() != 0 &&
            subTask->MakeAbortable(ped, 1, nullptr))
            return MakeKillPedOnFoot(m_pTargetPed);
        return subTask;
    }
    return subTask;
}
