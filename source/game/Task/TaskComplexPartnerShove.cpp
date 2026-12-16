#include "TaskComplexPartnerShove.h"

#include <cstddef>

// See header. All offsets/addresses TERAMATI from the arm64
// disassembly unless marked otherwise. The original ctor
// inlines the CTaskComplexPartner body (calling only
// CTaskComplex::CTaskComplex) and re-stores m_numLoops
// after RegisterReference; calling the base ctor here is
// observably the same apart from vptr transitions.

namespace {

extern "C" {
void* ExtTaskNew(std::size_t size) asm("_ZN5CTasknwEm");
void ExtSequenceCtor(void* self)
    asm("_ZN20CTaskComplexSequenceC1Ev");
void ExtSequenceAddTask(void* self, void* task)
    asm("_ZN20CTaskComplexSequence7AddTaskEP5CTask");
void ExtTurnToFaceCtor(void* self, void* entity, float a, float b)
    asm("_ZN35CTaskComplexTurnToFaceEntityOrCoordC1EP7CEntityff");
void ExtRunAnimCtor(void* self, int32 animGroup, int32 animId,
                    float blendDelta, bool flag)
    asm("_ZN18CTaskSimpleRunAnimC1E12AssocGroupId11AnimationIdfb");

extern float headingChangeRateFrac
    asm("_ZN25CTaskSimpleAchieveHeading25ms_fHeadingChangeRateFracE");
} // extern "C"

} // namespace

CTaskComplexPartnerShove::CTaskComplexPartnerShove(
    char* idString, CPed* partner, uint8 isLeader,
    float meetDist, int32 numLoops, CVector targetPos)
    : CTaskComplexPartner(idString, partner, isLeader, meetDist,
                          0, numLoops, targetPos) {
    m_taskType = 1209;
}

CTaskComplexPartnerShove::~CTaskComplexPartnerShove() {
    // Base dtor (CleanUpOldReference + RemoveStreamedAnims)
    // is the whole body, as in the original shared D1/D2.
}

CTask* CTaskComplexPartnerShove::Clone() const {
    // m_numLoops is loaded zero-extended in the original
    // (ldrb at +0x6F, quirk TERAMATI); the ctor truncates
    // it back to the same int8 byte.
    return new CTaskComplexPartnerShove(
        const_cast<char*>(m_idString), m_pPartner, m_isLeader,
        m_meetDist, static_cast<uint8>(m_numLoops), m_targetPos);
}

int32 CTaskComplexPartnerShove::GetTaskType() const {
    return 1209;
}

CTask* CTaskComplexPartnerShove::GetPartnerSequence() {
    void* sequence = ExtTaskNew(0x70);
    ExtSequenceCtor(sequence);
    void* turn = ExtTaskNew(0x38);
    ExtTurnToFaceCtor(turn, m_pPartner, headingChangeRateFrac,
                      0.001f);
    ExtSequenceAddTask(sequence, turn);

    // Shove anim, group 0 (names BELUM TERBUKTI): leader
    // 164, non-leader 142. m_isLeader is read only after
    // the turn task is added, as in the original.
    void* shove = ExtTaskNew(0x30);
    ExtRunAnimCtor(shove, 0, m_isLeader ? 164 : 142, 4.0f, false);
    ExtSequenceAddTask(sequence, shove);
    return static_cast<CTask*>(sequence);
}
