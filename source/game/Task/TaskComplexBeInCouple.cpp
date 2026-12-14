#include "TaskComplexBeInCouple.h"

#include <cstddef>
#include <cstdlib>
#include <new>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offsets:
// +0x08 position (when no matrix), +0x18 matrix ptr (right
// vector at +0x00, position at +0x30), +0x538 intelligence
// ptr (task manager at +0x08, event group at +0xC8).
// Subtask field offsets are raw: WanderStandard +0x34/+0x3C/
// +0x40 zeroed after the Wander ctor (as in
// TaskComplexPartner.cpp), WalkAlongsidePed partner +0x18 /
// give-up distance +0x20 / zeroes +0x24..+0x2F (the follower
// path also writes a float at +0x24 and zeroes +0x28/+0x2C of
// the running walk task; names BELUM TERBUKTI), WaitForPed
// partner +0x18 / 0.75f +0x20 / 20000 +0x24 / byte +0x28 /
// zeroes +0x2C..+0x35 (ctor argument names INFERENSI).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtWanderCtor(void* self, int32 moveState, uint8 dir,
                   bool sensibly, float radius)
    asm("_ZN18CTaskComplexWanderC2Eihbf");
uint8 ExtIsAlive(const void* ped) asm("_ZNK4CPed7IsAliveEv");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void* ExtFindActiveTaskByType(const void* manager, int32 type)
    asm("_ZNK12CTaskManager20FindActiveTaskByTypeEi");
void ExtEventGroupAdd(void* group, const void* event, bool flag)
    asm("_ZN11CEventGroup3AddER6CEventb");
uint8 ExtIkIsArmPointing(void* ik, int32 arm, void* ped)
    asm("_ZN16IKChainManager_c13IsArmPointingEiP4CPed");
void ExtIkAbortPointArm(void* ik, int32 arm, void* ped,
                        int32 blendTime)
    asm("_ZN16IKChainManager_c13AbortPointArmEiP4CPedi");
void ExtIkPointArm(void* ik, char* name, int32 arm, void* ped,
                   void* entity, int32 boneTag, float* offset,
                   float speed, int32 blendTime, float dist)
    asm("_ZN16IKChainManager_c8PointArmEPciP4CPedP7CEntityiP5RwV3dfif");
uint8 ExtIkIsLooking(void* ik, void* ped)
    asm("_ZN16IKChainManager_c9IsLookingEP4CPed");
void ExtIkLookAt(void* ik, char* name, void* ped, void* entity,
                 int32 duration, int32 boneTag, void* offset,
                 uint8 keepHeadStill, float speed,
                 int32 blendTime, int32 priority, uint8 force)
    asm("_ZN16IKChainManager_c6LookAtEPcP4CPedP7CEntityiiP5RwV3dhfiih");

extern char ikChainMan[] asm("g_ikChainMan");
extern float wanderTargetRadius
    asm("_ZN18CTaskComplexWander16ms_fTargetRadiusE");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing vtables.
extern char vtWanderStandard[]
    asm("_ZTV26CTaskComplexWanderStandard")
    __attribute__((weak));
extern char vtWalkAlongsidePed[]
    asm("_ZTV28CTaskComplexWalkAlongsidePed")
    __attribute__((weak));
extern char vtWaitForPed[] asm("_ZTV22CTaskComplexWaitForPed")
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

struct Vec3 {
    float x, y, z;
};

// Position via matrix+0x30, or entity+0x08 when no matrix.
__attribute__((always_inline)) inline Vec3 EntityPos(
    const void* entity) {
    const void* matrix = At<const void*>(entity, 0x18);
    const uint8* base = matrix
        ? static_cast<const uint8*>(matrix) + 0x30
        : static_cast<const uint8*>(entity) + 0x8;
    return *reinterpret_cast<const Vec3*>(base);
}

// dot(partnerRight, pedPos) - dot(partnerRight, partnerPos).
// The matrix row is dereferenced unchecked (quirk, TERAMATI:
// a partner without a matrix crashes here in the original).
__attribute__((always_inline)) inline float SideDiff(
    const void* partner, const void* ped) {
    const float* right = At<const float*>(partner, 0x18);
    Vec3 partnerPos = EntityPos(partner);
    Vec3 pedPos = EntityPos(ped);
    float partnerDot = right[0] * partnerPos.x +
                       right[1] * partnerPos.y +
                       right[2] * partnerPos.z;
    float pedDot = right[0] * pedPos.x + right[1] * pedPos.y +
                   right[2] * pedPos.z;
    return pedDot - partnerDot;
}

// ~19% chance per call: (rand() & 0xFFFF) / 65536 * 100 >= 81,
// then LookAt for 2000 + (rand() & 0xFFFF) / 65536 * 2000 ms.
__attribute__((always_inline)) inline void MaybeLookAt(
    void* ped, void* partner) {
    if (ExtIkIsLooking(ikChainMan, ped) & 0xFF)
        return;
    float frac = static_cast<float>(std::rand() & 0xFFFF) *
                 (1.0f / 65536.0f);
    if (static_cast<int32>(frac * 100.0f) < 81)
        return;
    float frac2 = static_cast<float>(std::rand() & 0xFFFF) *
                  (1.0f / 65536.0f);
    int32 duration = static_cast<int32>(frac2 * 2000.0f) + 2000;
    ExtIkLookAt(ikChainMan,
                const_cast<char*>("TaskBeInCouple"), ped, partner,
                duration, 5, nullptr, 0, 0.25f, 500, 3, 0);
}

} // namespace

CTaskComplexBeInCouple::CTaskComplexBeInCouple(
    CPed* partner, uint8 isLeader, uint8 holdHands,
    uint8 lookAtEachOther, float giveUpDist) {
    m_pPed = partner;
    m_isLeader = isLeader;
    m_holdHands = holdHands;
    m_lookAtEachOther = lookAtEachOther;
    m_giveUpDist = giveUpDist;
    m_prevSide = SIDE_NONE;
    if (m_pPed)
        ExtRegisterReference(m_pPed,
                             reinterpret_cast<void**>(&m_pPed));
}

CTaskComplexBeInCouple::~CTaskComplexBeInCouple() {
    if (m_pPed)
        ExtCleanUpOldReference(
            m_pPed, reinterpret_cast<void**>(&m_pPed));
}

CTask* CTaskComplexBeInCouple::Clone() const {
    // The original inlines the ctor with exactly these
    // arguments (TERAMATI), so PartnerType_e stays untouched
    // and m_prevSide resets to SIDE_NONE.
    void* mem = ExtTaskNew(0x38);
    return ::new (mem) CTaskComplexBeInCouple(
        m_pPed, m_isLeader, m_holdHands, m_lookAtEachOther,
        m_giveUpDist);
}

int32 CTaskComplexBeInCouple::GetTaskType() const { return 1215; }

void CTaskComplexBeInCouple::AbortArmIK(CPed* ped) {
    for (int32 arm = 0; arm < 2; ++arm) {
        if (ExtIkIsArmPointing(ikChainMan, arm, ped) & 0xFF)
            ExtIkAbortPointArm(ikChainMan, arm, ped, 250);
    }
}

bool CTaskComplexBeInCouple::MakeAbortable(CPed* ped, int32,
                                           const CEvent* event) {
    if (event && m_pPed) {
        // Slot-10 virtual (name BELUM TERBUKTI) gates the
        // forward; slot 2 is GetEventType (INFERENSI), called
        // again for each comparison (TERAMATI).
        void** vtable = At<void**>(event, 0);
        using Slot10 = uint8 (*)(const void*);
        using Slot2 = int32 (*)(const void*);
        if (reinterpret_cast<Slot10>(vtable[10])(event) & 1) {
            uint8& flag = At<uint8>(
                const_cast<CEvent*>(event), 0xD);
            uint8 saved = flag;
            flag = 0;
            auto type = [&] {
                return reinterpret_cast<Slot2>(vtable[2])(event);
            };
            if (type() == 9 || type() == 31 || type() == 15) {
                void* intelligence = At<void*>(m_pPed, 0x538);
                ExtEventGroupAdd(
                    static_cast<uint8*>(intelligence) + 0xC8,
                    event, false);
            }
            flag = saved;
        }
    }
    AbortArmIK(ped);
    return true;
}

CTask* CTaskComplexBeInCouple::CreateNextSubTask(CPed* ped) {
    AbortArmIK(ped);
    if (!m_pPed)
        return nullptr;
    if (m_isLeader) {
        void* task = ExtTaskNew(0x48);
        // Dir 0..7: fcvtzs with 3 fractional bits on
        // (rand() & 0xFFFF) / 65536 (TERAMATI).
        float frac = static_cast<float>(std::rand() & 0xFFFF) *
                     (1.0f / 65536.0f);
        int32 dir = static_cast<int32>(frac * 8.0f);
        ExtWanderCtor(task, 4, static_cast<uint8>(dir), true,
                      wanderTargetRadius);
        At<int16>(task, 0x3C) = 0;
        At<void*>(task, 0x34) = nullptr;
        At<int32>(task, 0x40) = 0;
        At<void*>(task, 0) = vtWanderStandard + 0x10;
        return static_cast<CTask*>(task);
    }
    // Inline CTaskComplexWalkAlongsidePed(m_pPed, m_giveUpDist)
    // (argument names INFERENSI). m_giveUpDist is stored twice,
    // before and after RegisterReference (quirk, TERAMATI).
    void* task = ExtTaskNew(0x30);
    ExtComplexCtor(task);
    At<void*>(task, 0) = vtWalkAlongsidePed + 0x10;
    At<CPed*>(task, 0x18) = m_pPed;
    At<float>(task, 0x20) = m_giveUpDist;
    At<void*>(task, 0x24) = nullptr;
    At<int32>(task, 0x2C) = 0;
    ExtRegisterReference(m_pPed,
                         &At<void*>(task, 0x18));
    At<float>(task, 0x20) = m_giveUpDist;
    return static_cast<CTask*>(task);
}

CTask* CTaskComplexBeInCouple::CreateFirstSubTask(CPed* ped) {
    return CreateNextSubTask(ped); // vtable slot 10 tail jump
}

int32 CTaskComplexBeInCouple::GetPartnerSide(CPed* ped) {
    return SideDiff(m_pPed, ped) < 0.0f ? SIDE_LEFT : SIDE_RIGHT;
}

CTask* CTaskComplexBeInCouple::ControlSubTask(CPed* ped) {
    if (!m_pPed || !(ExtIsAlive(m_pPed) & 1)) {
        AbortArmIK(ped);
        return nullptr;
    }
    void* partnerIntel = At<void*>(m_pPed, 0x538);
    auto* partnerTask = static_cast<CTaskComplexBeInCouple*>(
        ExtFindTaskByType(partnerIntel, 1215));
    // Exactly one of the pair must be leader, and the
    // partner's task must point back at this ped.
    bool invalid =
        m_isLeader
            ? (!partnerTask || partnerTask->m_isLeader)
            : (!partnerTask || !partnerTask->m_isLeader);
    if (invalid || partnerTask->m_pPed != ped) {
        AbortArmIK(ped);
        return nullptr;
    }

    void* pedIntel = At<void*>(ped, 0x538);
    void* ownTask = ExtFindActiveTaskByType(
        static_cast<uint8*>(pedIntel) + 8, 1215);
    void* partnerActive = ExtFindActiveTaskByType(
        static_cast<uint8*>(partnerIntel) + 8, 1215);

    float diff = SideDiff(m_pPed, ped);
    int32 side = diff < 0.0f ? SIDE_LEFT : SIDE_RIGHT;

    if (!m_isLeader) {
        void* walk = ExtFindTaskByType(pedIntel, 1208);
        if (walk) {
            At<float>(walk, 0x24) = diff >= 0.0f ? 1.05f : -1.05f;
            At<int32>(walk, 0x28) = 0;
            At<int32>(walk, 0x2C) = 0;
        }
    }

    Vec3 partnerPos = EntityPos(m_pPed);
    Vec3 pedPos = EntityPos(ped);
    float dx = partnerPos.x - pedPos.x;
    float dy = partnerPos.y - pedPos.y;

    // Checked only after the walk-offset write above (quirk).
    if (!partnerActive || !ownTask) {
        AbortArmIK(ped);
        return nullptr;
    }
    float dist2 = dy * dy + dx * dx; // 2D; z term is +0.0f
    if (dist2 > m_giveUpDist * m_giveUpDist) {
        AbortArmIK(ped);
        return nullptr;
    }

    if (dist2 > 4.0f && m_isLeader) {
        AbortArmIK(ped);
        if (!ExtFindTaskByType(pedIntel, 1213)) {
            // Inline CTaskComplexWaitForPed(m_pPed, 0.75f,
            // 20000, 0) (argument names INFERENSI).
            void* task = ExtTaskNew(0x40);
            ExtComplexCtor(task);
            At<int16>(task, 0x34) = 0;
            At<void*>(task, 0x2C) = nullptr;
            At<void*>(task, 0) = vtWaitForPed + 0x10;
            At<CPed*>(task, 0x18) = m_pPed;
            At<float>(task, 0x20) = 0.75f;
            At<int32>(task, 0x24) = 20000;
            At<uint8>(task, 0x28) = 0;
            ExtRegisterReference(m_pPed,
                                 &At<void*>(task, 0x18));
            return static_cast<CTask*>(task);
        }
    }

    if (m_holdHands) {
        float mid[3] = {pedPos.x + dx * 0.5f,
                        pedPos.y + dy * 0.5f, pedPos.z};
        if (dist2 >= 2.25f) {
            AbortArmIK(ped);
        } else {
            if (side != m_prevSide)
                AbortArmIK(ped);
            ExtIkPointArm(
                ikChainMan,
                const_cast<char*>("CTaskComplexBeInCouple"),
                diff < 0.0f ? 0 : 1, ped, nullptr, -1, mid,
                0.5f, 250, 30.0f);
            m_prevSide = static_cast<uint8>(side);
        }
    }

    if (m_lookAtEachOther) {
        MaybeLookAt(ped, m_pPed);
        MaybeLookAt(m_pPed, ped);
    }
    return m_pSubTask;
}
