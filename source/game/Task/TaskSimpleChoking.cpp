// CTaskSimpleChoking — see TaskSimpleChoking.h. Bodies
// reimplemented from the arm64 disassembly at 0x5854D4
// (CreateTask), 0x5E200C..0x5E25D8 and 0x5EE5F0..0x5EE7D0
// (Clone/GetTaskType/Serialize) of the locked target build.
// Reversed, NOT verified on device.
//
// Raw-offset field map for the forward-declared classes
// (TERAMATI from the accesses below; names INFERENSI where the
// owning class is not reversed yet):
//   CPed/CEntity: +0x08 position (when no matrix), +0x18
//     matrix* (position at matrix+0x30, forward at
//     matrix+0x10..0x18), +0x20 clump, +0x6C8 desired heading.
//   CAnimBlendAssociation: +0x34 blend delta, +0x3C speed,
//     +0x44 anim id (uint16), +0x46 flags (uint16, bit 2 set
//     on abort paths).
//   CEvent: vtable slot 3 is GetEventPriority (INFERENSI from
//     the Event.h vtable order; the call itself is TERAMATI).

#include "TaskSimpleChoking.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <new>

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
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
bool ExtIsPlayer(const void* ped) asm("_ZNK4CPed8IsPlayerEv");
int16 ExtSay(void* ped, uint16 event, uint32 arg, float volume,
             uint8 a, uint8 b, uint8 c)
    asm("_ZN4CPed3SayEtjfhhh");
void ExtDefaultAnimCB(CAnimBlendAssociation* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21CAnimBlendAssociationPv");
void ExtSetFinishCallback(void* anim, AnimCallback cb, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId11AnimationIdf");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGetPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");

extern uint8 useDataFence asm("UseDataFence");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern float timerStep asm("_ZN6CTimer12ms_fTimeStepE");
} // extern "C"

template <typename Ret, typename... Args>
Ret VCall(const void* obj, std::size_t slot, Args... args) {
    using Fn = Ret (*)(const void*, Args...);
    void* const* vtable = At<void* const*>(obj, 0);
    return reinterpret_cast<Fn>(vtable[slot])(obj, args...);
}

// (rand() & 0xFFFF) / 65536 * scale + base, truncated
// (TERAMATI constant 1/65536 and op order).
uint32 RandomDuration(float scale, uint32 base) {
    const float unit = 1.52587890625e-05f; // 1/65536
    float value = static_cast<float>(std::rand() & 0xFFFF);
    value = value * unit;
    value = value * scale;
    return static_cast<uint32>(static_cast<int32>(value)) + base;
}

// Anim speed: base + span * (rand() * 2^-31) (TERAMATI; rand
// is not masked here, unlike RandomDuration).
float RandomSpeed(float base, float span) {
    const float unit = 4.656612873077393e-10f; // 2^-31
    return base + span * (static_cast<float>(std::rand()) * unit);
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

} // namespace

CTaskSimpleChoking::CTaskSimpleChoking(CPed* attacker,
                                       uint8 isTeargas)
    : m_pAttacker(attacker), m_pAnim(nullptr),
      m_bIsTeargas(isTeargas), m_bIsFinished(false) {
    if (m_pAttacker)
        ExtRegisterReference(
            m_pAttacker,
            reinterpret_cast<void**>(&m_pAttacker));
    m_nTimeRemaining = RandomDuration(1000.0f, 1000);
    m_nTimeStarted = timerMs;
}

CTaskSimpleChoking::~CTaskSimpleChoking() {
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -4.0f; // blend delta
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
    }
    if (m_pAttacker)
        ExtCleanUpOldReference(
            m_pAttacker,
            reinterpret_cast<void**>(&m_pAttacker));
}

CTask* CTaskSimpleChoking::Clone() const {
    return new CTaskSimpleChoking(m_pAttacker, m_bIsTeargas);
}

int32 CTaskSimpleChoking::GetTaskType() const { return 263; }

bool CTaskSimpleChoking::MakeAbortable(CPed* /*ped*/,
                                       int32 priority,
                                       const CEvent* event) {
    if (static_cast<uint32>(priority - 1) <= 1) {
        if (event && VCall<int32>(event, 3) < 57)
            return false;
        if (m_pAnim) {
            At<float>(m_pAnim, 0x34) = -4.0f;
            ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB,
                                 nullptr);
            m_pAnim = nullptr;
        }
        m_bIsFinished = true;
        return true;
    }
    if (m_pAnim) {
        At<uint16>(m_pAnim, 0x46) |= 4; // flags
        At<float>(m_pAnim, 0x34) = -4.0f;
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = nullptr;
    }
    // m_bIsFinished deliberately not set here (quirk, TERAMATI).
    return true;
}

void CTaskSimpleChoking::DeleteAnimChokeCB(
    CAnimBlendAssociation* /*anim*/, void* data) {
    auto* task = static_cast<CTaskSimpleChoking*>(data);
    task->m_pAnim = nullptr;
    task->m_bIsFinished = true;
}

bool CTaskSimpleChoking::ProcessPed(CPed* ped) {
    if (m_bIsFinished)
        return true;
    if (m_pAttacker && !ExtIsPlayer(ped) && !m_bIsTeargas) {
        void* attackerMatrix = At<void*>(m_pAttacker, 0x18);
        void* pedMatrix = At<void*>(ped, 0x18);
        // Forward read through pedMatrix without a null check,
        // positions fall back to entity+8 (quirks, TERAMATI).
        const float fx = At<float>(pedMatrix, 0x10);
        const float fy = At<float>(pedMatrix, 0x14);
        const float fz = At<float>(pedMatrix, 0x18);
        (void)fy; // read in the original, unused in the dot
        const char* attackerPos =
            attackerMatrix
                ? static_cast<char*>(attackerMatrix) + 0x30
                : reinterpret_cast<char*>(m_pAttacker) + 8;
        const char* pedPos =
            pedMatrix ? static_cast<char*>(pedMatrix) + 0x30
                      : reinterpret_cast<char*>(ped) + 8;
        const float dx = At<float>(attackerPos, 0) -
                         At<float>(pedPos, 0);
        const float dy = At<float>(attackerPos, 4) -
                         At<float>(pedPos, 4);
        const float dz = At<float>(attackerPos, 8) -
                         At<float>(pedPos, 8);
        // dx*fx + pedPos.x + dz*fz: dy*fy missing (quirk).
        const float dot = dx * fx + At<float>(pedPos, 0) + dz * fz;
        if (dot > 0.0f)
            At<float>(ped, 0x6C8) = std::atan2(-dx, dy);
    }
    const float step = timerStep / 50.0f * 1000.0f;
    const uint32 decrement =
        step > 0.0f ? static_cast<uint32>(step) : 0;
    m_nTimeRemaining = m_nTimeRemaining > decrement
                           ? m_nTimeRemaining - decrement
                           : 0;
    if (!m_pAnim) {
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20), 0, 21, 4.0f));
        ExtSetFinishCallback(m_pAnim, DeleteAnimChokeCB, this);
        At<float>(m_pAnim, 0x3C) = RandomSpeed(0.75f, 0.25f);
    } else if (m_nTimeRemaining == 0) {
        if (At<uint16>(m_pAnim, 0x44) != 21) {
            At<float>(m_pAnim, 0x34) = -4.0f;
            At<uint16>(m_pAnim, 0x46) |= 4;
            // Anim and callback kept (quirk, TERAMATI).
        } else {
            ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB,
                                 nullptr);
            m_pAnim = static_cast<CAnimBlendAssociation*>(
                ExtBlendAnimation(At<void*>(ped, 0x20), 0, 10,
                                  4.0f));
            ExtSetFinishCallback(m_pAnim, DeleteAnimChokeCB,
                                 this);
            const uint32 elapsed = timerMs - m_nTimeStarted;
            m_nTimeRemaining = elapsed;
            if (elapsed >= RandomDuration(4000.0f, 8000))
                m_nTimeRemaining = RandomDuration(4000.0f, 8000);
        }
    }
    ExtSay(ped, 0x154, 0, 1.0f, 0, 0, 0);
    return false;
}

void CTaskSimpleChoking::UpdateChoke(CPed* ped, CPed* attacker,
                                     uint8 isTeargas) {
    m_bIsTeargas = isTeargas; // stored before retarget (TERAMATI)
    if (m_pAttacker != attacker) {
        if (m_pAttacker)
            ExtCleanUpOldReference(
                m_pAttacker,
                reinterpret_cast<void**>(&m_pAttacker));
        m_pAttacker = attacker;
        if (m_pAttacker)
            ExtRegisterReference(
                m_pAttacker,
                reinterpret_cast<void**>(&m_pAttacker));
    }
    if (m_bIsFinished)
        m_bIsFinished = false;
    if (m_pAnim && At<uint16>(m_pAnim, 0x44) != 21) {
        ExtSetFinishCallback(m_pAnim, ExtDefaultAnimCB, nullptr);
        m_pAnim = static_cast<CAnimBlendAssociation*>(
            ExtBlendAnimation(At<void*>(ped, 0x20), 0, 21, 4.0f));
        ExtSetFinishCallback(m_pAnim, DeleteAnimChokeCB, this);
        At<float>(m_pAnim, 0x3C) = RandomSpeed(0.8f, 0.3f);
        m_nTimeStarted = timerMs - m_nTimeRemaining;
    }
    m_nTimeRemaining = RandomDuration(1000.0f, 1000);
}

void CTaskSimpleChoking::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 263) {
        ExtClassSerializeError(263, GetTaskType());
        return;
    }
    SaveValue<int32>(m_pAttacker ? ExtGetPedRef(m_pAttacker)
                                 : -1);
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_bIsTeargas, 1);
}

CTask* CTaskSimpleChoking::CreateTask() {
    const int32 pedRef = LoadValue<int32>();
    CPed* attacker =
        pedRef == -1 ? nullptr
                     : static_cast<CPed*>(ExtGetPed(pedRef));
    const uint8 isTeargas = LoadValue<uint8>();
    return new CTaskSimpleChoking(attacker, isTeargas);
}
