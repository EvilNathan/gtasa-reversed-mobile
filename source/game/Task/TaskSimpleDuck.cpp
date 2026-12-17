// CTaskSimpleDuck — see TaskSimpleDuck.h. Bodies reimplemented
// from the arm64 disassembly at 0x585E04 (CreateTask),
// 0x660900..0x661598 and 0x661FB0..0x662150 (Clone/GetTaskType/
// Serialize) of the locked target build. Reversed, NOT
// verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CPed: +0x20 clump, +0x538 intelligence* (task manager at
//     +0x08 inside it), +0x584 flags (uint64; bit 26 =
//     ducking), +0x630 anim group (int32), +0x6A4 int32 set
//     to 1 when the duck anim is blended out in MakeAbortable
//     (name BELUM TERBUKTI), +0x6AC health, +0x730 weapon
//     slots (stride 0x20, type int32 first), +0x8DC current
//     weapon slot (int8).
//   CAnimBlendAssociation: +0x30 blend amount, +0x34 blend
//     delta, +0x3C speed, +0x44 anim id (int16), +0x46 flags
//     (uint16; bit 0 cleared on move-anim abort, bit 4 gates
//     blend-delta writes).
//   CEvent: vtable slot 2 returns the event type (0x31
//     tested), slot 11 returns a pointer (non-null tested,
//     name BELUM TERBUKTI), +0x0E uint16 (0x137 tested).
//   CWeaponInfo: +0x00 int32 (0/5 tested), +0x19 flag byte
//     (bit 5 tested). TheCamera: +0x5F active cam (uint8),
//     cams stride 0x228, +0x186 mode (uint16) inside a cam.

#include "TaskSimpleDuck.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>

namespace {

template <typename T>
T& At(void* p, int32 offset) {
    return *reinterpret_cast<T*>(static_cast<char*>(p) + offset);
}
template <typename T>
const T& At(const void* p, int32 offset) {
    return *reinterpret_cast<const T*>(
        static_cast<const char*>(p) + offset);
}

using AnimCallback = void (*)(CAnimBlendAssociation*, void*);

// --- externals (asm labels, original mangled names) ------------
extern "C" {
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtSetDeleteCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackEPFvPS_PvES1_");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void* ExtGetAssociation(void* clump, uint32 anim)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpj");
void* ExtGetTaskUseGun(const void* intelligence)
    asm("_ZNK16CPedIntelligence13GetTaskUseGunEv");
void ExtClearAnim(void* taskUseGun, void* ped)
    asm("_ZN17CTaskSimpleUseGun9ClearAnimEP4CPed");
void* ExtGetSimplestActiveTask(const void* taskManager)
    asm("_ZNK12CTaskManager21GetSimplestActiveTaskEv");
void* ExtGetTaskSecondary(const void* taskManager, int32 slot)
    asm("_ZNK12CTaskManager16GetTaskSecondaryEi");
int32 ExtGetWeaponSkill(void* ped) asm("_ZN4CPed14GetWeaponSkillEv");
void* ExtGetWeaponInfo(int32 type, int8 skill)
    asm("_ZN11CWeaponInfo13GetWeaponInfoE11eWeaponTypea");
int32 ExtGetInputType() asm("_ZN4CHID12GetInputTypeEv");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern float timerTimeStep asm("_ZN6CTimer12ms_fTimeStepE");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern char theCamera[] asm("TheCamera");
} // extern "C"

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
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

constexpr uint64 kDuckFlag = uint64(1) << 26;

void ClearUseGunAnim(CPed* ped) {
    void* intelligence = At<void*>(ped, 0x538);
    if (ExtGetTaskUseGun(intelligence))
        ExtClearAnim(ExtGetTaskUseGun(intelligence), ped);
}

// Detach an anim slot the way the abort paths do: optional
// blend-delta write, finish callback reset to the default,
// slot nulled. delta is only written when writeDelta.
void DetachAnim(CAnimBlendAssociation*& slot, bool writeDelta,
                float delta) {
    if (!slot)
        return;
    if (writeDelta)
        At<float>(slot, 0x34) = delta;
    ExtSetFinishCallback(slot, ExtDefaultAnimCB, nullptr);
    slot = nullptr;
}

} // namespace

const uint16 CTaskSimpleDuck::ms_nLengthOfDuck = 20000;

CTaskSimpleDuck::CTaskSimpleDuck(uint8 controlType,
                                 uint16 lengthOfDuck,
                                 int16 shotWhizzingCounter)
    : m_nStartTime(timerMs), m_nLengthOfDuck(lengthOfDuck),
      m_nShotWhizzingCounter(shotWhizzingCounter),
      m_pDuckAnim(nullptr), m_pMoveAnim(nullptr),
      m_bIsFinished(false), m_bIsAborting(false),
      m_bNeedToSetDuckFlag(true), m_bIsInControl(true),
      m_nDuckControlType(controlType), m_nCountDownFrames(0xFF) {
    m_vecMoveCommand.x = 0.0f; // r5 ctor A/B: orig zeroes .x too
    m_vecMoveCommand.y = 0.0f;
}

CTaskSimpleDuck::~CTaskSimpleDuck() {
    if (m_pDuckAnim) {
        ExtSetFinishCallback(m_pDuckAnim, ExtDefaultAnimCB,
                             nullptr);
        if (At<float>(m_pDuckAnim, 0x30) > 0.0f &&
            At<float>(m_pDuckAnim, 0x34) >= 0.0f &&
            (At<uint8>(m_pDuckAnim, 0x46) & 0x10))
            At<float>(m_pDuckAnim, 0x34) = -8.0f;
    }
    if (m_pMoveAnim) {
        ExtSetFinishCallback(m_pMoveAnim, ExtDefaultAnimCB,
                             nullptr);
        if (At<float>(m_pMoveAnim, 0x30) > 0.0f &&
            At<float>(m_pMoveAnim, 0x34) >= 0.0f)
            At<float>(m_pMoveAnim, 0x34) = -8.0f;
    }
}

CTask* CTaskSimpleDuck::Clone() const {
    return new CTaskSimpleDuck(m_nDuckControlType, m_nLengthOfDuck,
                               m_nShotWhizzingCounter);
}

int32 CTaskSimpleDuck::GetTaskType() const { return 415; }

void CTaskSimpleDuck::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 415) {
        ExtClassSerializeError(415, GetTaskType());
        return;
    }
    SaveValue<uint8>(m_nDuckControlType);
    SaveValue<uint16>(m_nLengthOfDuck);
    SaveValue<int16>(m_nShotWhizzingCounter);
}

CTask* CTaskSimpleDuck::CreateTask() {
    const uint8 controlType = LoadValue<uint8>();
    const uint16 lengthOfDuck = LoadValue<uint16>();
    const int16 shotWhizzingCounter = LoadValue<int16>();
    return new CTaskSimpleDuck(controlType, lengthOfDuck,
                               shotWhizzingCounter);
}

bool CTaskSimpleDuck::MakeAbortable(CPed* ped, int32 priority,
                                    const CEvent* event) {
    if (priority == 2) {
        if (m_pDuckAnim) {
            if (At<uint8>(m_pDuckAnim, 0x46) & 0x10)
                At<float>(m_pDuckAnim, 0x34) = -1000.0f;
            else
                ExtBlendAnimation(At<void*>(ped, 0x20),
                                  At<int32>(ped, 0x630), 3,
                                  1000.0f);
            DetachAnim(m_pDuckAnim, false, 0.0f);
        }
        DetachAnim(m_pMoveAnim, true, -1000.0f);
        At<uint64>(ped, 0x584) &= ~kDuckFlag;
        m_bNeedToSetDuckFlag = true;
        return true;
    }
    if (priority == 1 && event && m_nShotWhizzingCounter >= 0 &&
        VCall<int32>(event, 2) == 0x31 &&
        At<uint16>(event, 0xE) == 0x137 &&
        VCall<void*>(event, 11) != nullptr) {
        At<uint64>(ped, 0x584) &= ~kDuckFlag;
        m_bNeedToSetDuckFlag = true;
        return true;
    }
    if (m_pMoveAnim &&
        (At<int16>(m_pMoveAnim, 0x44) | 2) == 0x3B)
        return false;
    const float delta = priority == 1 ? -8.0f : -4.0f;
    if (m_pDuckAnim) {
        if (At<float>(m_pDuckAnim, 0x30) > 0.0f &&
            At<float>(m_pDuckAnim, 0x34) >= 0.0f) {
            if (At<uint8>(m_pDuckAnim, 0x46) & 0x10)
                At<float>(m_pDuckAnim, 0x34) = delta;
            ExtBlendAnimation(At<void*>(ped, 0x20),
                              At<int32>(ped, 0x630), 3, -delta);
            At<int32>(ped, 0x6A4) = 1;
        }
        if (priority == 1)
            DetachAnim(m_pDuckAnim, false, 0.0f);
    }
    if (m_pMoveAnim) {
        if (At<float>(m_pMoveAnim, 0x30) > 0.0f &&
            At<float>(m_pMoveAnim, 0x34) >= 0.0f &&
            (priority == 1 ||
             (At<int16>(m_pMoveAnim, 0x44) | 2) == 0x3A)) {
            At<float>(m_pMoveAnim, 0x34) = delta;
            At<uint16>(m_pMoveAnim, 0x46) &=
                static_cast<uint16>(~1);
        }
        if (priority == 1)
            DetachAnim(m_pMoveAnim, false, 0.0f);
    }
    ClearUseGunAnim(ped);
    if (priority == 1) {
        m_bIsFinished = true;
        At<uint64>(ped, 0x584) &= ~kDuckFlag;
        m_bNeedToSetDuckFlag = true;
        return true;
    }
    m_bIsAborting = true;
    return false;
}

bool CTaskSimpleDuck::AbortBecauseOfOtherDuck(CPed* /*ped*/) {
    DetachAnim(m_pDuckAnim, false, 0.0f);
    DetachAnim(m_pMoveAnim, true, -8.0f);
    m_bNeedToSetDuckFlag = true;
    m_bIsFinished = true;
    return true;
}

CTask* CTaskSimpleDuck::RestartTask(CPed* ped) {
    if (m_bNeedToSetDuckFlag) {
        At<uint64>(ped, 0x584) |= kDuckFlag;
        m_bNeedToSetDuckFlag = false;
    }
    m_nStartTime = timerMs;
    if (m_nShotWhizzingCounter >= 0) {
        const float scaled =
            static_cast<float>(std::rand() & 0xFFFF) *
            1.52587890625e-05f * 1500.0f;
        m_nShotWhizzingCounter =
            static_cast<int16>(static_cast<int32>(scaled) + 1000);
    }
    return this;
}

bool CTaskSimpleDuck::ProcessPed(CPed* ped) {
    if (m_bIsFinished || At<float>(ped, 0x6AC) < 1.0f) {
        if (!m_bIsAborting)
            VCall<bool>(this, 7, ped, 1,
                        static_cast<const CEvent*>(nullptr));
        if (!m_bNeedToSetDuckFlag)
            At<uint64>(ped, 0x584) &= ~kDuckFlag;
        return true;
    }
    if (m_bNeedToSetDuckFlag) {
        void* taskManager =
            static_cast<char*>(At<void*>(ped, 0x538)) + 8;
        CTask* simplest = static_cast<CTask*>(
            ExtGetSimplestActiveTask(taskManager));
        if (simplest && simplest->GetTaskType() != 415)
            simplest = nullptr;
        CTask* secondary = static_cast<CTask*>(
            ExtGetTaskSecondary(taskManager, 1));
        if (secondary && secondary->GetTaskType() != 415)
            secondary = nullptr;
        if (simplest && secondary == this)
            static_cast<CTaskSimpleDuck*>(simplest)
                ->AbortBecauseOfOtherDuck(ped);
        else if (simplest == this && secondary) {
            VCall<bool>(this, 7, ped, 1,
                        static_cast<const CEvent*>(nullptr));
            return false;
        }
        ClearUseGunAnim(ped);
        At<uint64>(ped, 0x584) |= kDuckFlag;
        m_bNeedToSetDuckFlag = false;
    } else if (!(At<uint8>(ped, 0x587) & 4)) {
        m_bIsFinished = true;
    }
    if (m_bIsAborting)
        return false;
    if (!m_bIsInControl) {
        const uint8 frames = m_nCountDownFrames;
        m_nCountDownFrames = static_cast<uint8>(frames - 1);
        if (frames != 0)
            return false;
        if (!VCall<bool>(this, 7, ped, 1,
                         static_cast<const CEvent*>(nullptr)))
            return false;
        At<uint64>(ped, 0x584) &= ~kDuckFlag;
        return true;
    }
    m_nCountDownFrames = 4;
    if (m_nLengthOfDuck != 0 &&
        timerMs > m_nStartTime + m_nLengthOfDuck)
        VCall<bool>(this, 7, ped, 0,
                    static_cast<const CEvent*>(nullptr));
    if (m_nShotWhizzingCounter >= 1) {
        // Quirk: subtracts from m_nLengthOfDuck, stores into
        // the counter.
        const uint32 step = static_cast<uint32>(
            timerTimeStep / 50.0f * 1000.0f);
        m_nShotWhizzingCounter = static_cast<int16>(
            static_cast<uint16>(m_nLengthOfDuck - step));
    }
    if (m_pDuckAnim) {
        if (At<float>(m_pDuckAnim, 0x30) > 0.99f &&
            (m_nDuckControlType == 4 || m_nDuckControlType == 2))
            SetMoveAnim(ped);
    } else {
        void* clump = At<void*>(ped, 0x20);
        if (void* assoc = ExtGetAssociation(clump, 10))
            At<float>(assoc, 0x34) = -2.0f;
        const int32 animId = m_nDuckControlType == 0 ? 0x8D : 0x37;
        const uint32 otherId =
            m_nDuckControlType == 0 ? 0x37 : 0x8D;
        m_pDuckAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(clump, 0, animId, 4.0f));
        ExtSetDeleteCallback(m_pDuckAnim, DeleteDuckAnimCB, this);
        if (void* other = ExtGetAssociation(clump, otherId)) {
            if (At<float>(other, 0x30) > 0.0f &&
                At<float>(other, 0x34) >= 0.0f) {
                if (At<uint8>(other, 0x46) & 0x10)
                    At<float>(other, 0x34) = -4.0f;
                else
                    ExtBlendAnimation(clump, 0, 3, 4.0f);
            }
        }
    }
    if (m_nDuckControlType == 2)
        m_bIsInControl = false;
    return false;
}

void CTaskSimpleDuck::DeleteDuckAnimCB(
    CAnimBlendAssociation* anim, void* data) {
    if (!anim || !data)
        return;
    CTaskSimpleDuck* self = static_cast<CTaskSimpleDuck*>(data);
    switch (At<int16>(anim, 0x44)) {
    case 0x37:
    case 0x8D: {
        CAnimBlendAssociation* move = self->m_pMoveAnim;
        self->m_pDuckAnim = nullptr;
        if (!move || !self->m_bIsAborting)
            self->m_bIsFinished = true;
        break;
    }
    case 0x38:
    case 0x3A:
        self->m_pMoveAnim = nullptr;
        if (self->m_bIsAborting)
            self->m_bIsFinished = true;
        break;
    case 0x39:
    case 0x3B:
        self->m_pMoveAnim = nullptr;
        self->m_vecMoveCommand.x = 0.0f;
        if (self->m_bIsAborting)
            self->m_bIsFinished = true;
        break;
    default:
        break;
    }
}

void CTaskSimpleDuck::SetMoveAnim(CPed* ped) {
    void* clump = At<void*>(ped, 0x20);
    if (m_vecMoveCommand.x != 0.0f) {
        if (m_pMoveAnim) {
            if ((At<int16>(m_pMoveAnim, 0x44) | 2) != 0x3A)
                return;
            ExtSetFinishCallback(m_pMoveAnim, ExtDefaultAnimCB,
                                 nullptr);
        }
        const int32 animId = m_vecMoveCommand.x > 0.0f ? 0x3B : 0x39;
        m_pMoveAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(clump, 0, animId, 8.0f));
        // Finish callback here, delete callback below (quirk).
        ExtSetFinishCallback(m_pMoveAnim, DeleteDuckAnimCB, this);
        return;
    }
    if (m_vecMoveCommand.y > 0.0f) {
        if (!m_pMoveAnim || At<uint16>(m_pMoveAnim, 0x44) == 0x38) {
            if (m_pMoveAnim)
                ExtSetFinishCallback(m_pMoveAnim, ExtDefaultAnimCB,
                                     nullptr);
            m_pMoveAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(clump, 0, 0x3A, 8.0f));
            ExtSetDeleteCallback(m_pMoveAnim, DeleteDuckAnimCB,
                                 this);
        }
        At<float>(m_pMoveAnim, 0x3C) =
            std::fmax(m_vecMoveCommand.y, 0.6f);
        return;
    }
    if (m_vecMoveCommand.y < 0.0f) {
        if (!m_pMoveAnim || At<uint16>(m_pMoveAnim, 0x44) == 0x3A) {
            if (m_pMoveAnim)
                ExtSetFinishCallback(m_pMoveAnim, ExtDefaultAnimCB,
                                     nullptr);
            m_pMoveAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(clump, 0, 0x38, 8.0f));
            ExtSetDeleteCallback(m_pMoveAnim, DeleteDuckAnimCB,
                                 this);
        }
        At<float>(m_pMoveAnim, 0x3C) =
            std::fmax(-m_vecMoveCommand.y, 0.6f);
        return;
    }
    if (m_pMoveAnim &&
        (At<int16>(m_pMoveAnim, 0x44) | 2) == 0x3A) {
        At<uint16>(m_pMoveAnim, 0x46) &= static_cast<uint16>(~1);
        At<float>(m_pMoveAnim, 0x34) = -4.0f;
    }
}

bool CTaskSimpleDuck::ControlDuckMove(CVector2D move) {
    m_bIsInControl = true;
    if (m_vecMoveCommand.x == 1.0f || m_vecMoveCommand.x == -1.0f)
        return true;
    const float step = timerTimeStep * 0.07f;
    const float diff = move.y - m_vecMoveCommand.y;
    if (diff > step)
        m_vecMoveCommand.y += step;
    else if (diff < -step)
        m_vecMoveCommand.y -= step;
    else
        m_vecMoveCommand.y = move.y;
    if (std::fabs(move.y) < 0.1f && std::fabs(move.x) > 0.9f) {
        m_vecMoveCommand.y = 0.0f;
        m_vecMoveCommand.x = move.x > 0.0f ? 1.0f : -1.0f;
    }
    return true;
}

void CTaskSimpleDuck::ForceStopMove() {
    m_bIsInControl = true;
    m_vecMoveCommand.y = 0.0f;
}

void CTaskSimpleDuck::StartCountDown(uint8 frames, bool onlyIfLess) {
    if (onlyIfLess && m_nCountDownFrames < frames)
        return;
    m_nCountDownFrames = frames;
}

bool CTaskSimpleDuck::SetControlType(uint8 controlType) {
    if (m_bIsFinished || m_bIsAborting)
        return false;
    if (controlType == 4)
        m_nLengthOfDuck = 0;
    m_nDuckControlType = controlType;
    m_bIsInControl = true;
    m_nStartTime = timerMs;
    return true;
}

void CTaskSimpleDuck::SetDuckTimer(uint16 lengthOfDuck) {
    if (m_nDuckControlType == 4)
        return;
    m_nLengthOfDuck = lengthOfDuck;
    m_nStartTime = timerMs;
}

bool CTaskSimpleDuck::CanPedDuck(CPed* ped) {
    const int8 slot = At<int8>(ped, 0x8DC);
    const int32 weaponType =
        At<int32>(ped, 0x730 + slot * 0x20);
    void* info = ExtGetWeaponInfo(
        weaponType, static_cast<int8>(ExtGetWeaponSkill(ped)));
    if (ExtGetInputType() == 0) {
        uint16 camMode = 0xFFFF;
        if (weaponType == 0x22 || weaponType == 0x2B) {
            const uint8 activeCam = At<uint8>(theCamera, 0x5F);
            camMode = At<uint16>(
                theCamera, activeCam * 0x228 + 0x186);
        }
        if ((weaponType == 0x22 && camMode == 7) ||
            (weaponType == 0x2B && camMode == 0x2E))
            return false;
    }
    const int32 infoType = At<int32>(info, 0);
    if (infoType == 0 || infoType == 5)
        return true;
    if ((weaponType | 2) == 0x2B)
        return true;
    return (At<uint8>(info, 0x19) & 0x20) != 0;
}
