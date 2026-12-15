#include "TaskSimpleRunNamedAnim.h"

#include <cmath>
#include <cstddef>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Raw field offsets:
// CPed +0x18 matrix ptr (position at matrix+0x30, else ped+0x08),
// +0x20 RpClump*, +0x28 uint64 flags, +0x538 event-group owner
// (CEventGroup at +0xC8 inside it). CAnimBlock +0x10 m_loaded.
// CAnimBlendHierarchy +0x08 sequence array ptr (name
// BELUM TERBUKTI). CAnimBlendAssociation +0x30/+0x34 floats,
// +0x44 int16 anim id, +0x46 uint16 flags, +0x48 int32,
// +0x58 ptr (names BELUM TERBUKTI).

// Outside extern "C"/anonymous namespace: returns CVector by
// value (HFA in s0..s2).
CVector ExtMultiply3x3(const void* matrix, const CVector& vec)
    asm("_Z11Multiply3x3RK7CMatrixRK7CVector");

namespace {

extern "C" {
void* ExtGetAnimationBlock(const char* groupName)
    asm("_ZN12CAnimManager17GetAnimationBlockEPKc");
void* ExtGetAnimation(const char* animName, const void* block)
    asm("_ZN12CAnimManager12GetAnimationEPKcPK10CAnimBlock");
void* ExtBlendAnimation(void* clump, void* hierarchy, int32 flags,
                        float blendDelta)
    asm("_ZN12CAnimManager14BlendAnimationEP7RpClump"
        "P19CAnimBlendHierarchyif");
void ExtSetDeleteCallback(void* association, void* callback,
                          void* data)
    asm("_ZN21CAnimBlendAssociation17SetDeleteCallbackE"
        "PFvPS_PvES1_");
void* ExtGetNode(void* association, int32 index)
    asm("_ZN21CAnimBlendAssociation7GetNodeEi");
void ExtGetCurrentTranslation(void* node, CVector& out, float time)
    asm("_ZN14CAnimBlendNode21GetCurrentTranslationER7CVectorf");
void ExtUpdateRpHAnim(void* ped) asm("_ZN7CEntity13UpdateRpHAnimEv");
void ExtGetBonePosition(void* ped, CVector& out, uint32 bone,
                        bool flag)
    asm("_ZN4CPed15GetBonePositionER5RwV3djb");
void ExtRemoveInvalidEvents(void* group, bool flag)
    asm("_ZN11CEventGroup19RemoveInvalidEventsEb");
void ExtReorganise(void* group) asm("_ZN11CEventGroup10ReorganiseEv");
void* ExtRpAnimBlendClumpGetAssociation(void* clump, bool flag,
                                        void* hierarchy)
    asm("_Z30RpAnimBlendClumpGetAssociationP7RpClumpb"
        "P19CAnimBlendHierarchy");

void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern uint8 useDataFence asm("UseDataFence");
extern uint32 timerMs asm("_ZN6CTimer22m_snTimeInMillisecondsE");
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

CVector& PedPosition(CPed* ped) {
    void* matrix = At<void*>(ped, 0x18);
    uint8* base = matrix
        ? static_cast<uint8*>(matrix) + 0x30
        : reinterpret_cast<uint8*>(ped) + 0x8;
    return *reinterpret_cast<CVector*>(base);
}

using Self = CTaskSimpleRunNamedAnim;

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
// Fixed buffers are saved straight from their address (no malloc).
void SaveRaw(const void* data, int32 size) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(const_cast<void*>(data), size);
}
void LoadRaw(void* data, int32 size) {
    if (useDataFence) {
        const uint8 use = useDataFence;
        uint16 fence;
        useDataFence = 0;
        ExtLoadData(&fence, 2);
        useDataFence = use;
    }
    ExtLoadData(data, size);
}
template <typename T>
T LoadValue() {
    T value;
    LoadRaw(&value, static_cast<int32>(sizeof(T)));
    return value;
}

} // namespace

Self::CTaskSimpleRunNamedAnim(const char* animName,
                              const char* animGroupName,
                              int32 flags, float blendDelta,
                              int32 time, bool dontInterrupt,
                              bool runInSequence, bool offsetAtEnd,
                              bool holdLastFrame)
    : CTaskSimpleAnim(holdLastFrame), m_fBlendDelta(blendDelta),
      m_iTime(time), m_flags(flags) {
    // Base ctor cleared bits 0/1 and set bit2; the original then
    // ORs in bits 1/4/5 and clears bit6, preserving bits 3 and 7
    // from the allocation (TERAMATI mask 0x88).
    m_bDontInterrupt = dontInterrupt ? 1 : 0;
    m_bRunInSequence = runInSequence ? 1 : 0;
    m_bOffsetAtEnd = offsetAtEnd ? 1 : 0;
    m_bOffsetAvailable = 0;
    m_timer.m_iStartTime = 0;
    m_timer.m_iDuration = 0;
    m_timer.m_bIsActive = 0;
    m_timer.m_bIsStopped = 0;
    m_offsetAtEnd = CVector(0.0f, 0.0f, 0.0f);
    // Unbounded strcpy into 24/16-byte buffers (quirk kept).
    std::strcpy(m_animName, animName);
    std::strcpy(m_animGroupName, animGroupName);
    void* block = ExtGetAnimationBlock(m_animGroupName);
    // No block: the null block pointer itself is stored as the
    // hierarchy (TERAMATI).
    m_pAnimHierarchy = static_cast<CAnimBlendHierarchy*>(
        block ? ExtGetAnimation(m_animName, block) : block);
    // m_animID deliberately left uninitialised (quirk).
}

CTask* Self::Clone() const {
    return new Self(m_animName, m_animGroupName, m_flags,
                    m_fBlendDelta, m_iTime, m_bDontInterrupt != 0,
                    m_bRunInSequence != 0, m_bOffsetAtEnd != 0,
                    m_bHoldLastFrame != 0);
}

int32 Self::GetTaskType() const { return 401; }

bool Self::ProcessPed(CPed* ped) {
    if (m_bOffsetAvailable)
        OffsetPedPosition(ped); // inlined in the original

    if (m_bIsFinished) {
        if (m_bOffsetAtEnd)
            return true;
        void* association = ExtRpAnimBlendClumpGetAssociation(
            At<void*>(ped, 0x20), true, m_pAnimHierarchy);
        CVector bonePos(0.0f, 0.0f, 0.0f);
        ExtGetBonePosition(ped, bonePos, 3, false);
        if (!association)
            return true;
        // Blend deltas up to 100 never trigger the blend-out
        // below (TERAMATI constant 100.0f at 0x738F6C).
        if (m_fBlendDelta <= 100.0f)
            return true;
        const CVector& pos = PedPosition(ped);
        const float dx = pos.x - bonePos.x;
        const float dy = pos.y - bonePos.y;
        const float dz = pos.z - bonePos.z;
        if (std::sqrt(dx * dx + dy * dy + dz * dz) <= 1.0f)
            return true;
        At<uint16>(association, 0x46) |= 4;
        At<float>(association, 0x34) = -m_fBlendDelta;
        return true;
    }

    if (!m_pAnimHierarchy || !At<void*>(m_pAnimHierarchy, 0x8))
        return true;

    if (m_bDontInterrupt && (m_flags & 0xA) != 8) {
        void* owner = At<void*>(ped, 0x538);
        ExtRemoveInvalidEvents(static_cast<uint8*>(owner) + 0xC8,
                               true);
        owner = At<void*>(ped, 0x538); // reloaded (TERAMATI)
        ExtReorganise(static_cast<uint8*>(owner) + 0xC8);
    }

    if (m_timer.m_bIsActive) {
        if (m_timer.m_bIsStopped) {
            m_timer.m_bIsStopped = 0;
            m_timer.m_iStartTime = static_cast<int32>(timerMs);
        }
        // Unsigned expiry compare (TERAMATI b.hi): expired when
        // start+duration <= now, wrapping included.
        if (static_cast<uint32>(m_timer.m_iStartTime +
                                m_timer.m_iDuration) <= timerMs) {
            if (!(m_flags & 8)) {
                if (m_pAnim)
                    TaskSimpleAnimDetail::ExtSetFinishCallback(
                        m_pAnim,
                        TaskSimpleAnimDetail::ExtDefaultAnimCB,
                        nullptr);
                m_pAnim = nullptr;
                m_bIsFinished = 1;
                return true;
            }
            // Virtual MakeAbortable (slot 7); its result is
            // ignored and control falls through to the anim
            // check below, which may StartAnim again (quirk).
            MakeAbortable(ped, 0, nullptr);
        }
    }

    if (m_pAnim)
        return m_bIsFinished != 0;
    void* association = ExtRpAnimBlendClumpGetAssociation(
        At<void*>(ped, 0x20), true, m_pAnimHierarchy);
    if (association && At<void*>(association, 0x58))
        return true;
    StartAnim(ped);
    return m_bIsFinished != 0;
}

void Self::OffsetPedPosition(CPed* ped) {
    ExtUpdateRpHAnim(ped);
    At<uint64>(ped, 0x28) |= 0x800000;
    // Matrix pointer passed unchecked (null would crash inside
    // Multiply3x3, as in the original).
    const CVector delta =
        ExtMultiply3x3(At<void*>(ped, 0x18), m_offsetAtEnd);
    CVector& pos = PedPosition(ped);
    pos.x += delta.x;
    pos.y += delta.y;
    pos.z += delta.z;
    m_bOffsetAvailable = 0;
}

void Self::StartAnim(CPed* ped) {
    if (m_iTime >= 0) {
        m_timer.m_bIsActive = 1;
        m_timer.m_iStartTime = static_cast<int32>(timerMs);
        m_timer.m_iDuration = m_iTime;
        // m_bIsStopped deliberately untouched (quirk).
    }
    if (!(m_flags & 8))
        m_flags |= 4;
    // No null check on the blend result before the callback and
    // the m_animID read (quirk kept).
    m_pAnim = static_cast<CAnimBlendAssociation*>(ExtBlendAnimation(
        At<void*>(ped, 0x20), m_pAnimHierarchy, m_flags,
        m_fBlendDelta));
    if (m_bOffsetAtEnd) {
        TaskSimpleAnimDetail::ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(&Self::FinishRunAnimMovePedCB),
            this);
    } else if (m_bRunInSequence || (m_flags & 8)) {
        TaskSimpleAnimDetail::ExtSetFinishCallback(
            m_pAnim,
            reinterpret_cast<void*>(
                &CTaskSimpleAnim::FinishRunAnimCB),
            this);
    } else {
        ExtSetDeleteCallback(
            m_pAnim,
            reinterpret_cast<void*>(
                &CTaskSimpleAnim::FinishRunAnimCB),
            this);
    }
    m_animID = At<int16>(m_pAnim, 0x44);
}

void Self::FinishRunAnimMovePedCB(CAnimBlendAssociation* association,
                                  void* data) {
    Self* task = static_cast<Self*>(data);
    void* node = ExtGetNode(association, 0);
    ExtGetCurrentTranslation(node, task->m_offsetAtEnd, 0.0f);
    task->m_bOffsetAvailable = 1;
    const uint16 flags = At<uint16>(association, 0x46);
    At<uint16>(association, 0x46) =
        static_cast<uint16>(flags | 0x2000);
    if ((flags & 8) || At<int32>(association, 0x48) == 2) {
        task->m_pAnim = nullptr;
        task->m_bIsFinished = 1;
    } else {
        ExtSetDeleteCallback(
            association,
            reinterpret_cast<void*>(
                &CTaskSimpleAnim::FinishRunAnimCB),
            task);
    }
}

void Self::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 401) {
        ExtClassSerializeError(401, GetTaskType());
        return;
    }
    SaveRaw(m_animName, 24);
    SaveRaw(m_animGroupName, 16);
    SaveValue<int32>(m_flags);
    SaveValue<float>(m_fBlendDelta);
    SaveValue<int32>(m_iTime);
}

CTask* Self::CreateTask() {
    char animName[24];
    char animGroupName[16];
    LoadRaw(animName, 24);
    LoadRaw(animGroupName, 16);
    const int32 flags = LoadValue<int32>();
    const float blendDelta = LoadValue<float>();
    // Loaded but discarded: the ctor always gets time -1 and
    // all-false bools, so they do not survive a round trip
    // (quirk, TERAMATI).
    (void)LoadValue<int32>();
    void* block = ExtGetAnimationBlock(animGroupName);
    if (!block || !At<uint8>(block, 0x10))
        return nullptr;
    return new Self(animName, animGroupName, flags, blendDelta, -1,
                    false, false, false, false);
}
