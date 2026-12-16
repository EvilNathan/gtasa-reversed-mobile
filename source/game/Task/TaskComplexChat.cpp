#include "TaskComplexChat.h"

#include <cstddef>
#include <cstdlib>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Ped field offset:
// +0x538 intelligence ptr (FindTaskByType is called on it
// directly). AssocGroupId 0, AnimationId 12/166/167/168 and
// CInterestingEvents::EType 1 names are BELUM TERBUKTI; the
// RunTimedAnim name string is "Chat" (TERAMATI).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtCleanUpOldReference(void* entity, void** ref)
    asm("_ZN7CEntity19CleanUpOldReferenceEPPS_");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
int16 ExtPedSay(void* ped, uint16 context, uint32 a, float b,
                uint8 c, uint8 d, uint8 e)
    asm("_ZN4CPed3SayEtjfhhh");
uint8 ExtGetPedTalking(void* ped) asm("_ZN4CPed13GetPedTalkingEv");
void ExtInterestingEventsAdd(void* self, int32 type, void* entity)
    asm("_ZN18CInterestingEvents3AddENS_5ETypeEP7CEntity");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtRunAnimCtor(void* self, int32 animGroup, int32 animId,
                    float blendDelta, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtRunTimedAnimCtor(void* self, int32 animGroup,
                         int32 animId, float blendDelta,
                         float blendDelta2, int32 time,
                         int32 time2, const char* name, bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb");

extern char g_InterestingEvents[] asm("g_InterestingEvents");
// Weak: resolved from the original binary at integration; host
// tests link with this null instead of stubbing the vtable,
// so the inline-constructed task's vtable pointer reads 0x10.
extern char vtSimpleChat[] asm("_ZTV15CTaskSimpleChat")
    __attribute__((weak));
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

// Constructed as CTaskSimpleRunTimedAnim, then the vtable
// pointer is overwritten with CTaskSimpleChat's (quirk,
// TERAMATI).
CTask* MakeSimpleChat(int32 time) {
    void* task = ExtTaskNew(0x40);
    ExtRunTimedAnimCtor(task, 0, 12, 4.0f, -4.0f, time, 416,
                        "Chat", false);
    At<void*>(task, 0) = vtSimpleChat + 0x10;
    return static_cast<CTask*>(task);
}

} // namespace

CTaskComplexChat::CTaskComplexChat(uint8 isChatter, CPed* partner,
                                   int32 stage,
                                   int16 speechContext) {
    m_isChatter = isChatter;
    m_pPartner = partner;
    m_stage = stage;
    m_GlobalSpeechContext = speechContext;
    if (m_pPartner)
        ExtRegisterReference(
            m_pPartner,
            reinterpret_cast<void**>(&m_pPartner));
    m_taskFinished = 0;
    m_timeout = 0;
}

CTaskComplexChat::~CTaskComplexChat() {
    if (m_pPartner)
        ExtCleanUpOldReference(
            m_pPartner,
            reinterpret_cast<void**>(&m_pPartner));
    // Base dtor runs after this body, as in the original.
}

CTask* CTaskComplexChat::Clone() const {
    CTaskComplexChat* clone = new CTaskComplexChat(
        m_isChatter, m_pPartner, m_stage, m_GlobalSpeechContext);
    // m_taskFinished is copied, m_timeout is not (quirk,
    // TERAMATI).
    clone->m_taskFinished = m_taskFinished;
    return clone;
}

int32 CTaskComplexChat::GetTaskType() const {
    return 1218;
}

CTask* CTaskComplexChat::CreateNextSubTask(CPed* /*ped*/) {
    return nullptr;
}

CTask* CTaskComplexChat::CreateFirstSubTask(CPed* ped) {
    if (!m_pPartner)
        return nullptr;
    if (!m_isChatter) {
        // Listener: stand still (effectively) forever.
        void* task = ExtTaskNew(0x28);
        ExtStandStillCtor(task, 999999, false, false, 8.0f);
        return static_cast<CTask*>(task);
    }
    if (m_GlobalSpeechContext >= 0)
        ExtPedSay(ped,
                  static_cast<uint16>(m_GlobalSpeechContext), 0,
                  1.0f, 0, 0, 0);
    ExtInterestingEventsAdd(g_InterestingEvents, 1, ped);
    const int32 context = m_GlobalSpeechContext;
    // Contexts 164, 167 and 168 (bitmask 0x19 over
    // context-164) pick one of three chat anims at random;
    // anything else runs the timed "Chat" anim. The 4000ms
    // arm is unreachable with rand()&0xFFFF (the scaled value
    // truncates to 0..2) but is kept as read (TERAMATI).
    if (static_cast<uint32>(context - 164) <= 4 &&
        ((1 << (context - 164)) & 0x19) != 0) {
        const int32 pick = static_cast<int32>(
            static_cast<float>(std::rand() & 0xFFFF) *
            (1.0f / 65536.0f) * 3.0f);
        if (pick == 0 || pick == 1 || pick == 2) {
            void* task = ExtTaskNew(0x30);
            ExtRunAnimCtor(task, 0, 166 + pick, 4.0f, false);
            return static_cast<CTask*>(task);
        }
        return MakeSimpleChat(4000);
    }
    return MakeSimpleChat(999999);
}

CTask* CTaskComplexChat::ControlSubTask(CPed* ped) {
    if (!m_pPartner)
        return nullptr;
    if (m_taskFinished &&
        m_pSubTask->MakeAbortable(ped, 1, nullptr))
        return nullptr;
    CTaskComplexChat* partnerTask =
        static_cast<CTaskComplexChat*>(ExtFindTaskByType(
            At<void*>(m_pPartner, 0x538), 1218));
    if (partnerTask) {
        if (partnerTask->m_stage < m_stage)
            m_taskFinished = 1;
        if (!partnerTask->m_taskFinished &&
            m_isChatter == partnerTask->m_isChatter)
            m_taskFinished = 1;
    }
    if (m_isChatter && !ExtGetPedTalking(ped)) {
        if (partnerTask && !partnerTask->m_taskFinished &&
            !partnerTask->m_isChatter) {
            m_taskFinished = 1;
            partnerTask->m_taskFinished = 1;
        }
        const int32 timeout = m_timeout;
        m_timeout = static_cast<int32>(
            static_cast<uint32>(timeout) + 1);
        if (timeout >= 50) {
            m_taskFinished = 1;
            if (partnerTask)
                partnerTask->m_taskFinished = 1;
        }
    }
    return m_pSubTask;
}
