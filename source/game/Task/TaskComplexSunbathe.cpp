#include "TaskComplexSunbathe.h"

#include <cmath>
#include <cstdint>
#include <cstdlib>

// See header. All offsets/addresses/constants TERAMATI from
// the arm64 disassembly unless marked otherwise. Raw field
// offsets used here:
// - CObject +0x1A0 ObjectCreatedBy byte (name INFERENSI from
//   Objects/Object.h; values 5 in ctor, 3 in dtor TERAMATI).
// - CAnimBlock +0x10 loaded byte.
// - CPed +0x32 int16 model, +0x584 flag qword (bit8 = byte
//   +0x585 bit0, in-vehicle INFERENSI), +0x58C flag qword
//   (bit20 set while bathing), +0x698 int32 (bit3 set while
//   bathing), +0x708 vehicle ptr, +0x720 int32 ped type
//   (5 and 22 get an interesting-event, names BELUM TERBUKTI).
// - vehicle +0x68..0x70 move-speed floats (INFERENSI name).
// - CWorld::Players stride 0x1D8, first ptr is the player ped.
// - CEvent vtable slot 2 = event type; CTask slot 5 =
//   GetTaskType, slot 7 = MakeAbortable.

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtGetAnimationBlock(const char* name)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
int32 ExtGetAnimationBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
bool ExtIsSunbather(int32 model)
    asm("_ZN11CPopulation11IsSunbatherEi");
void ExtInterestingEventsAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskSimpleCtor(void* self) asm("_ZN11CTaskSimpleC2Ev");
void ExtRunAnimCtor(void* self, int32 group, int32 anim,
                    float blend, int32 taskType, const char* name,
                    bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationId"
        "fiPKcb");
void ExtRunTimedAnimCtor(void* self, int32 group, int32 anim,
                         float blend, float blendOut,
                         int32 duration, int32 taskType,
                         const char* name, bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC1E12AssocGroupId"
        "11AnimationIdffiiPKcb");

extern uint8 clockHours asm("_ZN6CClock18ms_nGameClockHoursE");
extern uint16 newWeatherType asm("_ZN8CWeather14NewWeatherTypeE");
extern int32 timeInMilliseconds
    asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char players[] asm("_ZN6CWorld7PlayersE");
extern uint8 playerInFocus asm("_ZN6CWorld13PlayerInFocusE");
extern char interestingEvents[] asm("g_InterestingEvents");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable.
extern char vtPause[] asm("_ZTV16CTaskSimplePause")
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

using Self = CTaskComplexSunbathe;

// (rand() & 0xFFFF) * 2^-16, the original's random fraction;
// callers multiply by their range before truncating (TERAMATI
// instruction order at every site).
float RandFraction() {
    return static_cast<float>(std::rand() & 0xFFFF) *
           1.52587890625e-05f;
}

bool AnimLoaded(const CAnimBlock* block) {
    return At<uint8>(block, 0x10) != 0;
}

int32 SubTaskType(const CTask* task) {
    using Fn = int32 (*)(const CTask*);
    return reinterpret_cast<Fn*>(At<void*>(task, 0))[5](task);
}

// The 0x5F34FC tail: keep the subtask only if it already is
// `type`, else end (nullptr).
CTask* KeepIfType(const Self* self, int32 type) {
    CTask* sub = self->m_pSubTask;
    if (sub && SubTaskType(sub) == type)
        return sub;
    return nullptr;
}

CTask* MakeRunAnim(int32 anim, int32 taskType, const char* name,
                   bool flag) {
    void* task = ExtTaskNew(0x30);
    ExtRunAnimCtor(task, 48, anim, 4.0f, taskType, name, flag);
    return static_cast<CTask*>(task);
}

// Idle anim base: 254 male-1 / 257 female-1, plus 0..2 random.
// For any other sunbather type the original reads the `this`
// register as the base (TERAMATI; unreachable through
// CreateNextSubTask's guard, kept for CreateSubTask fidelity).
int32 IdleAnim(const Self* self) {
    int32 base;
    if (self->m_SunbatherType == Self::SUNBATHER_FEMALE_1)
        base = 257;
    else if (self->m_SunbatherType == Self::SUNBATHER_MALE_1)
        base = 254;
    else
        base = static_cast<int32>(
            reinterpret_cast<std::uintptr_t>(self));
    return base + static_cast<int32>(RandFraction() * 3.0f);
}

// Inline CTaskSimplePause(duration) (TERAMATI stores: qword
// +0x10 = 0, u16 +0x18 = 0, int +0x1C = duration; bytes
// +0x1A..0x1B untouched).
CTask* MakePause(int32 duration) {
    void* task = ExtTaskNew(0x20);
    ExtTaskSimpleCtor(task);
    At<uint16>(task, 0x18) = 0;
    At<void*>(task, 0x10) = nullptr;
    At<int32>(task, 0x1C) = duration;
    At<void*>(task, 0) = vtPause + 0x10;
    return static_cast<CTask*>(task);
}

void StartBathingTimer(Self* self) {
    self->m_BathingTimer.m_iStartTime = timeInMilliseconds;
    self->m_BathingTimer.m_iDuration =
        20000 + static_cast<int32>(RandFraction() * 80000.0f);
    self->m_BathingTimer.m_bIsActive = 1;
}

} // namespace

Self::CTaskComplexSunbathe(CObject* towel, bool startStanding) {
    m_bStartStanding = startStanding;
    m_BathingTimer.m_iStartTime = 0;
    m_BathingTimer.m_iDuration = 0;
    m_BathingTimer.m_bIsActive = 0;
    m_BathingTimer.m_bIsStopped = 0;
    m_pTowel = towel;
    m_bBathing = false;
    m_bBeachAnimsReferenced = false;
    m_bSunbatheAnimsReferenced = false;
    m_bAborted = false;
    if (m_pTowel) {
        ExtRegisterReference(m_pTowel,
                             reinterpret_cast<void**>(&m_pTowel));
        At<uint8>(m_pTowel, 0x1A0) = 5;
    }
    m_pBeachAnimBlock = static_cast<CAnimBlock*>(
        ExtGetAnimationBlock("beach"));
    m_BeachAnimBlockIndex = ExtGetAnimationBlockIndex("beach");
    m_pSunbatheAnimBlock = static_cast<CAnimBlock*>(
        ExtGetAnimationBlock("sunbathe"));
    m_SunbatheAnimBlockIndex =
        ExtGetAnimationBlockIndex("sunbathe");
    // m_SunbatherType deliberately left uninitialised (quirk).
}

Self::~CTaskComplexSunbathe() {
    if (m_pTowel) {
        ExtCleanUpOldReference(
            m_pTowel, reinterpret_cast<void**>(&m_pTowel));
        // Re-read through m_pTowel like the original; the
        // cleanup does not null it (TERAMATI).
        At<uint8>(m_pTowel, 0x1A0) = 3;
    }
    if (m_bBeachAnimsReferenced) {
        ExtRemoveAnimBlockRef(m_BeachAnimBlockIndex);
        m_bBeachAnimsReferenced = false;
    }
    if (m_bSunbatheAnimsReferenced) {
        ExtRemoveAnimBlockRef(m_SunbatheAnimBlockIndex);
        m_bSunbatheAnimsReferenced = false;
    }
}

CTask* Self::Clone() const {
    return new Self(m_pTowel, m_bStartStanding);
}

int32 Self::GetTaskType() const {
    return 417;
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* event) {
    if (event) {
        using Fn = int32 (*)(const CEvent*);
        auto type = reinterpret_cast<Fn*>(At<void*>(event, 0))[2];
        if (type(event) == 2 || type(event) == 3)
            return false;
    }
    using Fn = bool (*)(CTask*, CPed*, int32, const CEvent*);
    auto abortable =
        reinterpret_cast<Fn*>(At<void*>(m_pSubTask, 0))[7];
    if (abortable(m_pSubTask, ped, priority, event)) {
        m_bAborted = true;
        return true;
    }
    return false;
}

bool Self::CanSunbathe() {
    if (static_cast<uint32>(clockHours - 10) > 7)
        return false;
    if (newWeatherType > 0x12)
        return false;
    return (0x66C6F >> newWeatherType) & 1;
}

bool Self::ShouldLoadSunbatheAnims() {
    void* playerPed = At<void*>(
        players + static_cast<std::size_t>(playerInFocus) * 0x1D8,
        0);
    void* vehicle = At<void*>(playerPed, 0x708);
    if (vehicle && (At<uint64>(playerPed, 0x584) & 0x100)) {
        float x = At<float>(vehicle, 0x68);
        float y = At<float>(vehicle, 0x6C);
        float z = At<float>(vehicle, 0x70);
        float speedSq = std::fma(z, z, std::fma(x, x, y * y));
        if (speedSq > 0.04f)
            return false;
    }
    return true;
}

CTask* Self::CreateSubTask(int32 type, CPed* /*ped*/) {
    if (m_pSubTask && SubTaskType(m_pSubTask) == type)
        return m_pSubTask;
    switch (type) {
    case 418: {
        int32 duration;
        if (AnimLoaded(m_pSunbatheAnimBlock) &&
            (m_SunbatherType | 2) == 2) {
            float range;
            if (m_BathingTimer.m_bIsActive) {
                int32 remaining = static_cast<int32>(
                    static_cast<uint32>(m_BathingTimer.m_iStartTime) +
                    static_cast<uint32>(m_BathingTimer.m_iDuration) -
                    static_cast<uint32>(timeInMilliseconds));
                range = remaining > 11000
                            ? 9000.0f
                            : static_cast<float>(remaining - 2000);
            } else {
                range = -2000.0f;
            }
            duration = 3000 +
                       static_cast<int32>(RandFraction() * range);
        } else if (m_BathingTimer.m_bIsActive) {
            duration = static_cast<int32>(
                static_cast<uint32>(m_BathingTimer.m_iStartTime) +
                static_cast<uint32>(m_BathingTimer.m_iDuration) +
                1000 - static_cast<uint32>(timeInMilliseconds));
        } else {
            duration = 1000;
        }
        void* task = ExtTaskNew(0x40);
        ExtRunTimedAnimCtor(task, 47, m_SunbatherType + 239, 4.0f,
                            -4.0f, duration, 418, "sunbathe",
                            true);
        return static_cast<CTask*>(task);
    }
    case 428:
        return MakeRunAnim(m_SunbatherType + 244, 428,
                           "start sunbathing", true);
    case 429:
        return MakeRunAnim(IdleAnim(this), 429, "idle sunbathing",
                           true);
    case 430:
        return MakeRunAnim(m_SunbatherType + 249, 430,
                           "stop sunbathing", false);
    case 202:
        if (AnimLoaded(m_pSunbatheAnimBlock) ||
            !ShouldLoadSunbatheAnims()) {
            if (AnimLoaded(m_pBeachAnimBlock))
                return MakePause(1000 + static_cast<int32>(
                                            RandFraction() *
                                            4000.0f));
        }
        return MakePause(10000);
    default:
        return nullptr;
    }
}

CTask* Self::CreateFirstSubTask(CPed* ped) {
    (void)std::rand(); // discarded first roll (quirk, TERAMATI)
    int32 sunbatherType;
    if (At<int32>(ped, 0x720) == 5) {
        sunbatherType =
            2 + static_cast<int32>(RandFraction() * 3.0f);
    } else if (ExtIsSunbather(At<int16>(ped, 0x32))) {
        sunbatherType = std::rand() & 1;
    } else {
        sunbatherType = 1;
    }
    m_SunbatherType = static_cast<eSunbatherType>(sunbatherType);
    if (!AnimLoaded(m_pBeachAnimBlock))
        ExtRequestModel(m_BeachAnimBlockIndex + 25575, 8);
    if (!AnimLoaded(m_pSunbatheAnimBlock))
        ExtRequestModel(m_SunbatheAnimBlockIndex + 25575, 8);
    m_bBathing = false;
    if (!ShouldLoadSunbatheAnims()) {
        if (!AnimLoaded(m_pBeachAnimBlock))
            return nullptr;
    } else if (m_bStartStanding) {
        if (m_pTowel || !AnimLoaded(m_pSunbatheAnimBlock))
            return CreateSubTask(202, ped);
        if (CTask* keep = KeepIfType(this, 428))
            return keep;
        return MakeRunAnim(m_SunbatherType + 244, 428,
                           "start sunbathing", true);
    } else if (!AnimLoaded(m_pBeachAnimBlock)) {
        return CreateSubTask(202, ped);
    }
    StartBathingTimer(this);
    m_bBathing = true;
    return CreateSubTask(418, ped);
}

CTask* Self::CreateNextSubTask(CPed* ped) {
    int32 pedType = At<int32>(ped, 0x720);
    if (pedType == 22 || pedType == 5)
        ExtInterestingEventsAdd(interestingEvents, 2, ped);
    switch (SubTaskType(m_pSubTask)) {
    case 418: {
        if (!AnimLoaded(m_pSunbatheAnimBlock))
            return CreateSubTask(202, ped);
        if (CanSunbathe()) {
            bool expired = false;
            if (m_BathingTimer.m_bIsActive) {
                if (m_BathingTimer.m_bIsStopped) {
                    m_BathingTimer.m_bIsStopped = 0;
                    m_BathingTimer.m_iStartTime =
                        timeInMilliseconds;
                }
                uint32 end =
                    static_cast<uint32>(
                        m_BathingTimer.m_iStartTime) +
                    static_cast<uint32>(
                        m_BathingTimer.m_iDuration);
                expired =
                    end <=
                    static_cast<uint32>(timeInMilliseconds);
            }
            if (!expired) {
                if ((m_SunbatherType | 2) != 2)
                    break;
                if (CTask* keep = KeepIfType(this, 429))
                    return keep;
                return MakeRunAnim(IdleAnim(this), 429,
                                   "idle sunbathing", true);
            }
        }
        break;
    }
    case 428:
        if (!AnimLoaded(m_pBeachAnimBlock))
            return KeepIfType(this, 1302);
        StartBathingTimer(this);
        {
            CTask* task = CreateSubTask(418, ped);
            m_bBathing = true;
            return task;
        }
    case 429:
        if (!AnimLoaded(m_pBeachAnimBlock))
            return KeepIfType(this, 1302);
        return CreateSubTask(418, ped);
    case 430: {
        CTask* task = KeepIfType(this, 1302);
        m_bBathing = false;
        return task;
    }
    case 202:
        if (m_bBathing) {
            if (ShouldLoadSunbatheAnims() &&
                AnimLoaded(m_pSunbatheAnimBlock))
                break;
            return KeepIfType(this, 1302);
        }
        if (!AnimLoaded(m_pSunbatheAnimBlock) ||
            !AnimLoaded(m_pBeachAnimBlock))
            return KeepIfType(this, 1302);
        if (CTask* keep = KeepIfType(this, 428))
            return keep;
        return MakeRunAnim(m_SunbatherType + 244, 428,
                           "start sunbathing", true);
    default:
        return nullptr;
    }
    // Stop-sunbathing tail (0x5F3584).
    if (CTask* keep = KeepIfType(this, 430))
        return keep;
    return MakeRunAnim(m_SunbatherType + 249, 430,
                       "stop sunbathing", false);
}

CTask* Self::ControlSubTask(CPed* ped) {
    if (m_bAborted)
        return nullptr;
    if (!m_bBeachAnimsReferenced) {
        if (AnimLoaded(m_pBeachAnimBlock)) {
            ExtAddAnimBlockRef(m_BeachAnimBlockIndex);
            m_bBeachAnimsReferenced = true;
        } else {
            ExtRequestModel(m_BeachAnimBlockIndex + 25575, 8);
        }
    }
    if (!m_bSunbatheAnimsReferenced &&
        ShouldLoadSunbatheAnims()) {
        if (AnimLoaded(m_pSunbatheAnimBlock)) {
            ExtAddAnimBlockRef(m_SunbatheAnimBlockIndex);
            m_bSunbatheAnimsReferenced = true;
        } else {
            ExtRequestModel(m_SunbatheAnimBlockIndex + 25575, 8);
        }
    }
    if (m_bBathing) {
        At<int32>(ped, 0x698) |= 8;
        At<uint64>(ped, 0x58C) |= 0x100000;
    }
    if (!CanSunbathe()) {
        if (m_BathingTimer.m_bIsActive) {
            m_BathingTimer.m_bIsStopped = 1;
            m_BathingTimer.m_iDuration = static_cast<int32>(
                static_cast<uint32>(m_BathingTimer.m_iDuration) -
                static_cast<uint32>(timeInMilliseconds) +
                static_cast<uint32>(m_BathingTimer.m_iStartTime));
        }
        if (SubTaskType(m_pSubTask) == 418) {
            using Fn = bool (*)(CTask*, CPed*, int32,
                                const CEvent*);
            reinterpret_cast<Fn*>(At<void*>(m_pSubTask, 0))[7](
                m_pSubTask, ped, 0, nullptr);
        }
    }
    return m_pSubTask;
}
