#include "TaskComplexPartnerGreet.h"

#include <cstddef>
#include <cstdlib>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. Bytes +0x86/+0x87 are
// base-class padding and +0x88 is m_subType's low byte; the
// chat-audio branch in CreateFirstSubTask touches them
// exactly as the base-class copy does (quirk, TERAMATI).

namespace {

extern "C" {
uint8 ExtRequestPedConversation(void* ped, void* partner)
    asm("_ZN23CAEPedSpeechAudioEntity22RequestPedConversationEP4CPedS1_");
void ExtStopPlayingHandSignal(void* ped)
    asm("_ZN4CPed21StopPlayingHandSignalEv");
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtStandStillCtor(void* self, int32 time, bool a, bool b,
                       float radius)
    asm("_ZN21CTaskSimpleStandStillC1Eibbf");
uint8 ExtShouldLoadGangAnims()
    asm("_ZN22CTaskComplexGangLeader19ShouldLoadGangAnimsEv");
int32 ExtGetAnimBlockIndex(const char* name)
    asm("_ZN12CAnimManager22GetAnimationBlockIndexEPKc");
void ExtAddAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager15AddAnimBlockRefEi");
void ExtRemoveAnimBlockRef(int32 index)
    asm("_ZN12CAnimManager18RemoveAnimBlockRefEi");
void ExtRequestModel(int32 model, int32 flags)
    asm("_ZN10CStreaming12RequestModelEii");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtTurnToFaceCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void ExtRunAnimCtor(void* self, int32 animGroup, int32 animId,
                    float blendDelta, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");
void ExtDoHandSignalCtor(void* self)
    asm("_ZN23CTaskSimpleDoHandSignalC1Ev");
void ExtRunTimedAnimCtor(void* self, int32 animGroup,
                         int32 animId, float blendDelta,
                         float blendDelta2, int32 time,
                         int32 time2, const char* name, bool flag)
    asm("_ZN23CTaskSimpleRunTimedAnimC2E12AssocGroupId11AnimationIdffiiPKcb");

extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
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

void* MakeStandStill(int32 time) {
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, time, false, false, 8.0f);
    return task;
}

void* MakeDoHandSignal() {
    void* task = ExtTaskNew(0x18);
    ExtDoHandSignalCtor(task);
    return task;
}

// Constructed as CTaskSimpleRunTimedAnim, then the vtable
// pointer is overwritten with CTaskSimpleChat's (quirk,
// TERAMATI, same pattern as PartnerChat). AssocGroupId 0 /
// AnimationId 12 names are BELUM TERBUKTI; the string is
// "Chat" (TERAMATI).
void* MakeSimpleChat(int32 time) {
    void* task = ExtTaskNew(0x40);
    ExtRunTimedAnimCtor(task, 0, 12, 4.0f, -4.0f, time, 416,
                        "Chat", false);
    At<void*>(task, 0) = vtSimpleChat + 0x10;
    return task;
}

// (rand() & 0xFFFF) / 65536 * 4000 truncated, + 3000, so
// 3000..6999 (TERAMATI constants 1.52587890625e-05f and
// 4000.0f; the float arithmetic is exact at these values).
int32 RandTime() {
    const float frac =
        static_cast<float>(std::rand() & 0xFFFF) *
        1.52587890625e-05f;
    return static_cast<int32>(frac * 4000.0f) + 3000;
}

} // namespace

CTaskComplexPartnerGreet::CTaskComplexPartnerGreet(
    char* idString, CPed* partner, uint8 isLeader,
    float meetDist, int32 subType, CVector targetPos)
    : CTaskComplexPartner(idString, partner, isLeader, meetDist,
                          1, 1, targetPos) {
    m_subType = subType;
    m_taskType = 1203;
    std::strcpy(m_animString, "gangs");
}

CTaskComplexPartnerGreet::~CTaskComplexPartnerGreet() {
    // Base dtor (CleanUpOldReference + RemoveStreamedAnims)
    // is the whole body, as in the original shared D1/D2.
}

CTask* CTaskComplexPartnerGreet::Clone() const {
    return new CTaskComplexPartnerGreet(
        const_cast<char*>(m_idString), m_pPartner, m_isLeader,
        m_meetDist, m_subType, m_targetPos);
}

int32 CTaskComplexPartnerGreet::GetTaskType() const {
    return 1203;
}

CTask* CTaskComplexPartnerGreet::CreateFirstSubTask(CPed* ped) {
    // Logic copy of CTaskComplexPartner::CreateFirstSubTask,
    // chat-audio branch included (see header quirk note).
    if (m_isLeader && m_taskType == 1204 && At<uint8>(this, 0x86)) {
        if (ExtRequestPedConversation(ped, m_pPartner) & 0xFF) {
            At<uint8>(this, 0x88) = 1; // m_subType low byte
        } else if (!At<uint8>(this, 0x87)) {
            return nullptr;
        } else {
            At<uint8>(this, 0x86) = 0;
        }
    }
    ExtStopPlayingHandSignal(ped);
    return static_cast<CTask*>(MakeStandStill(50));
}

void CTaskComplexPartnerGreet::StreamRequiredAnims() {
    const uint8 referenced = m_animsReferenced;
    const uint8 shouldLoad = ExtShouldLoadGangAnims();
    if (referenced) {
        if (shouldLoad)
            return;
        ExtRemoveAnimBlockRef(ExtGetAnimBlockIndex(m_animString));
        m_animsReferenced = 0;
        return;
    }
    if (!shouldLoad)
        return;
    const int32 index = ExtGetAnimBlockIndex(m_animString);
    // Anim block stride 0x20, flag byte at +0x10 (name BELUM
    // TERBUKTI). A negative index reads before the array,
    // as in the original (quirk, TERAMATI).
    if (animBlocks[index * 0x20 + 0x10] == 1) {
        ExtAddAnimBlockRef(index);
        m_animsReferenced = 1;
    } else {
        // Model not loaded yet: request it and leave
        // m_animsReferenced clear so a later call retries.
        ExtRequestModel(index + 25575, 8);
    }
}

CTask* CTaskComplexPartnerGreet::GetPartnerSequence() {
    void* sequence = ExtTaskNew(0x70);
    ExtSequenceCtor(sequence);
    void* turn = ExtTaskNew(0x38);
    ExtTurnToFaceCtor(turn, m_pPartner, headingChangeRateFrac,
                      0.001f);
    ExtSequenceAddTask(sequence, turn);

    // Greet anim, group 52 (name BELUM TERBUKTI). Subtypes
    // outside 0..5 (unsigned compare, so negatives too) add
    // no greet anim (TERAMATI).
    int32 animId = -1;
    switch (m_subType) {
    case 0: animId = 289; break;
    case 1: animId = 290; break;
    case 2: animId = m_isLeader ? 291 : 292; break;
    case 3: animId = 293; break;
    case 4: animId = 294; break;
    case 5: animId = 295; break;
    default: break;
    }
    if (animId >= 0) {
        void* greet = ExtTaskNew(0x30);
        ExtRunAnimCtor(greet, 52, animId, 4.0f, false);
        ExtSequenceAddTask(sequence, greet);
    }

    // Five rand() draws happen unconditionally, in this
    // order, before the leader branch (TERAMATI).
    const int32 time1 = RandTime();
    const int32 time2 = RandTime();
    const int32 time3 = RandTime();
    const int32 time4 = RandTime();
    const int32 extra = std::rand();

    // Leader signals first, then waits, then chats for
    // time2; the partner waits first, signals, chats for
    // time1, then waits time2. The optional extra round
    // (stand still time3 + chat time4) is shared. Order and
    // time assignment are asymmetric (quirk, TERAMATI).
    if (m_isLeader) {
        ExtSequenceAddTask(sequence, MakeDoHandSignal());
        ExtSequenceAddTask(sequence, MakeStandStill(1000));
        ExtSequenceAddTask(sequence, MakeStandStill(time1));
        ExtSequenceAddTask(sequence, MakeSimpleChat(time2));
    } else {
        ExtSequenceAddTask(sequence, MakeStandStill(1000));
        ExtSequenceAddTask(sequence, MakeDoHandSignal());
        ExtSequenceAddTask(sequence, MakeSimpleChat(time1));
        ExtSequenceAddTask(sequence, MakeStandStill(time2));
    }
    if (extra & 1) {
        ExtSequenceAddTask(sequence, MakeStandStill(time3));
        ExtSequenceAddTask(sequence, MakeSimpleChat(time4));
    }
    return static_cast<CTask*>(sequence);
}
