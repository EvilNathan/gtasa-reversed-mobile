#include "TaskComplexPartnerChat.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. m_useAudio is
// m_pad86[0] (+0x86) and m_defaultToNonAudio is m_pad86[1]
// (+0x87); see the layout conflict in the header. Ped field
// offset: +0x538 intelligence ptr (FindTaskByType is called
// on it directly, unlike the base class which goes through
// the task manager at intelligence+0x08 — TERAMATI).

namespace {

extern "C" {
void ExtRegisterReference(void* entity, void** ref)
    asm("_ZN7CEntity17RegisterReferenceEPPS_");
void ExtReleasePedConversation()
    asm("_ZN23CAEPedSpeechAudioEntity22ReleasePedConversationEv");
void* ExtFindTaskByType(const void* intelligence, int32 type)
    asm("_ZNK16CPedIntelligence14FindTaskByTypeEi");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtTaskComplexCtor(void* self) asm("_ZN12CTaskComplexC2Ev");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtTurnToFaceCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
void ExtRunTimedAnimCtor(void* self, int32 animGroup,
                         int32 animId, float blendDelta,
                         float blendDelta2, int32 time,
                         int32 time2, const char* name, bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb");
void* ExtGetPed(int32 ref) asm("_ZN6CPools6GetPedEi");
int32 ExtGettPoolPedRef(void* ped) asm("_Z14GettPoolPedRefP4CPed");
void ExtAddDataFence() asm("_Z12AddDataFencev");
void ExtSaveData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage21_SaveDataToWorkBufferEPvi");
void ExtLoadData(void* data, int32 size)
    asm("_ZN19CGenericGameStorage23_LoadDataFromWorkBufferEPvi");
void ExtClassSerializeError(int32 expected, int32 actual)
    asm("_Z19ClassSerializeErrorii");

extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
// Conversation stage table: pairs of uint16 speech contexts
// indexed by (3 - m_numLoops); the exact element type beyond
// the two uint16 loads is BELUM TERBUKTI.
extern uint16 sConversation[]
    asm("_ZN23CAEPedSpeechAudioEntity14s_ConversationE");
extern int16 sConversationLength
    asm("_ZN23CAEPedSpeechAudioEntity20s_ConversationLengthE");
extern uint8 useDataFence asm("UseDataFence");
// Weak: resolved from the original binary at integration; host
// tests link with these null instead of stubbing the vtables,
// so the inline-constructed tasks' vtable pointers read 0x10.
extern char vtComplexChat[] asm("_ZTV16CTaskComplexChat")
    __attribute__((weak));
extern char vtSimpleChat[] asm("_ZTV15CTaskSimpleChat")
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

template <typename T>
void SaveValue(T value) {
    if (useDataFence)
        ExtAddDataFence();
    void* buf = std::malloc(sizeof(T));
    *static_cast<T*>(buf) = value;
    ExtSaveData(buf, static_cast<int32>(sizeof(T)));
    std::free(buf);
}
void SaveRaw(void* data, int32 size) {
    if (useDataFence)
        ExtAddDataFence();
    ExtSaveData(data, size);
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

// Inline-constructed CTaskComplexChat (size 0x38, DWARF
// TaskPartner.h:310): m_isChatter +0x18, m_pPartner +0x20,
// m_stage +0x28, m_GlobalSpeechContext +0x2C,
// m_taskFinished +0x2E, m_timeout +0x30. Bytes +0x19..+0x1F
// and +0x34..+0x37 are left as whatever the allocation held
// (quirk, TERAMATI).
void* MakeComplexChat(uint8 isChatter, CPed* partner, int32 stage,
                      uint16 speechContext) {
    void* task = ExtTaskNew(0x38);
    ExtTaskComplexCtor(task);
    At<void*>(task, 0) = vtComplexChat + 0x10;
    At<uint8>(task, 0x18) = isChatter;
    At<CPed*>(task, 0x20) = partner;
    At<int32>(task, 0x28) = stage;
    At<uint16>(task, 0x2C) = speechContext;
    if (partner)
        ExtRegisterReference(
            partner,
            reinterpret_cast<void**>(
                static_cast<uint8*>(task) + 0x20));
    At<uint8>(task, 0x2E) = 0;
    At<int32>(task, 0x30) = 0;
    return task;
}

// Constructed as CTaskSimpleRunTimedAnim, then the vtable
// pointer is overwritten with CTaskSimpleChat's (quirk,
// TERAMATI). AssocGroupId 0 / AnimationId 12 names are
// BELUM TERBUKTI; the string is "Chat" (TERAMATI).
void* MakeSimpleChat(int32 time) {
    void* task = ExtTaskNew(0x40);
    ExtRunTimedAnimCtor(task, 0, 12, 4.0f, -4.0f, time, 416,
                        "Chat", false);
    At<void*>(task, 0) = vtSimpleChat + 0x10;
    return task;
}

void* MakeStandStill(int32 time) {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, time, false, false, 8.0f);
    return task;
}

} // namespace

CTaskComplexPartnerChat::CTaskComplexPartnerChat(
    char* idString, CPed* partner, uint8 isLeader,
    float meetDist, int32 numLoops, uint8 useAudio,
    uint8 defaultToNonAudio, CVector targetPos)
    : CTaskComplexPartner(idString, partner, isLeader, meetDist,
                          0, numLoops, targetPos) {
    m_chatStarted = 0;
    m_taskType = 1204;
    m_pad86[0] = useAudio; // m_useAudio
    if (useAudio)
        m_numLoops = 4;
    m_pad86[1] = defaultToNonAudio; // m_defaultToNonAudio
    std::strcpy(m_idString, idString);
}

CTaskComplexPartnerChat::~CTaskComplexPartnerChat() {
    if (m_pad86[0] && m_chatStarted)
        ExtReleasePedConversation();
    // Base dtor (CleanUpOldReference + RemoveStreamedAnims)
    // runs after this body, as in the original.
}

CTask* CTaskComplexPartnerChat::Clone() const {
    return new CTaskComplexPartnerChat(
        const_cast<char*>(m_idString), m_pPartner, m_isLeader,
        m_meetDist, m_numLoops, m_pad86[0], m_pad86[1],
        m_targetPos);
}

int32 CTaskComplexPartnerChat::GetTaskType() const {
    return 1204;
}

bool CTaskComplexPartnerChat::MakeAbortable(CPed* ped,
                                            int32 priority,
                                            const CEvent* event) {
    // m_pSubTask dereferenced unchecked (TERAMATI).
    if (!m_pSubTask->MakeAbortable(ped, priority, event))
        return false;
    if (m_pad86[0] && m_chatStarted) {
        ExtReleasePedConversation();
        m_chatStarted = 0;
    }
    return true;
}

CTask* CTaskComplexPartnerChat::GetPartnerSequence() {
    void* sequence = ExtTaskNew(0x70);
    ExtSequenceCtor(sequence);
    void* turn = ExtTaskNew(0x38);
    ExtTurnToFaceCtor(turn, m_pPartner, headingChangeRateFrac,
                      0.001f);
    ExtSequenceAddTask(sequence, turn);

    const int8 numLoops = m_numLoops;
    const CVector targetPos = m_targetPos;
    const uint8 isLeader = m_isLeader;
    if (!isLeader) {
        // Copy the partner's m_useAudio; the partner task is
        // dereferenced unchecked (TERAMATI).
        void* intelligence = At<void*>(m_pPartner, 0x538);
        const void* partnerTask =
            ExtFindTaskByType(intelligence, 1204);
        m_pad86[0] = At<uint8>(partnerTask, 0x86);
    }

    if (m_pad86[0]) {
        // Audio chat: two CTaskComplexChat tasks, chatter
        // first. The stage index (3 - m_numLoops) is not
        // bounds-checked against the table (quirk, TERAMATI);
        // reaching the conversation length resets m_numLoops
        // to 0, which also ends the partner loop in the base
        // class (INFERENSI).
        const int32 stageIndex = 3 - static_cast<int32>(m_numLoops);
        const uint16 contextLeader =
            sConversation[stageIndex * 2];
        const uint16 contextOther =
            sConversation[stageIndex * 2 + 1];
        if (stageIndex == sConversationLength)
            m_numLoops = 0;
        const uint16 context =
            isLeader ? contextLeader : contextOther;
        ExtSequenceAddTask(
            sequence,
            MakeComplexChat(isLeader ? 1 : 0, m_pPartner,
                            m_numLoops, context));
        ExtSequenceAddTask(
            sequence,
            MakeComplexChat(isLeader ? 0 : 1, m_pPartner,
                            m_numLoops, context));
        return static_cast<CTask*>(sequence);
    }

    // Non-audio chat: deterministic pseudo-random split of
    // 6500ms between the two partners from the target
    // position and loop count (TERAMATI arithmetic; the
    // intent is INFERENSI). Leader does the chat anim first,
    // the other stands still first, with the times swapped.
    float sum = static_cast<float>(numLoops << 4);
    sum = targetPos.x + sum;
    sum = targetPos.y + sum;
    sum = targetPos.z + sum;
    const int32 bucket = static_cast<int32>(sum) & 0x7F;
    const float frac = static_cast<float>(bucket) * 0.0078125f;
    const int32 timeA =
        static_cast<int32>(frac * 3000.0f + 3500.0f);
    const int32 timeB =
        static_cast<int32>((1.0f - frac) * 3000.0f + 3500.0f);
    if (isLeader) {
        ExtSequenceAddTask(sequence, MakeSimpleChat(timeA));
        ExtSequenceAddTask(sequence, MakeStandStill(timeB));
    } else {
        ExtSequenceAddTask(sequence, MakeStandStill(timeA));
        ExtSequenceAddTask(sequence, MakeSimpleChat(timeB));
    }
    return static_cast<CTask*>(sequence);
}

void CTaskComplexPartnerChat::Serialize() {
    SaveValue<int32>(GetTaskType());
    if (GetTaskType() != 1204) {
        ExtClassSerializeError(1204, GetTaskType());
        return;
    }
    SaveValue<int32>(ExtGettPoolPedRef(m_pPartner));
    SaveRaw(m_idString, 32);
    SaveRaw(&m_isLeader, 1);
    SaveValue<float>(m_meetDist);
    SaveRaw(&m_numLoops, 1);
    SaveRaw(&m_pad86[0], 1); // m_useAudio
    SaveRaw(&m_pad86[1], 1); // m_defaultToNonAudio
    SaveValue<CVector>(m_targetPos);
}

CTask* CTaskComplexPartnerChat::CreateTask() {
    const int32 partnerRef = LoadValue<int32>();
    CPed* partner = partnerRef == -1
        ? nullptr
        : static_cast<CPed*>(ExtGetPed(partnerRef));
    char idString[32];
    LoadRaw(idString, 32);
    const uint8 isLeader = LoadValue<uint8>();
    const float meetDist = LoadValue<float>();
    const int8 numLoops = LoadValue<int8>();
    const uint8 useAudio = LoadValue<uint8>();
    const uint8 defaultToNonAudio = LoadValue<uint8>();
    const CVector targetPos = LoadValue<CVector>();
    return new CTaskComplexPartnerChat(
        idString, partner, isLeader, meetDist, numLoops,
        useAudio, defaultToNonAudio, targetPos);
}
