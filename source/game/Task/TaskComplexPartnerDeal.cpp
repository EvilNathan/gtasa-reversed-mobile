#include "TaskComplexPartnerDeal.h"

#include <cstddef>
#include <cstring>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. The original ctor and
// Clone inline the CTaskComplexPartner ctor (only the
// CTaskComplex ctor is called out-of-line, at 0x64FBF8 /
// 0x652814); calling the base ctor here writes the same
// fields with the same values. CreateFirstSubTask likewise
// duplicates the base body instead of calling it.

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
// AssocGroupId/AnimationId are int32-sized enums; the bool
// argument is a real bool (mangling ...fb, TERAMATI).
void ExtRunAnimCtor(void* self, int32 animGroup, int32 animId,
                    float blendDelta, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");

extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
// Anim block stride 0x20, flag byte at +0x10 (name BELUM
// TERBUKTI, as in the base class).
extern char animBlocks[] asm("_ZN12CAnimManager14ms_aAnimBlocksE");
} // extern "C"

template <typename T>
T& At(void* base, std::size_t off) {
    return *reinterpret_cast<T*>(static_cast<uint8*>(base) + off);
}

} // namespace

CTaskComplexPartnerDeal::CTaskComplexPartnerDeal(
    char* idString, CPed* partner, uint8 isLeader,
    float meetDist, CVector targetPos)
    : CTaskComplexPartner(idString, partner, isLeader, meetDist,
                          1, 1, targetPos) {
    m_taskType = 1202;
    std::strcpy(m_animString, "gangs");
}

CTaskComplexPartnerDeal::~CTaskComplexPartnerDeal() {
    // Base dtor (CleanUpOldReference + RemoveStreamedAnims)
    // runs after this body, as in the original (whose D1/D2
    // is the base destructor itself, ICF-merged).
}

CTask* CTaskComplexPartnerDeal::Clone() const {
    // m_idString is passed but never read by the ctor; the
    // original inlines the ctor and does not read it either.
    return new CTaskComplexPartnerDeal(
        const_cast<char*>(m_idString), m_pPartner, m_isLeader,
        m_meetDist, m_targetPos);
}

int32 CTaskComplexPartnerDeal::GetTaskType() const {
    return 1202;
}

CTask* CTaskComplexPartnerDeal::CreateFirstSubTask(CPed* ped) {
    // Byte-for-byte copy of the base function (TERAMATI),
    // including the Chat-only branch: +0x86/+0x87 are the
    // base tail padding (m_pad86, Chat's m_useAudio/
    // m_defaultToNonAudio) and +0x88 is one past this
    // class's size (Chat's m_chatStarted). Unreachable for a
    // normally constructed Deal task (m_taskType is 1202).
    if (m_isLeader && m_taskType == 1204 &&
        At<uint8>(this, 0x86)) {
        if (ExtRequestPedConversation(ped, m_pPartner) & 0xFF) {
            At<uint8>(this, 0x88) = 1;
        } else if (!At<uint8>(this, 0x87)) {
            return nullptr;
        } else {
            At<uint8>(this, 0x86) = 0;
        }
    }
    ExtStopPlayingHandSignal(ped);
    void* task = ExtTaskNew(0x28);
    ExtStandStillCtor(task, 50, false, false, 8.0f);
    return static_cast<CTask*>(task);
}

void CTaskComplexPartnerDeal::StreamRequiredAnims() {
    // m_animsReferenced is read before the gate call
    // (TERAMATI order). Unlike the base there is no
    // empty-m_animString check; the block index is used
    // unchecked, so a missing block (index -1) reads the
    // flag byte before the array or requests model 25574
    // (quirk kept, TERAMATI arithmetic).
    const uint8 referenced = m_animsReferenced;
    const uint8 shouldLoad = ExtShouldLoadGangAnims() & 0xFF;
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
    if (animBlocks[index * 0x20 + 0x10] == 1) {
        ExtAddAnimBlockRef(index);
        m_animsReferenced = 1;
    } else {
        ExtRequestModel(index + 25575, 8);
    }
}

CTask* CTaskComplexPartnerDeal::GetPartnerSequence() {
    void* sequence = ExtTaskNew(0x70);
    ExtSequenceCtor(sequence);
    const uint8 isLeader = m_isLeader;
    void* turn = ExtTaskNew(0x38);
    // Second float is the literal 0.02f at 0x733880
    // (TERAMATI), not ms_fHeadingTolerance.
    ExtTurnToFaceCtor(turn, m_pPartner, headingChangeRateFrac,
                      0.02f);
    ExtSequenceAddTask(sequence, turn);
    void* runAnim = ExtTaskNew(0x30);
    // AssocGroupId 52 / AnimationId 287 (leader) or 288
    // names are BELUM TERBUKTI.
    ExtRunAnimCtor(runAnim, 52, isLeader ? 287 : 288, 4.0f,
                   false);
    ExtSequenceAddTask(sequence, runAnim);
    return static_cast<CTask*>(sequence);
}
