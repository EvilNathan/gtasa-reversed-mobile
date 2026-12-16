#include "TaskGangHasslePed.h"

#include <cstddef>
#include <cstdlib>

#include "TaskComplexGangLeader.h" // DoGangAbuseSpeech
#include "TaskComplexKillPedOnFoot.h"
#include "TaskComplexPlayHandSignalAnim.h"

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x538 intelligence ptr (task manager +0x08), +0x584 flag
// qword bit8, +0x708 vehicle ptr; vehicle +0x68 velocity.
// CWorld::Players stride 0x1D8, ped ptr +0x00. CAnimBlock
// stride 0x20, byte +0x10 == 1 means loaded (INFERENSI).

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");

void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void ExtPedSay(void* ped, uint16 phrase, uint32 delay, float volume,
               uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
uint8 ExtIsPlayingHandSignal(void* ped)
    asm("_ZN4CPed19IsPlayingHandSignalEv");

int32 ExtGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 block)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
bool ExtStreamingIsVeryBusy() asm("_ZN10CStreaming10IsVeryBusyEv");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");

void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
void ExtSetTaskSecondary(void* taskManager, void* task, int32 slot)
    asm("_ZN12CTaskManager16SetTaskSecondaryEP5CTaski");
void ExtRunAnimCtor(void* self, int32 group, int32 anim, float blend,
                    bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");

extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char worldPlayers[] asm("_ZN6CWorld7PlayersE");
extern uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing the vtables.
extern char vtSeekEntity[]
    asm("_ZTV22CTaskComplexSeekEntity"
        "I32CEntitySeekPosCalculatorStandardE")
    __attribute__((weak));
extern char vtSeekPosCalc[]
    asm("_ZTV32CEntitySeekPosCalculatorStandard")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// (rand() & 0xFFFF) * 2^-16, TERAMATI at the call sites.
float Rand01() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           (1.0f / 65536.0f);
}

// 3 + 2 * (rand() * 2^-31): full-range rand, TERAMATI.
float SeekDistance() {
    const float r = static_cast<float>(std::rand()) *
                    (1.0f / 2147483648.0f);
    return r * 2.0f + 3.0f;
}

// Inline CTaskComplexSeekEntity<Standard> construction (size
// 0x60, ctor inlined at both call sites, TERAMATI stores):
// +0x18 entity (registered when non-null), +0x20 999999,
// +0x24 1000, +0x28 distance, +0x2C 2.0f, +0x30 0.0f, +0x34
// 2.0f, +0x38..0x41 and +0x44..0x4D zeroed (bytes 0x42/0x43
// and 0x4E/0x4F untouched, quirk), +0x50 seek-pos calculator
// vptr, +0x58 6, +0x5C byte (old & 0xF0) | 2. Field names
// BELUM TERBUKTI.
CTask* MakeSeekEntity(void* ped, float distance) {
    void* task = ExtTaskNew(0x60);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtSeekEntity + 0x10;
    At<void*>(task, 0x18) = ped;
    At<int32>(task, 0x20) = 999999;
    At<int32>(task, 0x24) = 1000;
    At<float>(task, 0x28) = distance;
    At<float>(task, 0x2C) = 2.0f;
    At<float>(task, 0x30) = 0.0f;
    At<float>(task, 0x34) = 2.0f;
    At<uint64>(task, 0x38) = 0;
    At<uint16>(task, 0x40) = 0;
    At<uint64>(task, 0x44) = 0;
    At<uint16>(task, 0x4C) = 0;
    At<void*>(task, 0x50) = vtSeekPosCalc + 0x10;
    At<int32>(task, 0x58) = 6;
    At<uint8>(task, 0x5C) =
        static_cast<uint8>((At<uint8>(task, 0x5C) & 0xF0) | 2);
    if (ped)
        ExtRegisterReference(ped, &At<void*>(task, 0x18));
    return static_cast<CTask*>(task);
}

} // namespace

CTaskGangHasslePed::CTaskGangHasslePed(CPed* ped, int32 hassleType,
                                       int32 hassleTimeMin,
                                       int32 hassleTimeMax) {
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    m_timer.m_pad[0] = 0;
    m_timer.m_pad[1] = 0;
    m_pPed = ped;
    m_hassleType = hassleType;
    m_hassleTimeMin = hassleTimeMin;
    m_hassleTimeMax = hassleTimeMax;
    m_animsReferenced = 0;
    if (m_pPed)
        ExtRegisterReference(m_pPed,
                             reinterpret_cast<void**>(&m_pPed));
}

CTaskGangHasslePed::~CTaskGangHasslePed() {
    if (m_pPed)
        ExtCleanUpOldReference(m_pPed,
                               reinterpret_cast<void**>(&m_pPed));
    if (m_animsReferenced) {
        ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
        m_animsReferenced = 0;
    }
}

CTask* CTaskGangHasslePed::Clone() const {
    return new CTaskGangHasslePed(m_pPed, m_hassleType,
                                  m_hassleTimeMin, m_hassleTimeMax);
}

int32 CTaskGangHasslePed::GetTaskType() const { return 1212; }

CTask* CTaskGangHasslePed::CreateNextSubTask(CPed* /*ped*/) {
    const float distance = SeekDistance();
    // No subtask null check (quirk, TERAMATI).
    if (m_pSubTask->GetTaskType() == 1000)
        return nullptr;
    return MakeSeekEntity(m_pPed, distance);
}

CTask* CTaskGangHasslePed::CreateFirstSubTask(CPed* /*ped*/) {
    if (!m_pPed)
        return nullptr;
    const float distance = SeekDistance();
    m_timer.m_iStartTime = timeInMilliseconds;
    m_timer.m_iDuration =
        m_hassleTimeMin +
        static_cast<int32>(Rand01() * static_cast<float>(
                                          m_hassleTimeMax -
                                          m_hassleTimeMin));
    m_timer.m_bIsActive = 1;
    // m_timer.m_bIsStopped is not written here (quirk,
    // TERAMATI); the ctor zeroed it.
    return MakeSeekEntity(m_pPed, distance);
}

CTask* CTaskGangHasslePed::ControlSubTask(CPed* ped) {
    if (!m_pPed)
        return nullptr;

    if (m_timer.m_bIsActive) {
        int32 start = m_timer.m_iStartTime;
        if (m_timer.m_bIsStopped) {
            m_timer.m_bIsStopped = 0;
            start = timeInMilliseconds;
            m_timer.m_iStartTime = start;
        }
        if (static_cast<uint32>(m_timer.m_iDuration + start) <=
            static_cast<uint32>(timeInMilliseconds)) {
            if (m_hassleType == 2) {
                // No subtask null check (quirk, TERAMATI).
                if (m_pSubTask->GetTaskType() != 1000)
                    return new CTaskComplexKillPedOnFoot(
                        m_pPed, -1, 0, 0, 0, 1);
            } else if (m_hassleType != 1) {
                return nullptr;
            }
        }
    }

    // "gangs" anim block referencing (ShouldLoadGangAnims
    // inlined, TERAMATI).
    bool shouldLoad;
    void* playerPed = At<void*>(worldPlayers, playerInFocus * 0x1D8);
    void* playerVehicle = At<void*>(playerPed, 0x708);
    if (playerVehicle && (At<uint64>(playerPed, 0x584) & 0x100)) {
        const float* vel = reinterpret_cast<const float*>(
            static_cast<const uint8*>(playerVehicle) + 0x68);
        float speedSq = vel[1] * vel[1];
        speedSq = vel[0] * vel[0] + speedSq;
        speedSq = vel[2] * vel[2] + speedSq;
        shouldLoad =
            speedSq <= 0.04f ? !ExtStreamingIsVeryBusy() : false;
    } else {
        shouldLoad = !ExtStreamingIsVeryBusy();
    }
    if (m_animsReferenced) {
        if (!shouldLoad) {
            ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex("gangs"));
            m_animsReferenced = 0;
        }
    } else if (shouldLoad) {
        int32 block = ExtGetAnimBlockIndex("gangs");
        if (At<uint8>(animBlocks, block * 0x20 + 0x10) != 1) {
            ExtRequestModel(block + 25575, 8);
        } else {
            ExtAddAnimBlockRef(block);
            m_animsReferenced = 1;
        }
    }

    if (m_animsReferenced &&
        !(ExtIsPlayingHandSignal(ped) & 0xFF)) {
        void* taskManager =
            static_cast<uint8*>(At<void*>(ped, 0x538)) + 0x8;
        if (!ExtGetTaskSecondary(taskManager, 4)) {
            const int32 roll =
                static_cast<int32>(Rand01() * 200.0f);
            void* task = nullptr;
            if (roll >= 51 && roll <= 55) {
                // fcvtzs with 3 fraction bits:
                // trunc(rand01 * 8), TERAMATI.
                const int32 anim =
                    static_cast<int32>(Rand01() * 8.0f) + 279;
                task = ExtTaskNew(0x30);
                ExtRunAnimCtor(task, 52, anim, 4.0f, false);
            } else if (roll == 100) {
                task = new CTaskComplexPlayHandSignalAnim(
                    static_cast<AnimationId>(-1), 4.0f);
            }
            if (task)
                ExtSetTaskSecondary(
                    static_cast<uint8*>(At<void*>(ped, 0x538)) + 0x8,
                    task, 4);
        }
    }

    if (m_hassleType == 1 || m_hassleType == 2) {
        CTaskComplexGangLeader::DoGangAbuseSpeech(ped, m_pPed);
    } else if (m_hassleType == 0) {
        ExtPedSay(ped, 86, 0, 1.0f, 0, 0, 0);
    }
    return m_pSubTask;
}
