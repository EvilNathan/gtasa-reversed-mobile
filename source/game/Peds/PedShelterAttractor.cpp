#include "PedShelterAttractor.h"

#include <cmath>
#include <cstdlib>
#include <cstring>

// CPedShelterAttractor bodies; see PedShelterAttractor.h.
// External dependencies are declared with their original mangled
// names (TERAMATI via PLT/GOT) for dedupe when integrating;
// CTaskComplexGoToAttractor is already reversed in
// Task/TaskComplexGoToAttractor.h but including it here would
// pull in its CTaskComplex copy, so the same asm-label route as
// PedAttractor.cpp is used.

// CTask pool allocation (PLT 0x22C460).
void* TaskOperatorNew(std::size_t size) asm("_ZN5CTasknwEm");
// CTaskComplexGoToAttractor ctor (PLT 0x22B4B0), size 0x40.
CTask* TaskGoToAttractorCtor(void* self, CPedAttractor* attractor,
                             const CVector& pos, float heading,
                             float time, int32 slot, int32 moveState)
    asm("_ZN25CTaskComplexGoToAttractorC1EP13CPedAttractorRK7CVectorffii");

const int32 CPedShelterAttractor::ms_iMaxSlots = 5;
const float CPedShelterAttractor::ms_fSpacing = 1.0f;
const float CPedShelterAttractor::ms_fAchieveQueueTime = 30000.0f;
const float CPedShelterAttractor::ms_fAchieveQueueShuffleTime = 3000.0f;
const float CPedShelterAttractor::ms_fArriveRange = 0.5f;
const float CPedShelterAttractor::ms_fHeadingRange = 6.28f;
const float CPedShelterAttractor::ms_fDeltaPos = 0.1f;
const float CPedShelterAttractor::ms_fDeltaHeading = 0.1f;

SArray<CVector> CPedShelterAttractor::ms_displacements;

namespace {

// rand() scaled to [0, 1): 2^-31, constant at 0x70C0E0
// (TERAMATI, bits 0x30000000).
constexpr float kRandScale = 4.656612873077393e-10f;
// 2*pi, constant at 0x710AF4 (TERAMATI, bits 0x40C90FDB).
constexpr float kTwoPi = 6.2831855f;

} // namespace

// 0x5A4E70 (D0; weak in the original, where the base-dtor body
// and the pool operator delete are inlined). The defaulted
// destructor plus the inherited CPedAttractor::operator delete
// reproduce that behaviour.
CPedShelterAttractor::~CPedShelterAttractor() = default;

// 0x5A4E68 (weak in the original: header-inline there).
int32 CPedShelterAttractor::GetType() const {
    return 4;
}

// 0x5A0958: unconditional true; the ped argument is not read.
bool CPedShelterAttractor::IsAtHeadOfQueue(CPed* /*ped*/) const {
    return true;
}

// 0x5A09B4: on first use (table empty) generates ms_iMaxSlots
// displacements -- angle uniform in [0, 2pi), radius uniform in
// [0, 2), z = 0 -- redrawing any candidate whose squared
// distance to an existing entry (entry z included, always 0) is
// < 1, with no retry limit (quirk kept). Generation is skipped
// entirely when the table is non-empty, even if it somehow holds
// fewer than ms_iMaxSlots entries (quirk kept). The returned
// pointer is unchecked: an out-of-range slot reads/writes past
// the table (quirk kept).
CVector* CPedShelterAttractor::GetDisplacement(int32 slot) {
    if (ms_displacements.numEntries == 0) {
        int32 generated = 0;
        while (generated < ms_iMaxSlots) {
            const float angle =
                static_cast<float>(std::rand()) * kRandScale * kTwoPi;
            float x = std::cos(angle);
            float y = std::sin(angle);
            const float radius =
                static_cast<float>(std::rand()) * kRandScale * 2.0f;
            x *= radius;
            y *= radius;
            bool conflict = false;
            for (uint32 i = 0; i < ms_displacements.numEntries; i++) {
                const CVector& entry = ms_displacements.dataPtr[i];
                const float dx = entry.x - x;
                const float dy = entry.y - y;
                const float dist2 = dx * dx + dy * dy + entry.z * entry.z;
                if (dist2 < 1.0f) {
                    conflict = true;
                    break;
                }
            }
            if (conflict) {
                continue;
            }
            ms_displacements.Add(CVector(x, y, 0.0f));
            generated++;
        }
    }
    return &ms_displacements.dataPtr[slot];
}

// 0x5A0960: only writes pos when m_pEffect is non-null; the
// effect itself is never dereferenced beyond the null check
// (quirk kept).
void CPedShelterAttractor::ComputeAttractPos(int32 slot,
                                             CVector& pos) const {
    if (m_pEffect) {
        const CVector* displacement = GetDisplacement(slot);
        pos.x = m_vPos.x + displacement->x;
        pos.y = m_vPos.y + displacement->y;
        pos.z = m_vPos.z + displacement->z;
    }
}

// 0x5A0B7C: fresh random heading on every call; slot unused.
void CPedShelterAttractor::ComputeAttractHeading(int32 /*slot*/,
                                                 float& heading) const {
    heading = static_cast<float>(std::rand()) * kRandScale * kTwoPi;
}

// 0x5A0BC0: shelter departure. Quirks kept (TERAMATI): only a
// ped in m_arrivedPeds can depart -- one still walking in
// m_attractPeds returns false and stays registered; arrived peds
// behind the departed one are NOT shuffled forward (unlike the
// base); the departed ped's task pair is removed without
// destroying its task; every walking ped is re-tasked with a
// plain GoTo (no sequence/stand-still) to the same slot -- the
// arrived count after removal, re-read each iteration -- with
// move state 4 and m_fAchieveQueueTime. pos is uninitialised in
// the original when m_pEffect is null (ComputeAttractPos writes
// nothing); here CVector's default member initialisers zero it
// instead (known deviation, inherited from Vector.h).
bool CPedShelterAttractor::BroadcastDeparture(CPed* ped) {
    const int32 arrivedCount = static_cast<int32>(m_arrivedPeds.numEntries);
    if (arrivedCount < 1) {
        return false;
    }
    int32 slot = -1;
    for (int32 i = 0; i < arrivedCount; i++) {
        if (m_arrivedPeds.dataPtr[i] == ped) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        return false;
    }
    for (uint32 i = 0; i < m_pedTaskPairs.numEntries; i++) {
        if (m_pedTaskPairs.dataPtr[i].m_pPed == ped) {
            std::memmove(&m_pedTaskPairs.dataPtr[i],
                         &m_pedTaskPairs.dataPtr[i + 1],
                         static_cast<std::size_t>(
                             m_pedTaskPairs.numEntries - 1 - i) *
                             sizeof(CPedTaskPair));
            m_pedTaskPairs.numEntries--;
            break;
        }
    }
    std::memmove(&m_arrivedPeds.dataPtr[slot],
                 &m_arrivedPeds.dataPtr[slot + 1],
                 static_cast<std::size_t>(arrivedCount - 1 - slot) *
                     sizeof(CPed*));
    m_arrivedPeds.numEntries--;

    const int32 attractCount = static_cast<int32>(m_attractPeds.numEntries);
    for (int32 i = 0; i < attractCount; i++) {
        CPed* attractPed = m_attractPeds.dataPtr[i];
        const int32 freeSlot =
            static_cast<int32>(m_arrivedPeds.numEntries);
        CVector pos;
        float heading;
        ComputeAttractPos(freeSlot, pos);
        ComputeAttractHeading(freeSlot, heading);
        CTask* task = TaskGoToAttractorCtor(TaskOperatorNew(0x40), this,
                                            pos, heading,
                                            m_fAchieveQueueTime, freeSlot,
                                            4);
        SetTaskForPed(attractPed, task);
    }
    return true;
}
