#include "TaskSimpleSitIdle.h"

#include <cmath>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw fields reached:
// - CPed: +0x08 pos (no matrix), +0x14 heading float,
//   +0x18 CMatrix*, +0x20 clump, +0x538 CPedIntelligence*
//   (its CPedScanner is at +0x218).
// - CEntity (closest ped): +0x08 pos, +0x18 CMatrix*.
// - CMatrix: right +0x00, forward +0x10, pos +0x30.
// - CAnimBlendAssociation: +0x34 blend delta float,
//   +0x3C speed float (names INFERENSI).

namespace {

extern "C" {
void* ExtBlendAnimation(void* clump, int32 group, int32 anim,
                        float delta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump12AssocGroupId"
        "11AnimationIdf");
void ExtSetFinishCallback(void* anim, void* fn, void* data)
    asm("_ZN21CAnimBlendAssociation17SetFinishCallbackEPFvPS_PvES1_");
void ExtDefaultAnimCB(void* anim, void* data)
    asm("_ZN20CDefaultAnimCallback13DefaultAnimCBEP21"
        "CAnimBlendAssociationPv");
uint8 ExtIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtAbortLookAt(void* ik, void* ped, int32 time)
    asm("_ZN16IKChainManager_c11AbortLookAtEP4CPedi");
void ExtLookAt(void* ik, const char* name, void* ped,
               void* entity, int32 time, int32 arg5, void* pos,
               uint8 arg7, float arg8, int32 arg9, int32 arg10,
               uint8 arg11)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3d"
        "hfiih");
void* ExtGetClosestPedInRange(const void* scanner)
    asm("_ZNK11CPedScanner20GetClosestPedInRangeEv");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern char ikChainMan[] asm("g_ikChainMan");
extern int32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
extern uint8 useDataFence asm("UseDataFence");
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

struct Vec {
    float x, y, z;
};
// CEntity::GetPosition inlined: matrix pos or the +0x08 pos.
Vec PosOf(const void* entity) {
    const void* matrix = At<void*>(entity, 0x18);
    const void* src = matrix ? static_cast<const uint8*>(matrix) + 0x30
                             : static_cast<const uint8*>(entity) + 0x8;
    return *static_cast<const Vec*>(src);
}
// Forward row of the matrix, or (-sin, cos, 0) of the heading
// float at +0x14 when there is no matrix (TERAMATI).
Vec ForwardOf(const void* ped) {
    const void* matrix = At<void*>(ped, 0x18);
    if (matrix)
        return *reinterpret_cast<const Vec*>(
            static_cast<const uint8*>(matrix) + 0x10);
    const float heading = At<float>(ped, 0x14);
    return {-std::sin(heading), std::cos(heading), 0.0f};
}
// Right row of the matrix, or (cos, sin, 0) of the heading.
Vec RightOf(const void* ped) {
    const void* matrix = At<void*>(ped, 0x18);
    if (matrix)
        return *static_cast<const Vec*>(matrix);
    const float heading = At<float>(ped, 0x14);
    return {std::cos(heading), std::sin(heading), 0.0f};
}

// (rand() & 0xFFFF) / 65536 * 100, truncated (TERAMATI).
int32 RandPercent() {
    return static_cast<int32>(
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f * 100.0f);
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

using Self = CTaskSimpleSitIdle;

} // namespace

Self::CTaskSimpleSitIdle(int32 duration, uint8 sitOnStep)
    : m_sitOnStep(sitOnStep), m_iDuration(duration),
      m_pAnim(nullptr) {
    // m_bIsFinished and the padding stay untouched (quirk).
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
}

Self::~CTaskSimpleSitIdle() {}

CTask* Self::Clone() const {
    return new Self(m_iDuration, m_sitOnStep);
}

int32 Self::GetTaskType() const { return 221; }

void Self::SetTimer(int32 duration) {
    m_iDuration = duration;
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = timerMs;
    m_timer.m_iDuration = duration;
}

void Self::StartAnim(CPed* ped) {
    m_timer.m_bIsActive = 1;
    m_timer.m_iStartTime = timerMs;
    m_timer.m_iDuration = m_iDuration;
    // Delta 256.0f: instant blend (quirk, TERAMATI).
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(ped, 0x20), m_sitOnStep ? 0x35 : 0,
        m_sitOnStep ? 0x136 : 0x96, 256.0f));
    if (m_pAnim)
        At<float>(m_pAnim, 0x3C) = std::fma(
            static_cast<float>(std::rand()) *
                4.656612873077393e-10f,
            0.6f, 0.9f);
}

bool Self::MakeAbortable(CPed* ped, int32 priority,
                         const CEvent* /*event*/) {
    if (priority != 2) {
        SetTimer(-1);
        return false;
    }
    if (m_pAnim) {
        At<float>(m_pAnim, 0x34) = -1000.0f;
        ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&ExtDefaultAnimCB), nullptr);
        m_pAnim = nullptr;
    }
    if (ExtIsLooking(ikChainMan, ped))
        ExtAbortLookAt(ikChainMan, ped, 750);
    return true;
}

bool Self::ProcessPed(CPed* ped) {
    if (!m_pAnim)
        StartAnim(ped); // inlined in the original

    if (!ExtIsLooking(ikChainMan, ped) && RandPercent() <= 4) {
        const void* scanner =
            static_cast<const uint8*>(At<void*>(ped, 0x538)) + 0x218;
        void* closest = ExtGetClosestPedInRange(scanner);
        // Look duration 3000..7999 ms (TERAMATI arithmetic).
        const float lookTime = static_cast<float>(
            static_cast<int32>(
                static_cast<float>(std::rand() & 0xFFFF) *
                1.52587890625e-05f * 5000.0f) +
            3000);
        bool lookAtClosest = false;
        if (closest) {
            const Vec diff0 = PosOf(closest);
            const Vec pos = PosOf(ped);
            const Vec fwd = ForwardOf(ped);
            // Original FMA order: y, then x, then z.
            float dot = (diff0.y - pos.y) * fwd.y;
            dot = std::fma(diff0.x - pos.x, fwd.x, dot);
            dot += (diff0.z - pos.z) * fwd.z;
            // In front of the ped: maybe look at them.
            if (dot > 0.2f) {
                lookAtClosest = true;
                if (RandPercent() <= 24)
                    ExtLookAt(ikChainMan, "TaskSitIdle", ped,
                              closest,
                              static_cast<int32>(lookTime), 5,
                              nullptr, 0, 0.25f, 750, 3, 0);
            }
        }
        if (!lookAtClosest) {
            // Look at a random point around the ped instead:
            // pos + forward * (1 + 4r) + right * (-4 + 8r),
            // r = rand()/2^31 each (TERAMATI).
            Vec pos = PosOf(ped);
            const Vec fwd = ForwardOf(ped);
            const float fwdScale = std::fma(
                static_cast<float>(std::rand()) *
                    4.656612873077393e-10f,
                4.0f, 1.0f);
            pos.x = std::fma(fwd.x, fwdScale, pos.x);
            pos.y = std::fma(fwd.y, fwdScale, pos.y);
            pos.z = std::fma(fwd.z, fwdScale, pos.z);
            const Vec right = RightOf(ped);
            const float rightScale = std::fma(
                static_cast<float>(std::rand()) *
                    4.656612873077393e-10f,
                8.0f, -4.0f);
            pos.x = std::fma(right.x, rightScale, pos.x);
            pos.y = std::fma(right.y, rightScale, pos.y);
            pos.z = std::fma(right.z, rightScale, pos.z);
            ExtLookAt(ikChainMan, "TaskSitIdle", ped, nullptr,
                      static_cast<int32>(lookTime), -1, &pos, 0,
                      0.25f, 750, 3, 0);
        }
    }

    // CTaskTimer out-of-time check inlined: unsigned compare,
    // a stopped timer restarts from now first (TERAMATI).
    if (!m_timer.m_bIsActive)
        return false;
    int32 start = m_timer.m_iStartTime;
    if (m_timer.m_bIsStopped) {
        m_timer.m_bIsStopped = 0;
        start = timerMs;
        m_timer.m_iStartTime = start;
    }
    if (static_cast<uint32>(start + m_timer.m_iDuration) >
        static_cast<uint32>(timerMs))
        return false;
    if (ExtIsLooking(ikChainMan, ped))
        ExtAbortLookAt(ikChainMan, ped, 750);
    return true;
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 221) {
        ExtClassSerializeError(221, GetTaskType());
        return;
    }
    SaveValue<int32>(m_iDuration);
    // Saved straight from the object, no malloc copy.
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(&m_sitOnStep, 1);
}

CTask* Self::CreateTask() {
    const int32 duration = LoadValue<int32>();
    const uint8 sitOnStep = LoadValue<uint8>();
    return new Self(duration, sitOnStep);
}
